// Fit display names with the game's own Slate font. Keep ledger keys, filters and colors intact.

// Normalize single-line captions only. Plain TextBlocks display punctuation literally.
Pin* SingleLineName(FRecapGraph& G, Pin* Raw)
{
    auto* Line = Raw;
    for (const TCHAR* Break : {TEXT("\r"), TEXT("\n"), TEXT("\t"), TEXT("\u2028"), TEXT("\u2029")})
        Line = G.Str(TEXT("Replace"), {{TEXT("SourceString"), Line}, {TEXT("From"), Break}, {TEXT("To"), TEXT(" ")}});
    // Directional overrides must not reorder a neighboring amount in the readout.
    for (const TCHAR* Control : {TEXT("\u202a"), TEXT("\u202b"), TEXT("\u202c"), TEXT("\u202d"), TEXT("\u202e"),
        TEXT("\u2066"), TEXT("\u2067"), TEXT("\u2068"), TEXT("\u2069")})
        Line = G.Str(TEXT("Replace"), {{TEXT("SourceString"), Line}, {TEXT("From"), Control}, {TEXT("To"), TEXT("")}});
    return G.Str(TEXT("TrimTrailing"), {{TEXT("SourceString"), G.Str(TEXT("Trim"), {{TEXT("SourceString"), Line}})}});
}

// Left counts UTF-16 units on Windows. Never pass half a surrogate pair to Slate.
Pin* NamePrefix(FRecapGraph& G, Pin* Line, Pin* Count)
{
    auto* Last = G.Calc(TEXT("Subtract_IntInt"), Count, TEXT("1"));
    auto* Unit = G.Str(TEXT("GetCharacterAsNumber"), {{TEXT("SourceString"), Line}, {TEXT("Index"), Last}});
    auto* High = G.Value(Math::StaticClass(), TEXT("InRange_IntInt"),
        {{TEXT("Value"), Unit}, {TEXT("Min"), TEXT("55296")}, {TEXT("Max"), TEXT("56319")}});
    auto* Cut = G.Calc(TEXT("BooleanOR"), High, G.Calc(TEXT("EqualEqual_IntInt"), Unit, TEXT("8205"))); // Zero-width joiner.
    auto* Safe = G.Value(Math::StaticClass(), TEXT("SelectInt"), {{TEXT("A"), Last}, {TEXT("B"), Count}, {TEXT("bPickA"), Cut}});
    return G.Str(TEXT("Left"), {{TEXT("SourceString"), Line}, {TEXT("Count"), Safe}});
}

// Measure a single text leaf only on cache misses. Binary search includes the ellipsis width.
void MakeNameFitter(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("FitName"), {{TEXT("Block"), RecapType(K2::PC_Object, UTextBlock::StaticClass())},
        {TEXT("Raw"), RecapType(K2::PC_String)}, {TEXT("Budget"), RecapType(K2::PC_Int)}}, RecapType(K2::PC_String));
    auto* Block = RecapInput(G, TEXT("Block"));
    auto* Raw = RecapInput(G, TEXT("Raw"));
    auto* Width = RecapInput(G, TEXT("Budget"));
    // Each width corresponds to a single font style. Never use the abbreviated text as a key.
    auto* Key = Caption(G, {G.Str(TEXT("Conv_IntToString"), {{TEXT("InInt"), Width}}), TEXT(":"), Raw});
    auto* Index = Port(G.Array(TEXT("Array_Find"), TEXT("FitKeys"), {{TEXT("ItemToFind"), Key}}), TEXT("ReturnValue"));
    G.If(G.Calc(TEXT("GreaterEqual_IntInt"), Index, TEXT("0")), [&] { G.Return(G.At(TEXT("FitValues"), Index)); });

    const auto Fits = [&](Pin* Candidate) {
        auto* TextValue = G.Value(Text::StaticClass(), TEXT("Conv_StringToText"), {{TEXT("InString"), Candidate}});
        G.Call(UTextBlock::StaticClass(), TEXT("SetText"), {{TEXT("InText"), TextValue}}, Block);
        G.Call(UWidget::StaticClass(), TEXT("ForceLayoutPrepass"), {}, Block);
        auto* Size = G.Value(UWidget::StaticClass(), TEXT("GetDesiredSize"), {}, Block);
        auto* X = Port(G.Call(Math::StaticClass(), TEXT("BreakVector2D"), {{TEXT("InVec"), Size}}), TEXT("X"));
        return G.Calc(TEXT("LessEqual_FloatFloat"), X, Width);
    };
    G.Set(TEXT("FitLine"), SingleLineName(G, Raw));
    auto* Line = G.Get(TEXT("FitLine"));
    G.If(Not(G, HasText(G, Line)), [&] { G.Set(TEXT("FitLine"), TEXT("…")); });
    G.Set(TEXT("FitBest"), Line);
    const auto Finish = [&] {
        Append(G, TEXT("FitKeys"), Key);
        Append(G, TEXT("FitValues"), G.Get(TEXT("FitBest")));
        G.Return(G.Get(TEXT("FitBest")));
    };
    G.If(Not(G, Fits(Line)), [&] {
        G.Set(TEXT("FitBest"), TEXT("…"));
        G.Set(TEXT("FitMin"), TEXT("0"));
        G.Set(TEXT("FitMax"), G.Str(TEXT("Len"), {{TEXT("S"), Line}}));
        auto* Low = G.Get(TEXT("FitMin"));
        auto* High = G.Get(TEXT("FitMax"));
        auto* Mid = G.Get(TEXT("FitMid"));
        // The loop bound covers all signed string lengths, normally finishing in a few splits.
        G.Loop(TEXT("0"), TEXT("30"), [&](Pin*) {
            G.If(G.Calc(TEXT("Greater_IntInt"), G.Calc(TEXT("Subtract_IntInt"), High, Low), TEXT("1")), [&] {
                G.Set(TEXT("FitMid"), G.Calc(TEXT("Divide_IntInt"), G.Calc(TEXT("Add_IntInt"), Low, High), TEXT("2")));
                auto* Candidate = Join(G, NamePrefix(G, Line, Mid), TEXT("…"));
                G.If(Fits(Candidate), [&] {
                    G.Set(TEXT("FitBest"), Candidate);
                    G.Set(TEXT("FitMin"), Mid);
                }, [&] { G.Set(TEXT("FitMax"), Mid); });
            }, Finish);
        });
    });
    Finish();
}

// Measure with the actual destination font before the caller writes the finished caption.
Pin* FittedName(FRecapGraph& G, const TCHAR* Field, Pin* Raw, FRecapArg Width)
{
    return Port(G.Local(TEXT("FitName"), {{TEXT("Block"), G.Get(Field)}, {TEXT("Raw"), Raw},
        {TEXT("Budget"), Width}}), TEXT("Result"));
}
