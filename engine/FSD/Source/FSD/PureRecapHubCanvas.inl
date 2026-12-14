// Optional page artwork. The live View creates this widget only when a player opens a Hub page.
const FLinearColor HubDark = FLinearColor::FromSRGBColor(FColor(25, 24, 23));
const FLinearColor HubLine = FLinearColor::FromSRGBColor(FColor(73, 67, 54));
const FLinearColor HubButton = FLinearColor::FromSRGBColor(FColor(62, 58, 49));
const FLinearColor HubShade = FLinearColor::FromSRGBColor(FColor(41, 39, 35));

struct FHubArt
{
    UWidgetTree* Tree;
    UTexture2D* Sheet;
    UTexture2D* Arc;

    void Symbol(UCanvasPanel* Area, int Index, float X, float Y, FName Name = NAME_None) const
    {
        auto* Image = Tree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
        Image->bIsVariable = !Name.IsNone();
        Image->SetVisibility(ESlateVisibility::HitTestInvisible);
        FSlateBrush Brush;
        Brush.SetResourceObject(Sheet);
        Brush.DrawAs = ESlateBrushDrawType::Image;
        const float Left = Index < 0 ? 0 : Index * 30.f;
        const float Top = Index < 0 ? 0 : 48.f;
        const float W = Index < 0 ? 1080.f : 30.f;
        const float H = Index < 0 ? 48.f : 30.f;
        Brush.ImageSize = FVector2D(W, H);
        Brush.SetUVRegion(FBox2D(FVector2D(Left / 1080, Top / 96), FVector2D((Left + W) / 1080, (Top + H) / 96)));
        Image->SetBrush(Brush);
        Place(Area, Image, X, Y, W, H);
    }

    void Key(UCanvasPanel* Area, const TCHAR* Id, const TCHAR* Caption, float X, float Y, float W, float H, FLinearColor Base = HubButton,
             FLinearColor Color = Ink, int Size = 16, int Inset = 0) const
    {
        Paint(Tree, Area, X, Y, W, H, Base);
        Button(Tree, Area, Id, X, Y, W, H);
        AddLabel(Tree, Area, Caption, X + 5 + Inset, Y, W - 10 - Inset, H, Size, Color, TEXT(""), HAlign_Center, 15, true);
    }

    void Chart(UCanvasPanel* Page) const;
    void Ranking(UCanvasPanel* Page) const;
    void Controls(UCanvasPanel* Page) const;
};

void FHubArt::Ranking(UCanvasPanel* Page) const
{
    Symbol(Page, 0, 766, 10);
    AddLabel(Tree, Page, TEXT("DurationLabel"), 801, 1, 150, 47, 16, Soft);
    AddLabel(Tree, Page, TEXT("DurationValue"), 934, 1, 121, 47, 19, Ink, TEXT(""), HAlign_Right, 0, true);
    Paint(Tree, Page, 219, 72, 1, 148, HubLine);
    auto* Ring = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Ring"));
    Ring->bIsVariable = true;
    Ring->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Page, Ring, 25, 61, 170, 170);
    for (bool Right : {true, false})
    {
        auto* Clip = Tree->ConstructWidget<UCanvasPanel>();
        Clip->SetClipping(EWidgetClipping::ClipToBounds);
        Place(Ring, Clip, Right ? 85 : 0, 0, 85, 170);
        for (int i = DetailRows - 1; i >= 0; --i)
        {
            auto* Slice = Tree->ConstructWidget<UImage>(UImage::StaticClass(), *RowName(Right ? TEXT("RightArc") : TEXT("LeftArc"), i));
            Slice->bIsVariable = true;
            Slice->SetBrushFromTexture(Arc);
            Place(Clip, Slice, Right ? -85 : 0, 0, 170, 170);
        }
    }
    AddLabel(Tree, Page, TEXT("Primary"), 52, 104, 116, 61, 36, Ink, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Page, TEXT("TotalLabel"), 61, 160, 98, 26, 14, Soft, TEXT(""), HAlign_Center, 70);
    AddLabel(Tree, Page, TEXT("NoHits"), 253, 121, 760, 50, 19, Soft, TEXT(""), HAlign_Center);
    auto* Frame = Tree->ConstructWidget<UBorder>();
    Frame->SetBrush(FSlateColorBrush(FLinearColor::Transparent));
    Frame->SetPadding(FMargin(0));
    Frame->SetVerticalAlignment(VAlign_Center);
    Frame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Place(Page, Frame, 248, 52, 804, 188);
    auto* Stack = Tree->ConstructWidget<UVerticalBox>();
    Frame->SetContent(Stack);
    for (int i = 0; i < DetailRows; ++i)
    {
        auto* Holder = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *RowName(TEXT("Band"), i));
        Holder->bIsVariable = true;
        Holder->SetHeightOverride(26);
        Stack->AddChildToVerticalBox(Holder);
        auto* Bed = Tree->ConstructWidget<UCanvasPanel>();
        Holder->SetContent(Bed);
        auto* Row = Tree->ConstructWidget<UCanvasPanel>();
        auto* Align = Bed->AddChildToCanvas(Row);
        Align->SetAnchors(FAnchors(0, .5f));
        Align->SetAlignment(FVector2D(0, .5f));
        Align->SetPosition(FVector2D::ZeroVector);
        Align->SetSize(FVector2D(804, 26));
        auto* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), *RowName(TEXT("Badge"), i));
        Icon->bIsVariable = true;
        Place(Row, Icon, 1, 1, 24, 24);
        auto* Name = AddLabel(Tree, Row, *RowName(TEXT("Threat"), i), 42, 0, 274, 26, 17, Ink, TEXT(""), HAlign_Left, 0, true);
        Name->SetStretch(EStretch::None);
        Name->SetClipping(EWidgetClipping::ClipToBounds);
        AddLabel(Tree, Row, *RowName(TEXT("Taken"), i), 318, 0, 96, 26, 17, Ink, TEXT(""), HAlign_Right, 0, true);
        MakeBar(Tree, Row, i, 437, 9, 275, 8);
        ShareLabel(Tree, Row, TEXT("Part"), i, 719, 0, 85, 26, 17);
        Button(Tree, Bed, *RowName(TEXT("Drill"), i), 0, 0, 804, 26);
        auto* Hit = CastChecked<UCanvasPanelSlot>(Bed->GetChildAt(1)->Slot);
        Hit->SetAnchors(FAnchors(0, 0, 1, 1));
        Hit->SetOffsets(FMargin(0));
    }
    Paint(Tree, Page, 0, 244, 1080, 46, HubShade);
    Symbol(Page, 1, 21, 252);
    AddLabel(Tree, Page, TEXT("HealthLabel"), 59, 244, 86, 46, 16, Soft);
    AddLabel(Tree, Page, TEXT("HealthPool"), 143, 244, 98, 46, 19, HealthColor, TEXT(""), HAlign_Left, 0, true);
    Symbol(Page, 2, 244, 252);
    AddLabel(Tree, Page, TEXT("ShieldLabel"), 282, 244, 83, 46, 16, Soft);
    AddLabel(Tree, Page, TEXT("ShieldPool"), 368, 244, 98, 46, 19, ShieldColor, TEXT(""), HAlign_Left, 0, true);
    AddLabel(Tree, Page, TEXT("Context"), 460, 244, 342, 46, 15, Soft, TEXT(""), HAlign_Right);
    Key(Page, TEXT("ModeButton"), TEXT("Mode"), 829, 249, 226, 36, FLinearColor(.13f, .085f, .023f), Accent);
}

void FHubArt::Chart(UCanvasPanel* Page) const
{
    Symbol(Page, 5, 21, 305);
    AddLabel(Tree, Page, TEXT("ChartTitle"), 60, 298, 240, 42, 18, Accent, TEXT(""), HAlign_Left, 30, true);
    int X = 329;
    for (auto* KeyName : {TEXT("Short"), TEXT("Wide"), TEXT("All")})
    {
        Paint(Tree, Page, X, 302, 107, 34, FLinearColor::White, *(FString(KeyName) + TEXT("Fill")));
        Button(Tree, Page, KeyName, X, 300, 107, 38);
        AddLabel(Tree, Page, *(FString(KeyName) + TEXT("Caption")), X, 302, 107, 34, 15, Ink, TEXT(""), HAlign_Center, 15, true);
        X += 112;
    }
    AddLabel(Tree, Page, TEXT("Density"), 688, 299, 186, 40, 15, Soft, TEXT(""), HAlign_Right);
    Key(Page, TEXT("ResetButton"), TEXT("ResetLabel"), 900, 302, 155, 34, HubShade, Accent, 15);
    // Keep the two sliders under the view receiving wheel/double-click events.
    // The graph occupies x=60..1020. All lettering is outside the scaled plot.
    auto* Slot = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ChartDock"));
    Slot->bIsVariable = true;
    Slot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Slot->SetRenderTransformPivot(FVector2D::ZeroVector);
    Slot->SetRenderScale(FVector2D(2.5f, 1));
    Place(Page, Slot, -30, 303, 456, 168);
    for (int i = 0; i <= 4; ++i)
        AddLabel(Tree, Page, *RowName(TEXT("Tick"), i), 240 * i, 410, 120, 25, 14, Soft, TEXT(""), HAlign_Center);
    for (bool Left : {true, false})
    {
        int Start = Left ? 0 : 1041;
        Button(Tree, Page, Left ? TEXT("Older") : TEXT("Newer"), Start, 433, 39, 36);
        AddLabel(Tree, Page, NAME_None, Start, 432, 39, 36, 20, Accent, Left ? TEXT("<") : TEXT(">"), HAlign_Center, 0, true);
    }
    AddLabel(Tree, Page, TEXT("Readout"), 24, 462, 1032, 30, 15, Soft, TEXT(""), HAlign_Center);
    Paint(Tree, Page, 0, 494, 1080, 1, HubLine);
    Key(Page, TEXT("LifeButton"), TEXT("LifeButtonText"), 23, 502, 156, 37, HubShade);
    Key(Page, TEXT("AutoButton"), TEXT("AutoButtonText"), 186, 502, 145, 37, HubShade);
    Key(Page, TEXT("ChartButton"), TEXT("ChartButtonText"), 351, 502, 170, 37, HubButton, Accent);
    Key(Page, TEXT("PeakButton"), TEXT("PeakButtonText"), 528, 502, 145, 37, HubButton, Accent);
    Key(Page, TEXT("PlayButton"), TEXT("PlayButtonText"), 784, 502, 164, 37, Accent, Black, 17, 24);
    Symbol(Page, 3, 806, 505, TEXT("PlayGlyph"));
    Symbol(Page, 4, 806, 505, TEXT("PauseGlyph"));
    Key(Page, TEXT("RateButton"), TEXT("RateButtonText"), 955, 502, 100, 37, HubButton, Accent);
}

void FHubArt::Controls(UCanvasPanel* Page) const
{
    const auto Section = [&](int Y, const TCHAR* Name) {
        Paint(Tree, Page, 25, Y + 7, 6, 23, Accent);
        AddLabel(Tree, Page, Name, 43, Y, 300, 37, 17, Accent, TEXT(""), HAlign_Left, 45, true);
        Paint(Tree, Page, 350, Y + 18, 705, 1, HubLine);
    };
    const auto Field = [&](int Y, const TCHAR* Name) {
        Paint(Tree, Page, 25, Y, 1030, 38, HubShade);
        AddLabel(Tree, Page, Name, 47, Y, 512, 38, 16, Ink);
    };
    Section(56, TEXT("Appearance"));
    Field(95, TEXT("Position"));
    Key(Page, TEXT("MoveHud"), TEXT("MoveHudText"), 604, 95, 222, 38, HubButton, Accent);
    Key(Page, TEXT("DockHud"), TEXT("DockHudText"), 832, 95, 223, 38, HubButton, Accent);
    for (int i = 0; i < 3; ++i)
    {
        const TCHAR* Names[] = {TEXT("ScaleHud"), TEXT("FadeHud"), TEXT("ToneHud")};
        const TCHAR* Rows[] = {TEXT("ScaleLabel"), TEXT("FadeLabel"), TEXT("PaletteLabel")};
        const int Y = 137 + i * 42;
        Field(Y, Rows[i]);
        Key(Page, Names[i], *(FString(Names[i]) + TEXT("Text")), 604, Y, 451, 38);
        Symbol(Page, 7, 1011, Y + 4);
    }
    Section(267, TEXT("KeysSection"));
    Key(Page, TEXT("ResetKeys"), TEXT("ResetKeysText"), 872, 269, 183, 32, HubDark, Accent, 15);
    for (bool Hold : {false, true})
    {
        const int Y = 306 + (Hold ? 42 : 0);
        Field(Y, Hold ? TEXT("HoldTitle") : TEXT("OpenTitle"));
        auto* Picker =
            Tree->ConstructWidget<UInputKeySelector>(UInputKeySelector::StaticClass(), Hold ? TEXT("HoldPicker") : TEXT("OpenPicker"));
        Picker->bIsVariable = true;
        Picker->SetAllowModifierKeys(false);
        Picker->SetAllowGamepadKeys(false);
        Picker->SetEscapeKeys({EKeys::Escape});
        Picker->TextStyle.Font.Size = 16;
        Picker->TextStyle.ColorAndOpacity = FSlateColor(Accent);
        Picker->WidgetStyle.SetNormal(FSlateColorBrush(HubButton)).SetHovered(FSlateColorBrush(FLinearColor(.18f, .115f, .032f)));
        Place(Page, Picker, 604, Y, 451, 38);
    }
    Section(391, TEXT("StationSection"));
    Field(430, TEXT("TabTitle"));
    for (int i = 0; i < 3; ++i)
    {
        const int X = 604 + i * 152;
        Paint(Tree, Page, X, 430, 147, 38, FLinearColor::White, *RowName(TEXT("ChoiceFill"), i));
        Button(Tree, Page, *RowName(TEXT("Choice"), i), X, 430, 147, 38);
        AddLabel(Tree, Page, *RowName(TEXT("Option"), i), X + 4, 430, 139, 38, 15, Ink, TEXT(""), HAlign_Center, 10, true);
    }
    AddLabel(Tree, Page, TEXT("SettingsHelp"), 47, 476, 980, 40, 15, Soft);
}

UClass* MakeHubCanvas(UWidgetTree* Original)
{
    auto* BP = CastChecked<UWidgetBlueprint>(
        FKismetEditorUtilities::CreateBlueprint(UUserWidget::StaticClass(), CreatePackage(ScreenPath), TEXT("WBP_HubCanvas"), BPTYPE_Normal,
                                                UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
    auto* Tree = BP->WidgetTree;
    auto* Arc = CastChecked<UImage>(Original->FindWidget(TEXT("ArcRight0")));
    const FHubArt Art{Tree, RecapTexture(TEXT("Hub"), 1080, 96), CastChecked<UTexture2D>(Arc->Brush.GetResourceObject())};
    auto* Scale = Tree->ConstructWidget<UScaleBox>();
    Tree->RootWidget = Scale;
    Scale->SetStretch(EStretch::ScaleToFit);
    auto* Box = Tree->ConstructWidget<USizeBox>();
    Box->SetWidthOverride(1080);
    Box->SetHeightOverride(550);
    auto* Slot = CastChecked<UScaleBoxSlot>(Scale->AddChild(Box));
    Slot->SetHorizontalAlignment(HAlign_Center);
    Slot->SetVerticalAlignment(VAlign_Center);
    auto* Body = Tree->ConstructWidget<UCanvasPanel>();
    Box->SetContent(Body);
    Paint(Tree, Body, 0, 48, 1080, 502, HubDark);
    Art.Symbol(Body, -1, 0, 0);
    AddLabel(Tree, Body, TEXT("Header"), 69, 1, 200, 46, 21, Black, TEXT(""), HAlign_Left, 30, true);
    for (bool Review : {true, false})
    {
        auto* Area = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), Review ? TEXT("MissionBody") : TEXT("SettingsBody"));
        Area->bIsVariable = true;
        Place(Body, Area, 0, 0, 1080, 550);
        if (Review)
        {
            Art.Ranking(Area);
            Art.Chart(Area);
        }
        else
            Art.Controls(Area);
    }
    CompileRecap(BP);
    SaveBlueprint(BP, ScreenPath);
    return BP->GeneratedClass;
}

// The chart and both presentation layers share a single frozen snapshot.
void ScreenText(FRecapGraph& G, const TCHAR* Name, FRecapArg Value)
{
    auto* TextValue = G.Value(Text::StaticClass(), TEXT("Conv_StringToText"), {{TEXT("InString"), Value}});
    G.Call(UTextBlock::StaticClass(), TEXT("SetText"), {{TEXT("InText"), TextValue}}, ScreenItem(G, Name));
}

void ScreenShow(FRecapGraph& G, const TCHAR* Name, const TCHAR* Visibility)
{
    G.Call(UWidget::StaticClass(), TEXT("SetVisibility"), {{TEXT("InVisibility"), Visibility}}, ScreenItem(G, Name));
}

void ScreenFill(FRecapGraph& G, const TCHAR* Name, Pin* Active)
{
    const auto Fill = [&](FLinearColor Color) {
        G.Call(UBorder::StaticClass(), TEXT("SetBrushColor"), {{TEXT("InBrushColor"), Color.ToString()}}, ScreenItem(G, Name));
    };
    G.If(Active, [&] { Fill(FLinearColor(.44f, .21f, .016f)); }, [&] { Fill(HubButton); });
}

void HubRow(FRecapGraph& G, int32 Index, Pin* Total)
{
    const auto Item = [&](const TCHAR* Name) { return ScreenItem(G, *RowName(Name, Index)); };
    auto* Tone = G.Get(TEXT("ToneIndex"));
    auto* Color = G.Get(TEXT("RowColor"));
    auto* Amount = G.Get(TEXT("RowAmount"));
    // The aggregate owns the entire tail. Its amount is still in Remaining,
    // whereas individual rows were already subtracted by the shared sorter.
    auto* EndAngle = G.Calc(TEXT("Multiply_FloatFloat"), TEXT("360"),
                            G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), G.Calc(TEXT("Divide_FloatFloat"), G.Get(TEXT("Remaining")), Total)));
    auto* Last = G.Calc(TEXT("LessEqual_IntInt"), G.Length(TEXT("SourceNames")), FString::FromInt(Index + 1));
    FRecapArg Angle = Index == DetailRows - 1 ? FRecapArg(TEXT("360")) : FRecapArg(PickNumber(G, Last, TEXT("360"), EndAngle));
    for (bool Right : {true, false})
    {
        auto* Slice = Item(Right ? TEXT("RightArc") : TEXT("LeftArc"));
        G.Call(UImage::StaticClass(), TEXT("SetColorAndOpacity"), {{TEXT("InColorAndOpacity"), Color}}, Slice);
        G.Call(UWidget::StaticClass(), TEXT("SetRenderTransformAngle"),
               {{TEXT("Angle"), G.Calc(Right ? TEXT("FMin") : TEXT("FMax"), Angle, TEXT("180"))}}, Slice);
    }
    const auto Icon = [&](bool Aggregate) {
        auto* Call = G.Local(TEXT("PaintIcon"), {{TEXT("TargetIcon"), Item(TEXT("Badge"))},
                                                 {TEXT("Tone"), Color},
                                                 {TEXT("SlotId"), Tone},
                                                 {TEXT("Side"), TEXT("24")},
                                                 {TEXT("ShowSource"), Not(G, G.Get(TEXT("ByKind")))}});
        if (!Aggregate)
            Link(Port(Call, TEXT("Emblem")), G.At(TEXT("PaletteIcons"), Tone));
    };
    G.If(G.Calc(TEXT("GreaterEqual_IntInt"), Tone, TEXT("0")), [&] { Icon(false); }, [&] { Icon(true); });
    auto* TextValue = Port(
        G.Local(TEXT("FitName"), {{TEXT("Block"), Item(TEXT("Threat"))}, {TEXT("Raw"), G.Get(TEXT("RowName"))}, {TEXT("Budget"), TEXT("270")}}),
        TEXT("Result"));
    ScreenText(G, *RowName(TEXT("Threat"), Index), TextValue);
    ScreenText(G, *RowName(TEXT("Taken"), Index), Number(G, Amount));
    auto* Share = G.Str(TEXT("Conv_IntToString"), {{TEXT("InInt"), G.Get(TEXT("RowShare"))}});
    ScreenText(G, *RowName(TEXT("Part"), Index), Join(G, Share, TEXT("%")));
    G.Call(UBorder::StaticClass(), TEXT("SetContentColorAndOpacity"), {{TEXT("InContentColorAndOpacity"), Color}},
           ScreenItem(G, *(RowName(TEXT("Part"), Index) + TEXT("Tint"))));
    G.Call(UProgressBar::StaticClass(), TEXT("SetPercent"), {{TEXT("InPercent"), G.Calc(TEXT("Divide_FloatFloat"), Amount, Total)}},
           Item(TEXT("SourceBar")));
    G.Call(UProgressBar::StaticClass(), TEXT("SetFillColorAndOpacity"), {{TEXT("InColor"), Color}}, Item(TEXT("SourceBar")));
}

void HubSummary(FRecapGraph& G)
{
    const auto Copy = [&](const TCHAR* Field) {
        auto* CaptionText = G.Value(UTextBlock::StaticClass(), TEXT("GetText"), {}, G.Get(Field));
        G.Call(UTextBlock::StaticClass(), TEXT("SetText"), {{TEXT("InText"), CaptionText}}, ScreenItem(G, Field));
    };
    for (auto* Key : {TEXT("Primary"), TEXT("TotalLabel"), TEXT("NoHits"), TEXT("HealthLabel"), TEXT("HealthPool"), TEXT("ShieldLabel"),
                      TEXT("ShieldPool"), TEXT("Mode"), TEXT("ShortCaption"), TEXT("WideCaption"), TEXT("AllCaption"), TEXT("ResetLabel"),
                      TEXT("Density"), TEXT("AutoButtonText"), TEXT("ChartButtonText"), TEXT("PeakButtonText")})
        Copy(Key);
    for (int i = 0; i <= 4; ++i)
        Copy(*RowName(TEXT("Tick"), i));
    ScreenText(G, TEXT("Header"), LocalText(G, TEXT("LAST MISSION"), TEXT("上局复盘")));
    ScreenText(G, TEXT("DurationLabel"), LocalText(G, TEXT("RECORDED"), TEXT("记录时长")));
    auto* Recorded = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), G.Get(TEXT("JoinedAt")));
    ScreenText(G, TEXT("DurationValue"), Join(G, Number(G, Recorded), LocalText(G, TEXT("s"), TEXT("秒"))));
    ScreenText(G, TEXT("ChartTitle"), LocalText(G, TEXT("MISSION TIMELINE"), TEXT("任务时间轴")));
    ScreenText(G, TEXT("LifeButtonText"), LocalText(G, TEXT("Current life"), TEXT("本次生命")));
    auto* Span = G.Get(TEXT("ViewSpan"));
    auto* Full = G.Calc(TEXT("EqualEqual_FloatFloat"), Span, G.Get(TEXT("MissionSpan")));
    ScreenFill(G, TEXT("AllFill"), Full);
    ScreenFill(G, TEXT("ShortFill"), G.Calc(TEXT("BooleanAND"), Not(G, Full), G.Calc(TEXT("EqualEqual_FloatFloat"), Span, History)));
    ScreenFill(G, TEXT("WideFill"), G.Calc(TEXT("BooleanAND"), Not(G, Full), G.Calc(TEXT("EqualEqual_FloatFloat"), Span, TEXT("120"))));
    auto* Duration = G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("FarAge")), G.Get(TEXT("NearAge")));
    const auto Read = [&](const TCHAR* Key) {
        auto* TextValue = G.Value(UTextBlock::StaticClass(), TEXT("GetText"), {}, G.Get(Key));
        return G.Value(Text::StaticClass(), TEXT("Conv_TextToString"), {{TEXT("InText"), TextValue}});
    };
    auto* Info = Join(G, Read(TEXT("LastHitLabel")), Join(G, TEXT("   "), Read(TEXT("LastHit"))));
    ScreenText(G, TEXT("Context"), PickText(G, G.Calc(TEXT("EqualEqual_FloatFloat"), Duration, G.Get(TEXT("MissionSpan"))), TEXT(""), Info));
    auto* Count = G.Length(TEXT("DisplayIds"));
    auto* Height = G.Calc(TEXT("FMin"), TEXT("48"), G.Calc(TEXT("Divide_FloatFloat"), TEXT("184"), G.Calc(TEXT("FMax"), Count, TEXT("1"))));
    for (int i = 0; i < DetailRows; ++i)
    {
        auto Band = RowName(TEXT("Band"), i);
        G.If(G.Calc(TEXT("Greater_IntInt"), Count, FString::FromInt(i)), [&] {
            ScreenShow(G, *Band, TEXT("SelfHitTestInvisible"));
            G.Call(USizeBox::StaticClass(), TEXT("SetHeightOverride"), {{TEXT("InHeightOverride"), Height}}, ScreenItem(G, *Band));
        }, [&] { ScreenShow(G, *Band, TEXT("Collapsed")); });
    }
    G.If(G.Calc(TEXT("Greater_IntInt"), Count, TEXT("0")), [&] { ScreenShow(G, TEXT("Ring"), TEXT("HitTestInvisible")); },
         [&] { ScreenShow(G, TEXT("Ring"), TEXT("Collapsed")); });
}

void ScreenOptions(FRecapGraph& G, Pin* Zoom, Pin* Opacity)
{
    const auto Set = [&](const TCHAR* Field, const TCHAR* En, const TCHAR* Zh) { ScreenText(G, Field, LocalText(G, En, Zh)); };
    Set(TEXT("Header"), TEXT("SETTINGS"), TEXT("复盘设置"));
    Set(TEXT("Appearance"), TEXT("APPEARANCE"), TEXT("界面外观"));
    Set(TEXT("Position"), TEXT("HUD position"), TEXT("界面位置"));
    Set(TEXT("MoveHudText"), TEXT("Reset position"), TEXT("归位"));
    Set(TEXT("DockHudText"), TEXT("Switch side"), TEXT("切换停靠侧"));
    Set(TEXT("ScaleLabel"), TEXT("Scale"), TEXT("界面缩放"));
    Set(TEXT("FadeLabel"), TEXT("Opacity"), TEXT("不透明度"));
    Set(TEXT("PaletteLabel"), TEXT("Color scheme"), TEXT("配色方案"));
    Set(TEXT("KeysSection"), TEXT("KEY BINDINGS"), TEXT("快捷键"));
    Set(TEXT("OpenTitle"), TEXT("Open or close recap"), TEXT("打开或关闭复盘"));
    Set(TEXT("HoldTitle"), TEXT("Hold to interact"), TEXT("按住以使用鼠标"));
    Set(TEXT("ResetKeysText"), TEXT("Reset keys"), TEXT("重置按键"));
    Set(TEXT("StationSection"), TEXT("SPACE RIG"), TEXT("空间站"));
    Set(TEXT("TabTitle"), TEXT("Last Mission shortcut"), TEXT("上局复盘悬浮入口"));
    Set(TEXT("SettingsHelp"), TEXT("Auto hides the shortcut when Last Mission is available in Mod Hub."),
        TEXT("自动模式下，可在 Mod Hub 内查看上局复盘时隐藏悬浮入口。"));
    Set(TEXT("Option0"), TEXT("Auto"), TEXT("自动"));
    Set(TEXT("Option1"), TEXT("Always"), TEXT("始终显示"));
    Set(TEXT("Option2"), TEXT("Hidden"), TEXT("始终隐藏"));
    ScreenText(G, TEXT("ScaleHudText"), Zoom);
    ScreenText(G, TEXT("FadeHudText"), Opacity);
    ScreenText(G, TEXT("ToneHudText"),
               PickText(G, G.Get(TEXT("HighContrast")), LocalText(G, TEXT("High contrast"), TEXT("高对比")),
                        LocalText(G, TEXT("Classic"), TEXT("标准配色"))));
    for (int i = 0; i < 3; ++i)
        ScreenFill(G, *RowName(TEXT("ChoiceFill"), i), G.Calc(TEXT("EqualEqual_IntInt"), G.Get(TEXT("RigMode")), FString::FromInt(i)));
}
