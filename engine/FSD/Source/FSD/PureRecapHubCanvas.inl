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
    Paint(Tree, Page, 219, 72, 1, 148, HubLine);
    auto* Ring = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Ring"));
    Ring->bIsVariable = true;
    Ring->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Page, Ring, 25, 61, 170, 170);
    for (bool Right : {true, false})
    {
        auto* Clip = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), Right ? TEXT("RightLayer") : TEXT("LeftLayer"));
        Clip->bIsVariable = true;
        Clip->SetClipping(EWidgetClipping::ClipToBounds);
        Place(Ring, Clip, Right ? 85 : 0, 0, 85, 170);
    }
    const auto Fold = [&](UCanvasPanel* Parent, bool More, int X, int Y) {
        auto* Box = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), More ? TEXT("ExpandBox") : TEXT("CollapseBox"));
        Box->bIsVariable = true;
        Box->SetVisibility(ESlateVisibility::Collapsed);
        Place(Parent, Box, X, Y, 134, 26);
        Key(Box, More ? TEXT("ExpandList") : TEXT("CollapseList"), More ? TEXT("ShowAll") : TEXT("ShowLess"), 0, 0, 134, 26,
            FLinearColor(.14f, .087f, .021f), Accent, 14);
    };
    Fold(Page, false, 346, 12);
    AddLabel(Tree, Page, TEXT("Primary"), 52, 104, 116, 61, 36, Ink, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Page, TEXT("TotalLabel"), 61, 160, 98, 26, 14, Soft, TEXT(""), HAlign_Center, 70);
    AddLabel(Tree, Page, TEXT("NoHits"), 253, 121, 760, 50, 19, Soft, TEXT(""), HAlign_Center);
    auto* Frame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ListArea"));
    Frame->bIsVariable = true;
    Frame->SetBrush(FSlateColorBrush(FLinearColor::Transparent));
    Frame->SetPadding(FMargin(0));
    Frame->SetVerticalAlignment(VAlign_Center);
    Frame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Place(Page, Frame, 248, 50, 796, 196);
    auto* Stack = Tree->ConstructWidget<UVerticalBox>();
    Frame->SetContent(Stack);
    for (int i = 0; i < DetailRows; ++i)
    {
        auto* Holder = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *RowName(TEXT("Band"), i));
        Holder->bIsVariable = true;
        Holder->SetHeightOverride(28);
        Stack->AddChildToVerticalBox(Holder);
        auto* Bed = Tree->ConstructWidget<UCanvasPanel>();
        Holder->SetContent(Bed);
        auto* Row = Tree->ConstructWidget<UCanvasPanel>();
        auto* Align = Bed->AddChildToCanvas(Row);
        Align->SetAnchors(FAnchors(0, .5f));
        Align->SetAlignment(FVector2D(0, .5f));
        Align->SetPosition(FVector2D::ZeroVector);
        Align->SetSize(FVector2D(796, 26));
        auto* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), *RowName(TEXT("Badge"), i));
        Icon->bIsVariable = true;
        Place(Row, Icon, 1, 1, 24, 24);
        auto* Name = AddLabel(Tree, Row, *RowName(TEXT("Threat"), i), 42, 0, 274, 26, 17, Ink, TEXT(""), HAlign_Left, 0, false);
        Name->SetStretch(EStretch::None);
        Name->SetClipping(EWidgetClipping::ClipToBounds);
        AddLabel(Tree, Row, *RowName(TEXT("Taken"), i), 318, 0, 96, 26, 17, Ink, TEXT(""), HAlign_Right, 0, true);
        MakeBar(Tree, Row, i, 437, 9, 275, 8);
        ShareLabel(Tree, Row, TEXT("Part"), i, 717, 0, 79, 26, 17);
        Button(Tree, Bed, *RowName(TEXT("Drill"), i), 0, 0, 804, 26);
        auto* Hit = CastChecked<UCanvasPanelSlot>(Bed->GetChildAt(1)->Slot);
        Hit->SetAnchors(FAnchors(0, 0, 1, 1));
        Hit->SetOffsets(FMargin(0));
        if (i == DetailRows - 1)
            Fold(Bed, true, 186, 1);
    }
    auto* Scroll = Tree->ConstructWidget<USlider>(USlider::StaticClass(), TEXT("ListScroll"));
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
    Place(Page, Scroll, 1048, 50, 30, 196);
    Paint(Tree, Page, 0, 249, 1080, 40, HubShade);
    Stat(Page, TEXT("Icon_Health"), 23, 256, HealthColor);
    AddLabel(Tree, Page, TEXT("HealthLabel"), 59, 249, 86, 40, 16, Soft);
    AddLabel(Tree, Page, TEXT("HealthPool"), 143, 249, 98, 40, 19, HealthColor, TEXT(""), HAlign_Left, 0, true);
    Stat(Page, TEXT("Icon_Shield"), 251, 256, ShieldColor);
    AddLabel(Tree, Page, TEXT("ShieldLabel"), 282, 249, 83, 40, 16, Soft);
    AddLabel(Tree, Page, TEXT("ShieldPool"), 368, 249, 98, 40, 19, ShieldColor, TEXT(""), HAlign_Left, 0, true);
    AddLabel(Tree, Page, TEXT("Context"), 460, 249, 342, 40, 15, Soft, TEXT(""), HAlign_Right);
    Key(Page, TEXT("ModeButton"), TEXT("Mode"), 829, 251, 226, 36, FLinearColor(.13f, .085f, .023f), Accent);
}

void FHubArt::Chart(UCanvasPanel* Page) const
{
    Symbol(Page, 5, 21, 297);
    AddLabel(Tree, Page, TEXT("ChartTitle"), 60, 290, 240, 42, 18, Accent, TEXT(""), HAlign_Left, 30, true);
    int X = 329;
    for (auto* KeyName : {TEXT("Short"), TEXT("Wide"), TEXT("All")})
    {
        Paint(Tree, Page, X, 294, 107, 34, FLinearColor::White, *(FString(KeyName) + TEXT("Fill")));
        Button(Tree, Page, KeyName, X, 292, 107, 38);
        AddLabel(Tree, Page, *(FString(KeyName) + TEXT("Caption")), X, 294, 107, 34, 15, Ink, TEXT(""), HAlign_Center, 15, true);
        X += 112;
    }
    AddLabel(Tree, Page, TEXT("Density"), 688, 291, 186, 40, 15, Soft, TEXT(""), HAlign_Right);
    Key(Page, TEXT("ResetButton"), TEXT("ResetLabel"), 900, 294, 155, 34, HubShade, Accent, 15);
    // Keep the two sliders under the view receiving wheel/double-click events.
    // The graph occupies x=60..1020. All lettering is outside the scaled plot.
    auto* Slot = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("ChartDock"));
    Slot->bIsVariable = true;
    Slot->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Slot->SetRenderTransformPivot(FVector2D::ZeroVector);
    Slot->SetRenderScale(FVector2D(2.5f, 1.2f));
    Place(Page, Slot, -30, 284, 456, 168);
    for (int i = 0; i <= 4; ++i)
        AddLabel(Tree, Page, *RowName(TEXT("Tick"), i), 240 * i, 414, 120, 25, 14, Soft, TEXT(""), HAlign_Center);
    for (bool Left : {true, false})
    {
        int Start = Left ? 0 : 1041;
        Button(Tree, Page, Left ? TEXT("Older") : TEXT("Newer"), Start, 444, 39, 36);
        AddLabel(Tree, Page, NAME_None, Start, 443, 39, 36, 20, Accent, Left ? TEXT("<") : TEXT(">"), HAlign_Center, 0, true);
    }
    AddLabel(Tree, Page, TEXT("Readout"), 24, 470, 1032, 25, 15, Soft, TEXT(""), HAlign_Center);
    Paint(Tree, Page, 0, 494, 1080, 1, HubLine);
    Key(Page, TEXT("LifeButton"), TEXT("LifeButtonText"), 23, 502, 161, 37, HubShade);
    Key(Page, TEXT("AutoButton"), TEXT("AutoButtonText"), 191, 502, 130, 37, HubShade);
    Key(Page, TEXT("ChartButton"), TEXT("ChartButtonText"), 395, 502, 150, 37, HubButton, Accent);
    Key(Page, TEXT("PeakButton"), TEXT("PeakButtonText"), 552, 502, 150, 37, HubButton, Accent);
    Key(Page, TEXT("PlayButton"), TEXT("PlayButtonText"), 776, 502, 172, 37, Accent, Black, 17, 24);
    Symbol(Page, 3, 800, 505, TEXT("PlayGlyph"));
    Symbol(Page, 4, 800, 505, TEXT("PauseGlyph"));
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

void HubRow(FRecapGraph& G, int32 Index, Pin* Total)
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

// A row is a viewport slot. Only these seven controls and their click IDs change on scroll.
Pin* LastHubOffset(FRecapGraph& G)
{
    return G.Calc(TEXT("Max"), TEXT("0"), G.Calc(TEXT("Subtract_IntInt"), G.Length(TEXT("HubOrder")), FString::FromInt(DetailRows)));
}

void HubWindow(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RefreshHubRows"));
    auto* Count = G.Length(TEXT("HubOrder"));
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("SnapshotHp")), G.Get(TEXT("SnapshotShield")));
    auto* Limit = LastHubOffset(G);
    auto* Offset = G.Get(TEXT("HubOffset"));
    G.Set(TEXT("HubOffset"),
          G.Value(Math::StaticClass(), TEXT("Clamp"), {{TEXT("Value"), Offset}, {TEXT("Min"), TEXT("0")}, {TEXT("Max"), Limit}}));
    G.If(G.Calc(TEXT("Greater_IntInt"), Limit, TEXT("0")), [&] {
        auto* Ratio = G.Calc(TEXT("Divide_FloatFloat"), Offset, Limit);
        G.Call(USlider::StaticClass(), TEXT("SetValue"), {{TEXT("InValue"), G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), Ratio)}},
               ScreenItem(G, TEXT("ListScroll")));
    });
    G.Array(TEXT("Array_Clear"), TEXT("DisplayIds"));
    for (int32 i = 0; i < DetailRows; ++i)
    {
        auto* Position = G.Calc(TEXT("Add_IntInt"), Offset, FString::FromInt(i));
        G.If(G.Calc(TEXT("Less_IntInt"), Position, Count), [&] {
            auto* Index = G.At(TEXT("HubOrder"), Position);
            G.If(G.Calc(TEXT("Less_IntInt"), Index, TEXT("0")), [&] {
                G.Set(TEXT("ToneIndex"), TEXT("-1"));
                G.Set(TEXT("RowName"), LocalText(G, TEXT("Remaining"), TEXT("其余合计")));
                G.Set(TEXT("RowAmount"), G.Get(TEXT("Remaining")));
                G.Set(TEXT("RowShare"), G.Get(TEXT("RemainingShare")));
                G.Set(TEXT("RowColor"), OtherColor.ToString());
            }, [&] {
                G.Set(TEXT("ToneIndex"), PaletteIndex(G, G.At(TEXT("SourceNames"), Index)));
                G.Set(TEXT("RowName"), G.At(TEXT("PaletteLabels"), G.Get(TEXT("ToneIndex"))));
                G.Set(TEXT("RowColor"), G.At(TEXT("PaletteColors"), G.Get(TEXT("ToneIndex"))));
                G.Set(TEXT("RowAmount"), G.At(TEXT("SourceTotals"), Index));
                G.Set(TEXT("RowShare"), G.At(TEXT("Shares"), Index));
            });
            Append(G, TEXT("DisplayIds"), G.Get(TEXT("ToneIndex")));
            HubRow(G, i, Total);
        });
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

void HubRanking(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RankHubSources"));
    G.Array(TEXT("Array_Clear"), TEXT("HubOrder"));
    auto* Count = G.Length(TEXT("SourceNames"));
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("SnapshotHp")), G.Get(TEXT("SnapshotShield")));
    auto* Overflow = G.Calc(TEXT("Greater_IntInt"), Count, FString::FromInt(DetailRows));
    auto* Fold = G.Calc(TEXT("BooleanAND"), Overflow, Not(G, G.Get(TEXT("HubAll"))));
    auto* Scroll = G.Calc(TEXT("BooleanAND"), Overflow, G.Get(TEXT("HubAll")));
    const auto Toggle = [&](const TCHAR* Key, Pin* Enabled, const TCHAR* Visibility) {
        G.If(Enabled, [&] { ScreenShow(G, Key, Visibility); }, [&] { ScreenShow(G, Key, TEXT("Collapsed")); });
    };
    Toggle(TEXT("ExpandBox"), Fold, TEXT("SelfHitTestInvisible"));
    Toggle(TEXT("CollapseBox"), Scroll, TEXT("SelfHitTestInvisible"));
    Toggle(TEXT("ListScroll"), Scroll, TEXT("Visible"));
    ScreenText(G, TEXT("ShowAll"), LocalText(G, TEXT("+  Show all"), TEXT("+  展开全部")));
    ScreenText(G, TEXT("ShowLess"), LocalText(G, TEXT("−  Show less"), TEXT("−  收起")));
    G.Set(TEXT("SortTotals"), G.Get(TEXT("SourceTotals")));
    G.Set(TEXT("Remaining"), Total);
    G.Set(TEXT("RemainingShare"), TEXT("100"));
    auto* Last = G.Value(Math::StaticClass(), TEXT("SelectInt"),
                         {{TEXT("A"), FString::FromInt(DetailRows - 1)}, {TEXT("B"), G.Last(TEXT("SourceNames"))}, {TEXT("bPickA"), Fold}});
    G.Loop(TEXT("0"), Last, [&](Pin* Rank) {
        auto* Final = G.Calc(TEXT("EqualEqual_IntInt"), Rank, Last);
        G.If(G.Calc(TEXT("BooleanAND"), Fold, Final), [&] {
            Append(G, TEXT("HubOrder"), TEXT("-1"));
            G.Set(TEXT("RowColor"), OtherColor.ToString());
        }, [&] {
            NextSource(G);
            Append(G, TEXT("HubOrder"), G.Get(TEXT("DrawIndex")));
        });
        auto* End = G.Calc(TEXT("Multiply_FloatFloat"), TEXT("360"),
                           G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), G.Calc(TEXT("Divide_FloatFloat"), G.Get(TEXT("Remaining")), Total)));
        auto* Angle = PickNumber(G, Final, TEXT("360"), End);
        HubArc(G, Rank, Angle, true);
        HubArc(G, Rank, Angle, false);
    });
    G.Loop(G.Length(TEXT("HubOrder")), G.Last(TEXT("HubLeft")), [&](Pin* Extra) {
        for (auto* Pool : {TEXT("HubLeft"), TEXT("HubRight")})
            G.Call(UWidget::StaticClass(), TEXT("SetVisibility"), {{TEXT("InVisibility"), TEXT("Collapsed")}}, G.At(Pool, Extra));
    });
    G.Local(TEXT("RefreshHubRows"));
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
    auto* Height = G.Calc(TEXT("FMin"), TEXT("48"), G.Calc(TEXT("Divide_FloatFloat"), TEXT("196"), G.Calc(TEXT("FMax"), Count, TEXT("1"))));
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
