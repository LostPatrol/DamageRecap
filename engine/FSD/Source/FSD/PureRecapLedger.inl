// Author the rolling damage ledger and preserve ambiguous shield damage as a separate total.

// Keep losses with insufficient evidence in their own source row.
const TCHAR* const Unknown = TEXT("Unattributed");
// Ignore sub-millipoint pool noise.
const TCHAR* const Epsilon = TEXT("0.001");
// Seconds of history ending at the first observed down.
const TCHAR* const Window = TEXT("8.0");
// Maximum spacing between a guest notification and nearby pool changes.
const TCHAR* const PacketGap = TEXT("0.095");
// Bound a chain of closely spaced replication events.
const TCHAR* const PacketDuration = TEXT("0.190");
// Allow the final replicated pool and notice to arrive in either order.
const TCHAR* const Settle = TEXT("0.240");
// Allow for centipoint rounding in replicated damage.
const TCHAR* const MatchTolerance = TEXT("0.035");

// Record either a pool change or a hit notice with its optional reported HP amount.
void RecordEvent(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RecordEvent"),
        {{TEXT("At"), RecapType(K2::PC_Float)}, {TEXT("Hp"), RecapType(K2::PC_Float)},
         {TEXT("Shield"), RecapType(K2::PC_Float)}, {TEXT("Source"), RecapType(K2::PC_String)}});
    Append(G, TEXT("Events"), G.Value(Math::StaticClass(), TEXT("MakeVector"),
        {{TEXT("X"), RecapInput(G, TEXT("At"))}, {TEXT("Y"), RecapInput(G, TEXT("Hp"))}, {TEXT("Z"), RecapInput(G, TEXT("Shield"))}}));
    Append(G, TEXT("EventNames"), RecapInput(G, TEXT("Source")));
}

// Remove expired events while retaining the ordering of equally timed hits.
void TrimHistory(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("TrimHistory"), {{TEXT("Cutoff"), RecapType(K2::PC_Float)}});
    G.Set(TEXT("TrimLastIndex"), G.Last(TEXT("Events")));
    G.Loop(TEXT("0"), G.Get(TEXT("TrimLastIndex")), [&](Pin*) {
        auto* At = Port(G.Call(Math::StaticClass(), TEXT("BreakVector"),
            {{TEXT("InVec"), G.At(TEXT("Events"), TEXT("0"))}}), TEXT("X"));
        G.If(G.Calc(TEXT("GreaterEqual_FloatFloat"), At, RecapInput(G, TEXT("Cutoff"))), [&] { G.Return(); });
        G.Array(TEXT("Array_Remove"), TEXT("Events"), {{TEXT("IndexToRemove"), TEXT("0")}});
        G.Array(TEXT("Array_Remove"), TEXT("EventNames"), {{TEXT("IndexToRemove"), TEXT("0")}});
    });
}

// Merge one effective damage amount into the source totals, preserving first occurrence order.
void AddSource(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("AddSource"),
        {{TEXT("Label"), RecapType(K2::PC_String)}, {TEXT("Amount"), RecapType(K2::PC_Float)}});
    auto* Label = RecapInput(G, TEXT("Label"));
    auto* Amount = RecapInput(G, TEXT("Amount"));
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Amount, Epsilon), [&] { G.Return(); });
    G.Set(TEXT("SourceIndex"), Port(G.Array(TEXT("Array_Find"), TEXT("SourceNames"), {{TEXT("ItemToFind"), Label}}), TEXT("ReturnValue")));
    G.If(G.Calc(TEXT("Less_IntInt"), G.Get(TEXT("SourceIndex")), TEXT("0")), [&] {
        Append(G, TEXT("SourceNames"), Label);
        Append(G, TEXT("SourceTotals"), Amount);
    }, [&] {
        G.Put(TEXT("SourceTotals"), G.Get(TEXT("SourceIndex")),
            G.Calc(TEXT("Add_FloatFloat"), G.At(TEXT("SourceTotals"), G.Get(TEXT("SourceIndex"))), Amount));
    });
}

// Accumulate a value in an existing float member.
void Accumulate(FRecapGraph& G, const TCHAR* Member, FRecapArg Value)
{
    G.Set(Member, G.Calc(TEXT("Add_FloatFloat"), G.Get(Member), Value));
}

// Initialize a fresh replication group at the time of its first notice.
void ResetPacket(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("ResetPacket"), {{TEXT("At"), RecapType(K2::PC_Float)}});
    G.Set(TEXT("PacketStart"), RecapInput(G, TEXT("At")));
    for (auto* Name : {TEXT("PacketHp"), TEXT("PacketShield"), TEXT("PacketReported")}) G.Set(Name, TEXT("0"));
    for (auto* Name : {TEXT("PacketNames"), TEXT("HitNames"), TEXT("HitAmounts")}) G.Array(TEXT("Array_Clear"), Name);
}

// Attribute a replication group using measured pools and independently reported HP amounts.
void FinishPacket(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("FinishPacket"), {{TEXT("FinalGroup"), RecapType(K2::PC_Boolean)}});
    auto* Total = G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("PacketHp")), G.Get(TEXT("PacketShield")));
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Total, Epsilon), [&] { G.Return(); });
    Accumulate(G, TEXT("SnapshotHp"), G.Get(TEXT("PacketHp")));
    Accumulate(G, TEXT("SnapshotShield"), G.Get(TEXT("PacketShield")));
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("PacketNames")), TEXT("1")), [&] {
        G.Set(TEXT("LastSource"), G.At(TEXT("PacketNames"), TEXT("0")));
        G.Local(TEXT("AddSource"), {{TEXT("Label"), G.Get(TEXT("LastSource"))}, {TEXT("Amount"), Total}});
        G.Return();
    });
    G.Set(TEXT("LastSource"), Unknown);
    // Guest shield-only notices have no per-source amounts. Never split them by guesswork.
    G.Local(TEXT("AddSource"), {{TEXT("Label"), Unknown}, {TEXT("Amount"), G.Get(TEXT("PacketShield"))}});
    auto* Hp = G.Get(TEXT("PacketHp"));
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Hp, Epsilon), [&] { G.Return(); });
    const auto Unresolved = [&] {
        G.Local(TEXT("AddSource"), {{TEXT("Label"), Unknown}, {TEXT("Amount"), Hp}});
        G.Return();
    };
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("HitNames")), TEXT("0")), Unresolved);
    auto* Last = G.Last(TEXT("HitAmounts"));
    auto* Reported = G.Get(TEXT("PacketReported"));
    auto* Excess = G.Calc(TEXT("Subtract_FloatFloat"), Reported, Hp);
    auto* Matches = G.Calc(TEXT("Less_FloatFloat"), G.Calc(TEXT("Abs"), Excess), MatchTolerance);
    // Only the last positive hit can overkill. Earlier hits must leave actual HP for it.
    auto* Fatal = G.Calc(TEXT("BooleanAND"), RecapInput(G, TEXT("FinalGroup")),
        G.Calc(TEXT("LessEqual_FloatFloat"), G.Get(TEXT("PreviousHp")), Epsilon));
    auto* Overkill = G.Calc(TEXT("BooleanAND"), Fatal, G.Calc(TEXT("Greater_FloatFloat"), Excess, TEXT("0")));
    // Subtract small preceding hits from the real loss, avoiding cancellation on huge overkill.
    auto* Residual = G.Calc(TEXT("Subtract_FloatFloat"), Hp, G.Get(TEXT("BeforeLastHit")));
    G.If(Not(G, G.Calc(TEXT("BooleanOR"), Matches, Overkill)), Unresolved);
    G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Residual, Epsilon), Unresolved);
    G.Loop(TEXT("0"), Last, [&](Pin* Index) {
        auto* Amount = G.Value(Math::StaticClass(), TEXT("SelectFloat"),
            {{TEXT("A"), Residual}, {TEXT("B"), G.At(TEXT("HitAmounts"), Index)},
             {TEXT("bPickA"), G.Calc(TEXT("EqualEqual_IntInt"), Index, Last)}});
        G.Local(TEXT("AddSource"), {{TEXT("Label"), G.At(TEXT("HitNames"), Index)}, {TEXT("Amount"), Amount}});
    });
    G.Set(TEXT("LastSource"), G.At(TEXT("HitNames"), Last));
}

// Fold the rolling ledger into one frozen snapshot.
void Snapshot(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("BuildSnapshot"));
    G.Set(TEXT("SnapshotHp"), TEXT("0"));
    G.Set(TEXT("SnapshotShield"), TEXT("0"));
    G.Set(TEXT("LastSource"), Unknown);
    G.Array(TEXT("Array_Clear"), TEXT("SourceNames"));
    G.Array(TEXT("Array_Clear"), TEXT("SourceTotals"));
    G.Local(TEXT("ResetPacket"), {{TEXT("At"), TEXT("-1")}});
    G.Set(TEXT("PacketEnd"), TEXT("-1"));
    G.Loop(TEXT("0"), G.Last(TEXT("Events")), [&](Pin* Index) {
        auto* Event = G.Call(Math::StaticClass(), TEXT("BreakVector"), {{TEXT("InVec"), G.At(TEXT("Events"), Index)}});
        auto* At = Port(Event, TEXT("X"));
        auto* Hp = Port(Event, TEXT("Y"));
        auto* Shield = Port(Event, TEXT("Z"));
        auto* LongGap = G.Calc(TEXT("Greater_FloatFloat"), G.Calc(TEXT("Subtract_FloatFloat"), At, G.Get(TEXT("PacketEnd"))), PacketGap);
        auto* LongPacket = G.Calc(TEXT("Greater_FloatFloat"), G.Calc(TEXT("Subtract_FloatFloat"), At, G.Get(TEXT("PacketStart"))), PacketDuration);
        G.If(G.Calc(TEXT("BooleanOR"), LongGap, LongPacket), [&] {
            G.Local(TEXT("FinishPacket"), {{TEXT("FinalGroup"), TEXT("false")}});
            G.Local(TEXT("ResetPacket"), {{TEXT("At"), At}});
        });
        G.Set(TEXT("PacketEnd"), At);
        auto* Name = G.At(TEXT("EventNames"), Index);
        G.If(HasText(G, Name), [&] {
            Append(G, TEXT("PacketNames"), Name, true);
            // OnPlayerHit follows both local pool changes, even for two hits in one frame.
            // Its raw value precedes mitigation, so finish using only the measured amounts.
            G.If(G.Value(AActor::StaticClass(), TEXT("HasAuthority"), {}, G.Get(TEXT("TrackedPawn"))), [&] {
                G.Local(TEXT("FinishPacket"), {{TEXT("FinalGroup"), TEXT("false")}});
                G.Local(TEXT("ResetPacket"), {{TEXT("At"), At}});
            });
            G.If(G.Calc(TEXT("Greater_FloatFloat"), Hp, TEXT("0")), [&] {
                G.Set(TEXT("BeforeLastHit"), G.Get(TEXT("PacketReported")));
                Accumulate(G, TEXT("PacketReported"), Hp);
                Append(G, TEXT("HitNames"), Name);
                Append(G, TEXT("HitAmounts"), Hp);
            });
        }, [&] {
            Accumulate(G, TEXT("PacketHp"), Hp);
            Accumulate(G, TEXT("PacketShield"), Shield);
        });
    });
    G.Local(TEXT("FinishPacket"), {{TEXT("FinalGroup"), TEXT("true")}});
}
