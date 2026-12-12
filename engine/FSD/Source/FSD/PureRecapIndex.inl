// Index settled losses with cumulative checkpoints, independent of the displayed time scale.

// Checkpoint stride trades a small prefix table for at most two short edge scans.
constexpr int32 PageSize = 16;

// Read a vector component without allocating a second ledger.
Pin* Component(FRecapGraph& G, const TCHAR* Field, FRecapArg Index, const TCHAR* Axis)
{
    return Port(G.Call(Math::StaticClass(), TEXT("BreakVector"), {{TEXT("InVec"), G.At(Field, Index)}}), Axis);
}

// Append one label ID per axis. Checkpoints only include labels that already existed.
void IndexAxis(FRecapGraph& G, bool Types, Pin* Label, Pin* Amount)
{
    const auto* Names = Types ? TEXT("Kinds") : TEXT("Sources");
    const auto* Totals = Types ? TEXT("KindSums") : TEXT("SourceSums");
    const auto* Ids = Types ? TEXT("KindIds") : TEXT("SourceIds");
    // Kismet AddUnique returns INDEX_NONE for existing values. Reuse the actual dictionary index.
    G.Set(TEXT("RecordId"), Port(G.Array(TEXT("Array_Find"), Names, {{TEXT("ItemToFind"), Label}}), TEXT("ReturnValue")));
    auto* Id = G.Get(TEXT("RecordId"));
    G.If(G.Calc(TEXT("Less_IntInt"), Id, TEXT("0")), [&] {
        G.Set(TEXT("RecordId"), G.Length(Names));
        Append(G, Names, Label);
        Append(G, Totals, TEXT("0"));
    });
    Append(G, Ids, Id);
    G.Put(Totals, Id, G.Calc(TEXT("Add_FloatFloat"), G.At(Totals, Id), Amount));
}

// Keep a sparse source × type prefix for drilling into either axis without rescanning the mission.
void IndexPair(FRecapGraph& G, Pin* Hp, Pin* Shield)
{
    auto* Source = G.At(TEXT("SourceIds"), G.Last(TEXT("SourceIds")));
    auto* Kind = G.At(TEXT("KindIds"), G.Last(TEXT("KindIds")));
    auto* Key = G.Value(Math::StaticClass(), TEXT("MakeVector"), {{TEXT("X"), Source}, {TEXT("Y"), Kind}});
    auto* Delta = G.Value(Math::StaticClass(), TEXT("MakeVector"), {{TEXT("X"), Hp}, {TEXT("Y"), Shield}});
    auto* Find = G.Array(TEXT("Array_Find"), TEXT("Pairs"), {{TEXT("ItemToFind"), Key}});
    G.Set(TEXT("PairIndex"), Port(Find, TEXT("ReturnValue")));
    auto* Id = G.Get(TEXT("PairIndex"));
    G.If(G.Calc(TEXT("Less_IntInt"), Id, TEXT("0")), [&] {
        Append(G, TEXT("Pairs"), Key);
        Append(G, TEXT("PairSums"), Delta);
    }, [&] {
        G.Put(TEXT("PairSums"), Id, G.Calc(TEXT("Add_VectorVector"), G.At(TEXT("PairSums"), Id), Delta));
    });
}

// Expire each record once, using the same open-left boundary as the range queries.
void SlideSecond(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("SlideSecond"), {{TEXT("At"), RecapType(K2::PC_Float)}});
    auto* Edge = G.Calc(TEXT("Subtract_FloatFloat"), RecapInput(G, TEXT("At")), TEXT("1"));
    G.Loop(G.Get(TEXT("WindowStart")), G.Last(TEXT("Losses")), [&](Pin* Id) {
        auto* Time = Component(G, TEXT("Losses"), Id, TEXT("X"));
        G.If(G.Calc(TEXT("Greater_FloatFloat"), Time, Edge), [&] { G.Return(); });
        auto* Amount = G.Calc(TEXT("Add_FloatFloat"), Component(G, TEXT("Losses"), Id, TEXT("Y")),
            Component(G, TEXT("Losses"), Id, TEXT("Z")));
        G.Set(TEXT("WindowLoss"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("WindowLoss")), Amount));
        G.Set(TEXT("WindowStart"), G.Calc(TEXT("Add_IntInt"), Id, TEXT("1")));
    });
}

// Count simultaneous pool changes as a sample. A network sample can contain multiple attacks.
void TrackPeaks(FRecapGraph& G, Pin* Time, Pin* Amount)
{
    G.If(G.Calc(TEXT("NotEqual_FloatFloat"), Time, G.Get(TEXT("BatchAt"))), [&] {
        G.Set(TEXT("BatchAt"), Time);
        G.Set(TEXT("BatchLoss"), TEXT("0"));
    });
    G.Local(TEXT("SlideSecond"), {{TEXT("At"), Time}});
    Accumulate(G, TEXT("WindowLoss"), Amount);
    Accumulate(G, TEXT("BatchLoss"), Amount);
    for (bool Window : {true, false})
    {
        auto* Field = Window ? TEXT("PeakSecond") : TEXT("PeakSample");
        auto* Sum = G.Get(Window ? TEXT("WindowLoss") : TEXT("BatchLoss"));
        G.If(G.Calc(TEXT("Greater_FloatFloat"), Sum, G.Get(Field)), [&] {
            G.Set(Field, Sum);
            G.Set(Window ? TEXT("SecondAt") : TEXT("SampleAt"), Time);
        });
    }
}

// Store measured deltas with absolute mission times. Late replication belongs to the down itself.
void FreezeLoss(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("FreezeLoss"),
        {{TEXT("At"), RecapType(K2::PC_Float)}, {TEXT("Hp"), RecapType(K2::PC_Float)},
         {TEXT("Shield"), RecapType(K2::PC_Float)}, {TEXT("Source"), RecapType(K2::PC_String)},
         {TEXT("Kind"), RecapType(K2::PC_String)}});
    auto* Hp = RecapInput(G, TEXT("Hp"));
    auto* Shield = RecapInput(G, TEXT("Shield"));
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), Hp, Shield);
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Total, TEXT("0")), [&] { G.Return(); });
    auto* Down = G.Get(TEXT("DownedAt"));
    auto* At = RecapInput(G, TEXT("At"));
    auto* Time = G.Value(Math::StaticClass(), TEXT("SelectFloat"), {
        {TEXT("A"), G.Calc(TEXT("FMin"), At, Down)}, {TEXT("B"), At},
        {TEXT("bPickA"), G.Calc(TEXT("GreaterEqual_FloatFloat"), Down, TEXT("0"))}});
    Append(G, TEXT("Losses"), G.Value(Math::StaticClass(), TEXT("MakeVector"),
        {{TEXT("X"), Time}, {TEXT("Y"), Hp}, {TEXT("Z"), Shield}}));
    IndexAxis(G, false, RecapInput(G, TEXT("Source")), Total);
    IndexAxis(G, true, RecapInput(G, TEXT("Kind")), Total);
    IndexPair(G, Hp, Shield);
    TrackPeaks(G, Time, Total);
    Accumulate(G, TEXT("TotalHp"), Hp);
    Accumulate(G, TEXT("TotalShield"), Shield);
    // Only an observed HP drop at the current down can supply its final hit.
    auto* Recent = G.Calc(TEXT("GreaterEqual_FloatFloat"), At, G.Calc(TEXT("Subtract_FloatFloat"), Down, Settle));
    auto* Lethal = G.Calc(TEXT("BooleanAND"), Recent, G.Calc(TEXT("GreaterEqual_FloatFloat"), Down, TEXT("0")));
    G.If(G.Calc(TEXT("BooleanAND"), Lethal, G.Calc(TEXT("Greater_FloatFloat"), Hp, TEXT("0"))), [&] {
        G.Set(TEXT("LastSource"), RecapInput(G, TEXT("Source")));
    });
    auto* Offset = G.Calc(TEXT("Percent_IntInt"), G.Length(TEXT("Losses")), FString::FromInt(PageSize));
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), Offset, TEXT("0")), [&] {
        for (bool Types : {false, true})
        {
            auto* Field = Types ? TEXT("KindPrefix") : TEXT("SourcePrefix");
            auto* Totals = Types ? TEXT("KindSums") : TEXT("SourceSums");
            G.Array(TEXT("Array_Append"), Field, {{TEXT("SourceArray"), G.Get(Totals)}});
            Append(G, Types ? TEXT("KindEnds") : TEXT("SourceEnds"), G.Length(Field));
        }
        G.Array(TEXT("Array_Append"), TEXT("PairPrefix"), {{TEXT("SourceArray"), G.Get(TEXT("PairSums"))}});
        Append(G, TEXT("PairEnds"), G.Length(TEXT("PairPrefix")));
        Append(G, TEXT("HpPrefix"), G.Get(TEXT("TotalHp")));
        Append(G, TEXT("ShieldPrefix"), G.Get(TEXT("TotalShield")));
    });
}

// First record strictly after a timestamp. Equal-time deltas always stay together.
void UpperBound(UBlueprint* BP, const TCHAR* Name, const TCHAR* Series, bool Scalar = false)
{
    auto G = RecapFunction(BP, Name, {{TEXT("At"), RecapType(K2::PC_Float)}}, RecapType(K2::PC_Int));
    auto* Low = G.Get(TEXT("SearchLow"));
    auto* High = G.Get(TEXT("SearchHigh"));
    auto* Mid = G.Get(TEXT("SearchMid"));
    G.Set(TEXT("SearchLow"), TEXT("0"));
    G.Set(TEXT("SearchHigh"), G.Length(Series));
    // At most 31 splits for a signed TArray index.
    G.Loop(TEXT("0"), TEXT("30"), [&](Pin*) {
        G.If(G.Calc(TEXT("GreaterEqual_IntInt"), Low, High), [&] { G.Return(Low); });
        G.Set(TEXT("SearchMid"), G.Calc(TEXT("Divide_IntInt"), G.Calc(TEXT("Add_IntInt"), Low, High), TEXT("2")));
        auto* Time = Scalar ? G.At(Series, Mid) : Component(G, Series, Mid, TEXT("X"));
        G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Time, RecapInput(G, TEXT("At"))), [&] {
            G.Set(TEXT("SearchLow"), G.Calc(TEXT("Add_IntInt"), Mid, TEXT("1")));
        }, [&] { G.Set(TEXT("SearchHigh"), Mid); });
    });
    G.Return(Low);
}

// Select one of the two dictionary indices stored in the pair.
Pin* AxisId(FRecapGraph& G, Pin* Kind, Pin* Source)
{
    return G.Value(Math::StaticClass(), TEXT("SelectInt"), {{TEXT("A"), Kind}, {TEXT("B"), Source},
        {TEXT("bPickA"), G.Get(TEXT("ByKind"))}});
}

// Apply one measured contribution, keeping HP, shield and the legend in lockstep.
void AddAmount(FRecapGraph& G, Pin* Source, Pin* Kind, Pin* Hp, Pin* Shield)
{
    auto* Match = G.Calc(TEXT("EqualEqual_IntInt"), G.Get(TEXT("FilterId")), AxisId(G, Source, Kind));
    G.If(G.Calc(TEXT("BooleanOR"), Not(G, G.Get(TEXT("Drilling"))), Match), [&] {
        Accumulate(G, TEXT("RangeHp"), Hp);
        Accumulate(G, TEXT("RangeShield"), Shield);
        auto* Id = AxisId(G, Kind, Source);
        auto* Total = G.Calc(TEXT("Add_FloatFloat"), Hp, Shield);
        G.Put(TEXT("RangeTotals"), Id, G.Calc(TEXT("Add_FloatFloat"), G.At(TEXT("RangeTotals"), Id), Total));
    });
}

// Add the cumulative values through a page boundary with either sign.
void Prefix(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("Prefix"),
        {{TEXT("Page"), RecapType(K2::PC_Int)}, {TEXT("Sign"), RecapType(K2::PC_Float)}});
    auto* Page = RecapInput(G, TEXT("Page"));
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), Page, TEXT("0")), [&] { G.Return(); });
    auto* Index = G.Calc(TEXT("Subtract_IntInt"), Page, TEXT("1"));
    const auto Scaled = [&](Pin* V) { return G.Calc(TEXT("Multiply_FloatFloat"), V, RecapInput(G, TEXT("Sign"))); };
    G.If(G.Get(TEXT("Drilling")), [&] {
        G.Set(TEXT("PageStart"), TEXT("0"));
        G.If(G.Calc(TEXT("Greater_IntInt"), Index, TEXT("0")), [&] {
            G.Set(TEXT("PageStart"), G.At(TEXT("PairEnds"), G.Calc(TEXT("Subtract_IntInt"), Index, TEXT("1"))));
        });
        auto* Start = G.Get(TEXT("PageStart"));
        G.Loop(Start, G.Calc(TEXT("Subtract_IntInt"), G.At(TEXT("PairEnds"), Index), TEXT("1")), [&](Pin* Item) {
            auto* Id = G.Calc(TEXT("Subtract_IntInt"), Item, Start);
            auto* Source = G.Calc(TEXT("Round"), Component(G, TEXT("Pairs"), Id, TEXT("X")));
            auto* Kind = G.Calc(TEXT("Round"), Component(G, TEXT("Pairs"), Id, TEXT("Y")));
            AddAmount(G, Source, Kind, Scaled(Component(G, TEXT("PairPrefix"), Item, TEXT("X"))),
                Scaled(Component(G, TEXT("PairPrefix"), Item, TEXT("Y"))));
        });
        G.Return();
    });
    Accumulate(G, TEXT("RangeHp"), Scaled(G.At(TEXT("HpPrefix"), Index)));
    Accumulate(G, TEXT("RangeShield"), Scaled(G.At(TEXT("ShieldPrefix"), Index)));
    const auto Read = [&](const TCHAR* Ends, const TCHAR* Values) {
        G.Set(TEXT("PageStart"), TEXT("0"));
        G.If(G.Calc(TEXT("Greater_IntInt"), Index, TEXT("0")), [&] {
            G.Set(TEXT("PageStart"), G.At(Ends, G.Calc(TEXT("Subtract_IntInt"), Index, TEXT("1"))));
        });
        auto* Start = G.Get(TEXT("PageStart"));
        G.Loop(Start, G.Calc(TEXT("Subtract_IntInt"), G.At(Ends, Index), TEXT("1")), [&](Pin* Item) {
            auto* Id = G.Calc(TEXT("Subtract_IntInt"), Item, Start);
            G.Put(TEXT("RangeTotals"), Id, G.Calc(TEXT("Add_FloatFloat"), G.At(TEXT("RangeTotals"), Id), Scaled(G.At(Values, Item))));
        });
    };
    G.If(G.Get(TEXT("ByKind")), [&] { Read(TEXT("KindEnds"), TEXT("KindPrefix")); },
        [&] { Read(TEXT("SourceEnds"), TEXT("SourcePrefix")); });
}

// Read exact edge records, including both axes of any split loss.
void Edge(FRecapGraph& G, FRecapArg From, FRecapArg To)
{
    G.Loop(From, G.Calc(TEXT("Subtract_IntInt"), To, TEXT("1")), [&](Pin* I) {
        auto* Hp = Component(G, TEXT("Losses"), I, TEXT("Y"));
        auto* Shield = Component(G, TEXT("Losses"), I, TEXT("Z"));
        AddAmount(G, G.At(TEXT("SourceIds"), I), G.At(TEXT("KindIds"), I), Hp, Shield);
    });
}

// Sum a half-open range of record indices. Work is independent of mission length.
void SumRange(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("SumRange"),
        {{TEXT("First"), RecapType(K2::PC_Int)}, {TEXT("Limit"), RecapType(K2::PC_Int)}});
    auto* First = RecapInput(G, TEXT("First"));
    auto* Limit = RecapInput(G, TEXT("Limit"));
    G.Array(TEXT("Array_Clear"), TEXT("RangeTotals"));
    G.Array(TEXT("Array_Resize"), TEXT("RangeTotals"), {{TEXT("Size"), G.Length(TEXT("PaletteNames"))}});
    G.Set(TEXT("RangeHp"), TEXT("0"));
    G.Set(TEXT("RangeShield"), TEXT("0"));
    const auto Size = FString::FromInt(PageSize);
    auto* Left = G.Calc(TEXT("Divide_IntInt"), G.Calc(TEXT("Add_IntInt"), First, FString::FromInt(PageSize - 1)), Size);
    auto* Right = G.Calc(TEXT("Divide_IntInt"), Limit, Size);
    G.If(G.Calc(TEXT("Greater_IntInt"), Right, Left), [&] {
        G.Local(TEXT("Prefix"), {{TEXT("Page"), Right}, {TEXT("Sign"), TEXT("1")}});
        G.Local(TEXT("Prefix"), {{TEXT("Page"), Left}, {TEXT("Sign"), TEXT("-1")}});
        Edge(G, First, G.Calc(TEXT("Multiply_IntInt"), Left, Size));
        Edge(G, G.Calc(TEXT("Multiply_IntInt"), Right, Size), Limit);
    }, [&] { Edge(G, First, Limit); });
}

// Convert a relative selection boundary to an absolute mission index.
Pin* Boundary(FRecapGraph& G, Pin* Age)
{
    auto* When = G.Calc(TEXT("Subtract_FloatFloat"), ReviewTime(G), Age);
    return Port(G.Local(TEXT("UpperBound"), {{TEXT("At"), When}}), TEXT("Result"));
}

// Keep zero rows out of the ranking and use the same precision as the histogram.
void Snapshot(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("BuildSnapshot"));
    G.If(G.Get(TEXT("AtMarker")), [&] {
        // Reuse the exact timestamp. Reconstructing a distant down from its age can lose a float ULP.
        auto* Time = G.At(TEXT("DownTimes"), G.Get(TEXT("MarkIndex")));
        auto* Start = PickNumber(G, G.Get(TEXT("AutoRange")), G.Get(TEXT("AutoStart")),
            G.Calc(TEXT("Subtract_FloatFloat"), Time, DefaultWindow));
        auto* First = Port(G.Local(TEXT("UpperBound"), {{TEXT("At"), Start}}), TEXT("Result"));
        auto* Limit = Port(G.Local(TEXT("UpperBound"), {{TEXT("At"), Time}}), TEXT("Result"));
        G.Local(TEXT("SumRange"), {{TEXT("First"), First}, {TEXT("Limit"), Limit}});
    }, [&] {
        auto* First = Boundary(G, G.Get(TEXT("FarAge")));
        auto* Limit = Boundary(G, G.Get(TEXT("NearAge")));
        G.Local(TEXT("SumRange"), {{TEXT("First"), First}, {TEXT("Limit"), Limit}});
    });
    G.Set(TEXT("SnapshotHp"), G.Get(TEXT("RangeHp")));
    G.Set(TEXT("SnapshotShield"), G.Get(TEXT("RangeShield")));
    G.Array(TEXT("Array_Clear"), TEXT("SourceNames"));
    G.Array(TEXT("Array_Clear"), TEXT("SourceTotals"));
    G.Loop(TEXT("0"), G.Last(TEXT("RangeTotals")), [&](Pin* Id) {
        auto* Amount = G.At(TEXT("RangeTotals"), Id);
        G.If(G.Calc(TEXT("Greater_FloatFloat"), Amount, TEXT("0")), [&] {
            Append(G, TEXT("SourceNames"), G.At(TEXT("PaletteNames"), Id));
            Append(G, TEXT("SourceTotals"), Amount);
        });
    });
}
