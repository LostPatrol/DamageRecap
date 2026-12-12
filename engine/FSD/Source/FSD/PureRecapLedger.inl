// Author the short settlement queue and preserve ambiguous shield damage as a separate total.

// Keep losses with insufficient evidence in their own source row.
const TCHAR* const Unknown = TEXT("Unattributed");
// Ignore sub-millipoint pool noise.
const TCHAR* const Epsilon = TEXT("0.001");
// Keep the selection and waveform on the same half-open grid.
constexpr int32 HistorySeconds = 24;
// Number of histogram cells in one second.
constexpr int32 CellsPerSecond = 2;
// All waveform arrays share the same fixed horizontal extent.
constexpr int32 BinCount = HistorySeconds * CellsPerSecond;
// Blueprint literals for the range and its snap interval.
const FString History = FString::FromInt(HistorySeconds);
const FString TimeStep = FString::SanitizeFloat(1.f / CellsPerSecond);
// Start each down with the original eight-second view.
const TCHAR* const DefaultWindow = TEXT("8.0");
// Maximum spacing between a guest notification and nearby pool changes.
const TCHAR* const PacketGap = TEXT("0.095");
// Bound a chain of closely spaced replication events.
const TCHAR* const PacketDuration = TEXT("0.190");
// Allow the final replicated pool and notice to arrive in either order.
const TCHAR* const Settle = TEXT("0.240");
// Allow for centipoint rounding in replicated damage.
const TCHAR* const MatchTolerance = TEXT("0.035");

// Accumulate a value in an existing float member.
void Accumulate(FRecapGraph& G, const TCHAR* Member, FRecapArg Value)
{
    G.Set(Member, G.Calc(TEXT("Add_FloatFloat"), G.Get(Member), Value));
}

// Reset one group without disturbing any already frozen losses.
void ResetPacket(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("ResetPacket"), {{TEXT("At"), RecapType(K2::PC_Float)}});
    G.Set(TEXT("BeforeLastHit"), TEXT("0"));
    G.Set(TEXT("PacketStart"), RecapInput(G, TEXT("At")));
    for (auto* Name : {TEXT("PacketHp"), TEXT("PacketReported")}) G.Set(Name, TEXT("0"));
    for (auto* Name : {TEXT("PacketNames"), TEXT("PacketKinds"), TEXT("PoolIndices"), TEXT("HitIndices")})
        G.Array(TEXT("Array_Clear"), Name);
}

#include "PureRecapIndex.inl"

// Match HP notices to the measured HP stream without moving any loss to the notice time.
void FinishPacket(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("FinishPacket"), {{TEXT("FinalGroup"), RecapType(K2::PC_Boolean)}});
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("PoolIndices")), TEXT("0")), [&] { G.Return(); });
    const auto Common = [&](const TCHAR* Names, const TCHAR* Field) {
        G.Set(Field, Unknown);
        G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(Names), TEXT("1")), [&] {
            G.Set(Field, G.At(Names, TEXT("0")));
        });
    };
    // Each axis may still be known when the other one is ambiguous.
    Common(TEXT("PacketNames"), TEXT("CommonSource"));
    Common(TEXT("PacketKinds"), TEXT("CommonKind"));
    auto* Hp = G.Get(TEXT("PacketHp"));
    auto* Excess = G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("PacketReported")), Hp);
    auto* Matches = G.Calc(TEXT("Less_FloatFloat"), G.Calc(TEXT("Abs"), Excess), MatchTolerance);
    auto* Fatal = G.Calc(TEXT("BooleanAND"), RecapInput(G, TEXT("FinalGroup")),
        G.Calc(TEXT("LessEqual_FloatFloat"), G.Get(TEXT("PreviousHp")), Epsilon));
    auto* Overkill = G.Calc(TEXT("BooleanAND"), Fatal, G.Calc(TEXT("Greater_FloatFloat"), Excess, TEXT("0")));
    auto* Left = G.Calc(TEXT("Greater_FloatFloat"), Hp, G.Get(TEXT("BeforeLastHit")));
    auto* Known = G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("HitIndices")), TEXT("0"));
    G.Set(TEXT("MatchHits"), G.Calc(TEXT("BooleanAND"), G.Calc(TEXT("BooleanAND"), Known, Left),
        G.Calc(TEXT("BooleanOR"), Matches, Overkill)));

    G.Set(TEXT("PoolCursor"), TEXT("0"));
    G.Loop(TEXT("0"), G.Last(TEXT("PoolIndices")), [&](Pin* Index) {
        auto* Change = G.Call(Math::StaticClass(), TEXT("BreakVector"),
            {{TEXT("InVec"), G.At(TEXT("Events"), G.At(TEXT("PoolIndices"), Index))}});
        auto* At = Port(Change, TEXT("X"));
        auto* Lost = Port(Change, TEXT("Y"));
        // Shield-only notices give no per-hit amounts. Use just the known dimensions.
        const auto FreezeCommon = [&](FRecapArg Health) {
            G.Local(TEXT("FreezeLoss"), {{TEXT("At"), At}, {TEXT("Hp"), Health},
                {TEXT("Shield"), Port(Change, TEXT("Z"))}, {TEXT("Source"), G.Get(TEXT("CommonSource"))},
                {TEXT("Kind"), G.Get(TEXT("CommonKind"))}});
        };
        G.If(G.Get(TEXT("MatchHits")), [&] {
            FreezeCommon(TEXT("0"));
            G.Set(TEXT("HitCursor"), TEXT("0"));
            // Intersect cumulative intervals so coalesced or split notifications conserve HP.
            G.Loop(TEXT("0"), G.Last(TEXT("HitIndices")), [&](Pin* Hit) {
                auto* Entry = G.At(TEXT("HitIndices"), Hit);
                auto* Amount = Port(G.Call(Math::StaticClass(), TEXT("BreakVector"),
                    {{TEXT("InVec"), G.At(TEXT("Events"), Entry)}}), TEXT("Y"));
                auto* End = G.Value(Math::StaticClass(), TEXT("SelectFloat"),
                    {{TEXT("A"), Hp}, {TEXT("B"), G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("HitCursor")), Amount)},
                     {TEXT("bPickA"), G.Calc(TEXT("EqualEqual_IntInt"), Hit, G.Last(TEXT("HitIndices")))}});
                auto* High = G.Calc(TEXT("FMin"), End, G.Calc(TEXT("Add_FloatFloat"), G.Get(TEXT("PoolCursor")), Lost));
                auto* Low = G.Calc(TEXT("FMax"), G.Get(TEXT("PoolCursor")), G.Get(TEXT("HitCursor")));
                G.If(G.Calc(TEXT("Greater_FloatFloat"), High, Low), [&] {
                    G.Local(TEXT("FreezeLoss"), {{TEXT("At"), At}, {TEXT("Hp"), G.Calc(TEXT("Subtract_FloatFloat"), High, Low)},
                        {TEXT("Shield"), TEXT("0")}, {TEXT("Source"), G.At(TEXT("EventNames"), Entry)},
                        {TEXT("Kind"), G.At(TEXT("EventKinds"), Entry)}});
                });
                G.Set(TEXT("HitCursor"), End);
            });
            Accumulate(G, TEXT("PoolCursor"), Lost);
        }, [&] { FreezeCommon(Lost); });
    });
}

// Commit a bounded queue once and release all transient hit metadata.
void FlushPending(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("FlushPending"));
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("Events")), TEXT("0")), [&] { G.Return(); });
    auto* Final = G.Calc(TEXT("GreaterEqual_FloatFloat"), G.Get(TEXT("DownedAt")), TEXT("0"));
    G.Local(TEXT("FinishPacket"), {{TEXT("FinalGroup"), Final}});
    for (auto* Field : {TEXT("Events"), TEXT("EventNames"), TEXT("EventKinds")})
        G.Array(TEXT("Array_Clear"), Field);
    G.Local(TEXT("ResetPacket"), {{TEXT("At"), TEXT("-1")}});
}

// Stage pool deltas and nearby metadata separately. Host OnPlayerHit closes exactly one hit.
void RecordEvent(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("RecordEvent"),
        {{TEXT("At"), RecapType(K2::PC_Float)}, {TEXT("Hp"), RecapType(K2::PC_Float)},
         {TEXT("Shield"), RecapType(K2::PC_Float)}, {TEXT("Source"), RecapType(K2::PC_String)},
         {TEXT("Kind"), RecapType(K2::PC_String)}});
    auto* At = RecapInput(G, TEXT("At"));
    auto* Hp = RecapInput(G, TEXT("Hp"));
    auto* Name = RecapInput(G, TEXT("Source"));
    auto* Type = RecapInput(G, TEXT("Kind"));
    auto* Gap = G.Calc(TEXT("Greater_FloatFloat"), G.Calc(TEXT("Subtract_FloatFloat"), At, G.Get(TEXT("PacketEnd"))), PacketGap);
    auto* Full = G.Calc(TEXT("Greater_FloatFloat"), G.Calc(TEXT("Subtract_FloatFloat"), At, G.Get(TEXT("PacketStart"))), PacketDuration);
    G.If(G.Calc(TEXT("BooleanOR"), Gap, Full), [&] { G.Local(TEXT("FlushPending")); });
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("Events")), TEXT("0")), [&] { G.Set(TEXT("PacketStart"), At); });
    G.Set(TEXT("PacketEnd"), At);
    Append(G, TEXT("Events"), G.Value(Math::StaticClass(), TEXT("MakeVector"),
        {{TEXT("X"), At}, {TEXT("Y"), Hp}, {TEXT("Z"), RecapInput(G, TEXT("Shield"))}}));
    Append(G, TEXT("EventNames"), Name);
    Append(G, TEXT("EventKinds"), Type);
    auto* Index = G.Last(TEXT("Events"));
    G.If(HasText(G, Name), [&] {
        Append(G, TEXT("PacketNames"), Name, true);
        Append(G, TEXT("PacketKinds"), Type, true);
        G.If(G.Value(AActor::StaticClass(), TEXT("HasAuthority"), {}, G.Get(TEXT("TrackedPawn"))), [&] {
            // An invulnerable host can still get positive reports without any settled loss.
            G.Local(TEXT("FlushPending"));
        }, [&] {
            G.If(G.Calc(TEXT("Greater_FloatFloat"), Hp, TEXT("0")), [&] {
                G.Set(TEXT("BeforeLastHit"), G.Get(TEXT("PacketReported")));
                Accumulate(G, TEXT("PacketReported"), Hp);
                Append(G, TEXT("HitIndices"), Index);
            });
        });
    }, [&] {
        Append(G, TEXT("PoolIndices"), Index);
        Accumulate(G, TEXT("PacketHp"), Hp);
    });
}
