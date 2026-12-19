// Folded-only header, fatal attribution and control strip. The actual chart is shared.

// Keep the icon immediately before the right-aligned name, including short Chinese names.
void MakeBriefHit(UWidgetTree* Tree, UCanvasPanel* Face)
{
    auto* Tint = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BriefTint"));
    Tint->bIsVariable = true;
    Tint->SetBrush(FSlateColorBrush(FLinearColor::Transparent));
    Tint->SetPadding(FMargin(0));
    Tint->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Box = Tree->ConstructWidget<UScaleBox>();
    Box->SetStretch(EStretch::None);
    Box->SetClipping(EWidgetClipping::ClipToBounds);
    Box->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Face, Box, 166, 202, 270, 34);
    auto* Row = Tree->ConstructWidget<UHorizontalBox>();
    auto* Slot = CastChecked<UScaleBoxSlot>(Box->AddChild(Row));
    Slot->SetHorizontalAlignment(HAlign_Right);
    Slot->SetVerticalAlignment(VAlign_Center);
    auto* Icon = Tree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("BriefIcon"));
    Icon->bIsVariable = true;
    Icon->SetBrushSize(FVector2D(23, 23));
    Icon->SetVisibility(ESlateVisibility::Collapsed);
    auto* Left = Row->AddChildToHorizontalBox(Icon);
    Left->SetVerticalAlignment(VAlign_Center);
    Left->SetPadding(FMargin(0, 0, 7, 1));
    auto* Name = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("BriefName"));
    Name->bIsVariable = true;
    auto Font = Name->Font;
    Font.Size = 16;
    Font.TypefaceFontName = TEXT("Bold");
    Name->SetFont(Font);
    Name->SetColorAndOpacity(FSlateColor(FLinearColor::White));
    // PaintIcon applies the same tint directly to the icon. Do not multiply it twice.
    Tint->SetContent(Name);
    Row->AddChildToHorizontalBox(Tint)->SetVerticalAlignment(VAlign_Center);
}

// Match Draw-Hud's short shell without scaling the dial or the detailed controls.
void MakeBrief(UWidgetTree* Tree, UCanvasPanel* Face)
{
    auto* Back = Tree->ConstructWidget<UImage>();
    Back->SetBrushFromTexture(RecapTexture(TEXT("Brief"), PanelWidth, BriefHeight));
    Back->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Face, Back, 0, 0, PanelWidth, BriefHeight);
    AddLabel(Tree, Face, TEXT("BriefTitle"), 53, 0, 142, 38, 15, Black, TEXT(""), HAlign_Left, 20, true);
    Button(Tree, Face, TEXT("BriefMode"), 239, 0, 102, 38);
    AddLabel(Tree, Face, TEXT("BriefAxis"), 246, 0, 66, 38, 14, Accent, TEXT(""), HAlign_Center, 0, true);
    Button(Tree, Face, TEXT("BriefWindow"), 343, 0, 113, 38);
    AddLabel(Tree, Face, TEXT("BriefTime"), 369, 0, 52, 38, 14, Ink, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Face, TEXT("BriefHit"), 49, 200, 113, 38, 13, Accent, TEXT(""), HAlign_Left, 45, true);
    MakeBriefHit(Tree, Face);
    Button(Tree, Face, TEXT("BriefDetails"), 0, 238, PanelWidth, 36);
    AddLabel(Tree, Face, TEXT("BriefKey"), 19, 245, 32, 24, 12, Ink, TEXT(""), HAlign_Center, 0, true);
    AddLabel(Tree, Face, TEXT("BriefAction"), 62, 239, 164, 36, 13, Soft, TEXT(""), HAlign_Left, 45, true);
    AddLabel(Tree, Face, TEXT("BriefHint"), 246, 239, 163, 36, 12, Soft, TEXT(""), HAlign_Right, 30);
}

// Use the leading edge of each slice. Tiny slices keep their color without a separator.
void BriefDivider(FRecapGraph& G, int32 Index, Pin* Total)
{
    const auto Key = RowName(TEXT("Cut"), Index);
    auto* Amount = G.Get(TEXT("RowAmount"));
    auto* Multiple = G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("SourceNames")), TEXT("1"));
    auto* Large = G.Calc(TEXT("Greater_FloatFloat"), Amount, G.Calc(TEXT("Multiply_FloatFloat"), Total, TEXT(".014")));
    G.If(G.Calc(TEXT("BooleanAND"), Multiple, Large), [&] {
        auto* Rest = G.Get(TEXT("Remaining"));
        // Other still includes its own amount in Remaining.
        auto* Before = Index == 3 ? Rest : G.Calc(TEXT("Add_FloatFloat"), Rest, Amount);
        auto* Fraction = G.Calc(TEXT("Divide_FloatFloat"), Before, Total);
        auto* Angle = G.Calc(TEXT("Multiply_FloatFloat"), TEXT("360"), G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), Fraction));
        G.Call(UWidget::StaticClass(), TEXT("SetRenderTransformAngle"), {{TEXT("Angle"), Angle}}, G.Get(*Key));
        Visible(G, *Key, true);
    }, [&] { Visible(G, *Key, false); });
}

// Match the fatal source even when it ranked outside the displayed top three.
void TintBriefHit(FRecapGraph& G, Pin* Source)
{
    // A sole fatal source is already named in the footer. Keep the loss split instead.
    auto* Single = G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("SourceNames")), TEXT("1"));
    G.If(G.Calc(TEXT("BooleanAND"), Single, Not(G, G.Get(TEXT("ByKind")))), [&] {
        G.If(G.Str(TEXT("EqualEqual_StrStr"), {{TEXT("A"), G.At(TEXT("SourceNames"), TEXT("0"))}, {TEXT("B"), Source}}), [&] {
            Visible(G, TEXT("RankLegend"), false);
            Visible(G, TEXT("BriefPools"), true);
            Label(G, TEXT("BriefStat0"), LocalText(G, TEXT("Health"), TEXT("生命")));
            Label(G, TEXT("BriefStat1"), LocalText(G, TEXT("Shield"), TEXT("护盾")));
            Label(G, TEXT("BriefLoss0"), Number(G, G.Get(TEXT("SnapshotHp"))));
            Label(G, TEXT("BriefLoss1"), Number(G, G.Get(TEXT("SnapshotShield"))));
        });
    });
    // Even in type mode the fatal hit uses the source dictionary and its colors.
    auto* Id = Port(G.Array(TEXT("Array_Find"), TEXT("Sources"), {{TEXT("ItemToFind"), Source}}), TEXT("ReturnValue"));
    G.If(G.Calc(TEXT("GreaterEqual_IntInt"), Id, TEXT("0")), [&] {
        G.Call(UBorder::StaticClass(), TEXT("SetContentColorAndOpacity"),
            {{TEXT("InContentColorAndOpacity"), G.At(TEXT("SourceColors"), Id)}}, G.Get(TEXT("BriefTint")));
        auto* Texture = G.At(TEXT("SourceIcons"), Id);
        G.Local(TEXT("PaintIcon"), {{TEXT("TargetIcon"), G.Get(TEXT("BriefIcon"))}, {TEXT("Emblem"), Texture},
            {TEXT("Tone"), G.At(TEXT("SourceColors"), Id)}, {TEXT("SlotId"), Id}, {TEXT("Side"), TEXT("23")},
            {TEXT("ShowSource"), TEXT("true")}});
        Visible(G, TEXT("BriefIcon"), true);
    });
}

// Reuse the detailed ring's original brush when opening. No extra layers or per-frame work.
void SwitchArcStyle(FRecapGraph& G)
{
    auto* Tree = CastChecked<UWidgetBlueprint>(G.BP)->WidgetTree;
    auto* Arc = CastChecked<UImage>(Tree->FindWidget(TEXT("ArcRight0")));
    auto* Original = CastChecked<UTexture2D>(Arc->Brush.GetResourceObject());
    auto* Wider = RecapTexture(TEXT("BriefArc"), Radius * 2, Radius * 2);
    const auto Apply = [&](UTexture2D* Texture) {
        for (auto* Side : {TEXT("ArcRight"), TEXT("ArcLeft")})
            for (int32 Index = 0; Index < 4; ++Index)
            {
                auto* Image = G.Get(*RowName(Side, Index));
                auto* Set = G.Call(UImage::StaticClass(), TEXT("SetBrushFromTexture"), {}, Image);
                Port(Set, TEXT("Texture"))->DefaultObject = Texture;
            }
    };
    auto* Brief = Not(G, G.Get(TEXT("Expanded")));
    G.If(G.Calc(TEXT("NotEqual_BoolBool"), Brief, G.Get(TEXT("UsingBriefArc"))), [&] {
        G.If(Brief, [&] { Apply(Wider); }, [&] { Apply(Original); });
        G.Set(TEXT("UsingBriefArc"), Brief);
    });
}

// Switch only the shell. All time and attribution captions come from RenderTimeline.
void PresentFace(FRecapGraph& G)
{
    SwitchArcStyle(G);
    const auto Layout = [&](bool Detail) {
        auto* Fatal = G.Calc(TEXT("BooleanAND"), Not(G, G.Get(TEXT("Browsing"))),
                             G.Calc(TEXT("EqualEqual_FloatFloat"), G.Get(TEXT("NearAge")), TEXT("0")));
        const auto ShowDown = [&](bool Down) {
            Visible(G, Detail ? TEXT("FullDown") : TEXT("BriefDown"), Down);
            Visible(G, Detail ? TEXT("FullSight") : TEXT("BriefSight"), !Down);
        };
        G.If(G.Calc(TEXT("BooleanOR"), Fatal, G.Get(TEXT("AtMarker"))), [&] { ShowDown(true); }, [&] { ShowDown(false); });
        Visible(G, TEXT("FullFace"), Detail, true);
        Visible(G, TEXT("BriefFace"), !Detail, true);
        Visible(G, TEXT("BriefCuts"), !Detail);
        Visible(G, TEXT("Primary"), Detail);
        Visible(G, TEXT("BriefAmount"), !Detail);
        G.Call(USizeBox::StaticClass(), TEXT("SetHeightOverride"),
            {{TEXT("InHeightOverride"), FString::FromInt(Detail ? FaceHeight : BriefHeight)}}, G.Get(TEXT("FaceBox")));
        auto* Position = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("Y"), Detail ? TEXT("0") : TEXT("-13")}});
        G.Call(UWidget::StaticClass(), TEXT("SetRenderTranslation"), {{TEXT("Translation"), Position}}, G.Get(TEXT("Instrument")));
    };
    G.If(G.Get(TEXT("Expanded")), [&] { Layout(true); }, [&] {
        Layout(false);
        const auto Copy = [&](const TCHAR* To, const TCHAR* From) {
            auto* Value = G.Value(UTextBlock::StaticClass(), TEXT("GetText"), {}, G.Get(From));
            G.Call(UTextBlock::StaticClass(), TEXT("SetText"), {{TEXT("InText"), Value}}, G.Get(To));
        };
        Copy(TEXT("BriefTitle"), TEXT("Title"));
        Copy(TEXT("BriefAmount"), TEXT("Primary"));
        Label(G, TEXT("BriefAxis"), PickText(G, G.Get(TEXT("ByKind")),
            LocalText(G, TEXT("Type"), TEXT("类型")), LocalText(G, TEXT("Source"), TEXT("来源"))));
        Copy(TEXT("BriefTime"), TEXT("WindowLabel"));
        Copy(TEXT("BriefHit"), TEXT("LastHitLabel"));
        Copy(TEXT("BriefName"), TEXT("LastHit"));
        Label(G, TEXT("BriefAction"), LocalText(G, TEXT("Details"), TEXT("详情")));
        Copy(TEXT("BriefHint"), TEXT("DetailHint"));
        // Historical ranges must never inherit a previous fatal icon or color.
        Visible(G, TEXT("BriefIcon"), false);
        G.Call(UBorder::StaticClass(), TEXT("SetContentColorAndOpacity"),
            {{TEXT("InContentColorAndOpacity"), Ink.ToString()}}, G.Get(TEXT("BriefTint")));
        G.If(G.Get(TEXT("AtMarker")), [&] {
            TintBriefHit(G, G.At(TEXT("DownNames"), G.Get(TEXT("MarkIndex"))));
        }, [&] {
            G.If(G.Calc(TEXT("EqualEqual_FloatFloat"), G.Get(TEXT("NearAge")), TEXT("0")), [&] {
                TintBriefHit(G, G.Get(TEXT("LastSource")));
            });
        });
    });
}
