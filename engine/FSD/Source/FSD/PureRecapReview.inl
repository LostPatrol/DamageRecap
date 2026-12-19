// Expanded-only review controls and in-mission navigation.

// Keep the small control strip outside the compact artwork.
void ReviewButton(UWidgetTree* Tree, UCanvasPanel* Area, const TCHAR* Key, float X, float Width, const TCHAR* Title, float Y = 0)
{
    // Inset the paint only. The original 36-point click targets stay contiguous with their labels.
    const float Padding = 5;
    Paint(Tree, Area, X + 1, Y + 2, Width - 2, 32, FLinearColor(.055f, .05f, .042f));
    Button(Tree, Area, Key, X, Y, Width, 36);
    AddLabel(Tree, Area, *FString(Key).Append(TEXT("Text")), X + Padding, Y, Width - 2 * Padding,
        36, 12, Accent, Title, HAlign_Center, 0, true);
}

// Add commands after the blood and shield readouts so existing hit targets stay put.
void MakeReview(UWidgetTree* Tree, UVerticalBox* Details)
{
    auto* Info = Foldout(Tree, Details, NAME_None, 34);
    Paint(Tree, Info, 19, 0, 418, 1, FLinearColor(.09f, .085f, .07f));
    AddLabel(Tree, Info, TEXT("Readout"), 20, 0, 416, 33, 14, Ink, TEXT(""), HAlign_Center);
    auto* Row = Foldout(Tree, Details, NAME_None, 40);
    const auto Group = [&](const TCHAR* Name, float X, float Width) {
        auto* Area = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), Name);
        Area->bIsVariable = true;
        Area->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        Place(Row, Area, X, 0, Width, 40);
        return Area;
    };
    auto* Actions = Group(TEXT("ActionRail"), 0, 385);
    ReviewButton(Tree, Actions, TEXT("LifeButton"), 18, 57, TEXT(""));
    ReviewButton(Tree, Actions, TEXT("AutoButton"), 79, 60, TEXT(""));
    ReviewButton(Tree, Actions, TEXT("ChartButton"), 143, 76, TEXT(""));
    ReviewButton(Tree, Actions, TEXT("PeakButton"), 223, 54, TEXT(""));
    ReviewButton(Tree, Actions, TEXT("PlayButton"), 281, 56, TEXT(""));
    ReviewButton(Tree, Actions, TEXT("RateButton"), 341, 44, TEXT(""));
    ReviewButton(Tree, Group(TEXT("SettingsAction"), 389, 49), TEXT("HudButton"), 0, 49, TEXT(""));
    auto* Dock = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("SettingsDock"));
    Dock->bIsVariable = true;
    Details->AddChildToVerticalBox(Dock);
    auto* Holder = Tree->ConstructWidget<UVerticalBox>();
    Dock->SetContent(Holder);
    auto* Prefs = Foldout(Tree, Holder, TEXT("Preferences"), 120);
    ReviewButton(Tree, Prefs, TEXT("MoveHud"), 18, 68, TEXT(""));
    ReviewButton(Tree, Prefs, TEXT("DockHud"), 90, 67, TEXT(""));
    ReviewButton(Tree, Prefs, TEXT("ScaleHud"), 161, 83, TEXT(""));
    ReviewButton(Tree, Prefs, TEXT("FadeHud"), 248, 82, TEXT(""));
    ReviewButton(Tree, Prefs, TEXT("ToneHud"), 334, 104, TEXT(""));
    for (bool Hold : {false, true})
    {
        const float X = Hold ? 231 : 18;
        AddLabel(Tree, Prefs, Hold ? TEXT("HoldTitle") : TEXT("OpenTitle"), X + 3, 40, 88, 34, 13, Soft, TEXT(""));
        auto* Picker = Tree->ConstructWidget<UInputKeySelector>(UInputKeySelector::StaticClass(), Hold ? TEXT("HoldPicker") : TEXT("OpenPicker"));
        Picker->bIsVariable = true;
        Picker->SetAllowModifierKeys(false);
        Picker->SetAllowGamepadKeys(false);
        Picker->SetEscapeKeys({EKeys::Escape});
        Picker->TextStyle.Font.Size = 13;
        Picker->TextStyle.ColorAndOpacity = FSlateColor(Accent);
        Picker->WidgetStyle.SetNormal(FSlateColorBrush(FLinearColor(.075f,.065f,.05f)))
            .SetHovered(FSlateColorBrush(FLinearColor(.16f,.12f,.065f)));
        Place(Prefs, Picker, X + 96, 41, 110, 32);
    }
    ReviewButton(Tree, Prefs, TEXT("RigChoice"), 18, 260, TEXT(""), 79);
    ReviewButton(Tree, Prefs, TEXT("ResetKeys"), 282, 156, TEXT(""), 79);
}

// Select the latest or explicitly marked fatal segment. An expiration with no loss has no AUTO range.
void AutoFight(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("AutoFight"));
    G.If(Not(G, AltHeld(G)), [&] { G.Return(); });
    auto* Id = G.Get(TEXT("MarkIndex"));
    G.If(G.Calc(TEXT("Less_IntInt"), Id, TEXT("0")), [&] { G.Return(); });
    G.If(G.Calc(TEXT("BooleanAND"), G.Get(TEXT("AtMarker")), G.Get(TEXT("AutoRange"))), [&] {
        JumpToDown(G, Id);
        G.Return();
    });
    auto* Start = G.At(TEXT("FightStarts"), Id);
    G.If(G.Calc(TEXT("Less_FloatFloat"), Start, TEXT("0")), [&] { G.Return(); });
    G.Set(TEXT("TimelineOpen"), TEXT("true"));
    G.Set(TEXT("AtMarker"), TEXT("true"));
    G.Set(TEXT("AutoRange"), TEXT("true"));
    G.Set(TEXT("AutoStart"), Start);
    auto* Age = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), G.At(TEXT("DownTimes"), Id));
    G.Set(TEXT("NearAge"), Age);
    G.Set(TEXT("FarAge"), G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), Start));
    auto* Length = G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("FarAge")), Age);
    auto* Pages = G.Calc(TEXT("FCeil"), G.Calc(TEXT("Divide_FloatFloat"), G.Calc(TEXT("Add_FloatFloat"), Length, TEXT("1")), History));
    auto* Span = G.Calc(TEXT("Multiply_IntInt"), Pages, History);
    G.Set(TEXT("ViewSpan"), G.Calc(TEXT("FMin"), Span, G.Get(TEXT("MissionSpan"))));
    auto* Offset = G.Calc(TEXT("FFloor"), Age);
    G.Set(TEXT("ViewNear"), ClampView(G, Offset, G.Get(TEXT("ViewSpan"))));
    G.Set(TEXT("WaveReady"), TEXT("false"));
    G.Local(TEXT("RenderRecap"));
}

// Describe only a down at the selected endpoint. Never infer a kill from a ranked source.
void RecapSummary(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RecapSummary"), {}, RecapType(K2::PC_String));
    G.If(G.Get(TEXT("Drilling")), [&] {
        auto* Focus = RecapName(G, G.Get(TEXT("FocusName")), Not(G, G.Get(TEXT("ByKind"))));
        G.Return(Join(G, FittedName(G, TEXT("Readout"), Focus, TEXT("171")), LocalText(G, TEXT("   ·   Click the filter to return"), TEXT("   ·   点击筛选项返回"))));
    });
    auto* Latest = G.Calc(TEXT("BooleanAND"), Not(G, G.Get(TEXT("Browsing"))),
        G.Calc(TEXT("EqualEqual_FloatFloat"), G.Get(TEXT("NearAge")), TEXT("0")));
    auto* EndsDown = G.Calc(TEXT("BooleanOR"), Latest, G.Get(TEXT("AtMarker")));
    G.If(Not(G, EndsDown), [&] { G.Return(LocalText(G, TEXT("Click a row to filter   ·   Hover for values"), TEXT("点击条目筛选   ·   悬停查看数值"))); });
    G.If(G.Calc(TEXT("Less_IntInt"), G.Get(TEXT("MarkIndex")), TEXT("0")), [&] { G.Return(TEXT("")); });
    auto* When = PickNumber(G, G.Get(TEXT("AtMarker")), G.At(TEXT("DownTimes"), G.Get(TEXT("MarkIndex"))), ReviewTime(G));
    auto* Duration = G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("FarAge")), G.Get(TEXT("NearAge")));
    auto* Span = G.Calc(TEXT("FMin"), Duration, TEXT("2"));
    auto* First = Port(G.Local(TEXT("UpperBound"), {{TEXT("At"), G.Calc(TEXT("Subtract_FloatFloat"), When, Span)}}), TEXT("Result"));
    auto* Limit = Port(G.Local(TEXT("UpperBound"), {{TEXT("At"), When}}), TEXT("Result"));
    G.Local(TEXT("SumRange"), {{TEXT("First"), First}, {TEXT("Limit"), Limit}});
    auto* Loss = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("RangeHp")), G.Get(TEXT("RangeShield")));
    auto* Damage = LocalText(G, Caption(G, {Number(G, Loss), TEXT(" damage in final "), Number(G, Span), TEXT("s")}),
        Caption(G, {TEXT("最后 "), Number(G, Span), TEXT(" 秒承伤 "), Number(G, Loss)}));
    auto* Breaks = Port(G.Local(TEXT("FindBreak"), {{TEXT("At"), When}}), TEXT("Result"));
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), Breaks, TEXT("0")), [&] { G.Return(Damage); });
    auto* Last = G.At(TEXT("BreakTimes"), G.Calc(TEXT("Subtract_IntInt"), Breaks, TEXT("1")));
    const auto Life = [&](Pin* At) { return Port(G.Local(TEXT("FindLife"), {{TEXT("At"), At}}), TEXT("Result")); };
    auto* Current = Life(When);
    auto* Prior = Life(Last);
    G.If(G.Calc(TEXT("NotEqual_IntInt"), Current, Prior), [&] { G.Return(Damage); });
    auto* Delay = G.Calc(TEXT("Subtract_FloatFloat"), When, Last);
    G.If(G.Calc(TEXT("Greater_FloatFloat"), Delay, Duration), [&] { G.Return(Damage); });
    G.If(G.Calc(TEXT("Less_FloatFloat"), Delay, TEXT(".05")), [&] {
        G.Return(Join(G, LocalText(G, TEXT("Shield broke on down   ·   "), TEXT("破盾时倒地   ·   ")), Damage));
    });
    G.Return(Caption(G, {LocalText(G, TEXT("Shield broke "), TEXT("破盾后 ")), Number(G, Delay),
        LocalText(G, TEXT("s before down   ·   "), TEXT(" 秒倒地   ·   ")), Damage}));
}

// Navigate without pausing the live game or disturbing the damage queue.
void ReviewControls(UBlueprint* BP)
{
    const auto Filter = [&](int32 Rank, bool Leader) {
        const bool Types = Leader && Rank == 1;
        auto D = RecapFunction(BP, *RowName(Leader ? TEXT("FilterLeader") : TEXT("FilterRow"), Rank));
        D.If(Not(D, AltHeld(D)), [&] { D.Return(); });
        D.If(Not(D, D.Get(TEXT("Expanded"))), [&] { D.Return(); });
        D.If(D.Get(TEXT("Drilling")), [&] {
            D.Set(TEXT("Drilling"), TEXT("false"));
        }, [&] {
            auto* Id = Leader ? D.At(*HubField(Types, TEXT("HubOrder")), TEXT("0"))
                              : D.At(TEXT("DisplayIds"), FString::FromInt(Rank));
            D.If(D.Calc(TEXT("Less_IntInt"), Id, TEXT("0")), [&] { D.Return(); });
            D.Set(TEXT("FilterId"), Id);
            auto* Names = Leader ? (Types ? TEXT("Kinds") : TEXT("Sources")) : TEXT("PaletteNames");
            D.Set(TEXT("FocusName"), D.At(Names, Id));
            if (Leader) D.Set(TEXT("ByKind"), Types ? TEXT("true") : TEXT("false"));
            D.Set(TEXT("Drilling"), TEXT("true"));
        });
        D.Set(TEXT("ByKind"), Not(D, D.Get(TEXT("ByKind"))));
        D.Set(TEXT("WaveReady"), TEXT("false"));
        D.Local(TEXT("RenderRecap"));
    };
    for (int32 Rank = 0; Rank < DetailRows; ++Rank) Filter(Rank, false);
    for (int32 Axis = 0; Axis < 2; ++Axis) Filter(Axis, true);
    auto Chart = RecapFunction(BP, TEXT("ToggleChart"));
    Chart.If(Not(Chart, AltHeld(Chart)), [&] { Chart.Return(); });
    Chart.Set(TEXT("ChartPools"), Not(Chart, Chart.Get(TEXT("ChartPools"))));
    Chart.Set(TEXT("TimelineOpen"), TEXT("true"));
    Chart.Set(TEXT("WaveReady"), TEXT("false"));
    Chart.Local(TEXT("RenderRecap"));
    auto G = RecapFunction(BP, TEXT("ShowLife"));
    G.If(Not(G, AltHeld(G)), [&] { G.Return(); });
    G.Set(TEXT("TimelineOpen"), TEXT("true"));
    G.Set(TEXT("AtMarker"), TEXT("false"));
    G.Set(TEXT("NearAge"), TEXT("0"));
    auto* Life = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), G.Get(TEXT("LifeStart")));
    G.Set(TEXT("FarAge"), G.Calc(TEXT("FMax"), Life, TimeStep));
    G.Set(TEXT("ViewNear"), TEXT("0"));
    G.Set(TEXT("ViewSpan"), G.Get(TEXT("MissionSpan")));
    G.Set(TEXT("WaveReady"), TEXT("false"));
    G.Local(TEXT("RenderRecap"));
}

// Jump to measured extremes without scanning history or adding permanent markers.
void MomentControls(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("ShowMoment"));
    G.If(Not(G, AltHeld(G)), [&] { G.Return(); });
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"), G.Get(TEXT("SavedHit")), Epsilon), [&] { G.Return(); });
    const auto Jump = [&](const TCHAR* Field, const TCHAR* Time, const TCHAR* English, const TCHAR* Chinese, FRecapArg Next) {
        auto* Age = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), G.Get(Time));
        G.Set(TEXT("TimelineOpen"), TEXT("true"));
        G.Set(TEXT("Drilling"), TEXT("false"));
        G.Set(TEXT("AtMarker"), TEXT("false"));
        G.Set(TEXT("NearAge"), G.Calc(TEXT("FMax"), G.Calc(TEXT("Subtract_FloatFloat"), Age, TEXT("3")), TEXT("0")));
        G.Set(TEXT("FarAge"), G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("NearAge")), DefaultWindow));
        G.Set(TEXT("ViewSpan"), History);
        auto* Offset = G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("NearAge")), DefaultWindow);
        G.Set(TEXT("ViewNear"), ClampView(G, Offset, G.Get(TEXT("ViewSpan"))));
        G.Set(TEXT("WaveReady"), TEXT("false"));
        G.Set(TEXT("SpotIndex"), Next);
        G.Local(TEXT("RenderRecap"));
        auto* Value = Number(G, G.Get(Field));
        auto* TimeLabel = Join(G, TEXT("    ·    −"), Number(G, Age));
        G.Set(TEXT("MomentEnglish"), Caption(G, {English, Value, TimeLabel, TEXT("s")}));
        G.Set(TEXT("MomentChinese"), Caption(G, {Chinese, Value, TimeLabel, TEXT("秒")}));
        G.Set(TEXT("InfoText"), LocalText(G, G.Get(TEXT("MomentEnglish")), G.Get(TEXT("MomentChinese"))));
        Label(G, TEXT("Readout"), G.Get(TEXT("InfoText")));
        G.Return();
    };
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Get(TEXT("SpotIndex")), TEXT("0")), [&] {
        Jump(TEXT("SavedHit"), TEXT("SavedHitAt"), TEXT("Peak sample  "), TEXT("单次采样峰值  "), TEXT("1"));
    });
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Get(TEXT("SpotIndex")), TEXT("1")), [&] {
        auto* Low = G.Calc(TEXT("Greater_FloatFloat"), G.Get(TEXT("SavedLow")), Epsilon);
        Jump(TEXT("SavedSecond"), TEXT("SavedSecondAt"), TEXT("Peak in 1s  "), TEXT("一秒承伤峰值  "), G.Value(Math::StaticClass(), TEXT("SelectInt"), {{TEXT("A"), TEXT("2")}, {TEXT("B"), TEXT("0")}, {TEXT("bPickA"), Low}}));
    });
    Jump(TEXT("SavedLow"), TEXT("SavedLowAt"), TEXT("Healed from  "), TEXT("恢复前最低生命  "), TEXT("0"));
}

// Keep all the button delegates on the owner-local widget.
void BindReview(FRecapGraph& G)
{
    for (int32 Rank = 0; Rank < DetailRows; ++Rank)
        BindControl(G, *RowName(TEXT("Drill"), Rank), *RowName(TEXT("FilterRow"), Rank));
    for (int32 Axis = 0; Axis < 2; ++Axis)
        BindControl(G, *RowName(TEXT("FocusLeader"), Axis), *RowName(TEXT("FilterLeader"), Axis));
    BindControl(G, TEXT("AutoButton"), TEXT("AutoFight"));
    BindControl(G, TEXT("ChartButton"), TEXT("ToggleChart"));
    BindControl(G, TEXT("LifeButton"), TEXT("ShowLife"));
    BindControl(G, TEXT("PeakButton"), TEXT("ShowMoment"));
    BindControl(G, TEXT("PlayButton"), TEXT("TogglePlay"));
    BindControl(G, TEXT("RateButton"), TEXT("ChangeRate"));
    BindControl(G, TEXT("HudButton"), TEXT("TogglePrefs"));
    BindControl(G, TEXT("MoveHud"), TEXT("GrabPanel"), UButton::StaticClass(), TEXT("OnPressed"));
    BindControl(G, TEXT("MoveHud"), TEXT("DropPanel"), UButton::StaticClass(), TEXT("OnReleased"));
    for (auto* ButtonName : {TEXT("DockHud"), TEXT("ScaleHud"), TEXT("FadeHud"), TEXT("ToneHud")})
        BindControl(G, ButtonName, *FString(TEXT("Change")).Append(ButtonName));
}

// Return the last observed pair at the cursor. Never interpolate between healing events.
void ReadPools(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("ReadPools"), {{TEXT("At"), RecapType(K2::PC_Float)}}, RecapType(K2::PC_String));
    auto* End = Port(G.Local(TEXT("FindVital"), {{TEXT("At"), RecapInput(G, TEXT("At"))}}), TEXT("Result"));
    G.If(G.Calc(TEXT("LessEqual_IntInt"), End, TEXT("0")), [&] { G.Return(TEXT("—")); });
    auto* Index = G.Calc(TEXT("Subtract_IntInt"), End, TEXT("1"));
    G.Return(Caption(G, {LocalText(G, TEXT("HP "), TEXT("生命 ")), Number(G, Component(G, TEXT("Vitals"), Index, TEXT("Y"))),
        LocalText(G, TEXT("    SH "), TEXT("    护盾 ")), Number(G, Component(G, TEXT("Vitals"), Index, TEXT("Z")))}));
}

// Show the clipped bin and the largest contributors. The last value is the unrounded sum.
void InspectCell(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("InspectCell"), {{TEXT("Bin"), RecapType(K2::PC_Int)}});
    auto* Bin = RecapInput(G, TEXT("Bin"));
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), Bin, G.Get(TEXT("HoverBin"))), [&] { G.Return(); });
    G.Set(TEXT("HoverBin"), Bin);
    G.If(G.Calc(TEXT("Less_IntInt"), Bin, TEXT("0")), [&] {
        Label(G, TEXT("Readout"), G.Get(TEXT("InfoText")));
        G.Return();
    });
    auto* Span = G.Calc(TEXT("Divide_FloatFloat"), G.Get(TEXT("ViewSpan")), FString::FromInt(BinCount));
    auto* Back = G.Calc(TEXT("Subtract_IntInt"), FString::FromInt(BinCount - 1), Bin);
    auto* Right = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("ViewNear")), G.Calc(TEXT("Multiply_FloatFloat"), Back, Span));
    auto* Left = G.Calc(TEXT("Add_FloatFloat"), Right, Span);
    G.Set(TEXT("CursorNear"), G.Calc(TEXT("FMax"), Right, G.Get(TEXT("NearAge"))));
    G.Set(TEXT("CursorFar"), G.Calc(TEXT("FMin"), Left, G.Get(TEXT("FarAge"))));
    auto* Near = G.Get(TEXT("CursorNear"));
    auto* Far = G.Get(TEXT("CursorFar"));
    G.If(G.Calc(TEXT("GreaterEqual_FloatFloat"), Near, Far), [&] {
        G.Set(TEXT("CursorNear"), Right);
        G.Set(TEXT("CursorFar"), Left);
    });
    auto* First = Boundary(G, Far);
    auto* Limit = Boundary(G, Near);
    G.Local(TEXT("SumRange"), {{TEXT("First"), First}, {TEXT("Limit"), Limit}});
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("RangeHp")), G.Get(TEXT("RangeShield")));
    G.Set(TEXT("HintText"), Caption(G, {TEXT("−"), Number(G, Far), TEXT(" → "), Number(G, G.Calc(TEXT("Subtract_FloatFloat"), TEXT("0"), Near)),
        LocalText(G, TEXT("s   |   "), TEXT("秒   |   ")), Number(G, Total)}));
    auto* Hint = G.Get(TEXT("HintText"));
    G.If(G.Get(TEXT("ChartPools")), [&] {
        auto* When = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), Near);
        auto* Reading = Port(G.Local(TEXT("ReadPools"), {{TEXT("At"), When}}), TEXT("Result"));
        G.Set(TEXT("HintText"), Caption(G, {Hint, TEXT("   |   "), Reading}));
    });
    G.Loop(TEXT("0"), PickNumber(G, G.Get(TEXT("ChartPools")), TEXT("0"), TEXT("1")), [&](Pin*) {
        G.If(G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("RangeTotals")), TEXT("0")), [&] {
            auto* Max = G.Call(Math::StaticClass(), TEXT("MaxOfFloatArray"), {{TEXT("FloatArray"), G.Get(TEXT("RangeTotals"))}});
            auto* Id = Port(Max, TEXT("IndexOfMaxValue"));
            auto* Value = Port(Max, TEXT("MaxValue"));
            G.If(G.Calc(TEXT("Greater_FloatFloat"), Value, TEXT("0")), [&] {
                G.Set(TEXT("HintText"), Caption(G, {Hint, TEXT("   ·   "), FittedName(G, TEXT("Readout"), G.At(TEXT("PaletteLabels"), Id), TEXT("90")), TEXT(" "), Number(G, Value)}));
                G.Put(TEXT("RangeTotals"), Id, TEXT("0"));
            });
        });
    });
    auto* Moment = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), Near);
    auto* Active = Port(G.Local(TEXT("DescribeStates"), {{TEXT("At"), Moment}}), TEXT("Result"));
    Label(G, TEXT("Readout"), Join(G, Hint, Active));
}

// Poll only while details are shown and rebuild the readout only on a new cell.
void InspectCursor(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("InspectCursor"));
    auto* Hover = G.Value(UWidget::StaticClass(), TEXT("IsHovered"), {}, G.Get(TEXT("TimeTrack")));
    auto* Active = G.Calc(TEXT("BooleanAND"), G.Get(TEXT("TimelineOpen")), G.Calc(TEXT("BooleanAND"), AltHeld(G), Hover));
    G.If(Active, [&] {
        auto* Ratio = G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), CursorRatio(G, TEXT("TimeTrack")));
        auto* Bin = G.Calc(TEXT("FFloor"), G.Calc(TEXT("Multiply_FloatFloat"), Ratio, FString::FromInt(BinCount)));
        auto* Clamped = G.Value(Math::StaticClass(), TEXT("Clamp"), {{TEXT("Value"), Bin},
            {TEXT("Min"), TEXT("0")}, {TEXT("Max"), FString::FromInt(BinCount - 1)}});
        G.Local(TEXT("InspectCell"), {{TEXT("Bin"), Clamped}});
    }, [&] { G.Local(TEXT("InspectCell"), {{TEXT("Bin"), TEXT("-1")}}); });
}
