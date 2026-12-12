// Author the recap instrument, its live pool dial and the expandable damage list.

// Keep the original limit, combining the tail when there are more sources.
constexpr int32 DetailRows = 7;
// The face and its button share the point grid in Draw-Hud.ps1.
constexpr float PanelWidth = 420.f;
// Height of the fixed area above the optional rows.
constexpr float FaceHeight = 266.f;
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
// Neutral bar for amounts without a known source.
const FLinearColor UnattributedColor = FLinearColor::FromSRGBColor(FColor(154, 165, 172));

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
void AddLabel(UWidgetTree* Tree, UCanvasPanel* Parent, FName Name, float X, float Y, float Width,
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
}

// Sweep a colored semicircle through each clip. The two halves meet at twelve and six.
void MakeDial(UWidgetTree* Tree, UCanvasPanel* Face)
{
    auto* Dial = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PoolSplit"));
    Dial->bIsVariable = true;
    Dial->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Face, Dial, 24, 62, Radius * 2, Radius * 2);
    auto* Texture = RecapTexture(TEXT("Arc"), Radius * 2, Radius * 2);
    for (bool Right : {true, false})
    {
        auto* Clip = Tree->ConstructWidget<UCanvasPanel>();
        Clip->SetClipping(EWidgetClipping::ClipToBounds);
        Place(Dial, Clip, Right ? Radius : 0, 0, Radius, Radius * 2);
        for (bool Health : {false, true})
        {
            const FName Key = Health ? FName(Right ? TEXT("ArcRight") : TEXT("ArcLeft")) : NAME_None;
            auto* Arc = Tree->ConstructWidget<UImage>(UImage::StaticClass(), Key);
            Arc->bIsVariable = Health;
            Arc->SetBrushFromTexture(Texture);
            Arc->SetColorAndOpacity(Health ? HealthColor : ShieldColor);
            Arc->SetRenderTransformAngle(Right ? 180.f : 0.f);
            Place(Clip, Arc, Right ? -Radius : 0, 0, Radius * 2, Radius * 2);
        }
    }
}

// Keep the toggle still when the breakdown opens. Hover only affects the control strip.
void MakeFace(UWidgetTree* Tree, UCanvasPanel* Face)
{
    auto* Back = Tree->ConstructWidget<UImage>();
    Back->SetBrushFromTexture(RecapTexture(TEXT("Face"), PanelWidth, FaceHeight));
    Back->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Face, Back, 0, 0, PanelWidth, FaceHeight);
    MakeDial(Tree, Face);
    AddLabel(Tree, Face, TEXT("Title"), 59, 0, 166, 44, 17, Black, TEXT("DOWNED RECAP"), HAlign_Left, 35, true);
    AddLabel(Tree, Face, TEXT("WindowLabel"), 316, 0, 92, 44, 15, Ink, TEXT("LAST 8s"), HAlign_Center, 40);
    AddLabel(Tree, Face, TEXT("Primary"), 44, 94, 100, 53, 32, Ink, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Face, TEXT("TotalLabel"), 51, 144, 86, 23, 12, Soft, TEXT("DAMAGE"), HAlign_Center, 95);
    AddLabel(Tree, Face, TEXT("LastHitLabel"), 221, 57, 168, 29, 14, Accent, TEXT("LAST HIT"), HAlign_Left, 90);
    AddLabel(Tree, Face, TEXT("LastHit"), 189, 82, 209, 36, 21, Ink, TEXT(""), HAlign_Left, 0, true);
    AddLabel(Tree, Face, TEXT("HealthLabel"), 221, 133, 90, 30, 16, Soft, TEXT("Health"));
    AddLabel(Tree, Face, TEXT("ShieldLabel"), 221, 168, 90, 30, 16, Soft, TEXT("Shield"));
    AddLabel(Tree, Face, TEXT("HealthPool"), 304, 131, 94, 34, 20, HealthColor, TEXT(""), HAlign_Right, 0, true);
    AddLabel(Tree, Face, TEXT("ShieldPool"), 304, 166, 94, 34, 20, ShieldColor, TEXT(""), HAlign_Right, 0, true);

    auto* Button = Tree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("DetailButton"));
    Button->bIsVariable = true;
    Button->IsFocusable = false;
    Button->SetStyle(FButtonStyle()
        .SetNormal(FSlateColorBrush(FLinearColor::Transparent))
        .SetHovered(FSlateColorBrush(FLinearColor(1.f, .62f, .13f, .14f)))
        .SetPressed(FSlateColorBrush(FLinearColor(1.f, .62f, .13f, .26f))));
    Place(Face, Button, 0, 220, PanelWidth, 46);
    AddLabel(Tree, Face, TEXT("Keycap"), 19, 231, 37, 24, 14, Black, TEXT("F7"), HAlign_Center, 0, true);
    AddLabel(Tree, Face, TEXT("DetailButtonText"), 68, 222, 145, 42, 15, Accent, TEXT(""), HAlign_Left, 55, true);
    AddLabel(Tree, Face, TEXT("DetailHint"), 223, 222, 145, 42, 13, Soft, TEXT("HOLD LEFT ALT"), HAlign_Right, 40);
}

// Align names, damage and percentage independently, with a thin proportional bar below.
void MakeRows(UWidgetTree* Tree, UVerticalBox* Body)
{
    auto* Details = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("DetailBody"));
    Details->bIsVariable = true;
    Details->SetVisibility(ESlateVisibility::Collapsed);
    Body->AddChildToVerticalBox(Details);
    for (int32 Index = -1; Index < DetailRows; ++Index)
    {
        const bool Empty = Index < 0;
        const FString Key = Empty ? FString(TEXT("EmptySources")) : RowName(TEXT("SourceRow"), Index);
        auto* Row = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *Key);
        Row->SetHeightOverride(48);
        Row->bIsVariable = true;
        Row->SetVisibility(ESlateVisibility::Collapsed);
        Details->AddChildToVerticalBox(Row);
        auto* Canvas = Tree->ConstructWidget<UCanvasPanel>();
        Row->SetContent(Canvas);
        auto* Background = Tree->ConstructWidget<UBorder>();
        Background->SetBrush(FSlateColorBrush(FLinearColor(.009f, .010f, .011f, .965f)));
        Place(Canvas, Background, 0, 0, PanelWidth, 48);
        if (Empty)
        {
            AddLabel(Tree, Canvas, TEXT("EmptyLabel"), 20, 0, 380, 48, 15, Soft, TEXT("No damage recorded"));
            continue;
        }
        AddLabel(Tree, Canvas, *RowName(TEXT("SourceLabel"), Index), 20, 3, 235, 32, 16, Ink);
        AddLabel(Tree, Canvas, *RowName(TEXT("SourceValue"), Index), 262, 3, 71, 32, 16, Ink, TEXT(""), HAlign_Right);
        AddLabel(Tree, Canvas, *RowName(TEXT("SourceShare"), Index), 337, 3, 61, 32, 14, Soft, TEXT(""), HAlign_Right);
        auto* Bar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), *RowName(TEXT("SourceBar"), Index));
        Bar->bIsVariable = true;
        Bar->BorderPadding = FVector2D::ZeroVector;
        Bar->WidgetStyle.SetFillImage(FSlateColorBrush(FLinearColor::White));
        Bar->WidgetStyle.SetBackgroundImage(FSlateColorBrush(FLinearColor(.068f, .064f, .055f)));
        Place(Canvas, Bar, 20, 36, 378, 5);
    }
}

// Keep the recap clear of the native call-for-help and spectate controls.
void MakeTree(UWidgetBlueprint* BP)
{
    auto* Tree = BP->WidgetTree;
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas"));
    Tree->RootWidget = Canvas;
    Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Panel = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RecapPanel"));
    Panel->bIsVariable = true;
    Panel->SetWidthOverride(PanelWidth);
    Panel->SetVisibility(ESlateVisibility::Collapsed);
    auto* Slot = Canvas->AddChildToCanvas(Panel);
    Slot->SetAnchors(FAnchors(1.f, .19f));
    Slot->SetAlignment(FVector2D(1.f, 0.f));
    Slot->SetPosition(FVector2D(-32.f, 0.f));
    Slot->SetAutoSize(true);
    auto* Body = Tree->ConstructWidget<UVerticalBox>();
    Body->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Panel->SetContent(Body);
    auto* Fixed = Tree->ConstructWidget<USizeBox>();
    Fixed->SetHeightOverride(FaceHeight);
    Fixed->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Body->AddChildToVerticalBox(Fixed);
    auto* Face = Tree->ConstructWidget<UCanvasPanel>();
    Face->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Fixed->SetContent(Face);
    MakeFace(Tree, Face);
    MakeRows(Tree, Body);
    auto* Trim = Tree->ConstructWidget<UImage>();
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
}

// Show an interaction surface or a passive subtree, or remove it from the layout.
void Visible(FRecapGraph& G, const TCHAR* Field, bool Show, bool Interactive = false)
{
    const auto* Visibility = Show ? (Interactive ? TEXT("SelfHitTestInvisible") : TEXT("HitTestInvisible")) : TEXT("Collapsed");
    G.Call(UWidget::StaticClass(), TEXT("SetVisibility"),
        {{TEXT("InVisibility"), Visibility}}, G.Get(Field));
}

// Prepare one ranked source row, combining the remainder on the last visible line.
void SetSourceRow(FRecapGraph& G, int32 Index, Pin* Total)
{
    const FString Row = RowName(TEXT("SourceRow"), Index);
    const FString Name = RowName(TEXT("SourceLabel"), Index);
    const FString Value = RowName(TEXT("SourceValue"), Index);
    const FString Bar = RowName(TEXT("SourceBar"), Index);
    auto* HasRows = G.Calc(TEXT("Less_IntInt"), FString::FromInt(Index), G.Length(TEXT("SourceNames")));
    G.If(HasRows, [&] {
        const auto SetLargest = [&] {
            auto* Maximum = G.Call(Math::StaticClass(), TEXT("MaxOfFloatArray"), {{TEXT("FloatArray"), G.Get(TEXT("SortTotals"))}});
            G.Set(TEXT("DrawIndex"), Port(Maximum, TEXT("IndexOfMaxValue")));
            G.Set(TEXT("RowAmount"), G.At(TEXT("SortTotals"), G.Get(TEXT("DrawIndex"))));
            G.Set(TEXT("RowName"), G.At(TEXT("SourceNames"), G.Get(TEXT("DrawIndex"))));
            G.Put(TEXT("SortTotals"), G.Get(TEXT("DrawIndex")), TEXT("-1"));
            G.Set(TEXT("Remaining"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("Remaining")), G.Get(TEXT("RowAmount"))));
        };
        if (Index == DetailRows - 1) {
            auto* More = G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("SourceNames")), FString::FromInt(DetailRows));
            G.If(More, [&] {
                G.Set(TEXT("RowName"), TEXT("Other sources"));
                G.Set(TEXT("RowAmount"), G.Get(TEXT("Remaining")));
            }, SetLargest);
        } else SetLargest();
        auto* Fraction = G.Calc(TEXT("Divide_FloatFloat"), G.Get(TEXT("RowAmount")), Total);
        auto* Percentage = Number(G, G.Calc(TEXT("Multiply_FloatFloat"), Fraction, TEXT("100")), TEXT("0"));
        Label(G, *Name, G.Get(TEXT("RowName")));
        Label(G, *Value, Number(G, G.Get(TEXT("RowAmount"))));
        Label(G, *RowName(TEXT("SourceShare"), Index), Join(G, Percentage, TEXT("%")));
        G.Call(UProgressBar::StaticClass(), TEXT("SetPercent"), {{TEXT("InPercent"), Fraction}}, G.Get(*Bar));
        G.If(EqualText(G, G.Get(TEXT("RowName")), Unknown), [&] {
            auto* Node = G.Call(UProgressBar::StaticClass(), TEXT("SetFillColorAndOpacity"), {}, G.Get(*Bar));
            Port(Node, TEXT("InColor"))->DefaultValue = UnattributedColor.ToString();
        }, [&] {
            auto* Node = G.Call(UProgressBar::StaticClass(), TEXT("SetFillColorAndOpacity"), {}, G.Get(*Bar));
            Port(Node, TEXT("InColor"))->DefaultValue = Accent.ToString();
        });
        Visible(G, *Row, true);
    }, [&] { Visible(G, *Row, false); });
}

// Render the frozen snapshot and retain its values when toggling details.
void Render(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RenderRecap"));
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("SnapshotHp")), G.Get(TEXT("SnapshotShield")));
    G.If(G.Calc(TEXT("Greater_FloatFloat"), Total, TEXT("0")), [&] {
        Label(G, TEXT("Primary"), Number(G, Total));
        Label(G, TEXT("LastHit"), G.Get(TEXT("LastSource")));
        // Clockwise from twelve. Each clip admits exactly half a turn of the red arc.
        auto* Angle = G.Calc(TEXT("Multiply_FloatFloat"), TEXT("360"),
            G.Calc(TEXT("Divide_FloatFloat"), G.Get(TEXT("SnapshotHp")), Total));
        G.Call(UWidget::StaticClass(), TEXT("SetRenderTransformAngle"),
            {{TEXT("Angle"), G.Calc(TEXT("FMin"), Angle, TEXT("180"))}}, G.Get(TEXT("ArcRight")));
        G.Call(UWidget::StaticClass(), TEXT("SetRenderTransformAngle"),
            {{TEXT("Angle"), G.Calc(TEXT("FMax"), Angle, TEXT("180"))}}, G.Get(TEXT("ArcLeft")));
        Visible(G, TEXT("PoolSplit"), true);
    }, [&] {
        Label(G, TEXT("Primary"), TEXT("0"));
        Label(G, TEXT("LastHit"), TEXT("—"));
        Visible(G, TEXT("PoolSplit"), false);
    });
    Label(G, TEXT("HealthPool"), Number(G, G.Get(TEXT("SnapshotHp"))));
    Label(G, TEXT("ShieldPool"), Number(G, G.Get(TEXT("SnapshotShield"))));
    G.If(G.Get(TEXT("Expanded")), [&] {
        Label(G, TEXT("DetailButtonText"), TEXT("COLLAPSE   −"));
        G.Set(TEXT("SortTotals"), G.Get(TEXT("SourceTotals")));
        G.Set(TEXT("Remaining"), Total);
        G.If(G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("SourceNames")), TEXT("0")), [&] {
            Visible(G, TEXT("EmptySources"), false);
        }, [&] { Visible(G, TEXT("EmptySources"), true); });
        for (int32 Index = 0; Index < DetailRows; ++Index) SetSourceRow(G, Index, Total);
        Visible(G, TEXT("DetailBody"), true);
    }, [&] {
        Label(G, TEXT("DetailButtonText"), TEXT("DETAILS   +"));
        Visible(G, TEXT("DetailBody"), false);
    });
    Visible(G, TEXT("RecapPanel"), true, true);
}

// Bind the stock button to the same function that handles the F7 shortcut.
void BindDetails(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("BindDetails"));
    auto* ButtonClass = UButton::StaticClass();
    auto* Event = FindFProperty<FMulticastDelegateProperty>(ButtonClass, TEXT("OnClicked"));
    check(Event);
    auto* Binding = G.Add<UK2Node_AddDelegate>();
    Binding->SetFromProperty(Event, false, ButtonClass);
    Binding->AllocateDefaultPins();
    auto* Callback = G.Add<UK2Node_CreateDelegate>();
    Callback->AllocateDefaultPins();
    Link(G.Self(), Callback->GetObjectInPin());
    Link(G.Get(TEXT("DetailButton")), Port(Binding, TEXT("self")));
    Link(Callback->GetDelegateOutPin(), Binding->GetDelegatePin());
    Callback->SetFunction(TEXT("ToggleDetails"));
    G.Step(Binding);
}
