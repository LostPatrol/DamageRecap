// Local presentation preferences, separate from player progress and the mission ledger.

// Only the mod's own SaveGame type can be loaded by this widget.
const TCHAR* const PrefPath = TEXT("/Game/DownedRecapPak/BP_RecapSettings");
// A dedicated slot contains no gameplay records or profile references.
const TCHAR* const PrefSlot = TEXT("LostPatrol_DownedRecap_HUD_1");
// Copy only durable user choices, never transient input state.
const TCHAR* const PrefFields[] = {TEXT("OffsetX"), TEXT("OffsetY"), TEXT("ScaleMode"), TEXT("FadeMode"),
    TEXT("HighContrast"), TEXT("RigMode"), TEXT("HotKey"), TEXT("InteractKey"), TEXT("OwnOpen")};

// Compare physical keys independently of the user's display language.
Pin* SameKey(FRecapGraph& G, Pin* Key, FRecapArg Other)
{
    return G.Value(UKismetInputLibrary::StaticClass(), TEXT("EqualEqual_KeyKey"), {{TEXT("A"), Key}, {TEXT("B"), Other}});
}

// A key selector must not consume gameplay actions while refreshing from disk.
Pin* SelectingKey(FRecapGraph& G, Pin* View = nullptr, UClass* Class = nullptr)
{
    const auto Picking = [&](const TCHAR* Name) {
        return G.Value(UInputKeySelector::StaticClass(), TEXT("GetIsSelectingKey"), {}, G.Get(Name, View, Class));
    };
    return G.Calc(TEXT("BooleanOR"), Picking(TEXT("OpenPicker")), Picking(TEXT("HoldPicker")));
}

// Keep the key hints and the two editable controls in sync on every surface.
void KeyLabels(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("KeyLabels"));
    G.Set(TEXT("UpdatingKeys"), TEXT("true"));
    for (bool Hold : {false, true})
    {
        auto* Picker = G.Get(Hold ? TEXT("HoldPicker") : TEXT("OpenPicker"));
        auto* Key = G.Get(Hold ? TEXT("InteractKey") : TEXT("HotKey"));
        auto* Name = G.Value(UKismetInputLibrary::StaticClass(), TEXT("Key_GetDisplayName"), {{TEXT("Key"), Key}});
        auto* Caption = G.Value(Text::StaticClass(), TEXT("Conv_TextToString"), {{TEXT("InText"), Name}});
        if (Hold) Label(G, TEXT("DetailHint"), Join(G, LocalText(G, TEXT("HOLD "), TEXT("按住 ")), Caption));
        else for (auto* Field : {TEXT("Keycap"), TEXT("BriefKey"), TEXT("ArchiveKey")}) Label(G, Field, Caption);
        auto* Chord = G.Add<UK2Node_MakeStruct>();
        Chord->StructType = FInputChord::StaticStruct();
        Chord->AllocateDefaultPins();
        Link(Key, Port(Chord, TEXT("Key")));
        G.Call(UInputKeySelector::StaticClass(), TEXT("SetSelectedKey"), {{TEXT("InSelectedKey"), Port(Chord, TEXT("InputChord"))}}, Picker);
        auto* Prompt = G.Value(Text::StaticClass(), TEXT("Conv_StringToText"),
            {{TEXT("InString"), LocalText(G, TEXT("Press key"), TEXT("按下按键"))}});
        G.Call(UInputKeySelector::StaticClass(), TEXT("SetKeySelectionText"), {{TEXT("InKeySelectionText"), Prompt}}, Picker);
        G.If(G.Calc(TEXT("BooleanAND"),G.Get(TEXT("HubActive")),Not(G,G.Get(TEXT("HubReview")))),[&] {
            auto* Field = ScreenItem(G,Hold ? TEXT("HoldPicker") : TEXT("OpenPicker"));
            G.Call(UInputKeySelector::StaticClass(),TEXT("SetSelectedKey"),{{TEXT("InSelectedKey"),Port(Chord,TEXT("InputChord"))}},Field);
            G.Call(UInputKeySelector::StaticClass(),TEXT("SetKeySelectionText"),{{TEXT("InKeySelectionText"),Prompt}},Field);
        });
    }
    G.Set(TEXT("UpdatingKeys"), TEXT("false"));
    Label(G, TEXT("OpenTitle"), LocalText(G, TEXT("Recap"), TEXT("复盘开关")));
    Label(G, TEXT("HoldTitle"), LocalText(G, TEXT("Hold"), TEXT("按住交互")));
    Label(G, TEXT("ResetKeysText"), LocalText(G, TEXT("Reset keys"), TEXT("重置按键")));
    auto* Auto = G.Calc(TEXT("EqualEqual_IntInt"), G.Get(TEXT("RigMode")), TEXT("0"));
    auto* Always = G.Calc(TEXT("EqualEqual_IntInt"), G.Get(TEXT("RigMode")), TEXT("1"));
    auto* Mode = PickText(G, Auto, LocalText(G, TEXT("Auto"), TEXT("自动")),
        PickText(G, Always, LocalText(G, TEXT("Always"), TEXT("始终显示")), LocalText(G, TEXT("Hidden"), TEXT("始终隐藏"))));
    Label(G, TEXT("RigChoiceText"), Join(G, LocalText(G, TEXT("Space Rig tab  /  "), TEXT("空间站入口  /  ")), Mode));
}

// Auto hides the shortcut only after a live Hub registrar has created the archive page.
void RefreshTab(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RefreshTab"));
    auto* Auto = G.Calc(TEXT("EqualEqual_IntInt"), G.Get(TEXT("RigMode")), TEXT("0"));
    auto* Always = G.Calc(TEXT("EqualEqual_IntInt"), G.Get(TEXT("RigMode")), TEXT("1"));
    auto* Enabled = G.Calc(TEXT("BooleanOR"), Always, G.Calc(TEXT("BooleanAND"), Auto, Not(G, G.Get(TEXT("HubReady")))));
    auto* Idle = Not(G, G.Calc(TEXT("BooleanOR"), G.Get(TEXT("Browsing")), G.Get(TEXT("HubActive"))));
    G.Set(TEXT("RigButton"), G.Calc(TEXT("BooleanAND"), G.Get(TEXT("Archived")), G.Calc(TEXT("BooleanAND"), Enabled, Idle)));
    G.If(G.Get(TEXT("RigButton")), [&] { Visible(G, TEXT("ArchiveTab"), true, true); }, [&] { Visible(G, TEXT("ArchiveTab"), false); });
}

// Cook the standalone preferences type with the HUD.
UClass* MakePrefs()
{
    auto* Data = FKismetEditorUtilities::CreateBlueprint(USaveGame::StaticClass(), CreatePackage(PrefPath),
        TEXT("BP_RecapSettings"), BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("DownedRecap"));
    for (auto* Key : PrefFields)
    {
        FString Name(Key);
        auto Type = Name.StartsWith(TEXT("Offset")) ? K2::PC_Float : Name.EndsWith(TEXT("Mode")) ? K2::PC_Int : K2::PC_Boolean;
        if (Name.EndsWith(TEXT("Key")))
        {
            check(FBlueprintEditorUtils::AddMemberVariable(Data, Key, RecapType(K2::PC_Struct, FKey::StaticStruct()),
                Name == TEXT("HotKey") ? OpenKey : CursorKey));
        }
        else check(FBlueprintEditorUtils::AddMemberVariable(Data, Key, RecapType(Type)));
    }
    CompileRecap(Data);
    SaveBlueprint(Data, PrefPath);
    return Data->GeneratedClass;
}

// Avoid EMM's default F7 without changing saved custom bindings or other installations.
void DefaultOpenKey(FRecapGraph& G)
{
    G.Set(TEXT("HotKey"), OpenKey);
    G.If(G.Get(TEXT("EmmPresent")), [&] {
        G.Set(TEXT("HotKey"), TEXT("F8"));
        G.If(SameKey(G, G.Get(TEXT("InteractKey")), TEXT("F8")), [&] { G.Set(TEXT("HotKey"), TEXT("F9")); });
    });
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
    // 1.2.0 saves have no OwnOpen flag. Preserve any non-default open key.
    G.If(Not(G, SameKey(G, G.Get(TEXT("HotKey")), OpenKey)), [&] { G.Set(TEXT("OwnOpen"), TEXT("true")); });
    G.If(Not(G, G.Get(TEXT("OwnOpen"))), [&] { DefaultOpenKey(G); });
    G.Set(TEXT("Chinese"), UsesChinese(G));
    G.Local(TEXT("KeyLabels"));
    G.Local(TEXT("RefreshTab"));
}

// Reject conflicting keys and retain a reachable shortcut when an edit is cancelled.
void KeyControls(UBlueprint* BP)
{
    for (bool Hold : {false, true})
    {
        auto G = RecapFunction(BP, Hold ? TEXT("SetInteractKey") : TEXT("SetHotKey"),
            {{TEXT("SelectedKey"), RecapType(K2::PC_Struct, FInputChord::StaticStruct())}});
        G.If(G.Get(TEXT("UpdatingKeys")), [&] { G.Return(); });
        auto* Split = G.Add<UK2Node_BreakStruct>();
        Split->StructType = FInputChord::StaticStruct();
        Split->AllocateDefaultPins();
        Link(RecapInput(G, TEXT("SelectedKey")), Port(Split, TEXT("InputChord")));
        auto* Key = Port(Split, TEXT("Key"));
        auto* Valid = G.Value(UKismetInputLibrary::StaticClass(), TEXT("Key_IsKeyboardKey"), {{TEXT("Key"), Key}});
        auto* Conflict = SameKey(G, Key, G.Get(Hold ? TEXT("HotKey") : TEXT("InteractKey")));
        for (auto* Reserved : {TEXT("Escape"), TEXT("LeftCommand"), TEXT("RightCommand")})
            Conflict = G.Calc(TEXT("BooleanOR"), Conflict, SameKey(G, Key, Reserved));
        G.If(G.Calc(TEXT("BooleanOR"), Not(G, Valid), Conflict), [&] { G.Local(TEXT("KeyLabels")); G.Return(); });
        G.Set(Hold ? TEXT("InteractKey") : TEXT("HotKey"), Key);
        if (!Hold) G.Set(TEXT("OwnOpen"), TEXT("true"));
        else G.If(SameKey(G, Key, OpenKey), [&] { G.Set(TEXT("OwnOpen"), TEXT("true")); });
        G.Local(TEXT("SavePrefs"));
        G.Local(TEXT("KeyLabels"));
    }
    auto Reset = RecapFunction(BP, TEXT("DefaultKeys"));
    Reset.Set(TEXT("InteractKey"), CursorKey);
    Reset.Set(TEXT("OwnOpen"), TEXT("false"));
    DefaultOpenKey(Reset);
    Reset.Local(TEXT("KeyLabels"));
    Reset.Local(TEXT("SavePrefs"));
    auto Mode = RecapFunction(BP, TEXT("CycleRigMode"));
    Mode.Set(TEXT("RigMode"), Mode.Calc(TEXT("Percent_IntInt"), Mode.Calc(TEXT("Add_IntInt"), Mode.Get(TEXT("RigMode")), TEXT("1")), TEXT("3")));
    Mode.Local(TEXT("KeyLabels"));
    Mode.Local(TEXT("RefreshTab"));
    Mode.Local(TEXT("SavePrefs"));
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
        G.If(Not(G, G.Get(TEXT("OwnOpen"))), [&] { G.Set(TEXT("HotKey"), OpenKey, Data, Class); });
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
    auto* Extent = PickNumber(G, G.Get(TEXT("ShowPrefs")), TEXT("932"), TEXT("852"));
    auto* Floor = G.Calc(TEXT("Subtract_FloatFloat"), Height, G.Calc(TEXT("Multiply_FloatFloat"), Zoom, Extent));
    const auto Limit = [&](const TCHAR* Key, Pin* Min, FRecapArg Max) {
        G.Set(Key, G.Value(Math::StaticClass(), TEXT("FClamp"), {{TEXT("Value"), G.Get(Key)}, {TEXT("Min"), Min}, {TEXT("Max"), Max}}));
    };
    Limit(TEXT("OffsetX"), G.Calc(TEXT("Subtract_FloatFloat"), Left, Width), TEXT("0"));
    // Temporarily lift the longer options tray without changing the player's saved anchor.
    auto* Top = G.Calc(TEXT("Subtract_FloatFloat"), TEXT("12"), Anchor);
    auto* Bottom = G.Calc(TEXT("Subtract_FloatFloat"), Floor, Anchor);
    auto* Y = G.Value(Math::StaticClass(), TEXT("FClamp"), {{TEXT("Value"), G.Get(TEXT("OffsetY"))}, {TEXT("Min"), Top}, {TEXT("Max"), Bottom}});
    auto* Panel = G.Get(TEXT("RecapPanel"));
    auto* Scale = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), Zoom}, {TEXT("Y"), Zoom}});
    auto* Pos = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), G.Get(TEXT("OffsetX"))}, {TEXT("Y"), Y}});
    G.Call(UWidget::StaticClass(), TEXT("SetRenderScale"), {{TEXT("Scale"), Scale}}, Panel);
    G.Call(UWidget::StaticClass(), TEXT("SetRenderTranslation"), {{TEXT("Translation"), Pos}}, Panel);
    G.Call(UWidget::StaticClass(), TEXT("SetRenderOpacity"), {{TEXT("InOpacity"), Alpha}}, Panel);
    const auto Percent = [&](Pin* Value) { return Join(G, Number(G, G.Calc(TEXT("Multiply_FloatFloat"), Value, TEXT("100")), TEXT("0")), TEXT("%")); };
    Label(G, TEXT("ScaleHudText"), Join(G, LocalText(G, TEXT("Size "), TEXT("缩放 ")), Percent(Zoom)));
    Label(G, TEXT("FadeHudText"), Join(G, LocalText(G, TEXT("Ink "), TEXT("不透明 ")), Percent(Alpha)));
    Label(G, TEXT("ToneHudText"), PickText(G, G.Get(TEXT("HighContrast")),
        LocalText(G, TEXT("Contrast"), TEXT("高对比")), LocalText(G, TEXT("Classic"), TEXT("标准配色"))));
    Label(G, TEXT("DockHudText"), LocalText(G, TEXT("Dock"), TEXT("停靠")));
    Label(G, TEXT("MoveHudText"), PickText(G, G.Get(TEXT("HubActive")), LocalText(G, TEXT("Home"), TEXT("归位")), LocalText(G, TEXT("Move"), TEXT("拖动"))));
    G.If(G.Calc(TEXT("BooleanAND"),G.Get(TEXT("HubActive")),Not(G,G.Get(TEXT("HubReview")))),[&] {
        ScreenOptions(G,Percent(Zoom),Percent(Alpha));
    });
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
    Toggle.If(Toggle.Get(TEXT("HubReview")), [&] { Toggle.Return(); });
    Toggle.If(Not(Toggle, AltHeld(Toggle)), [&] { Toggle.Return(); });
    Toggle.Set(TEXT("ShowPrefs"), Not(Toggle, Toggle.Get(TEXT("ShowPrefs"))));
    Toggle.Local(TEXT("RenderRecap"));
    auto Begin = RecapFunction(BP, TEXT("GrabPanel"));
    Begin.If(Not(Begin, AltHeld(Begin)), [&] { Begin.Return(); });
    Begin.If(Begin.Get(TEXT("HubActive")), [&] {
        Begin.Set(TEXT("OffsetX"), TEXT("0"));
        Begin.Set(TEXT("OffsetY"), TEXT("0"));
        Begin.Local(TEXT("PositionPanel"));
        Begin.Local(TEXT("SavePrefs"));
        Begin.Return();
    });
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
        G.If(G.Get(TEXT("HubActive")), [&] { G.Local(TEXT("PositionPanel")); }, [&] { G.Local(TEXT("RenderRecap")); });
        G.Local(TEXT("SavePrefs"));
    }
}
