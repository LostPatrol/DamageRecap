// Optional page artwork. The live View creates this widget only when a player opens a Hub page.
const FLinearColor HubDark = FLinearColor::FromSRGBColor(FColor(25, 24, 23));
const FLinearColor HubLine = FLinearColor::FromSRGBColor(FColor(73, 67, 54));
const FLinearColor HubButton = FLinearColor::FromSRGBColor(FColor(62, 58, 49));
const FLinearColor HubShade = FLinearColor::FromSRGBColor(FColor(41, 39, 35));

struct FHubArt
{
    UWidgetTree* Tree;
    UTexture2D* Sheet;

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

    void Stat(UCanvasPanel* Area, const TCHAR* Icon, float X, float Y, const FLinearColor& Tint, FName Name = NAME_None) const
    {
        auto* Image = Tree->ConstructWidget<UImage>(UImage::StaticClass(), Name);
        Image->bIsVariable = !Name.IsNone();
        Image->SetVisibility(ESlateVisibility::HitTestInvisible);
        Image->SetBrushFromTexture(StatTexture(Icon));
        Image->SetColorAndOpacity(Tint);
        Place(Area, Image, X, Y, 26, 26);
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
    auto* Share = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ShareGroup"));
    Share->bIsVariable = true;
    Share->SetVisibility(ESlateVisibility::Collapsed);
    Place(Page, Share, 503, 6, 244, 36);
    Key(Share, TEXT("SaveCard"), TEXT("SaveLabel"), 0, 0, 244, 36, Accent, Black, 16);
    CastChecked<UButton>(Tree->FindWidget(TEXT("SaveCard")))->IsFocusable = true;
    Symbol(Page, 0, 766, 10);
    AddLabel(Tree, Page, TEXT("DurationLabel"), 801, 1, 150, 47, 16, Soft);
    AddLabel(Tree, Page, TEXT("DurationValue"), 934, 1, 121, 47, 19, Ink, TEXT(""), HAlign_Right, 0, true);
    auto* Ring = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Ring"));
    Ring->bIsVariable = true;
    Ring->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Page, Ring, 25, 64, 170, 170);
    for (bool Right : {true, false})
    {
        auto* Clip = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), Right ? TEXT("RightLayer") : TEXT("LeftLayer"));
        Clip->bIsVariable = true;
        Clip->SetClipping(EWidgetClipping::ClipToBounds);
        Place(Ring, Clip, Right ? 85 : 0, 0, 85, 170);
    }

    AddLabel(Tree, Page, TEXT("Primary"), 52, 107, 116, 61, 36, Ink, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Page, TEXT("TotalLabel"), 61, 163, 98, 26, 14, Soft, TEXT(""), HAlign_Center, 70);
    AddLabel(Tree, Page, TEXT("Context"), 8, 235, 204, 27, 14, Soft, TEXT(""), HAlign_Center);
    AddLabel(Tree, Page, TEXT("NoHits"), 23, 407, 1034, 50, 19, Soft, TEXT(""), HAlign_Center);
    Paint(Tree, Page, 224, 52, 832, 36, HubShade);
    for (int i = 0; i < 3; ++i)
    {
        const int X = 224 + 278 * i;
        const auto Tint = i == 0 ? HealthColor : i == 1 ? ShieldColor : Accent;
        if (i) Paint(Tree, Page, X, 58, 1, 24, HubLine);
        Stat(Page, i == 0 ? TEXT("Icon_Health") : i == 1 ? TEXT("Icon_Shield") : TEXT("Icon_Dwarf_Down"), X + 15, 57, Tint);
        AddLabel(Tree, Page, i == 0 ? TEXT("HealthLabel") : i == 1 ? TEXT("ShieldLabel") : TEXT("DownLabel"),
                 X + 51, 52, 113, 36, 16, Soft);
        AddLabel(Tree, Page, i == 0 ? TEXT("HealthPool") : i == 1 ? TEXT("ShieldPool") : TEXT("DownValue"),
                 X + 166, 52, 92, 36, 19, Tint, TEXT(""), HAlign_Right, 0, true);
    }
    for (bool Types : {false, true})
    {
        const int X = Types ? 552 : 22;
        Paint(Tree, Page, X, 313, 506, 30, HubShade);
        Paint(Tree, Page, X, 313, 5, 30, Accent);
        AddLabel(Tree, Page, *HubField(Types, TEXT("AxisLabel")), X + 14, 313, 114, 30, 16, Accent, TEXT(""), HAlign_Left, 0, true);
        AddLabel(Tree, Page, *HubField(Types, TEXT("AmountLabel")), X + 247, 313, 83, 30, 15, Soft, TEXT(""), HAlign_Right, 0, true);
        AddLabel(Tree, Page, *HubField(Types, TEXT("RatioLabel")), X + 410, 313, 85, 30, 15, Soft, TEXT(""), HAlign_Right, 0, true);
        auto* Fold = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), *HubField(Types, TEXT("CollapseBox")));
        Fold->bIsVariable = true;
        Fold->SetVisibility(ESlateVisibility::Collapsed);
        Place(Page, Fold, X + 134, 315, 108, 26);
        Key(Fold, *HubField(Types, TEXT("CollapseList")), *HubField(Types, TEXT("ShowLess")), 0, 0, 108, 26,
            FLinearColor(.14f, .087f, .021f), Accent, 14);

        auto* Frame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), *HubField(Types, TEXT("ListArea")));
        Frame->bIsVariable = true;
        Frame->SetBrush(FSlateColorBrush(FLinearColor::Transparent));
        Frame->SetPadding(FMargin(0));
        Frame->SetVerticalAlignment(VAlign_Top);
        Frame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        Place(Page, Frame, X, 344, 498, 203);
        auto* Stack = Tree->ConstructWidget<UVerticalBox>();
        Frame->SetContent(Stack);
        for (int n = 0; n < DetailRows; ++n)
        {
            const int i = n + (Types ? DetailRows : 0);
            auto* Holder = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *RowName(TEXT("Band"), i));
            Holder->bIsVariable = true;
            Holder->SetHeightOverride(29);
            Stack->AddChildToVerticalBox(Holder);
            auto* Bed = Tree->ConstructWidget<UCanvasPanel>();
            Holder->SetContent(Bed);
            auto* Row = Tree->ConstructWidget<UCanvasPanel>();
            auto* Align = Bed->AddChildToCanvas(Row);
            Align->SetAnchors(FAnchors(0, .5f));
            Align->SetAlignment(FVector2D(0, .5f));
            Align->SetPosition(FVector2D::ZeroVector);
            Align->SetSize(FVector2D(498, 28));
            auto* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), *RowName(TEXT("Badge"), i));
            Icon->bIsVariable = true;
            Place(Row, Icon, 7, 2, 24, 24);
            auto* Name = AddLabel(Tree, Row, *RowName(TEXT("Threat"), i), 40, 0, 208, 28, 16, Ink, TEXT(""), HAlign_Left, 0, false);
            Name->SetStretch(EStretch::None);
            Name->SetClipping(EWidgetClipping::ClipToBounds);
            AddLabel(Tree, Row, *RowName(TEXT("Taken"), i), 250, 0, 80, 28, 16, Ink, TEXT(""), HAlign_Right, 0, true);
            MakeBar(Tree, Row, i, 344, 10, 83, 8);
            ShareLabel(Tree, Row, TEXT("Part"), i, 430, 0, 65, 28, 16);
            Button(Tree, Bed, *RowName(TEXT("Drill"), i), 0, 0, 498, 28);
            auto* Hit = CastChecked<UCanvasPanelSlot>(Bed->GetChildAt(1)->Slot);
            Hit->SetAnchors(FAnchors(0, 0, 1, 1));
            Hit->SetOffsets(FMargin(0));
        }
        auto* Scroll = Tree->ConstructWidget<USlider>(USlider::StaticClass(), *HubField(Types, TEXT("ListScroll")));
        Scroll->bIsVariable = true;
        Scroll->IsFocusable = false;
        Scroll->Orientation = Orient_Vertical;
        Scroll->IndentHandle = true;
        Scroll->StepSize = .001f;
        Scroll->SetVisibility(ESlateVisibility::Collapsed);
        FSlateColorBrush Thumb(Accent);
        Thumb.ImageSize = FVector2D(32, 8);
        Scroll->WidgetStyle.SetNormalThumbImage(Thumb)
            .SetHoveredThumbImage(Thumb)
            .SetNormalBarImage(FSlateColorBrush(HubLine))
            .SetHoveredBarImage(FSlateColorBrush(HubButton))
            .SetBarThickness(4);
        Place(Page, Scroll, X + 498, 344, 22, 203);
    }
}

void FHubArt::Chart(UCanvasPanel* Page) const
{
    Symbol(Page, 5, 224, 93);
    AddLabel(Tree, Page, TEXT("ChartTitle"), 260, 90, 132, 36, 16, Accent, TEXT(""), HAlign_Left, 30, true);
    Key(Page, TEXT("ModeButton"), TEXT("Mode"), 401, 92, 164, 31, FLinearColor(.13f, .085f, .023f), Accent, 15);
    int X = 579;
    for (auto* KeyName : {TEXT("Short"), TEXT("Wide"), TEXT("All")})
    {
        Paint(Tree, Page, X, 92, 74, 31, FLinearColor::White, *(FString(KeyName) + TEXT("Fill")));
        Button(Tree, Page, KeyName, X, 92, 74, 31);
        AddLabel(Tree, Page, *(FString(KeyName) + TEXT("Caption")), X, 92, 74, 31, 15, Ink, TEXT(""), HAlign_Center, 15, true);
        X += 78;
    }
    AddLabel(Tree, Page, TEXT("Density"), 815, 90, 103, 36, 14, Soft, TEXT(""), HAlign_Right);
    Key(Page, TEXT("ResetButton"), TEXT("ResetLabel"), 930, 92, 126, 31, HubShade, Accent, 15);
    // Keep the two sliders under the view receiving wheel/double-click events.
    // The graph occupies x=264..1016. All lettering is outside the scaled plot.
    auto* Slot = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ChartDock"));
    Slot->bIsVariable = true;
    Slot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Slot->SetRenderTransformPivot(FVector2D::ZeroVector);
    Slot->SetRenderScale(FVector2D(1.96f, 1.05f));
    Place(Page, Slot, 193, 86, 456, 168);
    for (int i = 0; i <= 4; ++i)
        AddLabel(Tree, Page, *RowName(TEXT("Tick"), i), 204 + 188 * i, 198, 120, 23, 14, Soft, TEXT(""), HAlign_Center);
    for (bool Left : {true, false})
    {
        int Start = Left ? 219 : 1022;
        Button(Tree, Page, Left ? TEXT("Older") : TEXT("Newer"), Start, 224, 39, 33);
        AddLabel(Tree, Page, NAME_None, Start, 223, 39, 33, 20, Accent, Left ? TEXT("<") : TEXT(">"), HAlign_Center, 0, true);
    }
    AddLabel(Tree, Page, TEXT("Readout"), 222, 251, 834, 22, 14, Soft, TEXT(""), HAlign_Center);
    Paint(Tree, Page, 22, 274, 1036, 1, HubLine);
    Key(Page, TEXT("LifeButton"), TEXT("LifeButtonText"), 23, 278, 161, 31, HubShade);
    Key(Page, TEXT("AutoButton"), TEXT("AutoButtonText"), 191, 278, 130, 31, HubShade);
    Key(Page, TEXT("ChartButton"), TEXT("ChartButtonText"), 395, 278, 150, 31, HubButton, Accent);
    Key(Page, TEXT("PeakButton"), TEXT("PeakButtonText"), 552, 278, 150, 31, HubButton, Accent);
    Key(Page, TEXT("PlayButton"), TEXT("PlayButtonText"), 776, 278, 172, 31, Accent, Black, 17, 24);
    Symbol(Page, 3, 800, 279, TEXT("PlayGlyph"));
    Symbol(Page, 4, 800, 279, TEXT("PauseGlyph"));
    Key(Page, TEXT("RateButton"), TEXT("RateButtonText"), 955, 278, 100, 31, HubButton, Accent);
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
        Paint(Tree, Page, 604, Y, 451, 38, HubButton);
        Button(Tree, Page, *(FString(TEXT("Prev")) + Names[i]), 604, Y, 66, 38);
        Button(Tree, Page, Names[i], 989, Y, 66, 38);
        Symbol(Page, 8, 622, Y + 4);
        Symbol(Page, 7, 1007, Y + 4);
        AddLabel(Tree, Page, *(FString(Names[i]) + TEXT("Text")), 670, Y, 319, 38, 16, Ink, TEXT(""), HAlign_Center, 15, true);
    }
    Section(267, TEXT("KeysSection"));
    Key(Page, TEXT("ResetKeys"), TEXT("ResetKeysText"), 872, 269, 183, 32, HubShade, Accent, 15, 25);
    Symbol(Page, 9, 886, 270);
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

UClass* MakeHubCanvas(UTexture2D* Sheet)
{
    auto* BP = CastChecked<UWidgetBlueprint>(
        FKismetEditorUtilities::CreateBlueprint(UUserWidget::StaticClass(), CreatePackage(ScreenPath), TEXT("WBP_HubCanvas"), BPTYPE_Normal,
                                                UWidgetBlueprint::StaticClass(), UWidgetBlueprintGeneratedClass::StaticClass()));
    auto* Tree = BP->WidgetTree;
    const FHubArt Art{Tree, Sheet};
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

void HubRow(FRecapGraph& G, bool Types, int32 Index, Pin* Total)
{
    const auto Item = [&](const TCHAR* Name) { return ScreenItem(G, *RowName(Name, Index)); };
    auto* Tone = G.Get(TEXT("ToneIndex"));
    auto* Color = G.Get(TEXT("RowColor"));
    auto* Amount = G.Get(TEXT("RowAmount"));
    const auto Icon = [&](bool Aggregate) {
        auto* Call = G.Local(TEXT("PaintIcon"), {{TEXT("TargetIcon"), Item(TEXT("Badge"))},
                                                 {TEXT("Tone"), Color},
                                                 {TEXT("SlotId"), Tone},
                                                 {TEXT("Side"), TEXT("24")},
                                                 {TEXT("ShowSource"), Types ? TEXT("false") : TEXT("true")}});
        if (!Aggregate)
            Link(Port(Call, TEXT("Emblem")), G.At(Types ? TEXT("KindIcons") : TEXT("SourceIcons"), Tone));
    };
    G.If(G.Calc(TEXT("GreaterEqual_IntInt"), Tone, TEXT("0")), [&] { Icon(false); }, [&] { Icon(true); });
    auto* TextValue = Port(
        G.Local(TEXT("FitName"), {{TEXT("Block"), Item(TEXT("Threat"))}, {TEXT("Raw"), G.Get(TEXT("RowName"))}, {TEXT("Budget"), TEXT("204")}}),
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

// Each column owns its sorted IDs, amounts and percentages. Scrolling only repaints seven slots.
Pin* LastHubOffset(FRecapGraph& G, bool Types)
{
    auto* Count = G.Length(*HubField(Types, TEXT("HubOrder")));
    return G.Calc(TEXT("Max"), TEXT("0"), G.Calc(TEXT("Subtract_IntInt"), Count, FString::FromInt(DetailRows)));
}

void HubWindow(UBlueprint* BP, bool Types)
{
    const auto Field = [Types](const TCHAR* Name) { return HubField(Types, Name); };
    auto G = RecapFunction(BP, *Field(TEXT("RefreshHubRows")));
    auto* Count = G.Length(*Field(TEXT("HubOrder")));
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("SnapshotHp")), G.Get(TEXT("SnapshotShield")));
    auto* Limit = LastHubOffset(G, Types);
    auto* Offset = G.Get(*Field(TEXT("HubOffset")));
    G.Set(*Field(TEXT("HubOffset")),
          G.Value(Math::StaticClass(), TEXT("Clamp"), {{TEXT("Value"), Offset}, {TEXT("Min"), TEXT("0")}, {TEXT("Max"), Limit}}));
    G.If(G.Calc(TEXT("Greater_IntInt"), Limit, TEXT("0")), [&] {
        auto* Ratio = G.Calc(TEXT("Divide_FloatFloat"), Offset, Limit);
        G.Call(USlider::StaticClass(), TEXT("SetValue"), {{TEXT("InValue"), G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), Ratio)}},
               ScreenItem(G, *Field(TEXT("ListScroll"))));
        ScreenShow(G, *Field(TEXT("ListScroll")), TEXT("Visible"));
        ScreenShow(G, *Field(TEXT("CollapseBox")), TEXT("SelfHitTestInvisible"));
    }, [&] {
        ScreenShow(G, *Field(TEXT("ListScroll")), TEXT("Collapsed"));
        ScreenShow(G, *Field(TEXT("CollapseBox")), TEXT("Collapsed"));
    });
    for (int32 i = 0; i < DetailRows; ++i)
    {
        const int Slot = i + (Types ? DetailRows : 0);
        const auto Band = RowName(TEXT("Band"), Slot);
        auto* Position = G.Calc(TEXT("Add_IntInt"), Offset, FString::FromInt(i));
        G.If(G.Calc(TEXT("Less_IntInt"), Position, Count), [&] {
            ScreenShow(G, *Band, TEXT("SelfHitTestInvisible"));
            G.Set(TEXT("ToneIndex"), G.At(*Field(TEXT("HubOrder")), Position));
            auto* Id = G.Get(TEXT("ToneIndex"));
            G.If(G.Calc(TEXT("Less_IntInt"), Id, TEXT("0")), [&] {
                G.Set(TEXT("RowName"), LocalText(G, TEXT("Remaining   +"), TEXT("其余合计   +")));
                G.Set(TEXT("RowColor"), OtherColor.ToString());
            }, [&] {
                G.Set(TEXT("RowName"), G.At(Types ? TEXT("KindLabels") : TEXT("SourceLabels"), Id));
                G.Set(TEXT("RowColor"), G.At(Types ? TEXT("KindColors") : TEXT("SourceColors"), Id));
            });
            G.Set(TEXT("RowAmount"), G.At(*Field(TEXT("HubAmounts")), Position));
            G.Set(TEXT("RowShare"), G.At(*Field(TEXT("HubShares")), Position));
            HubRow(G, Types, Slot, Total);
        }, [&] { ScreenShow(G, *Band, TEXT("Collapsed")); });
    }
}

// Allocate clipped half-arcs lazily. Back-to-front order keeps the last slice
// behind the earlier cumulative angles as the interval gains or loses entries.
void HubArc(FRecapGraph& G, Pin* Layer, Pin* Angle, bool Right)
{
    auto* Pool = Right ? TEXT("HubRight") : TEXT("HubLeft");
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), Layer, G.Length(Pool)), [&] {
        auto* Spawn = G.Call(Gameplay::StaticClass(), TEXT("SpawnObject"), {{TEXT("Outer"), G.Self()}});
        Port(Spawn, TEXT("ObjectClass"))->DefaultObject = UImage::StaticClass();
        auto* Arc = G.Cast(Port(Spawn, TEXT("ReturnValue")), UImage::StaticClass());
        Append(G, Pool, Arc);
        auto* Set = G.Call(UImage::StaticClass(), TEXT("SetBrushFromTexture"), {}, Arc);
        auto* Tree = CastChecked<UWidgetBlueprint>(G.BP)->WidgetTree;
        Port(Set, TEXT("Texture"))->DefaultObject = CastChecked<UImage>(Tree->FindWidget(TEXT("ArcRight0")))->Brush.GetResourceObject();
        auto* Plane = ScreenItem(G, Right ? TEXT("RightLayer") : TEXT("LeftLayer"));
        auto* Slot = G.Value(UCanvasPanel::StaticClass(), TEXT("AddChildToCanvas"), {{TEXT("Content"), Arc}}, Plane);
        const auto Vec = [&](const TCHAR* X, const TCHAR* Y) {
            return G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), X}, {TEXT("Y"), Y}});
        };
        G.Call(UCanvasPanelSlot::StaticClass(), TEXT("SetPosition"), {{TEXT("InPosition"), Vec(Right ? TEXT("-85") : TEXT("0"), TEXT("0"))}},
               Slot);
        G.Call(UCanvasPanelSlot::StaticClass(), TEXT("SetSize"), {{TEXT("InSize"), Vec(TEXT("170"), TEXT("170"))}}, Slot);
        G.Call(UCanvasPanelSlot::StaticClass(), TEXT("SetZOrder"), {{TEXT("InZOrder"), G.Calc(TEXT("Subtract_IntInt"), TEXT("0"), Layer)}},
               Slot);
    });
    auto* Slice = G.At(Pool, Layer);
    G.Call(UWidget::StaticClass(), TEXT("SetVisibility"), {{TEXT("InVisibility"), TEXT("HitTestInvisible")}}, Slice);
    G.Call(UImage::StaticClass(), TEXT("SetColorAndOpacity"), {{TEXT("InColorAndOpacity"), G.Get(TEXT("RowColor"))}}, Slice);
    G.Call(UWidget::StaticClass(), TEXT("SetRenderTransformAngle"),
           {{TEXT("Angle"), G.Calc(Right ? TEXT("FMin") : TEXT("FMax"), Angle, TEXT("180"))}}, Slice);
}

void RankHubAxis(UBlueprint* BP, bool Types)
{
    const auto Field = [Types](const TCHAR* Name) { return HubField(Types, Name); };
    auto G = RecapFunction(BP, *Field(TEXT("RankAxis")), {{TEXT("Active"), RecapType(K2::PC_Boolean)}});
    auto* Active = RecapInput(G, TEXT("Active"));
    for (auto* Key : {TEXT("HubOrder"), TEXT("HubAmounts"), TEXT("HubShares")})
        G.Array(TEXT("Array_Clear"), *Field(Key));
    auto* Count = G.Length(TEXT("SourceNames"));
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("SnapshotHp")), G.Get(TEXT("SnapshotShield")));
    auto* Overflow = G.Calc(TEXT("Greater_IntInt"), Count, FString::FromInt(DetailRows));
    auto* Fold = G.Calc(TEXT("BooleanAND"), Overflow, Not(G, G.Get(*Field(TEXT("HubAll")))));
    G.Set(TEXT("SortTotals"), G.Get(TEXT("SourceTotals")));
    G.Set(TEXT("Remaining"), Total);
    G.Set(TEXT("RemainingShare"), TEXT("100"));
    auto* Last = G.Value(Math::StaticClass(), TEXT("SelectInt"),
                         {{TEXT("A"), FString::FromInt(DetailRows - 1)}, {TEXT("B"), G.Last(TEXT("SourceNames"))}, {TEXT("bPickA"), Fold}});
    G.Loop(TEXT("0"), Last, [&](Pin* Rank) {
        auto* Final = G.Calc(TEXT("EqualEqual_IntInt"), Rank, Last);
        G.If(G.Calc(TEXT("BooleanAND"), Fold, Final), [&] {
            G.Set(TEXT("ToneIndex"), TEXT("-1"));
            G.Set(TEXT("RowAmount"), G.Get(TEXT("Remaining")));
            G.Set(TEXT("RowShare"), G.Get(TEXT("RemainingShare")));
            G.Set(TEXT("RowColor"), OtherColor.ToString());
        }, [&] { NextSource(G); });
        Append(G, *Field(TEXT("HubOrder")), G.Get(TEXT("ToneIndex")));
        Append(G, *Field(TEXT("HubAmounts")), G.Get(TEXT("RowAmount")));
        Append(G, *Field(TEXT("HubShares")), G.Get(TEXT("RowShare")));
        G.If(Active, [&] {
            auto* End = G.Calc(TEXT("Multiply_FloatFloat"), TEXT("360"),
                G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), G.Calc(TEXT("Divide_FloatFloat"), G.Get(TEXT("Remaining")), Total)));
            auto* Angle = PickNumber(G, Final, TEXT("360"), End);
            HubArc(G, Rank, Angle, true);
            HubArc(G, Rank, Angle, false);
        });
    });
    G.If(Active, [&] {
        G.Loop(G.Length(*Field(TEXT("HubOrder"))), G.Last(TEXT("HubLeft")), [&](Pin* Extra) {
            for (auto* Pool : {TEXT("HubLeft"), TEXT("HubRight")})
                G.Call(UWidget::StaticClass(), TEXT("SetVisibility"), {{TEXT("InVisibility"), TEXT("Collapsed")}}, G.At(Pool, Extra));
        });
    });
    G.Local(*Field(TEXT("RefreshHubRows")));
}

// Leave the active snapshot and palette in place for the timeline, hover and playback.
void HubRanking(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RankHubSources"));
    const auto Rank = [&](const TCHAR* Active) {
        G.Local(TEXT("Apportion"));
        G.If(G.Get(TEXT("ByKind")), [&] { G.Local(TEXT("TypeRankAxis"), {{TEXT("Active"), Active}}); },
             [&] { G.Local(TEXT("RankAxis"), {{TEXT("Active"), Active}}); });
    };
    // In a drill-down the opposite column is the single selected source or type.
    // Measure it with the original filter direction, never with swapped dictionary IDs.
    G.If(G.Get(TEXT("Drilling")), [&] {
        G.Local(TEXT("BuildPalette"));
        G.Local(TEXT("BuildSnapshot"));
        G.Array(TEXT("Array_Clear"), TEXT("SourceNames"));
        G.Array(TEXT("Array_Clear"), TEXT("SourceTotals"));
        auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("SnapshotHp")), G.Get(TEXT("SnapshotShield")));
        G.If(G.Calc(TEXT("Greater_FloatFloat"), Total, TEXT("0")), [&] {
            Append(G, TEXT("SourceNames"), G.Get(TEXT("FocusName")));
            Append(G, TEXT("SourceTotals"), Total);
        });
    });
    G.Set(TEXT("ByKind"), Not(G, G.Get(TEXT("ByKind"))));
    G.Local(TEXT("BuildPalette"));
    G.If(Not(G, G.Get(TEXT("Drilling"))), [&] { G.Local(TEXT("BuildSnapshot")); });
    Rank(TEXT("false"));
    G.Set(TEXT("ByKind"), Not(G, G.Get(TEXT("ByKind"))));
    G.Local(TEXT("BuildPalette"));
    G.Local(TEXT("BuildSnapshot"));
    Rank(TEXT("true"));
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
    ScreenText(G, TEXT("DownLabel"), LocalText(G, TEXT("Total downs"), TEXT("整局倒地")));
    ScreenText(G, TEXT("DownValue"), G.Str(TEXT("Conv_IntToString"), {{TEXT("InInt"), G.Length(TEXT("DownTimes"))}}));
    ScreenText(G, TEXT("AxisLabel"), LocalText(G, TEXT("By source"), TEXT("按来源")));
    ScreenText(G, TEXT("TypeAxisLabel"), LocalText(G, TEXT("By type"), TEXT("按类型")));
    for (bool Types : {false, true})
    {
        ScreenText(G, *HubField(Types, TEXT("AmountLabel")), LocalText(G, TEXT("Damage"), TEXT("伤害量")));
        ScreenText(G, *HubField(Types, TEXT("RatioLabel")), LocalText(G, TEXT("Share"), TEXT("占比")));
        ScreenText(G, *HubField(Types, TEXT("ShowLess")), LocalText(G, TEXT("−  Show less"), TEXT("−  收起")));
    }
    auto* Count = G.Length(TEXT("HubOrder"));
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
    Set(TEXT("SettingsHelp"), TEXT("Auto hides the shortcut when Last Mission is available in Mod Hub or EMM."),
        TEXT("自动模式下，可在 Mod Hub 或 EMM 查看上局复盘时隐藏悬浮入口。"));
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
