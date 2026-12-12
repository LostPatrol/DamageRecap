// Local presentation preferences, separate from player progress and the mission ledger.

// Only the mod's own SaveGame type can be loaded by this widget.
const TCHAR* const PrefPath = TEXT("/Game/DownedRecapPak/BP_RecapSettings");
// A dedicated slot contains no gameplay records or profile references.
const TCHAR* const PrefSlot = TEXT("LostPatrol_DownedRecap_HUD_1");
// Copy only durable user choices, never transient input state.
const TCHAR* const PrefFields[] = {TEXT("OffsetX"), TEXT("OffsetY"), TEXT("ScaleMode"), TEXT("FadeMode"), TEXT("HighContrast")};

// Cook the standalone preferences type with the HUD.
UClass* MakePrefs()
{
    auto* Data = FKismetEditorUtilities::CreateBlueprint(USaveGame::StaticClass(), CreatePackage(PrefPath),
        TEXT("BP_RecapSettings"), BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("DownedRecap"));
    for (auto* Key : PrefFields)
    {
        FString Name(Key);
        auto Type = Name.StartsWith(TEXT("Offset")) ? K2::PC_Float : Name.EndsWith(TEXT("Mode")) ? K2::PC_Int : K2::PC_Boolean;
        check(FBlueprintEditorUtils::AddMemberVariable(Data, Key, RecapType(Type)));
    }
    CompileRecap(Data);
    SaveBlueprint(Data, PrefPath);
    return Data->GeneratedClass;
}

// Load once on widget creation. Missing settings leave the original layout intact.
void ReadPrefs(UBlueprint* BP, UClass* Class)
{
    auto G = RecapFunction(BP, TEXT("ReadPrefs"));
    auto* Exists = G.Value(Gameplay::StaticClass(), TEXT("DoesSaveGameExist"), {{TEXT("SlotName"), PrefSlot}});
    G.If(Exists, [&] {
        auto* Data = G.Cast(G.Value(Gameplay::StaticClass(), TEXT("LoadGameFromSlot"), {{TEXT("SlotName"), PrefSlot}}), Class);
        G.If(G.Valid(Data), [&] {
            for (auto* Key : PrefFields) G.Set(Key, G.Get(Key, Data, Class));
        });
    });
}

// Write only on a deliberate preference change or a completed drag.
void SavePrefs(UBlueprint* BP, UClass* Class)
{
    auto G = RecapFunction(BP, TEXT("SavePrefs"));
    auto* Node = G.Call(Gameplay::StaticClass(), TEXT("CreateSaveGameObject"));
    Port(Node, TEXT("SaveGameClass"))->DefaultObject = Class;
    auto* Data = G.Cast(Port(Node, TEXT("ReturnValue")), Class);
    G.If(G.Valid(Data), [&] {
        for (auto* Key : PrefFields) G.Set(Key, G.Get(Key), Data, Class);
        G.Call(Gameplay::StaticClass(), TEXT("SaveGameToSlot"), {{TEXT("SaveGameObject"), Data}, {TEXT("SlotName"), PrefSlot}});
    });
}

// Keep the largest expanded view reachable after a viewport or UI scale change.
void PositionPanel(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("PositionPanel"));
    auto* Size = G.Value(UWidgetLayoutLibrary::StaticClass(), TEXT("GetViewportSize"));
    auto* Dpi = G.Value(UWidgetLayoutLibrary::StaticClass(), TEXT("GetViewportScale"));
    auto* Split = G.Call(Math::StaticClass(), TEXT("BreakVector2D"), {{TEXT("InVec"), Size}});
    auto* Width = G.Calc(TEXT("Divide_FloatFloat"), Port(Split, TEXT("X")), Dpi);
    auto* Height = G.Calc(TEXT("Divide_FloatFloat"), Port(Split, TEXT("Y")), Dpi);
    const auto Choice = [&](const TCHAR* Key, const TCHAR* First, const TCHAR* Second) {
        auto* Id = G.Get(Key);
        auto* Other = PickNumber(G, G.Calc(TEXT("EqualEqual_IntInt"), Id, TEXT("1")), First, Second);
        return PickNumber(G, G.Calc(TEXT("EqualEqual_IntInt"), Id, TEXT("0")), TEXT("1"), Other);
    };
    auto* Zoom = Choice(TEXT("ScaleMode"), TEXT(".85"), TEXT("1.1"));
    auto* Alpha = Choice(TEXT("FadeMode"), TEXT(".85"), TEXT(".70"));
    auto* Left = G.Calc(TEXT("Add_FloatFloat"), G.Calc(TEXT("Multiply_FloatFloat"), Zoom, TEXT("456")), TEXT("48"));
    auto* Anchor = G.Calc(TEXT("Multiply_FloatFloat"), Height, TEXT(".19"));
    auto* Floor = G.Calc(TEXT("Subtract_FloatFloat"), Height, G.Calc(TEXT("Multiply_FloatFloat"), Zoom, TEXT("852")));
    const auto Limit = [&](const TCHAR* Key, Pin* Min, FRecapArg Max) {
        G.Set(Key, G.Value(Math::StaticClass(), TEXT("FClamp"), {{TEXT("Value"), G.Get(Key)}, {TEXT("Min"), Min}, {TEXT("Max"), Max}}));
    };
    Limit(TEXT("OffsetX"), G.Calc(TEXT("Subtract_FloatFloat"), Left, Width), TEXT("0"));
    Limit(TEXT("OffsetY"), G.Calc(TEXT("Subtract_FloatFloat"), TEXT("12"), Anchor), G.Calc(TEXT("Subtract_FloatFloat"), Floor, Anchor));
    auto* Panel = G.Get(TEXT("RecapPanel"));
    auto* Scale = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), Zoom}, {TEXT("Y"), Zoom}});
    auto* Pos = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), G.Get(TEXT("OffsetX"))}, {TEXT("Y"), G.Get(TEXT("OffsetY"))}});
    G.Call(UWidget::StaticClass(), TEXT("SetRenderScale"), {{TEXT("Scale"), Scale}}, Panel);
    G.Call(UWidget::StaticClass(), TEXT("SetRenderTranslation"), {{TEXT("Translation"), Pos}}, Panel);
    G.Call(UWidget::StaticClass(), TEXT("SetRenderOpacity"), {{TEXT("InOpacity"), Alpha}}, Panel);
    const auto Percent = [&](Pin* Value) { return Join(G, Number(G, G.Calc(TEXT("Multiply_FloatFloat"), Value, TEXT("100")), TEXT("0")), TEXT("%")); };
    Label(G, TEXT("ScaleHudText"), Join(G, LocalText(G, TEXT("Size "), TEXT("缩放 ")), Percent(Zoom)));
    Label(G, TEXT("FadeHudText"), Join(G, LocalText(G, TEXT("Ink "), TEXT("不透明 ")), Percent(Alpha)));
    Label(G, TEXT("ToneHudText"), PickText(G, G.Get(TEXT("HighContrast")),
        LocalText(G, TEXT("Contrast"), TEXT("高对比")), LocalText(G, TEXT("Classic"), TEXT("标准配色"))));
    Label(G, TEXT("DockHudText"), LocalText(G, TEXT("Dock"), TEXT("停靠")));
    Label(G, TEXT("MoveHudText"), LocalText(G, TEXT("Move"), TEXT("拖动")));
}

// Measure in viewport units so pointer movement remains independent of panel scale.
void DragOffset(FRecapGraph& G, bool Begin)
{
    auto* Cursor = G.Value(UWidgetLayoutLibrary::StaticClass(), TEXT("GetMousePositionOnViewport"));
    auto* Split = G.Call(Math::StaticClass(), TEXT("BreakVector2D"), {{TEXT("InVec"), Cursor}});
    for (bool X : {true, false})
    {
        auto* Grab = X ? TEXT("GrabX") : TEXT("GrabY");
        auto* Offset = X ? TEXT("OffsetX") : TEXT("OffsetY");
        auto* Value = G.Calc(TEXT("Subtract_FloatFloat"), Port(Split, X ? TEXT("X") : TEXT("Y")), G.Get(Begin ? Offset : Grab));
        G.Set(Begin ? Grab : Offset, Value);
    }
}

// Confine mouse capture to the explicit move handle.
void PreferenceControls(UBlueprint* BP)
{
    auto Toggle = RecapFunction(BP, TEXT("TogglePrefs"));
    Toggle.If(Not(Toggle, AltHeld(Toggle)), [&] { Toggle.Return(); });
    Toggle.Set(TEXT("ShowPrefs"), Not(Toggle, Toggle.Get(TEXT("ShowPrefs"))));
    Toggle.Local(TEXT("RenderRecap"));
    auto Begin = RecapFunction(BP, TEXT("GrabPanel"));
    Begin.If(Not(Begin, AltHeld(Begin)), [&] { Begin.Return(); });
    DragOffset(Begin, true);
    Begin.Set(TEXT("DragHud"), TEXT("true"));
    auto End = RecapFunction(BP, TEXT("DropPanel"));
    End.If(End.Get(TEXT("DragHud")), [&] {
        End.Set(TEXT("DragHud"), TEXT("false"));
        End.Local(TEXT("SavePrefs"));
    });
    auto Drag = RecapFunction(BP, TEXT("MovePanel"));
    DragOffset(Drag, false);
    Drag.Local(TEXT("PositionPanel"));
    for (auto* Key : {TEXT("DockHud"), TEXT("ScaleHud"), TEXT("FadeHud"), TEXT("ToneHud")})
    {
        auto G = RecapFunction(BP, *FString(TEXT("Change")).Append(Key));
        G.If(Not(G, AltHeld(G)), [&] { G.Return(); });
        const FString Action(Key);
        if (Action == TEXT("DockHud"))
        {
            auto* Right = G.Calc(TEXT("Greater_FloatFloat"), G.Get(TEXT("OffsetX")), TEXT("-1"));
            G.Set(TEXT("OffsetX"), PickNumber(G, Right, TEXT("-100000"), TEXT("0")));
            G.Set(TEXT("OffsetY"), TEXT("0"));
        }
        else if (Action == TEXT("ToneHud"))
        {
            G.Set(TEXT("HighContrast"), Not(G, G.Get(TEXT("HighContrast"))));
            G.Set(TEXT("PaletteReady"), TEXT("false"));
        }
        else
        {
            auto* Field = Action == TEXT("ScaleHud") ? TEXT("ScaleMode") : TEXT("FadeMode");
            auto* Next = G.Calc(TEXT("Add_IntInt"), G.Get(Field), TEXT("1"));
            G.Set(Field, G.Calc(TEXT("Percent_IntInt"), Next, TEXT("3")));
        }
        G.Local(TEXT("RenderRecap"));
        G.Local(TEXT("SavePrefs"));
    }
}
