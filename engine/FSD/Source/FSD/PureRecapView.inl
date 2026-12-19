// Author the recap instrument, its live source dial and the expandable damage list.

// Keep the original limit, combining the tail when there are more sources.
constexpr int32 DetailRows = 7;
// The face and its button share the point grid in Draw-Hud.ps1.
constexpr float PanelWidth = 456.f;
// Height of the fixed area above the optional rows.
constexpr float FaceHeight = 304.f;
// The folded shell trims the header and key guide while retaining full-size text.
constexpr float BriefHeight = 274.f;
// The arc pivot is its center, on the seam between the two clips.
constexpr float Radius = 70.f;
// Light text over the dark instrument.
const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(255, 249, 233));
// Secondary labels and proportions.
const FLinearColor Soft = FLinearColor::FromSRGBColor(FColor(201, 200, 191));
// Dark text on amber paint.
const FLinearColor Black = FLinearColor::FromSRGBColor(FColor(26, 24, 22));
// Header, action and attributed amounts.
const FLinearColor Accent = FLinearColor::FromSRGBColor(FColor(255, 197, 71));
// Match the medical cross.
const FLinearColor HealthColor = FLinearColor::FromSRGBColor(FColor(255, 105, 88));
// Match the shield emblem.
const FLinearColor ShieldColor = FLinearColor::FromSRGBColor(FColor(80, 213, 255));
// The compact tail is warm gray, distinct from cool gray unattributed damage.
const FLinearColor OtherColor = FLinearColor::FromSRGBColor(FColor(169, 154, 136));

// Bake the generated pixels as ordinary unlit UI textures. No runtime materials are needed.
UTexture2D* RecapTexture(const TCHAR* Suffix, int32 Width, int32 Height)
{
    const FString Path = FString(ArtPath) + Suffix;
    const FString Name = FPackageName::GetLongPackageAssetName(Path);
    TArray<uint8> Pixels;
    check(FFileHelper::LoadFileToArray(Pixels, *(FPaths::ProjectDir() / (Name + TEXT(".bgra")))));
    // Draw-Hud emits two pixels per Slate point on both axes.
    constexpr int32 Scale = 2;
    check(Pixels.Num() == Width * Height * Scale * Scale * sizeof(FColor));
    auto* Package = CreatePackage(*Path);
    auto* Texture = NewObject<UTexture2D>(Package, *Name, RF_Public | RF_Standalone);
    Texture->Source.Init(Width * Scale, Height * Scale, 1, 1, TSF_BGRA8, Pixels.GetData());
    Texture->CompressionSettings = TC_EditorIcon;
    Texture->LODGroup = TEXTUREGROUP_UI;
    Texture->MipGenSettings = TMGS_NoMipmaps;
    Texture->NeverStream = true;
    Texture->SRGB = true;
    Texture->Filter = TF_Bilinear;
    Texture->PostEditChange();
    FAssetRegistryModule::AssetCreated(Texture);
    const auto Filename = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
    check(UPackage::SavePackage(Package, Texture, RF_Public | RF_Standalone, *Filename));
    return Texture;
}

// Name the widgets so the same row can be addressed in the renderer.
FString RowName(const TCHAR* Prefix, int32 Index)
{
    return FString::Printf(TEXT("%s%d"), Prefix, Index);
}

// Place a widget in logical units, leaving viewport scaling to the game.
void Place(UCanvasPanel* Parent, UWidget* Item, float X, float Y, float Width, float Height)
{
    auto* Slot = Parent->AddChildToCanvas(Item);
    Slot->SetPosition(FVector2D(X, Y));
    Slot->SetSize(FVector2D(Width, Height));
}

// Use one line for long names and numbers without letting them displace adjacent columns.
UScaleBox* AddLabel(UWidgetTree* Tree, UCanvasPanel* Parent, FName Name, float X, float Y, float Width,
    float Height, int32 Size, FLinearColor Color, const TCHAR* Content = TEXT(""),
    EHorizontalAlignment Align = HAlign_Left, int32 Tracking = 0, bool Bold = false)
{
    auto* Box = Tree->ConstructWidget<UScaleBox>();
    Box->SetStretch(EStretch::ScaleToFit);
    Box->SetStretchDirection(EStretchDirection::DownOnly);
    Box->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Parent, Box, X, Y, Width, Height);
    auto* Label = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Label->bIsVariable = !*Content;
    auto Font = Label->Font;
    Font.Size = Size;
    Font.TypefaceFontName = Bold ? TEXT("Bold") : TEXT("Regular");
    Font.LetterSpacing = Tracking;
    Label->SetFont(Font);
    Label->SetColorAndOpacity(FSlateColor(Color));
    Label->SetText(FText::FromString(Content));
    auto* Slot = CastChecked<UScaleBoxSlot>(Box->AddChild(Label));
    Slot->SetHorizontalAlignment(Align);
    Slot->SetVerticalAlignment(VAlign_Center);
    return Box;
}

// Paint a passive rectangle, optionally addressable for animation.
UBorder* Paint(UWidgetTree* Tree, UCanvasPanel* Parent, float X, float Y, float W, float H,
    FLinearColor Color, FName Key = NAME_None)
{
    auto* Block = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), Key);
    Block->bIsVariable = !Key.IsNone();
    Block->SetBrush(FSlateColorBrush(Color));
    Block->SetVisibility(ESlateVisibility::HitTestInvisible);
    Block->SetRenderTransformPivot(FVector2D::ZeroVector);
    Place(Parent, Block, X, Y, W, H);
    return Block;
}

// Keep hover targets independent from text scaling and out of keyboard navigation.
void Button(UWidgetTree* Tree, UCanvasPanel* Parent, FName Key, float X, float Y, float W, float H)
{
    auto* Target = Tree->ConstructWidget<UButton>(UButton::StaticClass(), Key);
    Target->bIsVariable = true;
    Target->IsFocusable = false;
    Target->SetStyle(FButtonStyle()
        .SetNormal(FSlateColorBrush(FLinearColor::Transparent))
        .SetHovered(FSlateColorBrush(FLinearColor(1.f, .62f, .13f, .14f)))
        .SetPressed(FSlateColorBrush(FLinearColor(1.f, .62f, .13f, .26f))));
    Place(Parent, Target, X, Y, W, H);
}

// Sweep cumulative layers clockwise. The largest source starts at twelve.
void MakeDial(UWidgetTree* Tree, UCanvasPanel* Face)
{
    auto* Dial = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("SourceRing"));
    Dial->bIsVariable = true;
    Dial->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Face, Dial, 24, 62, Radius * 2, Radius * 2);
    auto* Texture = RecapTexture(TEXT("Arc"), Radius * 2, Radius * 2);
    for (bool Right : {true, false})
    {
        auto* Clip = Tree->ConstructWidget<UCanvasPanel>();
        Clip->SetClipping(EWidgetClipping::ClipToBounds);
        Place(Dial, Clip, Right ? Radius : 0, 0, Radius, Radius * 2);
        for (int32 Index = 3; Index >= 0; --Index)
        {
            auto* Side = Right ? TEXT("ArcRight") : TEXT("ArcLeft");
            auto* Arc = Tree->ConstructWidget<UImage>(UImage::StaticClass(), *RowName(Side, Index));
            Arc->bIsVariable = true;
            Arc->SetBrushFromTexture(Texture);
            Arc->SetColorAndOpacity(OtherColor);
            Arc->SetRenderTransformAngle(Right ? 180.f : 0.f);
            Place(Clip, Arc, Right ? -Radius : 0, 0, Radius * 2, Radius * 2);
        }
    }
    // One dark radial sliver per visible boundary, rotated around the dial center.
    auto* Cuts = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("BriefCuts"));
    Cuts->bIsVariable = true;
    Place(Dial, Cuts, 0, 0, Radius * 2, Radius * 2);
    for (int32 Index = 0; Index < 4; ++Index)
    {
        auto* Cut = Paint(Tree, Cuts, Radius, 1, 2.2f, 16, FLinearColor(.006f, .007f, .009f), *RowName(TEXT("Cut"), Index));
        Cut->SetRenderTransformPivot(FVector2D(0, (Radius - 1) / 16));
    }
}

// Assign integer points once. Tied fractional remainders use frozen palette order.
void Apportion(UBlueprint* BP, bool Card = false)
{
    // Card amounts already follow the frozen source order, with player identities combined.
    auto G = RecapFunction(BP, Card ? TEXT("ApportionCard") : TEXT("Apportion"));
    const auto* Points = Card ? TEXT("CardShares") : TEXT("Shares");
    const auto* Rows = Card ? TEXT("CardKeys") : TEXT("SourceNames");
    const auto* Totals = Card ? TEXT("CardAmounts") : TEXT("SourceTotals");
    G.Array(TEXT("Array_Clear"), Points);
    G.Array(TEXT("Array_Clear"), TEXT("Remainders"));
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(Card ? TEXT("TotalHp") : TEXT("SnapshotHp")), G.Get(Card ? TEXT("TotalShield") : TEXT("SnapshotShield")));
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Total, TEXT("0")), [&] { G.Return(); });
    G.Loop(TEXT("0"), G.Last(Card ? Rows : TEXT("PaletteNames")), [&](Pin*) { Append(G, TEXT("Remainders"), TEXT("-1")); });
    G.Set(TEXT("PercentLeft"), TEXT("100"));
    G.Loop(TEXT("0"), G.Last(Rows), [&](Pin* Index) {
        auto* Ratio = G.Calc(TEXT("Divide_FloatFloat"), G.At(Totals, Index), Total);
        auto* Exact = G.Calc(TEXT("Multiply_FloatFloat"), Ratio, TEXT("100"));
        auto* Whole = G.Calc(TEXT("FFloor"), Exact);
        Append(G, Points, Whole);
        auto* Tone = Card ? Index : PaletteIndex(G, G.At(Rows, Index));
        G.Put(TEXT("Remainders"), Tone, G.Calc(TEXT("Subtract_FloatFloat"), Exact, Whole));
        G.Set(TEXT("PercentLeft"), G.Calc(TEXT("Subtract_IntInt"), G.Get(TEXT("PercentLeft")), Whole));
    });
    G.Loop(TEXT("1"), G.Get(TEXT("PercentLeft")), [&](Pin*) {
        auto* Max = G.Call(Math::StaticClass(), TEXT("MaxOfFloatArray"), {{TEXT("FloatArray"), G.Get(TEXT("Remainders"))}});
        auto* Tone = Port(Max, TEXT("IndexOfMaxValue"));
        if (Card) G.Set(TEXT("BonusIndex"), Tone);
        else
        {
            auto* Key = G.At(TEXT("PaletteNames"), Tone);
            G.Set(TEXT("BonusIndex"), Port(G.Array(TEXT("Array_Find"), Rows, {{TEXT("ItemToFind"), Key}}), TEXT("ReturnValue")));
        }
        auto* Index = G.Get(TEXT("BonusIndex"));
        G.Put(Points, Index, G.Calc(TEXT("Add_IntInt"), G.At(Points, Index), TEXT("1")));
        G.Put(TEXT("Remainders"), Tone, TEXT("-1"));
    });
}

// Color the whole text subtree with the same linear value as the chart segments.
void ShareLabel(UWidgetTree* Tree, UCanvasPanel* Parent, const TCHAR* Field, int32 Index,
    float X, float Y, float Width, float Height, int32 Size)
{
    auto* Box = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), *(RowName(Field, Index) + TEXT("Tint")));
    Box->bIsVariable = true;
    Box->SetBrush(FSlateColorBrush(FLinearColor::Transparent));
    Box->SetPadding(FMargin(0));
    Place(Parent, Box, X, Y, Width, Height);
    auto* Area = Tree->ConstructWidget<UCanvasPanel>();
    Box->SetContent(Area);
    AddLabel(Tree, Area, *RowName(Field, Index), 0, 0, Width, Height, Size, FLinearColor::White, TEXT(""), HAlign_Right, 0, true);
}

// Make each proportional bar a flat, unstyled track with a runtime tint.
void MakeBar(UWidgetTree* Tree, UCanvasPanel* Parent, int32 Index, float X, float Y, float Width, float Height)
{
    auto* Bar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), *RowName(TEXT("SourceBar"), Index));
    Bar->bIsVariable = true;
    Bar->BorderPadding = FVector2D::ZeroVector;
    Bar->WidgetStyle.SetFillImage(FSlateColorBrush(FLinearColor::White));
    Bar->WidgetStyle.SetBackgroundImage(FSlateColorBrush(FLinearColor(.068f, .064f, .055f)));
    Place(Parent, Bar, X, Y, Width, Height);
}

// The folded and expanded artwork share one hit target but no mutable geometry.
void MakeLegendLine(UWidgetTree* Tree, UCanvasPanel* Parent, int32 Index, bool Detail, float Width)
{
    const bool Below = Detail && Index >= 3 && Index < DetailRows;
    const auto Key = [&](const TCHAR* Short, const TCHAR* Full) { return RowName(Detail ? Full : Short, Index); };
    auto* Row = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), *Key(TEXT("CompactLine"), TEXT("DetailLine")));
    Row->bIsVariable = true;
    Place(Parent, Row, Below ? 20 : 0, Below ? 4 : 0, Width, 40);
    Paint(Tree, Row, 0, Detail ? 3 : 7, 3, Detail ? 34 : 26, FLinearColor::White,
        *Key(TEXT("Stripe"), TEXT("DetailStripe")));
    auto* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), *Key(TEXT("Glyph"), TEXT("DetailGlyph")));
    Icon->bIsVariable = true;
    Icon->SetVisibility(ESlateVisibility::Collapsed);
    auto* Names = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), *Key(TEXT("NameArea"), TEXT("DetailNames")));
    Names->bIsVariable = !Detail;
    if (!Detail)
    {
        Place(Row, Icon, 11, 7, 26, 26);
        // The fixed 15 pt heading matches the detail legend and leaves room for common English names.
        Place(Row, Names, 44, 1, 159, 38);
        auto* Title = AddLabel(Tree, Names, *RowName(TEXT("Threat"), Index), 0, 0, 159, 38, 15, Ink, TEXT(""), HAlign_Left, 0, true);
        Title->SetStretch(EStretch::None);
        Title->SetClipping(EWidgetClipping::ClipToBounds);
        ShareLabel(Tree, Row, TEXT("Share"), Index, 191, 0, 58, 40, 16);
        return;
    }

    // Let the heading and number reclaim the icon's space together when it collapses.
    const float ShareWidth = 49;
    const float TrackLeft = 89;
    auto* Heading = Tree->ConstructWidget<UHorizontalBox>();
    Place(Row, Heading, 10, 0, Width - 10 - ShareWidth - 4, 40);
    // Optical center sits a point above the text box center at the game's native DPI.
    Icon->SetBrushSize(FVector2D(20, 20));
    auto* IconSlot = Heading->AddChildToHorizontalBox(Icon);
    IconSlot->SetVerticalAlignment(VAlign_Top);
    IconSlot->SetPadding(FMargin(0, 0, 7, 0));
    auto* TextSlot = Heading->AddChildToHorizontalBox(Names);
    TextSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Title = AddLabel(Tree, Names, *RowName(TEXT("SourceLabel"), Index), 0, 0, 0, 22, 15, Ink, TEXT(""), HAlign_Left, 0, true);
    Title->SetStretch(EStretch::None);
    Title->SetClipping(EWidgetClipping::ClipToBounds);
    CastChecked<UCanvasPanelSlot>(Title->Slot)->SetAnchors(FAnchors(0, 0, 1, 0));
    ShareLabel(Tree, Row, TEXT("SourceShare"), Index, Width - ShareWidth, 0, ShareWidth, 22, 15);
    AddLabel(Tree, Names, *RowName(TEXT("SourceValue"), Index), 0, 21, 48, 18, 12, Soft);
    MakeBar(Tree, Row, Index, TrackLeft, 28, Width - TrackLeft, 4);
}

// Center the compact legend as a group regardless of how many sources are visible.
void MakeLegend(UWidgetTree* Tree, UCanvasPanel* Face)
{
    auto* Frame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("RankLegend"));
    Frame->bIsVariable = true;
    Frame->SetBrush(FSlateColorBrush(FLinearColor::Transparent));
    Frame->SetPadding(FMargin(0));
    Frame->SetVerticalAlignment(VAlign_Center);
    Frame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Place(Face, Frame, 188, 50, 249, 164);
    auto* List = Tree->ConstructWidget<UVerticalBox>();
    Frame->SetContent(List);
    for (int32 Index = 0; Index < 4; ++Index)
    {
        auto* Line = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *RowName(TEXT("Legend"), Index));
        Line->bIsVariable = true;
        Line->SetHeightOverride(40);
        List->AddChildToVerticalBox(Line);
        auto* Canvas = Tree->ConstructWidget<UCanvasPanel>();
        Line->SetContent(Canvas);
        MakeLegendLine(Tree, Canvas, Index, false, 249);
        // The summary of the remaining sources has its own slot above rank four.
        MakeLegendLine(Tree, Canvas, Index == 3 ? DetailRows : Index, true, 249);
        if (Index < 3) Button(Tree, Canvas, *RowName(TEXT("Drill"), Index), 0, 0, 249, 40);
    }
    AddLabel(Tree, Face, TEXT("NoHits"), 197, 111, 230, 42, 16, Soft);
}

// The narrow archive stacks the two leaders next to the same ring used by the live HUD.
void MakeSummarySlots(UWidgetTree* Tree, UCanvasPanel* Face)
{
    const auto Slot = [&](const TCHAR* Name) {
        auto* Box = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), Name);
        Box->bIsVariable = true;
        Box->SetVisibility(ESlateVisibility::Collapsed);
        Place(Face, Box, 188, 50, 249, 164);
        return Box;
    };
    auto* Tops = Slot(TEXT("RigLeaders"));
    auto* Pools = Slot(TEXT("BriefPools"));
    auto* Medal = StockTexture(TEXT("/Game/UI/Art/Icons/Icons_Specials/Icons_Special_MedalOfHonor"));
    Paint(Tree, Tops, 0, 81, 249, 1, FLinearColor(.082f, .072f, .052f));
    for (int i = 0; i < 2; ++i)
    {
        const int Y = i * 82;
        auto* Award = Tree->ConstructWidget<UImage>();
        Award->SetBrushFromTexture(Medal);
        Award->SetColorAndOpacity(Accent);
        Place(Tops, Award, 1, Y + 5, 21, 21);
        AddLabel(Tree, Tops, *RowName(TEXT("TopAxis"), i), 27, Y + 1, 126, 28, 13, Accent, TEXT(""), HAlign_Left, 0, true);
        auto* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), *RowName(TEXT("TopIcon"), i));
        Icon->bIsVariable = true;
        Place(Tops, Icon, 0, Y + 36, 32, 32);
        AddLabel(Tree, Tops, *RowName(TEXT("TopName"), i), 40, Y + 30, 143, 42, 15, Ink, TEXT(""), HAlign_Left, 0, true);
        AddLabel(Tree, Tops, *RowName(TEXT("TopAmount"), i), 153, Y + 1, 94, 28, 14, Soft, TEXT(""), HAlign_Right, 0, true);
        ShareLabel(Tree, Tops, TEXT("TopShare"), i, 185, Y + 30, 62, 42, 17);
        Button(Tree, Tops, *RowName(TEXT("FocusLeader"), i), 0, Y, 249, 81);

        const auto Tint = i ? ShieldColor : HealthColor;
        const int Top = 28 + i * 54;
        auto* Stat = Tree->ConstructWidget<UImage>();
        Stat->SetBrushFromTexture(StatTexture(i ? TEXT("Icon_Shield") : TEXT("Icon_Health")));
        Stat->SetColorAndOpacity(Tint);
        Place(Pools, Stat, 6, Top + 9, 30, 30);
        AddLabel(Tree, Pools, *RowName(TEXT("BriefStat"), i), 46, Top, 86, 48, 15, Soft);
        AddLabel(Tree, Pools, *RowName(TEXT("BriefLoss"), i), 134, Top, 106, 48, 22, Tint, TEXT(""), HAlign_Right, 0, true);
    }
}

// Implement the folded shell after the common visibility helpers.
void MakeBrief(UWidgetTree* Tree, UCanvasPanel* Face);

// Retain the stock HUD's right margin while reserving the lower strip for actions.
void MakeFace(UWidgetTree* Tree, UCanvasPanel* Parent)
{
    const auto Layer = [&](const TCHAR* Key, float Height) {
        auto* Panel = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), Key);
        Panel->bIsVariable = true;
        Panel->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
        Place(Parent, Panel, 0, 0, PanelWidth, Height);
        return Panel;
    };
    MakeBrief(Tree, Layer(TEXT("BriefFace"), BriefHeight));
    auto* Face = Layer(TEXT("FullFace"), FaceHeight);
    auto* Instrument = Layer(TEXT("Instrument"), FaceHeight);
    auto* Back = Tree->ConstructWidget<UImage>();
    Back->SetBrushFromTexture(RecapTexture(TEXT("Face"), PanelWidth, FaceHeight));
    Back->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Face, Back, 0, 0, PanelWidth, FaceHeight);
    MakeDial(Tree, Instrument);
    MakeLegend(Tree, Instrument);
    MakeSummarySlots(Tree, Instrument);
    AddLabel(Tree, Face, TEXT("Title"), 59, 0, 166, 44, 17, Black, TEXT(""), HAlign_Left, 35, true);
    Button(Tree, Face, TEXT("WindowButton"), 280, 0, 176, 44);
    AddLabel(Tree, Face, TEXT("WindowLabel"), 315, 0, 108, 44, 16, Ink, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Instrument, TEXT("Primary"), 44, 94, 100, 53, 32, Ink, TEXT(""), HAlign_Center, 0, true);
    // Leave room for the curved edge above wide totals such as 163.3.
    AddLabel(Tree, Instrument, TEXT("BriefAmount"), 51, 94, 86, 53, 32, Ink, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Instrument, TEXT("TotalLabel"), 51, 144, 86, 23, 12, Soft, TEXT(""), HAlign_Center, 95);
    AddLabel(Tree, Face, TEXT("LastHitLabel"), 50, 219, 121, 38, 13, Accent, TEXT(""), HAlign_Left, 65, true);
    auto* Fatal = AddLabel(Tree, Face, TEXT("LastHit"), 176, 219, 260, 38, 16, Ink, TEXT(""), HAlign_Right, 0, true);
    Fatal->SetStretch(EStretch::None);
    Fatal->SetClipping(EWidgetClipping::ClipToBounds);
    Button(Tree, Face, TEXT("DetailButton"), 0, 258, PanelWidth, 46);
    AddLabel(Tree, Face, TEXT("Keycap"), 19, 269, 37, 24, 14, Black, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Face, TEXT("DetailButtonText"), 68, 260, 160, 42, 15, Accent, TEXT(""), HAlign_Left, 55, true);
    AddLabel(Tree, Face, TEXT("DetailHint"), 289, 260, 115, 42, 13, Soft, TEXT(""), HAlign_Right, 15);
    // Only browsing has a separate close command. The center opens the same timeline as the clock.
    auto* Toggle = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("BrowseToggle"));
    Toggle->bIsVariable = true;
    Toggle->SetVisibility(ESlateVisibility::Collapsed);
    Place(Face, Toggle, 143, 261, 144, 40);
    Paint(Tree, Toggle, 0, 3, 144, 34, FLinearColor(.13f, .085f, .023f));
    AddLabel(Tree, Toggle, TEXT("BrowseCaption"), 4, 0, 136, 40, 14, Accent, TEXT(""), HAlign_Center, 0, true);
    Button(Tree, Toggle, TEXT("BrowseDetails"), 0, 0, 144, 40);
}

// Give each foldout its own background and hit-testable children.
UCanvasPanel* Foldout(UWidgetTree* Tree, UVerticalBox* Parent, FName Key, float Height)
{
    auto* Panel = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), Key);
    Panel->bIsVariable = !Key.IsNone();
    Panel->SetHeightOverride(Height);
    Panel->SetVisibility(Key.IsNone() ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
    Parent->AddChildToVerticalBox(Panel);
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>();
    Panel->SetContent(Canvas);
    Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Paint(Tree, Canvas, 0, 0, PanelWidth, Height, FLinearColor(.009f, .010f, .011f, .97f));
    return Canvas;
}

// Supply the waveform between the fixed controls and the optional rows.
void MakeTimeline(UWidgetTree* Tree, UVerticalBox* Body);

// Keep all extra controls in the optional foldout.
void MakeReview(UWidgetTree* Tree, UVerticalBox* Details);

// Align names, damage and percentage independently, with a thin proportional bar below.
void MakeRows(UWidgetTree* Tree, UVerticalBox* Body)
{
    auto* Details = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("DetailBody"));
    Details->bIsVariable = true;
    Details->SetVisibility(ESlateVisibility::Collapsed);
    Body->AddChildToVerticalBox(Details);
    auto* Dock = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PoolDock"));
    Dock->bIsVariable = true;
    Details->AddChildToVerticalBox(Dock);
    auto* Holder = Tree->ConstructWidget<UVerticalBox>();
    Dock->SetContent(Holder);
    auto* Header = Foldout(Tree, Holder, TEXT("Pools"), 52);
    Holder->GetChildAt(0)->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    AddLabel(Tree, Header, TEXT("HealthLabel"), 20, 2, 60, 46, 14, Soft, TEXT(""));
    AddLabel(Tree, Header, TEXT("HealthPool"), 85, 2, 55, 46, 16, HealthColor, TEXT(""), HAlign_Left, 0, true);
    AddLabel(Tree, Header, TEXT("ShieldLabel"), 147, 2, 59, 46, 14, Soft, TEXT(""));
    AddLabel(Tree, Header, TEXT("ShieldPool"), 210, 2, 59, 46, 16, ShieldColor, TEXT(""), HAlign_Left, 0, true);
    Paint(Tree, Header, 280, 8, 156, 34, FLinearColor(.09f, .065f, .025f));
    Button(Tree, Header, TEXT("ModeButton"), 280, 8, 156, 34);
    AddLabel(Tree, Header, TEXT("Mode"), 284, 8, 148, 34, 13, Accent, TEXT(""), HAlign_Center, 25, true);
    auto* Tray = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ReviewTray"));
    Tray->bIsVariable = true;
    Details->AddChildToVerticalBox(Tray);
    MakeReview(Tree, Tray);
    for (int32 Index = 3; Index < DetailRows; ++Index)
    {
        auto* Canvas = Foldout(Tree, Tray, *RowName(TEXT("SourceRow"), Index), 48);
        MakeLegendLine(Tree, Canvas, Index, true, 416);
        Button(Tree, Canvas, *RowName(TEXT("Drill"), Index), 18, 0, 420, 46);
    }
}

// Offer a single small hotkey tab while the rig review is closed.
void MakeArchiveTab(UWidgetTree* Tree, UCanvasPanel* Canvas)
{
    auto* Tab = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ArchiveTab"));
    Tab->bIsVariable = true;
    Tab->SetVisibility(ESlateVisibility::Collapsed);
    auto* Slot = Canvas->AddChildToCanvas(Tab);
    Slot->SetAnchors(FAnchors(1.f, .19f));
    Slot->SetAlignment(FVector2D(1.f, 0.f));
    Slot->SetPosition(FVector2D(-32.f, 0.f));
    Slot->SetSize(FVector2D(185, 40));
    Paint(Tree, Tab, 0, 0, 185, 40, FLinearColor(.009f, .010f, .012f, .91f));
    Paint(Tree, Tab, 0, 0, 4, 40, Accent);
    Paint(Tree, Tab, 13, 8, 35, 24, Accent);
    AddLabel(Tree, Tab, TEXT("ArchiveKey"), 13, 8, 35, 24, 13, Black, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Tab, TEXT("ArchiveLabel"), 56, 0, 119, 40, 14, Ink, TEXT(""), HAlign_Center, 45, true);
    Button(Tree, Tab, TEXT("ArchiveButton"), 0, 0, 185, 40);
}

// An empty dock costs no Hub page creation during a mission.
const TCHAR* const ScreenPath = TEXT("/Game/DownedRecapPak/WBP_HubCanvas");
UClass* ScreenClass = nullptr;
Pin* ScreenItem(FRecapGraph& G, const TCHAR* Key)
{
    return G.Get(Key, G.Get(TEXT("HubScreen")), ScreenClass);
}

void MakeEmbeddedLayout(UWidgetTree* Tree, UCanvasPanel* Canvas)
{
    auto* Mount = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("Spread"));
    Mount->bIsVariable = true;
    Mount->SetVisibility(ESlateVisibility::Collapsed);
    auto* Anchor = Canvas->AddChildToCanvas(Mount);
    Anchor->SetAnchors(FAnchors(0,0,1,1));
    Anchor->SetOffsets(FMargin(8));
}

// Keep the recap clear of the native call-for-help and spectate controls.
void MakeTree(UWidgetBlueprint* BP)
{
    auto* Tree = BP->WidgetTree;
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas"));
    Tree->RootWidget = Canvas;
    Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    MakeArchiveTab(Tree, Canvas);
    MakeEmbeddedLayout(Tree, Canvas);
    auto* Panel = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RecapPanel"));
    Panel->bIsVariable = true;
    Panel->SetRenderTransformPivot(FVector2D(1.f, 0.f));
    Panel->SetWidthOverride(PanelWidth);
    Panel->SetVisibility(ESlateVisibility::Collapsed);
    auto* Slot = Canvas->AddChildToCanvas(Panel);
    Slot->SetAnchors(FAnchors(1.f, .19f));
    Slot->SetAlignment(FVector2D(1.f, 0.f));
    Slot->SetPosition(FVector2D(-32.f, 0.f));
    Slot->SetAutoSize(true);
    auto* Body = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PanelBody"));
    Body->bIsVariable = true;
    Body->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Panel->SetContent(Body);
    auto* Fixed = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("FaceBox"));
    Fixed->bIsVariable = true;
    Fixed->SetHeightOverride(FaceHeight);
    Fixed->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Body->AddChildToVerticalBox(Fixed);
    auto* Face = Tree->ConstructWidget<UCanvasPanel>();
    Face->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Fixed->SetContent(Face);
    MakeFace(Tree, Face);
    MakeTimeline(Tree, Body);
    MakeRows(Tree, Body);
    auto* Trim = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("BottomTrim"));
    Trim->bIsVariable = true;
    Trim->SetBrushFromTexture(RecapTexture(TEXT("Trim"), PanelWidth, 10));
    Trim->SetBrushSize(FVector2D(PanelWidth, 10));
    Trim->SetVisibility(ESlateVisibility::HitTestInvisible);
    Body->AddChildToVerticalBox(Trim);
}

// Format effective damage to one decimal and percentages to whole units.
Pin* Number(FRecapGraph& G, Pin* Value, const TCHAR* Digits = TEXT("1"))
{
    auto* Out = G.Value(Text::StaticClass(), TEXT("Conv_FloatToText"),
        {{TEXT("Value"), Value}, {TEXT("RoundingMode"), TEXT("HalfFromZero")},
         {TEXT("bUseGrouping"), TEXT("false")}, {TEXT("MaximumFractionalDigits"), Digits}});
    return G.Value(Text::StaticClass(), TEXT("Conv_TextToString"), {{TEXT("InText"), Out}});
}

// Update a text block by its generated member name.
void Label(FRecapGraph& G, const TCHAR* Field, FRecapArg Value)
{
    auto* Out = G.Value(Text::StaticClass(), TEXT("Conv_StringToText"), {{TEXT("InString"), Value}});
    G.Call(UTextBlock::StaticClass(), TEXT("SetText"), {{TEXT("InText"), Out}}, G.Get(Field));
    // Hover and playback update outside the normal snapshot render.
    if (!FCString::Strcmp(Field, TEXT("Readout")) || !FCString::Strcmp(Field, TEXT("PlayButtonText")) ||
        !FCString::Strcmp(Field, TEXT("RateButtonText")))
        G.If(G.Get(TEXT("HubReview")), [&] {
            G.Call(UTextBlock::StaticClass(), TEXT("SetText"), {{TEXT("InText"), Out}}, ScreenItem(G, Field));
        });
}

// Show an interaction surface or a passive subtree, or remove it from the layout.
void Visible(FRecapGraph& G, const TCHAR* Field, bool Show, bool Interactive = false)
{
    const auto* Visibility = Show ? (Interactive ? TEXT("SelfHitTestInvisible") : TEXT("HitTestInvisible")) : TEXT("Collapsed");
    G.Call(UWidget::StaticClass(), TEXT("SetVisibility"),
        {{TEXT("InVisibility"), Visibility}}, G.Get(Field));
}

#include "PureRecapBrief.inl"

// Update a colored percentage without converting the underlying damage to an integer.
void SetShare(FRecapGraph& G, const TCHAR* Field, int32 Index, Pin* Points, Pin* Color)
{
    const FString Key = RowName(Field, Index);
    auto* Value = G.Str(TEXT("Conv_IntToString"), {{TEXT("InInt"), Points}});
    Label(G, *Key, Join(G, Value, TEXT("%")));
    G.Call(UBorder::StaticClass(), TEXT("SetContentColorAndOpacity"),
        {{TEXT("InContentColorAndOpacity"), Color}}, G.Get(*(Key + TEXT("Tint"))));
}

// Keep the same amount, share and bar whether a row is above or below the fold.
void SetMeasure(FRecapGraph& G, int32 Index, Pin* Amount, Pin* Color, Pin* Total)
{
    Label(G, *RowName(TEXT("SourceValue"), Index), Number(G, Amount));
    auto* Bar = G.Get(*RowName(TEXT("SourceBar"), Index));
    G.Call(UProgressBar::StaticClass(), TEXT("SetPercent"),
        {{TEXT("InPercent"), G.Calc(TEXT("Divide_FloatFloat"), Amount, Total)}}, Bar);
    G.Call(UProgressBar::StaticClass(), TEXT("SetFillColorAndOpacity"), {{TEXT("InColor"), Color}}, Bar);
}

// Fill only the active presentation. The input surface is a sibling above both.
void SetLegendLine(FRecapGraph& G, int32 Index, Pin* Total, bool Detail)
{
    const auto Key = [&](const TCHAR* Short, const TCHAR* Full) { return RowName(Detail ? Full : Short, Index); };
    auto* Color = G.Get(TEXT("RowColor"));
    auto* Name = G.Get(TEXT("RowName"));
    const auto Field = Key(TEXT("Threat"), TEXT("SourceLabel"));
    // Reserve the icon and a small gap before the share, including on the wider lower rows.
    const bool Below = Detail && Index >= 3 && Index < DetailRows;
    // Reserve the extra digit for a three-digit percentage on a lone compact row.
    FRecapArg Width = Below ? TEXT("323") : TEXT("156");
    if (!Detail)
    {
        auto* Full = G.Calc(TEXT("EqualEqual_IntInt"), G.Get(TEXT("RowShare")), TEXT("100"));
        Width = G.Value(Math::StaticClass(), TEXT("SelectInt"), {{TEXT("A"), TEXT("146")}, {TEXT("B"), TEXT("156")}, {TEXT("bPickA"), Full}});
    }
    Label(G, *Field, FittedName(G, *Field, Name, Width));
    SetShare(G, Detail ? TEXT("SourceShare") : TEXT("Share"), Index, G.Get(TEXT("RowShare")), Color);
    G.Call(UBorder::StaticClass(), TEXT("SetBrushColor"), {{TEXT("InBrushColor"), Color}}, G.Get(*Key(TEXT("Stripe"), TEXT("DetailStripe"))));
    const auto Icon = Key(TEXT("Glyph"), TEXT("DetailGlyph"));
    // Aggregated rows have no texture or source index. PaintIcon gives them a distinct ellipsis.
    auto* Tone = G.Get(TEXT("ToneIndex"));
    const auto Draw = [&](bool Aggregate) {
        auto* Call = G.Local(TEXT("PaintIcon"), {{TEXT("TargetIcon"), G.Get(*Icon)}, {TEXT("Tone"), Color},
            {TEXT("SlotId"), Tone}, {TEXT("Side"), Detail ? TEXT("20") : TEXT("26")},
            {TEXT("ShowSource"), Not(G, G.Get(TEXT("ByKind")))}});
        if (!Aggregate) Link(Port(Call, TEXT("Emblem")), G.At(TEXT("PaletteIcons"), Tone));
    };
    G.If(G.Calc(TEXT("GreaterEqual_IntInt"), Tone, TEXT("0")), [&] { Draw(false); }, [&] { Draw(true); });
    Visible(G, *Icon, true);
    if (Detail) SetMeasure(G, Index, G.Get(TEXT("RowAmount")), Color, Total);
}

// The chart and the two legend layouts use the exact same dictionary entry.
void SetLegend(FRecapGraph& G, int32 Index, Pin* Total)
{
    const bool Other = Index == 3;
    const int32 Field = Other ? DetailRows : Index;
    const auto Compact = RowName(TEXT("CompactLine"), Index);
    const auto Expanded = RowName(TEXT("DetailLine"), Field);
    Visible(G, *RowName(TEXT("Legend"), Index), true, true);
    G.If(G.Get(TEXT("Expanded")), [&] {
        Visible(G, *Compact, false);
        Visible(G, *Expanded, true);
        SetLegendLine(G, Field, Total, true);
    }, [&] {
        Visible(G, *Expanded, false);
        Visible(G, *Compact, true);
        SetLegendLine(G, Index, Total, false);
        BriefDivider(G, Index, Total);
    });
    for (auto* Side : {TEXT("ArcRight"), TEXT("ArcLeft")})
        G.Call(UImage::StaticClass(), TEXT("SetColorAndOpacity"), {{TEXT("InColorAndOpacity"), G.Get(TEXT("RowColor"))}}, G.Get(*RowName(Side, Index)));
    if (!Other)
    {
        auto* Ratio = G.Calc(TEXT("Divide_FloatFloat"), G.Get(TEXT("Remaining")), Total);
        auto* Angle = G.Calc(TEXT("Multiply_FloatFloat"), TEXT("360"), G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), Ratio));
        G.Call(UWidget::StaticClass(), TEXT("SetRenderTransformAngle"),
            {{TEXT("Angle"), G.Calc(TEXT("FMin"), Angle, TEXT("180"))}}, G.Get(*RowName(TEXT("ArcRight"), Index)));
        G.Call(UWidget::StaticClass(), TEXT("SetRenderTransformAngle"),
            {{TEXT("Angle"), G.Calc(TEXT("FMax"), Angle, TEXT("180"))}}, G.Get(*RowName(TEXT("ArcLeft"), Index)));
    }
}

void ScreenShow(FRecapGraph& G, const TCHAR* Name, const TCHAR* Visibility);
// The two lists use separate controls and offsets. Their row widget indices never overlap.
FString HubField(bool Types, const TCHAR* Field)
{
    return Types ? FString(TEXT("Type")) + Field : FString(Field);
}

Pin* LastHubOffset(FRecapGraph& G, bool Types);
// Use the same amount order, tie handling and pre-apportioned shares on both surfaces.
void NextSource(FRecapGraph& G)
{
    auto* Max = G.Call(Math::StaticClass(), TEXT("MaxOfFloatArray"), {{TEXT("FloatArray"), G.Get(TEXT("SortTotals"))}});
    G.Set(TEXT("DrawIndex"), Port(Max, TEXT("IndexOfMaxValue")));
    auto* Key = G.Get(TEXT("DrawIndex"));
    G.Set(TEXT("RowName"), G.At(TEXT("SourceNames"), Key));
    G.Set(TEXT("ToneIndex"), PaletteIndex(G, G.Get(TEXT("RowName"))));
    G.Set(TEXT("RowName"), G.At(TEXT("PaletteLabels"), G.Get(TEXT("ToneIndex"))));
    G.Set(TEXT("RowColor"), G.At(TEXT("PaletteColors"), G.Get(TEXT("ToneIndex"))));
    G.Set(TEXT("RowShare"), G.At(TEXT("Shares"), Key));
    G.Set(TEXT("RowAmount"), G.At(TEXT("SortTotals"), Key));
    G.Put(TEXT("SortTotals"), Key, TEXT("-1"));
    G.Set(TEXT("Remaining"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("Remaining")), G.Get(TEXT("RowAmount"))));
    G.Set(TEXT("RemainingShare"), G.Calc(TEXT("Subtract_IntInt"), G.Get(TEXT("RemainingShare")), G.Get(TEXT("RowShare"))));
}
void HubSummary(FRecapGraph& G);
void PaintLeaders(FRecapGraph& G, bool Hub);

// Partition the tail once for Other, then continue with the individually colored detail rows.
void SetSourceRow(FRecapGraph& G, int32 Index, Pin* Total)
{
    const FString Row = RowName(TEXT("SourceRow"), Index);
    auto* HasRows = G.Calc(TEXT("Less_IntInt"), FString::FromInt(Index), G.Length(TEXT("SourceNames")));
    G.If(HasRows, [&] {
        const auto Combine = [&](FRecapArg Caption) {
            G.Set(TEXT("ToneIndex"), TEXT("-1"));
            G.Set(TEXT("RowName"), Caption);
            G.Set(TEXT("RowAmount"), G.Get(TEXT("Remaining")));
            G.Set(TEXT("RowShare"), G.Get(TEXT("RemainingShare")));
            G.Set(TEXT("RowColor"), OtherColor.ToString());
        };
        if (Index == 3)
        {
            Combine(LocalText(G, TEXT("Other"), TEXT("其他")));
            SetLegend(G, Index, Total);
        }
        const auto Largest = [&] { NextSource(G); };
        if (Index == DetailRows - 1)
        {
            auto* More = G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("SourceNames")), FString::FromInt(DetailRows));
            G.If(More, [&] { Combine(LocalText(G, TEXT("Remaining"), TEXT("其余合计"))); }, Largest);
        }
        else Largest();
        Append(G, TEXT("DisplayIds"), G.Get(TEXT("ToneIndex")));
        G.If(G.Get(TEXT("Expanded")), [&] {
            G.Call(UWidget::StaticClass(), TEXT("SetVisibility"), {{TEXT("InVisibility"), TEXT("Visible")}},
                G.Get(*RowName(TEXT("Drill"), Index)));
            if (Index >= 3)
            {
                SetLegendLine(G, Index, Total, true);
                Visible(G, *Row, true, true);
            }
        }, [&] { Visible(G, *RowName(TEXT("Drill"), Index), false); });
        if (Index < 3) SetLegend(G, Index, Total);
    }, [&] {
        if (Index >= 3) Visible(G, *Row, false);
        if (Index < 4)
        {
            Visible(G, *RowName(TEXT("Legend"), Index), false);
            Visible(G, *RowName(TEXT("Cut"), Index), false);
        }
    });
}

// Refresh the chart and both foldouts from the same interval.
void RenderTimeline(FRecapGraph& G);

// Render only when the selection or display mode changes.
void Render(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RenderRecap"));
    // An in-place language refresh must not interrupt playback or clear a peak annotation.
    G.If(Not(G, G.Get(TEXT("RefreshingLanguage"))), [&] {
        G.Set(TEXT("Playing"), TEXT("false"));
        G.Set(TEXT("HasPlayhead"), TEXT("false"));
        G.Set(TEXT("MomentEnglish"), TEXT(""));
        Visible(G, TEXT("PlayHead"), false);
    });
    auto* Title = LocalText(G, TEXT("DAMAGE RECAP"), TEXT("承伤复盘"));
    Label(G, TEXT("Title"), PickText(G, G.Get(TEXT("Archived")), LocalText(G, TEXT("LAST MISSION"), TEXT("上局复盘")), Title));
    Label(G, TEXT("TotalLabel"), LocalText(G, TEXT("DAMAGE"), TEXT("承伤")));
    G.Local(TEXT("KeyLabels"));
    G.If(G.Get(TEXT("Expanded")), [&] { G.Local(TEXT("PlayLabels")); });
    G.Local(TEXT("PositionPanel"));
    auto* Compact = G.Calc(TEXT("BooleanAND"), G.Get(TEXT("Browsing")), Not(G, G.Get(TEXT("TimelineOpen"))));
    auto* Rig = G.Calc(TEXT("BooleanAND"), G.Get(TEXT("Archived")), Not(G, G.Get(TEXT("HubReview"))));
    auto* Leaders = G.Calc(TEXT("BooleanAND"), Compact, Rig);
    G.If(G.Calc(TEXT("BooleanOR"), G.Get(TEXT("HubReview")), Leaders), [&] { G.Local(TEXT("RankHubSources")); }, [&] {
        G.Local(TEXT("BuildPalette"));
        G.Local(TEXT("BuildSnapshot"));
        G.Local(TEXT("Apportion"));
    });
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("SnapshotHp")), G.Get(TEXT("SnapshotShield")));
    Label(G, TEXT("Primary"), Number(G, Total));
    G.If(G.Calc(TEXT("Greater_FloatFloat"), Total, TEXT("0")), [&] {
        Label(G, TEXT("NoHits"), TEXT(""));
        Visible(G, TEXT("SourceRing"), true);
    }, [&] {
        Label(G, TEXT("NoHits"), LocalText(G, TEXT("No damage recorded"), TEXT("暂无承伤记录")));
        Visible(G, TEXT("SourceRing"), false);
    });
    G.If(Not(G, G.Get(TEXT("HubReview"))), [&] {
        G.Array(TEXT("Array_Clear"), TEXT("DisplayIds"));
        G.Set(TEXT("SortTotals"), G.Get(TEXT("SourceTotals")));
        G.Set(TEXT("Remaining"), Total);
        G.Set(TEXT("RemainingShare"), TEXT("100"));
        for (int32 Index = 0; Index < DetailRows; ++Index) SetSourceRow(G, Index, Total);
    });
    Visible(G, TEXT("RankLegend"), true, true);
    Visible(G, TEXT("BriefPools"), false);
    Visible(G, TEXT("RigLeaders"), false);
    G.If(Leaders, [&] {
        Visible(G, TEXT("RankLegend"), false);
        G.If(G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("HubOrder")), TEXT("0")), [&] {
            Visible(G, TEXT("RigLeaders"), true, true);
            PaintLeaders(G, false);
        });
    });
    Label(G, TEXT("HealthPool"), Number(G, G.Get(TEXT("SnapshotHp"))));
    Label(G, TEXT("ShieldPool"), Number(G, G.Get(TEXT("SnapshotShield"))));
    G.If(G.Get(TEXT("Expanded")), [&] {
        G.If(G.Get(TEXT("Browsing")), [&] {
            Visible(G, TEXT("BrowseToggle"), true, true);
            Label(G, TEXT("BrowseCaption"), PickText(G, G.Get(TEXT("TimelineOpen")),
                LocalText(G, TEXT("▲  Hide details"), TEXT("▲  收起详情")), LocalText(G, TEXT("▼  Details"), TEXT("▼  详细复盘"))));
        }, [&] { Visible(G, TEXT("BrowseToggle"), false); });
        G.If(Compact, [&] { Visible(G, TEXT("ReviewTray"), false); },
            [&] { Visible(G, TEXT("ReviewTray"), true, true); });
        Label(G, TEXT("DetailButtonText"), PickText(G, G.Get(TEXT("Browsing")),
            LocalText(G, TEXT("CLOSE"), TEXT("关闭")), LocalText(G, TEXT("COLLAPSE   −"), TEXT("收起   −"))));
        Label(G, TEXT("HealthLabel"), LocalText(G, TEXT("Health"), TEXT("生命")));
        Label(G, TEXT("ShieldLabel"), LocalText(G, TEXT("Shield"), TEXT("护盾")));
        Label(G, TEXT("PeakButtonText"), PickText(G, G.Calc(TEXT("Greater_FloatFloat"), G.Get(TEXT("SavedHit")), Epsilon),
            LocalText(G, TEXT("Peak"), TEXT("险境")), TEXT("—")));
        Label(G, TEXT("LifeButtonText"), LocalText(G, TEXT("Life"), TEXT("本次")));
        G.If(Not(G, G.Get(TEXT("HubActive"))), [&] {
            G.If(G.Get(TEXT("ShowPrefs")), [&] { Visible(G, TEXT("Preferences"), true, true); },
                [&] { Visible(G, TEXT("Preferences"), false); });
        });
        G.If(G.Get(TEXT("ByKind")), [&] { Label(G, TEXT("Mode"), LocalText(G, TEXT("BY TYPE   ⇄"), TEXT("按类型   ⇄"))); },
            [&] { Label(G, TEXT("Mode"), LocalText(G, TEXT("BY SOURCE   ⇄"), TEXT("按来源   ⇄"))); });
        G.If(G.Get(TEXT("Drilling")), [&] {
            auto* Focus = RecapName(G, G.Get(TEXT("FocusName")), Not(G, G.Get(TEXT("ByKind"))));
            Label(G, TEXT("Mode"), Join(G, TEXT("‹  "), FittedName(G, TEXT("Mode"), Focus, TEXT("124"))));
        });
        G.Set(TEXT("HoverBin"), TEXT("-1"));
        G.Set(TEXT("InfoText"), PickText(G, G.Get(TEXT("ChartPools")),
            LocalText(G, TEXT("HP above   ·   Shield below   ·   White = break   /   Gold = life"), TEXT("上方生命   ·   下方护盾   ·   白色破盾   ·   金色新生命")),
            Port(G.Local(TEXT("RecapSummary")), TEXT("Result"))));
        G.If(HasText(G, G.Get(TEXT("MomentEnglish"))), [&] {
            G.Set(TEXT("InfoText"), LocalText(G, G.Get(TEXT("MomentEnglish")), G.Get(TEXT("MomentChinese"))));
        });
        Label(G, TEXT("Readout"), G.Get(TEXT("InfoText")));
        Label(G, TEXT("HudButtonText"), LocalText(G, TEXT("HUD"), TEXT("设置")));
        auto* Auto = G.Calc(TEXT("BooleanAND"), G.Get(TEXT("AtMarker")), G.Get(TEXT("AutoRange")));
        Label(G, TEXT("AutoButtonText"), PickText(G, Auto, LocalText(G, TEXT("✓ Auto"), TEXT("✓ 自动")), LocalText(G, TEXT("Auto"), TEXT("自动"))));
        G.If(G.Calc(TEXT("Less_IntInt"), G.Get(TEXT("MarkIndex")), TEXT("0")), [&] {
            Label(G, TEXT("AutoButtonText"), TEXT("—"));
        });
        Label(G, TEXT("ChartButtonText"), PickText(G, G.Get(TEXT("ChartPools")), LocalText(G, TEXT("Damage"), TEXT("伤害")), LocalText(G, TEXT("Vitals"), TEXT("血盾"))));
        Visible(G, TEXT("DetailBody"), true, true);
    }, [&] {
        Label(G, TEXT("DetailButtonText"), LocalText(G, TEXT("DETAILS   +"), TEXT("详情   +")));
        Visible(G, TEXT("DetailBody"), false);
    });
    RenderTimeline(G);
    PresentFace(G);
    G.If(G.Get(TEXT("HubReview")), [&] { HubSummary(G); });
    G.If(Not(G, G.Get(TEXT("HubReview"))), [&] { Visible(G, TEXT("RecapPanel"), true, true); });
}

// Bind each stock UMG control to its corresponding generated function.
void BindControl(FRecapGraph& G, const TCHAR* Widget, const TCHAR* Handler,
    UClass* Class = UButton::StaticClass(), const TCHAR* Delegate = TEXT("OnClicked"), bool Hub = false)
{
    auto* Event = FindFProperty<FMulticastDelegateProperty>(Class, Delegate);
    check(Event);
    auto* Binding = G.Add<UK2Node_AddDelegate>();
    Binding->SetFromProperty(Event, false, Class);
    Binding->AllocateDefaultPins();
    auto* Callback = G.Add<UK2Node_CreateDelegate>();
    Callback->AllocateDefaultPins();
    Link(G.Self(), Callback->GetObjectInPin());
    Link(Hub ? ScreenItem(G, Widget) : G.Get(Widget), Port(Binding, TEXT("self")));
    Link(Callback->GetDelegateOutPin(), Binding->GetDelegatePin());
    Callback->SetFunction(Handler);
    G.Step(Binding);
}

// Attach only the detail actions here.
void BindReview(FRecapGraph& G);

// Bind once at creation, independent of down and revive cycles.
void BindDetails(UBlueprint* BP)
{
    auto End = RecapFunction(BP, TEXT("EndDrag"));
    End.Local(TEXT("MoveHandle"), {{TEXT("Value"), TEXT("0")}});
    auto G = RecapFunction(BP, TEXT("BindDetails"));
    G.Local(TEXT("ReadPrefs"));
    BindControl(G, TEXT("RigChoice"), TEXT("CycleRigMode"));
    BindControl(G, TEXT("ResetKeys"), TEXT("DefaultKeys"));
    BindControl(G, TEXT("OpenPicker"), TEXT("SetHotKey"), UInputKeySelector::StaticClass(), TEXT("OnKeySelected"));
    BindControl(G, TEXT("HoldPicker"), TEXT("SetInteractKey"), UInputKeySelector::StaticClass(), TEXT("OnKeySelected"));
    BindControl(G, TEXT("ArchiveButton"), TEXT("OpenArchive"));
    BindReview(G);
    BindControl(G, TEXT("BriefDetails"), TEXT("ToggleDetails"));
    BindControl(G, TEXT("BriefMode"), TEXT("ToggleMode"));
    BindControl(G, TEXT("BriefWindow"), TEXT("ToggleTimeline"));
    BindControl(G, TEXT("DetailButton"), TEXT("ToggleDetails"));
    BindControl(G, TEXT("WindowButton"), TEXT("ToggleTimeline"));
    BindControl(G, TEXT("BrowseDetails"), TEXT("ToggleTimeline"));
    BindControl(G, TEXT("ModeButton"), TEXT("ToggleMode"));
    BindControl(G, TEXT("ResetButton"), TEXT("ResetRange"));
    BindControl(G, TEXT("Short"), TEXT("ShortRange"));
    BindControl(G, TEXT("Wide"), TEXT("WideRange"));
    BindControl(G, TEXT("All"), TEXT("AllRange"));
    BindControl(G, TEXT("Older"), TEXT("OlderDown"));
    BindControl(G, TEXT("Newer"), TEXT("NewerDown"));
    BindControl(G, TEXT("MissionTrack"), TEXT("StartRail"), USlider::StaticClass(), TEXT("OnMouseCaptureBegin"));
    BindControl(G, TEXT("MissionTrack"), TEXT("MoveRail"), USlider::StaticClass(), TEXT("OnValueChanged"));
    BindControl(G, TEXT("MissionTrack"), TEXT("SeekMission"), USlider::StaticClass(), TEXT("OnMouseCaptureEnd"));
    BindControl(G, TEXT("TimeTrack"), TEXT("StartDrag"), USlider::StaticClass(), TEXT("OnMouseCaptureBegin"));
    BindControl(G, TEXT("TimeTrack"), TEXT("EndDrag"), USlider::StaticClass(), TEXT("OnMouseCaptureEnd"));
    BindControl(G, TEXT("TimeTrack"), TEXT("MoveHandle"), USlider::StaticClass(), TEXT("OnValueChanged"));
}
