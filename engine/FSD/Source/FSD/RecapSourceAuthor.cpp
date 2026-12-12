// Build a Blueprint listener that copies stock weak pointers into reflected object fields.
#include "RecapSourceAuthor.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "EdGraphSchema_K2.h"
#include "K2Node_BreakStruct.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "KismetCompiler.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"
#include "WidgetBlueprint.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, FSD, "FSD");

namespace
{
// This is the only authored package included in the test Pak.
const TCHAR* const ReaderPath = TEXT("/Game/DownedRecap/BP_RecapAttribution");

// Add a Blueprint graph node and allocate its declared pins.
template<class NodeType> NodeType* AddNode(UEdGraph* Graph, int32 X)
{
    auto* Node = NewObject<NodeType>(Graph);
    Graph->AddNode(Node, false, false);
    Node->CreateNewGuid();
    Node->NodePosX = X;
    return Node;
}

// Connect two checked pins using the standard K2 schema.
void Connect(UEdGraphPin* From, UEdGraphPin* To)
{
    check(From && To);
    checkf(GetDefault<UEdGraphSchema_K2>()->TryCreateConnection(From, To),
        TEXT("Cannot wire %s to %s"), *From->PinName.ToString(), *To->PinName.ToString());
}

// Add an ordinary actor reference readable by the JavaScript runtime.
void AddReference(UBlueprint* BP, const TCHAR* Member, UClass* Class)
{
    FEdGraphPinType Type;
    Type.PinCategory = UEdGraphSchema_K2::PC_Object;
    Type.PinSubCategoryObject = Class;
    check(FBlueprintEditorUtils::AddMemberVariable(BP, Member, Type));
}

// Write one reference when the original hit delegate broadcasts.
UEdGraphPin* Store(UEdGraph* Graph, const TCHAR* Member, UEdGraphPin* Exec, UEdGraphPin* Value, int32 X)
{
    auto* Set = AddNode<UK2Node_VariableSet>(Graph, X);
    Set->VariableReference.SetSelfMember(Member);
    Set->AllocateDefaultPins();
    Connect(Exec, Set->GetExecPin());
    Connect(Value, Set->FindPinChecked(Member));
    return Set->FindPinChecked(UEdGraphSchema_K2::PN_Then);
}
}

// Cooked bytecode reads the game-owned struct by reflected field path.
int32 URecapSourceAuthorCommandlet::Main(const FString& Params)
{
    auto* Package = CreatePackage(ReaderPath);
    auto* BP = FKismetEditorUtilities::CreateBlueprint(UUserWidget::StaticClass(), Package, TEXT("BP_RecapAttribution"),
        BPTYPE_Normal, UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass(), TEXT("DownedRecap"));
    AddReference(BP, TEXT("ObservedCauser"), AActor::StaticClass());
    AddReference(BP, TEXT("ObservedInstigator"), AController::StaticClass());
    FEdGraphPinType BooleanType;
    BooleanType.PinCategory = UEdGraphSchema_K2::PC_Boolean;
    check(FBlueprintEditorUtils::AddMemberVariable(BP, TEXT("ObservedHit"), BooleanType));
    FKismetEditorUtilities::CompileBlueprint(BP);

    const auto* Signature = FindObject<UFunction>(nullptr, TEXT("/Script/FSD.HitSig__DelegateSignature"));
    check(Signature);
    auto* Graph = FBlueprintEditorUtils::FindEventGraph(BP);
    auto* Event = UK2Node_CustomEvent::CreateFromFunction(FVector2D(0, 0), Graph, TEXT("CaptureRecapHit"), Signature, false);
    auto* Fields = AddNode<UK2Node_BreakStruct>(Graph, 250);
    Fields->StructType = FDamageData::StaticStruct();
    Fields->AllocateDefaultPins();
    Connect(Event->FindPinChecked(TEXT("DamageData")), Fields->FindPinChecked(TEXT("DamageData")));
    auto* AfterCauser = Store(Graph, TEXT("ObservedCauser"), Event->FindPinChecked(TEXT("then")),
        Fields->FindPinChecked(TEXT("DamageCauser")), 540);
    auto* AfterInstigator = Store(Graph, TEXT("ObservedInstigator"), AfterCauser,
        Fields->FindPinChecked(TEXT("Instigator")), 830);
    auto* PrevHit = AddNode<UK2Node_VariableGet>(Graph, 890);
    PrevHit->VariableReference.SetSelfMember(TEXT("ObservedHit"));
    PrevHit->AllocateDefaultPins();
    auto* Flip = AddNode<UK2Node_CallFunction>(Graph, 1040);
    Flip->SetFromFunction(UKismetMathLibrary::StaticClass()->FindFunctionByName(TEXT("Not_PreBool")));
    Flip->AllocateDefaultPins();
    Connect(PrevHit->FindPinChecked(TEXT("ObservedHit")), Flip->FindPinChecked(TEXT("A")));
    Store(Graph, TEXT("ObservedHit"), AfterInstigator, Flip->FindPinChecked(TEXT("ReturnValue")), 1300);

    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(BP);
    FCompilerResultsLog Log;
    FKismetEditorUtilities::CompileBlueprint(BP, EBlueprintCompileOptions::None, &Log);
    checkf(!Log.NumErrors && BP->Status != BS_Error, TEXT("Could not compile the damage source reader"));
    FAssetRegistryModule::AssetCreated(BP);
    Package->MarkPackageDirty();
    check(UPackage::SavePackage(Package, BP, RF_Public | RF_Standalone,
        *FPackageName::LongPackageNameToFilename(ReaderPath, FPackageName::GetAssetPackageExtension())));
    UE_LOG(LogTemp, Display, TEXT("DOWNED_RECAP_SOURCE_AUTHORED"));
    return 0;
}
