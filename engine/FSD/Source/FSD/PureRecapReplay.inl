// Replay measured data without changing the selected interval or the live player.

// Cycle 1x, 2x and 0.5x. Speed changes do not invalidate the selected data.
Pin* PlayRate(FRecapGraph& G)
{
    auto* Id = G.Get(TEXT("RateIndex"));
    auto* Faster = PickNumber(G, G.Calc(TEXT("EqualEqual_IntInt"), Id, TEXT("1")), TEXT("2"), TEXT(".5"));
    return PickNumber(G, G.Calc(TEXT("EqualEqual_IntInt"), Id, TEXT("0")), TEXT("1"), Faster);
}

// Keep the playback controls inside the expanded action bar.
void PlayLabels(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("PlayLabels"));
    Label(G, TEXT("PlayButtonText"), PickText(G, G.Get(TEXT("Playing")),
        LocalText(G, TEXT("Pause"), TEXT("暂停")), LocalText(G, TEXT("Play"), TEXT("播放"))));
    Label(G, TEXT("RateButtonText"), Join(G, Number(G, PlayRate(G)), TEXT("×")));
    G.If(G.Get(TEXT("HubReview")), [&] {
        G.If(G.Get(TEXT("Playing")), [&] {
            ScreenShow(G,TEXT("PauseGlyph"),TEXT("HitTestInvisible"));
            ScreenShow(G,TEXT("PlayGlyph"),TEXT("Collapsed"));
        }, [&] {
            ScreenShow(G,TEXT("PlayGlyph"),TEXT("HitTestInvisible"));
            ScreenShow(G,TEXT("PauseGlyph"),TEXT("Collapsed"));
        });
    });
}

// Only touch the playhead and its readout. Look up the preceding half-second for the active group.
void AdvancePlay(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("AdvancePlay"));
    auto* Age = G.Get(TEXT("PlayAge"));
    auto* Near = G.Get(TEXT("NearAge"));
    auto* Far = G.Get(TEXT("FarAge"));
    auto* Delta = G.Calc(TEXT("Subtract_FloatFloat"), G.Now(), G.Get(TEXT("PlayStamp")));
    auto* Next = G.Calc(TEXT("Subtract_FloatFloat"), Age, G.Calc(TEXT("Multiply_FloatFloat"), Delta, PlayRate(G)));
    G.Set(TEXT("PlayAge"), G.Calc(TEXT("FMax"), Near, Next));
    G.Set(TEXT("PlayStamp"), G.Now());
    auto* Offset = G.Calc(TEXT("Subtract_FloatFloat"), Age, G.Get(TEXT("ViewNear")));
    auto* Back = G.Calc(TEXT("Divide_FloatFloat"), Offset, G.Get(TEXT("ViewSpan")));
    auto* X = G.Calc(TEXT("Multiply_FloatFloat"), G.Calc(TEXT("Subtract_FloatFloat"), TEXT("1"), Back), FString::FromInt(TrackWidth));
    auto* Pos = G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), X}});
    auto* Head = G.Get(TEXT("PlayHead"));
    G.Call(UWidget::StaticClass(), TEXT("SetRenderTranslation"), {{TEXT("Translation"), Pos}}, Head);
    Visible(G, TEXT("PlayHead"), true);
    auto* At = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), Age);
    auto* Pools = Port(G.Local(TEXT("ReadPools"), {{TEXT("At"), At}}), TEXT("Result"));
    auto* Flags = Port(G.Local(TEXT("DescribeStates"), {{TEXT("At"), At}}), TEXT("Result"));
    auto* Start = Boundary(G, Far);
    auto* End = Boundary(G, Age);
    G.Local(TEXT("SumRange"), {{TEXT("First"), Start}, {TEXT("Limit"), End}});
    auto* Loss = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("RangeHp")), G.Get(TEXT("RangeShield")));
    G.Set(TEXT("HintText"), Caption(G, {Number(G, G.Calc(TEXT("Subtract_FloatFloat"), TEXT("0"), Age)), LocalText(G, TEXT("s  |  "), TEXT("秒  |  ")), Pools,
        LocalText(G, TEXT("  |  Taken "), TEXT("  |  承伤 ")), Number(G, Loss)}));
    auto* Since = G.Calc(TEXT("FMin"), Far, G.Calc(TEXT("Add_FloatFloat"), Age, TimeStep));
    auto* First = Boundary(G, Since);
    G.Local(TEXT("SumRange"), {{TEXT("First"), First}, {TEXT("Limit"), End}});
    G.Call(UBorder::StaticClass(), TEXT("SetBrushColor"), {{TEXT("InBrushColor"), Ink.ToString()}}, Head);
    G.If(G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("RangeTotals")), TEXT("0")), [&] {
        auto* Max = G.Call(Math::StaticClass(), TEXT("MaxOfFloatArray"), {{TEXT("FloatArray"), G.Get(TEXT("RangeTotals"))}});
        auto* Id = Port(Max, TEXT("IndexOfMaxValue"));
        auto* Value = Port(Max, TEXT("MaxValue"));
        G.If(G.Calc(TEXT("Greater_FloatFloat"), Value, TEXT("0")), [&] {
            G.Set(TEXT("HintText"), Caption(G, {G.Get(TEXT("HintText")), TEXT("  ·  "), FittedName(G, TEXT("Readout"), G.At(TEXT("PaletteLabels"), Id), TEXT("112")), TEXT(" "), Number(G, Value)}));
            G.Call(UBorder::StaticClass(), TEXT("SetBrushColor"), {{TEXT("InBrushColor"), G.At(TEXT("PaletteColors"), Id)}}, Head);
        });
    });
    Label(G, TEXT("Readout"), Join(G, G.Get(TEXT("HintText")), Flags));
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Age, Near), [&] {
        G.Set(TEXT("Playing"), TEXT("false"));
        G.Set(TEXT("HasPlayhead"), TEXT("false"));
        G.Local(TEXT("PlayLabels"));
    });
}

// Pause or resume an active selection. A different selection starts a new replay.
void PlayControls(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("TogglePlay"));
    G.If(Not(G, AltHeld(G)), [&] { G.Return(); });
    G.If(Not(G, G.Get(TEXT("TimelineOpen"))), [&] {
        G.Set(TEXT("TimelineOpen"), TEXT("true"));
        G.Local(TEXT("RenderRecap"));
    });
    G.If(Not(G, G.Get(TEXT("HasPlayhead"))), [&] {
        G.Set(TEXT("PlayAge"), G.Get(TEXT("FarAge")));
        G.Set(TEXT("HasPlayhead"), TEXT("true"));
        G.Set(TEXT("HoverBin"), TEXT("-1"));
    });
    G.Set(TEXT("PlayStamp"), G.Now());
    G.Set(TEXT("Playing"), Not(G, G.Get(TEXT("Playing"))));
    G.Local(TEXT("PlayLabels"));
    auto Rate = RecapFunction(BP, TEXT("ChangeRate"));
    Rate.If(Not(Rate, AltHeld(Rate)), [&] { Rate.Return(); });
    auto* Next = Rate.Calc(TEXT("Add_IntInt"), Rate.Get(TEXT("RateIndex")), TEXT("1"));
    Rate.Set(TEXT("RateIndex"), Rate.Calc(TEXT("Percent_IntInt"), Next, TEXT("3")));
    Rate.Local(TEXT("PlayLabels"));
}
