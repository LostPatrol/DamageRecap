// Author the folded histogram and the two independent endpoints of the review interval.

// Track geometry is shared by the bars, custom handles and stock capture surface.
constexpr int32 TrackWidth = 384;
// Width of one histogram cell including its gutter.
constexpr int32 CellWidth = TrackWidth / BinCount;

// Draw measured losses and capture the pointer with a single transparent Slate slider.
void MakeTimeline(UWidgetTree* Tree, UVerticalBox* Body)
{
    auto* Area = Foldout(Tree, Body, TEXT("Timeline"), 168);
    const auto Scale = [&](const TCHAR* Key, int32 X) {
        Paint(Tree, Area, X + 2, 5, 62, 30, FLinearColor::White, *FString(Key).Append(TEXT("Fill")));
        Button(Tree, Area, Key, X, 2, 66, 36);
        AddLabel(Tree, Area, *FString(Key).Append(TEXT("Caption")), X, 2, 66, 36, 13, Ink, TEXT(""), HAlign_Center, 30, true);
    };
    Scale(TEXT("Short"), 17);
    Scale(TEXT("Wide"), 86);
    Scale(TEXT("All"), 155);
    AddLabel(Tree, Area, TEXT("Density"), 225, 3, 82, 35, 12, Soft, TEXT(""), HAlign_Center);
    Button(Tree, Area, TEXT("ResetButton"), 320, 2, 136, 36);
    AddLabel(Tree, Area, TEXT("ResetLabel"), 333, 3, 103, 35, 13, Accent, TEXT(""), HAlign_Right, 45, true);
    // Only this unlettered layer moves into the Hub. Native plot coordinates
    // include both slider margins, the playhead and the down-marker rail.
    auto* Captions = Area;
    auto* Bed = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PlotBed"));
    Bed->bIsVariable = true;
    Bed->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Place(Captions, Bed, 0, 0, PanelWidth, 168);
    Area = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PlotLayer"));
    Area->bIsVariable = true;
    Area->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Bed->SetContent(Area);
    Paint(Tree, Area, 36, 44, TrackWidth, 56, FLinearColor(.065f, .052f, .034f));
    Paint(Tree, Area, 36, 146, TrackWidth, 4, FLinearColor(.15f, .14f, .12f));
    auto* Overview = Paint(Tree, Area, 36, 144, TrackWidth, 8, Accent, TEXT("ViewportBar"));
    Overview->SetRenderTransformPivot(FVector2D::ZeroVector);
    auto* Host = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("WaveHost"));
    Host->bIsVariable = true;
    Host->SetVisibility(ESlateVisibility::HitTestInvisible);
    Place(Area, Host, 36, 48, TrackWidth, 114);
    Paint(Tree, Area, 36, 98, TrackWidth, 3, Accent);
    // Shade the excluded intervals from opposite edges. The waveform never moves.
    const FLinearColor Shade(.004f, .006f, .008f, .57f);
    Paint(Tree, Area, 36, 44, TrackWidth, 57, Shade, TEXT("BeforeRange"));
    auto* After = Paint(Tree, Area, 36, 44, TrackWidth, 57, Shade, TEXT("AfterRange"));
    After->SetRenderTransformPivot(FVector2D(1.f, 0.f));
    for (auto* Key : {TEXT("StartGrip"), TEXT("EndGrip")})
    {
        auto* Grip = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), Key);
        Grip->bIsVariable = true;
        Place(Area, Grip, 30, 40, 12, 68);
        Paint(Tree, Grip, 5, 0, 2, 64, Ink);
        Paint(Tree, Grip, 2, 52, 8, 16, Accent);
        Paint(Tree, Grip, 5, 55, 2, 10, Black);
    }
    auto* Head = Paint(Tree, Area, 34.5f, 41, 3, 61, Ink, TEXT("PlayHead"));
    Head->SetVisibility(ESlateVisibility::Collapsed);
    auto* Plot = Area;
    Area = Captions;
    for (int32 Index = 0; Index <= 4; ++Index)
        AddLabel(Tree, Area, *RowName(TEXT("Tick"), Index), Index * TrackWidth / 4, 105, 72, 30, 12, Soft, TEXT(""), HAlign_Center);
    // The lower rail always spans the mission. Arrows also reach tightly clustered downs.
    Button(Tree, Area, TEXT("Older"), 0, 130, 34, 36);
    Button(Tree, Area, TEXT("Newer"), 422, 130, 34, 36);
    AddLabel(Tree, Area, TEXT("OlderLabel"), 0, 129, 34, 36, 17, Ink, TEXT("<"), HAlign_Center, 0, true);
    AddLabel(Tree, Area, TEXT("NewerLabel"), 422, 129, 34, 36, 17, Ink, TEXT(">"), HAlign_Center, 0, true);

    const auto Slider = [&](const TCHAR* Key, int32 Y, int32 Height) {
        auto* Track = Tree->ConstructWidget<USlider>(USlider::StaticClass(), Key);
        Track->bIsVariable = true;
        Track->IsFocusable = false;
        Track->IndentHandle = false;
        Track->MaxValue = HistorySeconds;
        Track->StepSize = .5f;
        FSlateColorBrush Clear(FLinearColor::Transparent);
        Clear.ImageSize = FVector2D::ZeroVector;
        Track->WidgetStyle.SetNormalThumbImage(Clear).SetHoveredThumbImage(Clear)
            .SetNormalBarImage(Clear).SetHoveredBarImage(Clear);
        // Extra padding keeps the outside halves of the two extreme grips clickable.
        Place(Plot, Track, 28, Y, TrackWidth + 16, Height);
    };
    Slider(TEXT("TimeTrack"), 38, 74);
    Slider(TEXT("MissionTrack"), 131, 35);
}

// Flatten one complete group-by-time matrix without depending on the visible ranking.
Pin* StackIndex(FRecapGraph& G, Pin* Bin, Pin* Tone)
{
    auto* Row = G.Calc(TEXT("Multiply_IntInt"), Tone, FString::FromInt(BinCount));
    return G.Calc(TEXT("Add_IntInt"), Row, Bin);
}

// Allocate only nonempty segments and leave the same geometry in place while dragging.
void DrawWave(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("DrawWave"));
    G.If(G.Get(TEXT("WaveReady")), [&] { G.Return(); });
    auto* Host = G.Get(TEXT("WaveHost"));
    G.Set(TEXT("SliceCount"), TEXT("0"));
    G.Array(TEXT("Array_Clear"), TEXT("Wave"));
    G.Array(TEXT("Array_Clear"), TEXT("Stacks"));
    auto* Size = G.Calc(TEXT("Multiply_IntInt"), G.Length(TEXT("PaletteNames")), FString::FromInt(BinCount));
    G.Array(TEXT("Array_Resize"), TEXT("Stacks"), {{TEXT("Size"), Size}});
    auto* Span = G.Get(TEXT("ViewSpan"));
    auto* Near = G.Get(TEXT("ViewNear"));
    auto* Step = G.Calc(TEXT("Divide_FloatFloat"), Span, FString::FromInt(BinCount));
    Label(G, TEXT("ShortCaption"), LocalText(G, TEXT("24s"), TEXT("24秒")));
    Label(G, TEXT("WideCaption"), LocalText(G, TEXT("2m"), TEXT("2分钟")));
    Label(G, TEXT("AllCaption"), LocalText(G, TEXT("ALL"), TEXT("整局")));
    Label(G, TEXT("ResetLabel"), LocalText(G, TEXT("RESET  8s"), TEXT("重置  8秒")));
    Label(G, TEXT("Density"), Join(G, Number(G, Step), LocalText(G, TEXT("s/bar"), TEXT("秒/格"))));
    const auto Tint = [&](const TCHAR* Key, Pin* Current) {
        const auto Set = [&](const FLinearColor& Color) {
            G.Call(UBorder::StaticClass(), TEXT("SetBrushColor"), {{TEXT("InBrushColor"), Color.ToString()}}, G.Get(Key));
        };
        G.If(Current, [&] { Set(FLinearColor(.36f, .19f, .02f)); }, [&] { Set(FLinearColor(.08f, .07f, .05f)); });
    };
    auto* All = G.Calc(TEXT("EqualEqual_FloatFloat"), Span, G.Get(TEXT("MissionSpan")));
    Tint(TEXT("ShortFill"), G.Calc(TEXT("EqualEqual_FloatFloat"), Span, History));
    Tint(TEXT("WideFill"), G.Calc(TEXT("BooleanAND"), Not(G, All), G.Calc(TEXT("EqualEqual_FloatFloat"), Span, TEXT("120"))));
    Tint(TEXT("AllFill"), G.Calc(TEXT("BooleanAND"), All, G.Calc(TEXT("Greater_FloatFloat"), Span, History)));
    for (int32 Tick = 0; Tick <= 4; ++Tick)
    {
        auto* Age = G.Calc(TEXT("Add_FloatFloat"), Near, G.Calc(TEXT("Multiply_FloatFloat"), Span, FString::SanitizeFloat(1.f - Tick * .25f)));
        // Subtraction keeps the down time at positive zero in the localized formatter.
        auto* Offset = G.Calc(TEXT("Subtract_FloatFloat"), TEXT("0"), Age);
        Label(G, *RowName(TEXT("Tick"), Tick), Join(G, Number(G, Offset), LocalText(G, TEXT("s"), TEXT("秒"))));
    }
    G.Set(TEXT("BinFirst"), Boundary(G, G.Calc(TEXT("Add_FloatFloat"), Near, Span)));
    G.Loop(TEXT("0"), FString::FromInt(BinCount - 1), [&](Pin* Cell) {
        auto* Cells = G.Calc(TEXT("Subtract_IntInt"), FString::FromInt(BinCount - 1), Cell);
        auto* Age = G.Calc(TEXT("Add_FloatFloat"), Near, G.Calc(TEXT("Multiply_FloatFloat"), Cells, Step));
        G.Set(TEXT("BinLimit"), Boundary(G, Age));
        G.If(G.Calc(TEXT("Greater_IntInt"), G.Get(TEXT("BinLimit")), G.Get(TEXT("BinFirst"))), [&] {
            G.Local(TEXT("SumRange"), {{TEXT("First"), G.Get(TEXT("BinFirst"))}, {TEXT("Limit"), G.Get(TEXT("BinLimit"))}});
            Append(G, TEXT("Wave"), G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("RangeHp")), G.Get(TEXT("RangeShield"))));
            G.Loop(TEXT("0"), G.Last(TEXT("RangeTotals")), [&](Pin* Id) {
                G.Put(TEXT("Stacks"), StackIndex(G, Cell, Id), G.At(TEXT("RangeTotals"), Id));
            });
        }, [&] { Append(G, TEXT("Wave"), TEXT("0")); });
        G.Set(TEXT("BinFirst"), G.Get(TEXT("BinLimit")));
    });
    auto* Maximum = G.Call(Math::StaticClass(), TEXT("MaxOfFloatArray"), {{TEXT("FloatArray"), G.Get(TEXT("Wave"))}});
    auto* Peak = G.Calc(TEXT("FMax"), Port(Maximum, TEXT("MaxValue")), Epsilon);
    const auto Y = [&](Pin* Amount) {
        auto* Ratio = G.Calc(TEXT("Divide_FloatFloat"), Amount, Peak);
        return G.Calc(TEXT("Multiply_FloatFloat"), TEXT("50"), G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), Ratio));
    };
    const auto Point = [&](FRecapArg X, FRecapArg Height) {
        return G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), X}, {TEXT("Y"), Height}});
    };
    // Reuse existing Slate slots across zoom and grouping changes.
    const auto Rect = [&](Pin* X, FRecapArg Top, FRecapArg W, FRecapArg H, FRecapArg Color, bool Down = false) {
        // Keep textured markers separate from solid histogram slices when the graph changes.
        const auto* Counter = Down ? TEXT("DownGlyphCount") : TEXT("SliceCount");
        const auto* Pool = Down ? TEXT("DownGlyphs") : TEXT("Slices");
        auto* Count = G.Get(Counter);
        G.If(G.Calc(TEXT("EqualEqual_IntInt"), Count, G.Length(Pool)), [&] {
            auto* Spawn = G.Call(Gameplay::StaticClass(), TEXT("SpawnObject"), {{TEXT("Outer"), G.Self()}});
            Port(Spawn, TEXT("ObjectClass"))->DefaultObject = UImage::StaticClass();
            auto* Slice = G.Cast(Port(Spawn, TEXT("ReturnValue")), UImage::StaticClass());
            Append(G, Pool, Slice);
            auto* Add = G.Call(UCanvasPanel::StaticClass(), TEXT("AddChildToCanvas"), {{TEXT("Content"), Slice}}, Host);
            if (Down)
            {
                auto* Set = G.Call(UImage::StaticClass(), TEXT("SetBrushFromTexture"), {}, Slice);
                Port(Set, TEXT("Texture"))->DefaultObject = StatTexture(TEXT("Icon_Dwarf_Down"));
                G.Call(UCanvasPanelSlot::StaticClass(), TEXT("SetZOrder"), {{TEXT("InZOrder"), TEXT("1")}}, Port(Add, TEXT("ReturnValue")));
            }
        });
        auto* Slice = G.At(Pool, Count);
        G.Call(UWidget::StaticClass(), TEXT("SetVisibility"), {{TEXT("InVisibility"), TEXT("HitTestInvisible")}}, Slice);
        G.Call(UImage::StaticClass(), TEXT("SetColorAndOpacity"), {{TEXT("InColorAndOpacity"), Color}}, Slice);
        auto* Slot = G.Value(UWidgetLayoutLibrary::StaticClass(), TEXT("SlotAsCanvasSlot"), {{TEXT("Widget"), Slice}});
        G.Call(UCanvasPanelSlot::StaticClass(), TEXT("SetPosition"), {{TEXT("InPosition"), Point(X, Top)}}, Slot);
        G.Call(UCanvasPanelSlot::StaticClass(), TEXT("SetSize"), {{TEXT("InSize"), Point(W, H)}}, Slot);
        G.Set(Counter, G.Calc(TEXT("Add_IntInt"), Count, TEXT("1")));
    };
    G.If(Not(G, G.Get(TEXT("ChartPools"))), [&] {
        G.Loop(TEXT("0"), G.Last(TEXT("Wave")), [&](Pin* Bin) {
            G.If(G.Calc(TEXT("Greater_FloatFloat"), G.At(TEXT("Wave"), Bin), TEXT("0")), [&] {
                G.Set(TEXT("StackBase"), TEXT("0"));
                G.Loop(TEXT("0"), G.Last(TEXT("PaletteNames")), [&](Pin* Tone) {
                    auto* Amount = G.At(TEXT("Stacks"), StackIndex(G, Bin, Tone));
                    G.If(G.Calc(TEXT("Greater_FloatFloat"), Amount, TEXT("0")), [&] {
                        auto* Bottom = Y(G.Get(TEXT("StackBase")));
                        auto* Top = Y(G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("StackBase")), Amount));
                        auto* X = G.Calc(TEXT("Add_IntInt"), TEXT("1"), G.Calc(TEXT("Multiply_IntInt"), Bin, FString::FromInt(CellWidth)));
                        Rect(X, Top, FString::FromInt(CellWidth - 2), G.Calc(TEXT("Subtract_FloatFloat"), Bottom, Top), G.At(TEXT("PaletteColors"), Tone));
                        Accumulate(G, TEXT("StackBase"), Amount);
                    });
                });
            });
        });
    }, [&] {
        // Sample both step curves on the same fixed grid. Separate lanes use observed maxima.
        auto* At = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), Near);
        G.Loop(TEXT("0"), FString::FromInt(BinCount - 1), [&](Pin* Cell) {
            auto* Back = G.Calc(TEXT("Subtract_IntInt"), FString::FromInt(BinCount - 1), Cell);
            auto* End = G.Calc(TEXT("Subtract_FloatFloat"), At, G.Calc(TEXT("Multiply_FloatFloat"), Back, Step));
            auto* Start = G.Calc(TEXT("Subtract_FloatFloat"), End, Step);
            auto* X = G.Calc(TEXT("Multiply_IntInt"), Cell, FString::FromInt(CellWidth));
            auto* Limit = Port(G.Local(TEXT("FindVital"), {{TEXT("At"), End}}), TEXT("Result"));
            G.If(G.Calc(TEXT("Greater_IntInt"), Limit, TEXT("0")), [&] {
                auto* Index = G.Calc(TEXT("Subtract_IntInt"), Limit, TEXT("1"));
                const auto Changed = [&](const TCHAR* Lookup) {
                    auto* Before = Port(G.Local(Lookup, {{TEXT("At"), Start}}), TEXT("Result"));
                    auto* After = Port(G.Local(Lookup, {{TEXT("At"), End}}), TEXT("Result"));
                    return G.Calc(TEXT("Greater_IntInt"), After, Before);
                };
                auto* Rebound = Changed(TEXT("FindLife"));
                G.If(Rebound, [&] { Rect(X, TEXT("0"), TEXT("2"), TEXT("49"), Accent.ToString()); });
                for (bool Medical : {true, false})
                {
                    auto* Prev = Medical ? TEXT("HpPoint") : TEXT("ShieldPoint");
                    const auto Color = (Medical ? HealthColor : ShieldColor).ToString();
                    auto* Pool = Component(G, TEXT("Vitals"), Index, Medical ? TEXT("Y") : TEXT("Z"));
                    auto* Max = G.Calc(TEXT("FMax"), G.Get(Medical ? TEXT("HpHigh") : TEXT("ShieldHigh")), TEXT("1"));
                    auto* Height = G.Calc(TEXT("Multiply_FloatFloat"), TEXT("20"), G.Calc(TEXT("Divide_FloatFloat"), Pool, Max));
                    auto* Top = G.Calc(TEXT("Subtract_FloatFloat"), Medical ? TEXT("21") : TEXT("47"), Height);
                    auto* Connect = G.Calc(TEXT("Greater_IntInt"), Cell, TEXT("0"));
                    G.If(G.Calc(TEXT("BooleanAND"), Connect, Not(G, Rebound)), [&] {
                        auto* Low = G.Calc(TEXT("FMin"), Top, G.Get(Prev));
                        auto* Delta = G.Calc(TEXT("Abs"), G.Calc(TEXT("Subtract_FloatFloat"), Top, G.Get(Prev)));
                        G.If(G.Calc(TEXT("Greater_FloatFloat"), Delta, TEXT("1")), [&] {
                            Rect(X, Low, TEXT("2"), Delta, Color);
                        });
                    });
                    Rect(X, Top, FString::FromInt(CellWidth), TEXT("2"), Color);
                    G.Set(Prev, Top);
                }
                G.If(Changed(TEXT("FindBreak")), [&] {
                    Rect(G.Calc(TEXT("Add_IntInt"), X, TEXT("2")), TEXT("42"), TEXT("4"), TEXT("7"), Ink.ToString());
                });
            });
        });
    });
    // A separate thin lane never competes with the height of a damage stack.
    auto* HasState = G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("States")), TEXT("0"));
    G.If(G.Calc(TEXT("BooleanAND"), G.Get(TEXT("Expanded")), HasState), [&] {
        auto* At = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), Near);
        G.Loop(TEXT("0"), FString::FromInt(BinCount - 1), [&](Pin* Cell) {
            auto* Back = G.Calc(TEXT("Subtract_IntInt"), FString::FromInt(BinCount - 1), Cell);
            auto* End = G.Calc(TEXT("Subtract_FloatFloat"), At, G.Calc(TEXT("Multiply_FloatFloat"), Back, Step));
            auto* Bits = Port(G.Local(TEXT("StateAt"), {{TEXT("At"), End}}), TEXT("Result"));
            auto* X = G.Calc(TEXT("Multiply_IntInt"), Cell, FString::FromInt(CellWidth));
            for (bool Guard : {true, false})
            {
                auto* Mask = G.Calc(TEXT("And_IntInt"), Bits, Guard ? TEXT("3") : TEXT("252"));
                G.If(G.Calc(TEXT("Greater_IntInt"), Mask, TEXT("0")), [&] {
                    auto Tone = Guard ? FLinearColor(.12f, 1.f, .67f) : FLinearColor(.75f, .34f, 1.f);
                    Rect(X, Guard ? TEXT("-8") : TEXT("-4"), FString::FromInt(CellWidth), TEXT("3"), Tone.ToString());
                });
            }
        });
    });
    auto* Mission = G.Get(TEXT("MissionSpan"));
    auto* Ratio = G.Calc(TEXT("Divide_FloatFloat"), FString::FromInt(TrackWidth), Mission);
    auto* Offset = G.Calc(TEXT("Subtract_FloatFloat"), Mission, G.Calc(TEXT("Add_FloatFloat"), Near, Span));
    auto* Rail = G.Get(TEXT("ViewportBar"));
    G.Call(UWidget::StaticClass(), TEXT("SetRenderTranslation"), {{TEXT("Translation"), Point(G.Calc(TEXT("Multiply_FloatFloat"), Offset, Ratio), TEXT("0"))}}, Rail);
    G.Call(UWidget::StaticClass(), TEXT("SetRenderScale"), {{TEXT("Scale"), Point(G.Calc(TEXT("Divide_FloatFloat"), Span, Mission), TEXT("1"))}}, Rail);
    G.Set(TEXT("DownGlyphCount"), TEXT("0"));
    // Preserve the original five-unit tick spacing. Sentinels keep both ends full-size.
    const auto* Marks = TEXT("DownPositions");
    G.Array(TEXT("Array_Clear"), Marks);
    Append(G, Marks, TEXT("-32"));
    G.Loop(TEXT("0"), G.Last(TEXT("DownTimes")), [&](Pin* Index) {
        auto* Age = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), G.At(TEXT("DownTimes"), Index));
        auto* X = G.Calc(TEXT("Multiply_FloatFloat"), G.Calc(TEXT("Subtract_FloatFloat"), Mission, Age), Ratio);
        auto* Gap = G.Calc(TEXT("Subtract_FloatFloat"), X, G.At(Marks, G.Last(Marks)));
        G.If(G.Calc(TEXT("GreaterEqual_FloatFloat"), Gap, TEXT("5")), [&] { Append(G, Marks, X); });
    });
    Append(G, Marks, FString::FromInt(TrackWidth+32));
    // Fit each icon between its visible neighbours and undo the Hub chart's 2.5 x 1.2 stretch.
    G.Loop(TEXT("1"), G.Calc(TEXT("Subtract_IntInt"), G.Last(Marks), TEXT("1")), [&](Pin* Index) {
        auto* X = G.At(Marks, Index);
        auto* Before = G.At(Marks, G.Calc(TEXT("Subtract_IntInt"), Index, TEXT("1")));
        auto* After = G.At(Marks, G.Calc(TEXT("Add_IntInt"), Index, TEXT("1")));
        auto* Space = G.Calc(TEXT("FMin"), G.Calc(TEXT("Subtract_FloatFloat"), X, Before),
                             G.Calc(TEXT("Subtract_FloatFloat"), After, X));
        auto* Aspect = PickNumber(G, G.Get(TEXT("HubReview")), TEXT("0.48"), TEXT("1"));
        auto* Width = G.Calc(TEXT("FMin"), Space, G.Calc(TEXT("Multiply_FloatFloat"), TEXT("18"), Aspect));
        auto* Height = G.Calc(TEXT("Divide_FloatFloat"), Width, Aspect);
        auto* Left = G.Calc(TEXT("Subtract_FloatFloat"), X, G.Calc(TEXT("Multiply_FloatFloat"), Width, TEXT("0.5")));
        auto* Top = G.Calc(TEXT("Subtract_FloatFloat"), TEXT("100"), G.Calc(TEXT("Multiply_FloatFloat"), Height, TEXT("0.5")));
        Rect(Left, Top, Width, Height, Black.ToString());
        Rect(Left, Top, Width, Height, HealthColor.ToString(), true);
    });
    for (bool Down : {false, true})
    {
        const auto* Pool = Down ? TEXT("DownGlyphs") : TEXT("Slices");
        G.Loop(G.Get(Down ? TEXT("DownGlyphCount") : TEXT("SliceCount")), G.Last(Pool), [&](Pin* Index) {
            G.Call(UWidget::StaticClass(), TEXT("SetVisibility"), {{TEXT("InVisibility"), TEXT("Collapsed")}}, G.At(Pool, Index));
        });
    }
    G.Set(TEXT("WaveReady"), TEXT("true"));
}

// Keep the absolute down time separate from the interval's most recent hit.
void RenderTimeline(FRecapGraph& G)
{
    auto* Far = G.Get(TEXT("FarAge"));
    auto* Near = G.Get(TEXT("NearAge"));
    auto* Start = Join(G, TEXT("−"), Number(G, Far));
    auto* End = G.Value(Math::StaticClass(), TEXT("SelectString"),
        {{TEXT("A"), Join(G, TEXT("−"), Number(G, Near))}, {TEXT("B"), TEXT("0")},
         {TEXT("bPickA"), G.Calc(TEXT("Greater_FloatFloat"), Near, TEXT("0"))}});
    auto* Range = Join(G, Join(G, Start, LocalText(G, TEXT("s   →   "), TEXT("秒   →   "))), Join(G, End, LocalText(G, TEXT("s"), TEXT("秒"))));
    auto* Duration = G.Calc(TEXT("Subtract_FloatFloat"), Far, Near);
    Label(G, TEXT("WindowLabel"), Join(G, Number(G, Duration), LocalText(G, TEXT("s"), TEXT("秒"))));
    const auto FatalName = [&](Pin* Raw) {
        // Both faces use 16 pt bold. The folded face keeps space for its class icon.
        auto* Width = G.Value(Math::StaticClass(), TEXT("SelectInt"),
            {{TEXT("A"), TEXT("257")}, {TEXT("B"), TEXT("237")}, {TEXT("bPickA"), G.Get(TEXT("Expanded"))}});
        return FittedName(G, TEXT("LastHit"), RecapName(G, Raw, TEXT("false")), Width);
    };
    G.If(G.Get(TEXT("AtMarker")), [&] {
        auto* Id = G.Get(TEXT("MarkIndex"));
        auto* N = G.Str(TEXT("Conv_IntToString"), {{TEXT("InInt"), G.Calc(TEXT("Add_IntInt"), Id, TEXT("1"))}});
        Label(G, TEXT("LastHitLabel"), Join(G, LocalText(G, TEXT("DOWN #"), TEXT("倒地 #")), N));
        Label(G, TEXT("LastHit"), FatalName(G.At(TEXT("DownNames"), Id)));
    }, [&] {
        G.If(G.Calc(TEXT("Greater_FloatFloat"), Near, TEXT("0")), [&] {
            Label(G, TEXT("LastHitLabel"), LocalText(G, TEXT("INTERVAL"), TEXT("区间")));
            Label(G, TEXT("LastHit"), Range);
        }, [&] {
            Label(G, TEXT("LastHitLabel"), PickText(G, G.Get(TEXT("Browsing")), LocalText(G, TEXT("REVIEW"), TEXT("回顾")), LocalText(G, TEXT("FINAL HIT"), TEXT("致命一击"))));
            Label(G, TEXT("LastHit"), PickText(G, G.Get(TEXT("Browsing")), Range, FatalName(G.Get(TEXT("LastSource")))));
        });
    });
    // The archive opens on a padded chart. Report actual observed time, not the chart width.
    G.If(G.Calc(TEXT("BooleanAND"), G.Get(TEXT("Archived")), G.Calc(TEXT("EqualEqual_FloatFloat"), Duration, G.Get(TEXT("MissionSpan")))), [&] {
        auto* Recorded = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), G.Get(TEXT("JoinedAt")));
        Label(G, TEXT("WindowLabel"), LocalText(G, TEXT("ALL"), TEXT("整局")));
        Label(G, TEXT("LastHitLabel"), LocalText(G, TEXT("RECORDED"), TEXT("记录时长")));
        Label(G, TEXT("LastHit"), Join(G, Number(G, Recorded), LocalText(G, TEXT("s"), TEXT("秒"))));
    });
    G.If(G.Get(TEXT("TimelineOpen")), [&] {
        G.Local(TEXT("DrawWave"));
        Visible(G, TEXT("Timeline"), true, true);
        const auto Position = [&](Pin* Age, const TCHAR* Grip, const TCHAR* Mask, bool Left) {
            auto* Span = G.Get(TEXT("ViewSpan"));
            auto* Relative = G.Calc(TEXT("Subtract_FloatFloat"), Age, G.Get(TEXT("ViewNear")));
            auto* Offset = G.Calc(TEXT("Subtract_FloatFloat"), Span, Relative);
            auto* X = G.Calc(TEXT("Multiply_FloatFloat"), G.Calc(TEXT("Divide_FloatFloat"), Offset, Span), FString::FromInt(TrackWidth));
            auto* Translation = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), X}, {TEXT("Y"), TEXT("0")}});
            G.Call(UWidget::StaticClass(), TEXT("SetRenderTranslation"), {{TEXT("Translation"), Translation}}, G.Get(Grip));
            auto* Width = G.Calc(TEXT("Divide_FloatFloat"), Left ? Offset : Relative, Span);
            auto* Scale = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), Width}, {TEXT("Y"), TEXT("1")}});
            G.Call(UWidget::StaticClass(), TEXT("SetRenderScale"), {{TEXT("Scale"), Scale}}, G.Get(Mask));
        };
        Position(Far, TEXT("StartGrip"), TEXT("BeforeRange"), true);
        Position(Near, TEXT("EndGrip"), TEXT("AfterRange"), false);
    }, [&] { Visible(G, TEXT("Timeline"), false); });
}

// Mod Hub supplies mouse focus. The standalone view requires the saved gesture.
Pin* AltHeld(FRecapGraph& G)
{
    auto* Owner = G.Value(UUserWidget::StaticClass(), TEXT("GetOwningPlayer"), {}, G.Self());
    auto* Held = G.Value(APlayerController::StaticClass(), TEXT("IsInputKeyDown"), {{TEXT("Key"), G.Get(TEXT("InteractKey"))}}, Owner);
    return G.Calc(TEXT("BooleanOR"), G.Get(TEXT("HubActive")), G.Calc(TEXT("BooleanAND"), Held, Not(G, G.Get(TEXT("BlockInput")))));
}

// Snap times to a half second regardless of scale.
Pin* Snap(FRecapGraph& G, Pin* Age)
{
    auto* Steps = G.Calc(TEXT("Round"), G.Calc(TEXT("Divide_FloatFloat"), Age, TimeStep));
    return G.Calc(TEXT("Multiply_FloatFloat"), Steps, TimeStep);
}

// Right-to-left distance from the newest point in either rail.
Pin* CursorRatio(FRecapGraph& G, const TCHAR* Track, Pin* Position = nullptr)
{
    auto* Cursor = Position ? Position : G.Value(UWidgetLayoutLibrary::StaticClass(), TEXT("GetMousePositionOnPlatform"));
    auto* Geometry = G.Value(UWidget::StaticClass(), TEXT("GetCachedGeometry"), {}, G.Get(Track));
    auto* Local = G.Value(USlateBlueprintLibrary::StaticClass(), TEXT("AbsoluteToLocal"),
        {{TEXT("Geometry"), Geometry}, {TEXT("AbsoluteCoordinate"), Cursor}});
    auto* X = Port(G.Call(Math::StaticClass(), TEXT("BreakVector2D"), {{TEXT("InVec"), Local}}), TEXT("X"));
    auto* Pixels = G.Calc(TEXT("Subtract_FloatFloat"), FString::FromInt(TrackWidth + 8), X);
    return G.Calc(TEXT("Divide_FloatFloat"), Pixels, FString::FromInt(TrackWidth));
}

// Keep a viewport of the requested width inside the local mission.
Pin* ClampView(FRecapGraph& G, Pin* Near, Pin* Span)
{
    auto* End = G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("MissionSpan")), Span);
    return G.Value(Math::StaticClass(), TEXT("FClamp"), {{TEXT("Value"), Snap(G, Near)}, {TEXT("Min"), TEXT("0")}, {TEXT("Max"), End}});
}

// Select the viewport, reusing the existing palette and pooled slices.
void SelectScale(FRecapGraph& G, FRecapArg Span, FRecapArg Near)
{
    G.Set(TEXT("NewSpan"), G.Calc(TEXT("FMin"), Span, G.Get(TEXT("MissionSpan"))));
    G.Set(TEXT("NewNear"), Near);
    G.Set(TEXT("ViewNear"), ClampView(G, G.Get(TEXT("NewNear")), G.Get(TEXT("NewSpan"))));
    G.Set(TEXT("ViewSpan"), G.Get(TEXT("NewSpan")));
    G.Set(TEXT("NearAge"), G.Get(TEXT("ViewNear")));
    G.Set(TEXT("FarAge"), G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("ViewNear")), G.Get(TEXT("ViewSpan"))));
    G.Set(TEXT("AtMarker"), TEXT("false"));
    G.Set(TEXT("WaveReady"), TEXT("false"));
    G.Local(TEXT("RenderRecap"));
}

// Center an eight-second selection on a stored down without rounding away the fatal delta.
void JumpToDown(FRecapGraph& G, Pin* Index)
{
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("DownTimes")), TEXT("0")), [&] { G.Return(); });
    auto* Id = G.Value(Math::StaticClass(), TEXT("Clamp"), {{TEXT("Value"), Index}, {TEXT("Min"), TEXT("0")}, {TEXT("Max"), G.Last(TEXT("DownTimes"))}});
    G.Set(TEXT("MarkIndex"), Id);
    auto* Age = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), G.At(TEXT("DownTimes"), G.Get(TEXT("MarkIndex"))));
    G.Set(TEXT("NearAge"), Age);
    G.Set(TEXT("FarAge"), G.Calc(TEXT("Add_FloatFloat"), Age, DefaultWindow));
    G.Set(TEXT("ViewSpan"), History);
    G.Set(TEXT("ViewNear"), ClampView(G, G.Calc(TEXT("Subtract_FloatFloat"), Age, DefaultWindow), G.Get(TEXT("ViewSpan"))));
    G.Set(TEXT("AutoRange"), TEXT("false"));
    G.Set(TEXT("AtMarker"), TEXT("true"));
    G.Set(TEXT("WaveReady"), TEXT("false"));
    G.Local(TEXT("RenderRecap"));
}

// Update the current handle, keeping a nonempty selection on either side.
void Adjust(FRecapGraph& G, bool Start, Pin* Desired)
{
    auto* Field = Start ? TEXT("FarAge") : TEXT("NearAge");
    auto* Age = G.Get(Field);
    FRecapArg Low = Start ? FRecapArg(G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("NearAge")), TimeStep)) : FRecapArg(G.Get(TEXT("ViewNear")));
    FRecapArg High = Start ? FRecapArg(G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("ViewNear")), G.Get(TEXT("ViewSpan")))) : FRecapArg(G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("FarAge")), TimeStep));
    auto* Value = G.Value(Math::StaticClass(), TEXT("FClamp"), {{TEXT("Value"), Desired}, {TEXT("Min"), Low}, {TEXT("Max"), High}});
    G.If(G.Calc(TEXT("NotEqual_FloatFloat"), Age, Value), [&] {
        G.Set(TEXT("AtMarker"), TEXT("false"));
        G.Set(Field, Value);
        G.Local(TEXT("RenderRecap"));
    });
}

// Toggle the available views and mark each new drag as unclaimed.
void TimelineControls(UBlueprint* BP)
{
    for (bool Time : {true, false})
    {
        auto G = RecapFunction(BP, Time ? TEXT("ToggleTimeline") : TEXT("ToggleMode"));
        auto* Field = Time ? TEXT("TimelineOpen") : TEXT("ByKind");
        G.If(AltHeld(G), [&] {
            G.Set(Field, Not(G, G.Get(Field)));
            if (Time) G.If(G.Get(TEXT("Browsing")), [&] {
                G.Set(TEXT("ShowPrefs"), TEXT("false"));
                G.Set(TEXT("DragHud"), TEXT("false"));
            });
            if (!Time) G.Set(TEXT("Drilling"), TEXT("false"));
            if (!Time) G.Set(TEXT("WaveReady"), TEXT("false"));
            G.Local(TEXT("RenderRecap"));
        });
    }
    auto Reset = RecapFunction(BP, TEXT("ResetRange"));
    Reset.Set(TEXT("MarkIndex"), Reset.Last(TEXT("DownTimes")));
    Reset.Set(TEXT("ViewNear"), TEXT("0"));
    Reset.Set(TEXT("ViewSpan"), History);
    Reset.Set(TEXT("WaveReady"), TEXT("false"));
    Reset.Set(TEXT("AtMarker"), TEXT("false"));
    Reset.Set(TEXT("FarAge"), DefaultWindow);
    Reset.Set(TEXT("NearAge"), TEXT("0"));
    Reset.Set(TEXT("DragStart"), TEXT("true"));
    Reset.Local(TEXT("RenderRecap"));
    for (auto* Key : {TEXT("ShortRange"), TEXT("WideRange"), TEXT("AllRange")})
    {
        auto Scale = RecapFunction(BP, Key);
        if (FString(Key) == TEXT("AllRange")) SelectScale(Scale, Scale.Get(TEXT("MissionSpan")), TEXT("0"));
        else SelectScale(Scale, FString(Key) == TEXT("WideRange") ? FString(TEXT("120")) : History, Scale.Get(TEXT("NearAge")));
    }
    for (bool Older : {false, true})
    {
        auto Pick = RecapFunction(BP, Older ? TEXT("OlderDown") : TEXT("NewerDown"));
        if (Older)
        {
            auto* Fresh = Pick.Calc(TEXT("BooleanAND"), Pick.Get(TEXT("Browsing")), Not(Pick, Pick.Get(TEXT("AtMarker"))));
            Pick.If(Fresh, [&] { JumpToDown(Pick, Pick.Get(TEXT("MarkIndex"))); Pick.Return(); });
        }
        JumpToDown(Pick, Pick.Calc(Older ? TEXT("Subtract_IntInt") : TEXT("Add_IntInt"), Pick.Get(TEXT("MarkIndex")), TEXT("1")));
    }
    // Drag the overview to pan the viewport and selection without changing either width.
    auto Begin = RecapFunction(BP, TEXT("StartRail"));
    Begin.Set(TEXT("RailMoved"), TEXT("false"));
    Begin.Set(TEXT("RailPress"), CursorRatio(Begin, TEXT("MissionTrack")));
    Begin.Set(TEXT("RailNear"), Begin.Get(TEXT("ViewNear")));
    auto Move = RecapFunction(BP, TEXT("MoveRail"), {{TEXT("Value"), RecapType(K2::PC_Float)}});
    Move.If(Not(Move, AltHeld(Move)), [&] { Move.Return(); });
    auto* Delta = Move.Calc(TEXT("Subtract_FloatFloat"), CursorRatio(Move, TEXT("MissionTrack")), Move.Get(TEXT("RailPress")));
    auto* Distance = Move.Calc(TEXT("Abs"), Delta);
    auto* Moved = Move.Calc(TEXT("Greater_FloatFloat"), Distance, TEXT("0.009"));
    Move.If(Move.Calc(TEXT("BooleanOR"), Move.Get(TEXT("RailMoved")), Moved), [&] {
        Move.Set(TEXT("RailMoved"), TEXT("true"));
        auto* Width = Move.Get(TEXT("ViewSpan"));
        auto* Shift = Move.Calc(TEXT("Multiply_FloatFloat"), Delta, Move.Get(TEXT("MissionSpan")));
        auto* Target = Move.Calc(TEXT("Add_FloatFloat"), Move.Get(TEXT("RailNear")), Shift);
        Move.Set(TEXT("NewNear"), ClampView(Move, Target, Width));
        auto* Difference = Move.Calc(TEXT("Subtract_FloatFloat"), Move.Get(TEXT("NewNear")), Move.Get(TEXT("ViewNear")));
        Move.If(Move.Calc(TEXT("NotEqual_FloatFloat"), Difference, TEXT("0")), [&] {
            for (auto* Field : {TEXT("FarAge"), TEXT("NearAge")}) Accumulate(Move, Field, Difference);
            Move.Set(TEXT("ViewNear"), Move.Get(TEXT("NewNear")));
            Move.Set(TEXT("WaveReady"), TEXT("false"));
            Move.Set(TEXT("AtMarker"), TEXT("false"));
            Move.Local(TEXT("RenderRecap"));
        });
    });
    auto Rail = RecapFunction(BP, TEXT("SeekMission"));
    Rail.If(Rail.Get(TEXT("RailMoved")), [&] { Rail.Return(); });
    Rail.If(Not(Rail, AltHeld(Rail)), [&] { Rail.Return(); });
    auto* Full = Rail.Get(TEXT("MissionSpan"));
    auto* Age = Rail.Calc(TEXT("Multiply_FloatFloat"), CursorRatio(Rail, TEXT("MissionTrack")), Full);
    Rail.Set(TEXT("MarkerDistance"), Rail.Calc(TEXT("Add_FloatFloat"), Full, Full));
    Rail.Loop(TEXT("0"), Rail.Last(TEXT("DownTimes")), [&](Pin* Index) {
        auto* Mark = Rail.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(Rail), Rail.At(TEXT("DownTimes"), Index));
        auto* Distance = Rail.Calc(TEXT("Abs"), Rail.Calc(TEXT("Subtract_FloatFloat"), Age, Mark));
        Rail.If(Rail.Calc(TEXT("Less_FloatFloat"), Distance, Rail.Get(TEXT("MarkerDistance"))), [&] {
            Rail.Set(TEXT("MarkerDistance"), Distance);
            Rail.Set(TEXT("ClosestMark"), Index);
        });
    });
    auto* MarkerRadius = Rail.Calc(TEXT("Multiply_FloatFloat"), Full, TEXT("0.022"));
    Rail.If(Rail.Calc(TEXT("LessEqual_FloatFloat"), Rail.Get(TEXT("MarkerDistance")), MarkerRadius), [&] {
        JumpToDown(Rail, Rail.Get(TEXT("ClosestMark")));
    }, [&] {
        auto* Width = Rail.Calc(TEXT("FMin"), Rail.Get(TEXT("ViewSpan")), TEXT("120"));
        auto* Center = Rail.Calc(TEXT("Subtract_FloatFloat"), Age, Rail.Calc(TEXT("Multiply_FloatFloat"), Width, TEXT("0.5")));
        SelectScale(Rail, Width, Center);
    });
    auto G = RecapFunction(BP, TEXT("StartDrag"));
    G.Set(TEXT("ChooseHandle"), TEXT("true"));
    G.Set(TEXT("IgnoreDrag"), Not(G, AltHeld(G)));
}

// Preserve the original width, even if the pointer crosses an edge or reverses direction.
void PanSelection(FRecapGraph& G)
{
    auto* Delta = G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("DragAge")), G.Get(TEXT("PressAge")));
    auto* Near = G.Get(TEXT("PressNear"));
    auto* Far = G.Get(TEXT("PressFar"));
    auto* Min = G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("ViewNear")), Near);
    auto* Max = G.Calc(TEXT("Subtract_FloatFloat"), G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("ViewNear")), G.Get(TEXT("ViewSpan"))), Far);
    auto* Shift = G.Value(Math::StaticClass(), TEXT("FClamp"), {{TEXT("Value"), Delta}, {TEXT("Min"), Min}, {TEXT("Max"), Max}});
    auto* Next = G.Calc(TEXT("Add_FloatFloat"), Near, Shift);
    G.If(G.Calc(TEXT("NotEqual_FloatFloat"), Next, G.Get(TEXT("NearAge"))), [&] {
        G.Set(TEXT("AtMarker"), TEXT("false"));
        G.Set(TEXT("FarAge"), G.Calc(TEXT("Add_FloatFloat"), Far, Shift));
        G.Set(TEXT("NearAge"), Next);
        G.Local(TEXT("RenderRecap"));
    });
}

// Use the live position, including on release. UE 4.27's slider reports the previous mouse position.
void MoveHandle(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("MoveHandle"), {{TEXT("Value"), RecapType(K2::PC_Float)}});
    G.If(G.Calc(TEXT("BooleanOR"), G.Get(TEXT("IgnoreDrag")), Not(G, AltHeld(G))), [&] { G.Return(); });
    auto* Offset = G.Calc(TEXT("Multiply_FloatFloat"), CursorRatio(G, TEXT("TimeTrack")), G.Get(TEXT("ViewSpan")));
    auto* Raw = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("ViewNear")), Offset);
    G.Set(TEXT("DragAge"), Snap(G, Raw));
    auto* Age = G.Get(TEXT("DragAge"));
    G.If(G.Get(TEXT("ChooseHandle")), [&] {
        G.Set(TEXT("ChooseHandle"), TEXT("false"));
        auto* Far = G.Get(TEXT("FarAge"));
        auto* Near = G.Get(TEXT("NearAge"));
        G.Set(TEXT("PressAge"), Age);
        G.Set(TEXT("PressFar"), Far);
        G.Set(TEXT("PressNear"), Near);
        // Hit-test the unsnapped position. At minimum width, the middle third still pans.
        auto* Width = G.Calc(TEXT("Subtract_FloatFloat"), Far, Near);
        auto* Edge = G.Calc(TEXT("FMin"), G.Calc(TEXT("Multiply_FloatFloat"), G.Get(TEXT("ViewSpan")), TEXT("0.025")), G.Calc(TEXT("Multiply_FloatFloat"), Width, TEXT("0.33")));
        auto* ToLeft = G.Calc(TEXT("Subtract_FloatFloat"), Far, Raw);
        auto* ToRight = G.Calc(TEXT("Subtract_FloatFloat"), Raw, Near);
        G.Set(TEXT("PanRange"), G.Calc(TEXT("Greater_FloatFloat"), G.Calc(TEXT("FMin"), ToLeft, ToRight), Edge));
        G.If(Not(G, G.Get(TEXT("PanRange"))), [&] {
            G.Set(TEXT("DragStart"), G.Calc(TEXT("LessEqual_FloatFloat"), ToLeft, ToRight));
        });
    });
    G.If(G.Get(TEXT("PanRange")), [&] { PanSelection(G); }, [&] {
        G.If(G.Get(TEXT("DragStart")), [&] { Adjust(G, true, Age); }, [&] { Adjust(G, false, Age); });
    });
}

// Only intercept gestures on the open chart with Alt held. Double clicks are separate Slate events.
void TimelinePointer(UBlueprint* BP, bool Wheel)
{
    auto* OverrideName = Wheel ? TEXT("OnMouseWheel") : TEXT("OnMouseButtonDoubleClick");
    auto* Graph = FBlueprintEditorUtils::CreateNewGraph(BP, OverrideName, UEdGraph::StaticClass(), K2::StaticClass());
    FBlueprintEditorUtils::AddFunctionGraph(BP, Graph, false, UUserWidget::StaticClass());
    TArray<UK2Node_FunctionEntry*> Entries;
    TArray<UK2Node_FunctionResult*> Results;
    Graph->GetNodesOfClass(Entries);
    Graph->GetNodesOfClass(Results);
    check(Entries.Num() == 1 && Results.Num() == 1);
    auto* End = Results[0];
    Port(End, TEXT("execute"))->BreakAllPinLinks();
    FRecapGraph G{BP, Graph, Port(Entries[0], TEXT("then")), {}};
    // Test the event location directly. Hover state can lag by one Slate frame.
    auto* Input = RecapInput(G, Wheel ? TEXT("MouseEvent") : TEXT("InMouseEvent"));
    auto* Position = G.Value(UKismetInputLibrary::StaticClass(), TEXT("PointerEvent_GetScreenSpacePosition"), {{TEXT("Input"), Input}});
    if (Wheel)
    {
        // Consume list gestures even at either end. Never pass them on to zoom or the parent page.
        for (bool Types : {false, true})
        {
            const auto Field = [Types](const TCHAR* Name) { return HubField(Types, Name); };
            G.If(G.Calc(TEXT("BooleanAND"), G.Get(TEXT("HubReview")), G.Get(*Field(TEXT("HubAll")))), [&] {
                const auto Inside = [&](const TCHAR* Name) {
                    auto* Bounds = G.Value(UWidget::StaticClass(), TEXT("GetCachedGeometry"), {}, ScreenItem(G, Name));
                    return G.Value(USlateBlueprintLibrary::StaticClass(), TEXT("IsUnderLocation"),
                                   {{TEXT("Geometry"), Bounds}, {TEXT("AbsoluteCoordinate"), Position}});
                };
                auto* Over = G.Calc(TEXT("BooleanOR"), Inside(*Field(TEXT("ListArea"))), Inside(*Field(TEXT("ListScroll"))));
                G.If(G.Calc(TEXT("BooleanAND"), Over, G.Calc(TEXT("Greater_IntInt"), LastHubOffset(G, Types), TEXT("0"))), [&] {
                    auto* Delta = G.Value(UKismetInputLibrary::StaticClass(), TEXT("PointerEvent_GetWheelDelta"), {{TEXT("Input"), Input}});
                    auto* Step = G.Calc(TEXT("Round"), G.Calc(TEXT("SignOfFloat"), Delta));
                    G.Set(*Field(TEXT("HubOffset")), G.Calc(TEXT("Subtract_IntInt"), G.Get(*Field(TEXT("HubOffset"))), Step));
                    G.Local(*Field(TEXT("RefreshHubRows")));
                    auto* Stop = G.Add<UK2Node_FunctionResult>();
                    Stop->FunctionReference = End->FunctionReference;
                    Stop->AllocateDefaultPins();
                    Link(G.Exec, Port(Stop, TEXT("execute")));
                    Link(G.Value(UWidgetBlueprintLibrary::StaticClass(), TEXT("Handled")), Port(Stop, TEXT("ReturnValue")));
                });
            });
        }
    }
    auto* Geometry = G.Value(UWidget::StaticClass(), TEXT("GetCachedGeometry"), {}, G.Get(TEXT("TimeTrack")));
    auto* Hover = G.Value(USlateBlueprintLibrary::StaticClass(), TEXT("IsUnderLocation"),
        {{TEXT("Geometry"), Geometry}, {TEXT("AbsoluteCoordinate"), Position}});
    auto* Active = G.Calc(TEXT("BooleanAND"), G.Get(TEXT("TimelineOpen")), G.Calc(TEXT("BooleanAND"), Hover, AltHeld(G)));
    if (!Wheel)
    {
        auto* Left = G.Value(UKismetInputLibrary::StaticClass(), TEXT("PointerEvent_IsMouseButtonDown"),
            {{TEXT("Input"), RecapInput(G, TEXT("InMouseEvent"))}, {TEXT("MouseButton"), TEXT("LeftMouseButton")}});
        Active = G.Calc(TEXT("BooleanAND"), Active, Left);
    }
    auto* Branch = G.Add<UK2Node_IfThenElse>();
    Branch->AllocateDefaultPins();
    Link(G.Exec, Port(Branch, TEXT("execute")));
    Link(Active, Port(Branch, TEXT("Condition")));
    Link(Port(Branch, TEXT("else")), Port(End, TEXT("execute")));
    Link(G.Value(UWidgetBlueprintLibrary::StaticClass(), TEXT("Unhandled")), Port(End, TEXT("ReturnValue")));
    G.Exec = Port(Branch, TEXT("then"));
    if (Wheel)
    {
        auto* Delta = G.Value(UKismetInputLibrary::StaticClass(), TEXT("PointerEvent_GetWheelDelta"),
            {{TEXT("Input"), RecapInput(G, TEXT("MouseEvent"))}});
        auto* Ratio = CursorRatio(G, TEXT("TimeTrack"), Position);
        auto* Span = G.Get(TEXT("ViewSpan"));
        auto* Focus = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("ViewNear")), G.Calc(TEXT("Multiply_FloatFloat"), Ratio, Span));
        const auto Distance = [&](const TCHAR* Edge) {
            return G.Calc(TEXT("Abs"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(Edge), Focus));
        };
        auto* Left = Distance(TEXT("FarAge"));
        auto* Right = Distance(TEXT("NearAge"));
        auto* Minimum = G.Calc(TEXT("FMin"), Left, Right);
        G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Minimum, G.Calc(TEXT("Multiply_FloatFloat"), Span, TEXT("0.025"))), [&] {
            auto* Offset = G.Calc(TEXT("Multiply_FloatFloat"), G.Calc(TEXT("SignOfFloat"), Delta), TimeStep);
            G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Left, Right), [&] {
                Adjust(G, true, G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("FarAge")), Offset));
            }, [&] { Adjust(G, false, G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("NearAge")), Offset)); });
        }, [&] {
            auto* Halves = G.Calc(TEXT("FCeil"), G.Calc(TEXT("Divide_FloatFloat"), Span, TEXT("48")));
            auto* Target = G.Value(Math::StaticClass(), TEXT("SelectFloat"), {
                {TEXT("A"), G.Calc(TEXT("Multiply_IntInt"), Halves, History)}, {TEXT("B"), G.Calc(TEXT("Multiply_FloatFloat"), Span, TEXT("2"))},
                {TEXT("bPickA"), G.Calc(TEXT("Greater_FloatFloat"), Delta, TEXT("0"))}});
            auto* Next = G.Calc(TEXT("FMin"), Target, G.Get(TEXT("MissionSpan")));
            G.If(G.Calc(TEXT("NotEqual_FloatFloat"), Span, Next), [&] {
                SelectScale(G, Next, G.Calc(TEXT("Subtract_FloatFloat"), Focus, G.Calc(TEXT("Multiply_FloatFloat"), Ratio, Next)));
            });
        });
    }
    else G.Local(TEXT("ResetRange"));
    auto* Handled = G.Add<UK2Node_FunctionResult>();
    Handled->FunctionReference = End->FunctionReference;
    Handled->AllocateDefaultPins();
    Link(G.Exec, Port(Handled, TEXT("execute")));
    Link(G.Value(UWidgetBlueprintLibrary::StaticClass(), TEXT("Handled")), Port(Handled, TEXT("ReturnValue")));
}
