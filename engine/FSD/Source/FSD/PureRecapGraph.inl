// Assemble stock K2 nodes for the cooked Damage Recap graphs.

using K2 = UEdGraphSchema_K2;
using Math = UKismetMathLibrary;
using Arrays = UKismetArrayLibrary;
using Strings = UKismetStringLibrary;
using Text = UKismetTextLibrary;
using System = UKismetSystemLibrary;
using Gameplay = UGameplayStatics;
using Pin = UEdGraphPin;

// Describe a scalar, object or array pin without adding runtime types.
FEdGraphPinType RecapType(FName Kind, UObject* Class = nullptr, bool Array = false)
{
    FEdGraphPinType Type;
    Type.PinCategory = Kind;
    Type.PinSubCategoryObject = Class;
    if (Array) Type.ContainerType = EPinContainerType::Array;
    return Type;
}

// Check every pin name during authoring so an engine mismatch cannot quietly miswire a graph.
Pin* Port(UEdGraphNode* Node, const TCHAR* Name)
{
    auto* Result = Node->FindPin(Name);
    checkf(Result, TEXT("Missing pin %s on %s"), Name, *Node->GetNodeTitle(ENodeTitleType::FullTitle).ToString());
    return Result;
}

// Let K2 apply native type conversions and wildcard specialization.
void Link(Pin* From, Pin* To)
{
    checkf(From && To && GetDefault<K2>()->TryCreateConnection(From, To), TEXT("Cannot wire %s to %s in %s"),
        From ? *From->PinName.ToString() : TEXT("<none>"), To ? *To->PinName.ToString() : TEXT("<none>"),
        From ? *From->GetOwningNode()->GetGraph()->GetName() : TEXT("<unknown>"));
}

// Carry either a connected value or a stock pin's serialized default.
struct FRecapArg
{
    Pin* Value = nullptr;
    FString Literal;
    FRecapArg(Pin* In) : Value(In) {}
    FRecapArg(const TCHAR* In) : Literal(In) {}
    FRecapArg(const FString& In) : Literal(In) {}
    // Preserve class and object defaults supplied by K2.
    void Apply(Pin* To) const { if (Value) Link(Value, To); else To->DefaultValue = Literal; }
};

// Allow natural brace initialization for named pins and parameter types.
template<class T> struct FRecapNamed
{
    const TCHAR* Key;
    T Value;
};
using FRecapArgs = std::initializer_list<FRecapNamed<FRecapArg>>;

// Author a branch or sequence with an explicit continuation pin.
struct FRecapGraph
{
    UBlueprint* BP;
    UEdGraph* Graph;
    Pin* Exec;
    FEdGraphPinType ResultType;

    // Place each generated node with enough spacing for review in the editor.
    template<class NodeType> NodeType* Add()
    {
        auto* Node = NewObject<NodeType>(Graph);
        Graph->AddNode(Node, false, false);
        Node->CreateNewGuid();
        Node->NodePosX = (Graph->Nodes.Num() % 7) * 320;
        Node->NodePosY = (Graph->Nodes.Num() / 7) * 155;
        return Node;
    }

    // Attach an impure node to the current execution chain.
    void Step(UEdGraphNode* Node)
    {
        Link(Exec, Port(Node, TEXT("execute")));
        Exec = Port(Node, TEXT("then"));
    }

    // Invoke a stock function or a previously declared widget function.
    UK2Node_CallFunction* Call(UClass* Class, const TCHAR* Name, FRecapArgs Args = {}, Pin* Target = nullptr, bool Local = false)
    {
        auto* Fn = Class->FindFunctionByName(Name);
        checkf(Fn, TEXT("Missing function %s.%s"), *Class->GetName(), Name);
        UK2Node_CallFunction* Node = Class == Arrays::StaticClass() ? Add<UK2Node_CallArrayFunction>() : Add<UK2Node_CallFunction>();
        if (Local) Node->FunctionReference.SetSelfMember(Name);
        else Node->SetFromFunction(Fn);
        Node->AllocateDefaultPins();
        if (Target) Link(Target, Port(Node, TEXT("self")));
        for (const auto& Arg : Args) Arg.Value.Apply(Port(Node, Arg.Key));
        if (Node->FindPin(TEXT("execute"))) Step(Node);
        return Node;
    }

    // Use a typed function return pin as an expression.
    Pin* Value(UClass* Class, const TCHAR* Name, FRecapArgs Args = {}, Pin* Target = nullptr)
    {
        return Port(Call(Class, Name, Args, Target), TEXT("ReturnValue"));
    }

    // Invoke a generated helper on the same widget.
    UK2Node_CallFunction* Local(const TCHAR* Name, FRecapArgs Args = {})
    {
        return Call(BP->SkeletonGeneratedClass, Name, Args, nullptr, true);
    }

    // Read a local member or a reflected field on another object.
    Pin* Get(const TCHAR* Name, Pin* Target = nullptr, UClass* Class = nullptr)
    {
        auto* Node = Add<UK2Node_VariableGet>();
        if (Target) Node->VariableReference.SetExternalMember(Name, Class);
        else Node->VariableReference.SetSelfMember(Name);
        Node->AllocateDefaultPins();
        if (Target) Link(Target, Port(Node, TEXT("self")));
        return Port(Node, Name);
    }

    // Write a local state variable or an exposed stock property.
    void Set(const TCHAR* Name, FRecapArg Arg, Pin* Target = nullptr, UClass* Class = nullptr)
    {
        auto* Node = Add<UK2Node_VariableSet>();
        if (Target) Node->VariableReference.SetExternalMember(Name, Class);
        else Node->VariableReference.SetSelfMember(Name);
        Node->AllocateDefaultPins();
        if (Target) Link(Target, Port(Node, TEXT("self")));
        Arg.Apply(Port(Node, Name));
        Step(Node);
    }

    // Produce the widget or actor's self reference.
    Pin* Self()
    {
        auto* Node = Add<UK2Node_Self>();
        Node->AllocateDefaultPins();
        return Port(Node, TEXT("self"));
    }

    // Cast through the original Unreal hierarchy.
    Pin* Cast(Pin* Object, UClass* Class)
    {
        auto* Node = Add<UK2Node_DynamicCast>();
        Node->TargetType = Class;
        Node->SetPurity(true);
        Node->AllocateDefaultPins();
        Link(Object, Node->GetCastSourcePin());
        return Node->GetCastResultPin();
    }

    // Test for a valid UObject before calling it.
    Pin* Valid(Pin* Object)
    {
        return Value(System::StaticClass(), TEXT("IsValid"), {{TEXT("Object"), Object}});
    }

    // Emit one stock unary or binary math node.
    Pin* Calc(const TCHAR* Name, FRecapArg A, FRecapArg B = TEXT(""))
    {
        auto* Node = Call(Math::StaticClass(), Name, {{TEXT("A"), A}});
        if (auto* Input = Node->FindPin(TEXT("B"))) B.Apply(Input);
        return Port(Node, TEXT("ReturnValue"));
    }

    // Emit a stock string operation.
    Pin* Str(const TCHAR* Name, FRecapArgs Args) { return Value(Strings::StaticClass(), Name, Args); }

    // Sequence actions that should run after either branch has finished.
    template<class Action> void Sequence(Action Do)
    {
        auto* Node = Add<UK2Node_ExecutionSequence>();
        Node->AllocateDefaultPins();
        Link(Exec, Port(Node, TEXT("execute")));
        Exec = Port(Node, TEXT("then_0"));
        Do();
        Exec = Port(Node, TEXT("then_1"));
    }

    // Build two paths, each with its own flow, followed by an outer continuation.
    template<class True, class False> void If(Pin* Condition, True Yes, False No)
    {
        Sequence([&] {
            auto* Branch = Add<UK2Node_IfThenElse>();
            Branch->AllocateDefaultPins();
            Link(Exec, Port(Branch, TEXT("execute")));
            Link(Condition, Port(Branch, TEXT("Condition")));
            Exec = Port(Branch, TEXT("then"));
            Yes();
            Exec = Port(Branch, TEXT("else"));
            No();
        });
    }

    // Build a conditional action with no else-side effects.
    template<class Action> void If(Pin* Condition, Action Yes) { If(Condition, Yes, [] {}); }

    // Visit an inclusive range using the stock Blueprint loop macro.
    template<class Body> void Loop(FRecapArg First, FRecapArg Last, Body Visit)
    {
        auto* Macros = LoadObject<UBlueprint>(nullptr, TEXT("/Engine/EditorBlueprintResources/StandardMacros.StandardMacros"));
        check(Macros);
        UEdGraph* Definition = nullptr;
        for (auto* Item : Macros->MacroGraphs) if (Item->GetFName() == TEXT("ForLoop")) Definition = Item;
        check(Definition);
        auto* Node = Add<UK2Node_MacroInstance>();
        Node->SetMacroGraph(Definition);
        Node->AllocateDefaultPins();
        Link(Exec, Port(Node, TEXT("execute")));
        First.Apply(Port(Node, TEXT("FirstIndex")));
        Last.Apply(Port(Node, TEXT("LastIndex")));
        Exec = Port(Node, TEXT("LoopBody"));
        Visit(Port(Node, TEXT("Index")));
        Exec = Port(Node, TEXT("Completed"));
    }

    // Return from an authored function, including early exits from a loop.
    void Return(FRecapArg Arg = TEXT(""))
    {
        auto* Node = Add<UK2Node_FunctionResult>();
        Node->AllocateDefaultPins();
        if (!ResultType.PinCategory.IsNone()) Arg.Apply(Node->CreateUserDefinedPin(TEXT("Result"), ResultType, EGPD_Input));
        Link(Exec, Port(Node, TEXT("execute")));
    }

    // Use the engine's typed array thunks for the rolling ledger.
    UK2Node_CallFunction* Array(const TCHAR* Op, const TCHAR* Field, FRecapArgs Args = {})
    {
        auto* Node = Call(Arrays::StaticClass(), Op, {{TEXT("TargetArray"), Get(Field)}});
        for (const auto& Arg : Args) Arg.Value.Apply(Port(Node, Arg.Key));
        return Node;
    }

    // Get one array element using the caller's checked index.
    Pin* At(const TCHAR* Field, FRecapArg Index)
    {
        return Port(Array(TEXT("Array_Get"), Field, {{TEXT("Index"), Index}}), TEXT("Item"));
    }

    // Read an array length or final index.
    Pin* Length(const TCHAR* Field) { return Port(Array(TEXT("Array_Length"), Field), TEXT("ReturnValue")); }
    Pin* Last(const TCHAR* Field) { return Port(Array(TEXT("Array_LastIndex"), Field), TEXT("ReturnValue")); }

    // Update a previously allocated element without resizing the array.
    void Put(const TCHAR* Field, FRecapArg Index, FRecapArg Item)
    {
        Array(TEXT("Array_Set"), Field, {{TEXT("Index"), Index}, {TEXT("Item"), Item}, {TEXT("bSizeToFit"), TEXT("false")}});
    }

    // Use the mission world clock so pausing solo play does not age the selection.
    Pin* Now() { return Value(Gameplay::StaticClass(), TEXT("GetTimeSeconds")); }
};

// Compare object references, including null references.
Pin* Same(FRecapGraph& G, Pin* A, Pin* B)
{
    return G.Calc(TEXT("EqualEqual_ObjectObject"), A, B);
}

// Invert a branch condition using a stock Boolean node.
Pin* Not(FRecapGraph& G, Pin* Value)
{
    return G.Calc(TEXT("Not_PreBool"), Value);
}

// Test a nonempty label returned by an earlier lookup.
Pin* HasText(FRecapGraph& G, Pin* Value)
{
    return G.Calc(TEXT("Greater_IntInt"), G.Str(TEXT("Len"), {{TEXT("S"), Value}}), TEXT("0"));
}

// Join display text without creating game-owned objects.
Pin* Join(FRecapGraph& G, FRecapArg A, FRecapArg B)
{
    return G.Str(TEXT("Concat_StrStr"), {{TEXT("A"), A}, {TEXT("B"), B}});
}

// Compare a label with an exact stock asset name.
Pin* EqualText(FRecapGraph& G, Pin* A, const TCHAR* B)
{
    return G.Str(TEXT("EqualEqual_StrStr"), {{TEXT("A"), A}, {TEXT("B"), B}});
}

// Test the prefix of a stock asset name.
Pin* Starts(FRecapGraph& G, Pin* Name, const TCHAR* Prefix)
{
    return G.Str(TEXT("StartsWith"), {{TEXT("SourceString"), Name}, {TEXT("InPrefix"), Prefix}});
}

// Choose an expression without changing an execution branch.
Pin* PickText(FRecapGraph& G, Pin* Test, FRecapArg Yes, FRecapArg No)
{
    return G.Value(Math::StaticClass(), TEXT("SelectString"), {
        {TEXT("A"), Yes}, {TEXT("B"), No}, {TEXT("bPickA"), Test}});
}

// Select a time or a measured value.
Pin* PickNumber(FRecapGraph& G, Pin* Test, FRecapArg Yes, FRecapArg No)
{
    return G.Value(Math::StaticClass(), TEXT("SelectFloat"), {
        {TEXT("A"), Yes}, {TEXT("B"), No}, {TEXT("bPickA"), Test}});
}

// Combine short fragments for a single scaled HUD line.
Pin* Caption(FRecapGraph& G, std::initializer_list<FRecapArg> Parts)
{
    auto Part = Parts.begin();
    FRecapArg Value = *Part++;
    while (Part != Parts.end()) Value = Join(G, Value, *Part++);
    return Value.Value;
}

// Keep down detection independent of the time being reviewed while alive.
Pin* ReviewTime(FRecapGraph& G)
{
    return PickNumber(G, G.Get(TEXT("Browsing")), G.Get(TEXT("BrowseTime")), G.Get(TEXT("DownedAt")));
}

// Append to one of the widget's typed arrays.
void Append(FRecapGraph& G, const TCHAR* Field, FRecapArg Value, bool Unique = false)
{
    G.Array(Unique ? TEXT("Array_AddUnique") : TEXT("Array_Add"), Field, {{TEXT("NewItem"), Value}});
}

// Add one authored Blueprint function and declare its input pins.
FRecapGraph RecapFunction(UBlueprint* BP, const TCHAR* Name,
    std::initializer_list<FRecapNamed<FEdGraphPinType>> Params = {}, FEdGraphPinType Result = {})
{
    auto* Graph = FBlueprintEditorUtils::CreateNewGraph(BP, Name, UEdGraph::StaticClass(), K2::StaticClass());
    FBlueprintEditorUtils::AddFunctionGraph(BP, Graph, true, static_cast<UClass*>(nullptr));
    TArray<UK2Node_FunctionEntry*> Entries;
    Graph->GetNodesOfClass(Entries);
    check(Entries.Num() == 1);
    for (const auto& Param : Params) Entries[0]->CreateUserDefinedPin(Param.Key, Param.Value, EGPD_Output);
    return {BP, Graph, Port(Entries[0], TEXT("then")), Result};
}

// Find an authored function's input value by name.
Pin* RecapInput(const FRecapGraph& G, const TCHAR* Name)
{
    TArray<UK2Node_FunctionEntry*> Entries;
    G.Graph->GetNodesOfClass(Entries);
    return Port(Entries[0], Name);
}

// Keep identifiers independent of the game's current display language.
Pin* LocalText(FRecapGraph& G, FRecapArg English, FRecapArg Chinese)
{
    return PickText(G, G.Get(TEXT("Chinese")), Chinese, English);
}

// Validate each dependency layer before adding graphs that invoke it.
void CompileRecap(UBlueprint* BP)
{
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    FCompilerResultsLog Log;
    FKismetEditorUtilities::CompileBlueprint(BP, EBlueprintCompileOptions::None, &Log);
    checkf(!Log.NumErrors && BP->Status != BS_Error, TEXT("Could not compile %s"), *BP->GetName());
}
