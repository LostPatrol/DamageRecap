// A local, whole-mission card. No viewport capture or mutation of the live selection.
using CardRender = UKismetRenderingLibrary;
void AddShareMembers(UBlueprint* BP)
{
    auto Add = [&](const TCHAR* Key, FEdGraphPinType Type) {
        check(FBlueprintEditorUtils::AddMemberVariable(BP, Key, Type));
    };
    Add(TEXT("Settled"), RecapType(K2::PC_Boolean));
    Add(TEXT("ShareDock"), RecapType(K2::PC_Object, USizeBox::StaticClass()));
    Add(TEXT("CardSheet"), RecapType(K2::PC_Object, UTexture2D::StaticClass()));
    Add(TEXT("CardFile"), RecapType(K2::PC_String));
    Add(TEXT("CardBins"), RecapType(K2::PC_Float, nullptr, true));
    Add(TEXT("CardAmounts"), RecapType(K2::PC_Float, nullptr, true));
    Add(TEXT("CardShares"), RecapType(K2::PC_Int, nullptr, true));
    Add(TEXT("CardKeys"), RecapType(K2::PC_Int, nullptr, true));
    Add(TEXT("CardPeak"), RecapType(K2::PC_Float));
    Add(TEXT("CardBest"), RecapType(K2::PC_Int));
    Add(TEXT("CardMap"), RecapType(K2::PC_Int, nullptr, true));
    Add(TEXT("CardIds"), RecapType(K2::PC_Int, nullptr, true));
    Add(TEXT("BadgeSlots"), RecapType(K2::PC_Int, nullptr, true));
    Add(TEXT("CardWave"), RecapType(K2::PC_Float, nullptr, true));
    Add(TEXT("CardTop"), RecapType(K2::PC_Float));
    Add(TEXT("CardPhase"), RecapType(K2::PC_Int));
    Add(TEXT("CardKind"), RecapType(K2::PC_Boolean));
    Add(TEXT("CardTone"), RecapType(K2::PC_Struct, TBaseStructure<FLinearColor>::Get()));
    Add(TEXT("CardValue"), RecapType(K2::PC_Float));
    Add(TEXT("CardPoints"), RecapType(K2::PC_Int));
    Add(TEXT("CardRest"), RecapType(K2::PC_Float));
    Add(TEXT("CardLeft"), RecapType(K2::PC_Int));
    Add(TEXT("CardStamp"), RecapType(K2::PC_Struct, TBaseStructure<FDateTime>::Get()));
}

// The same page can be reparented between EMM and Mod Hub. Inspect its actual host.
void ShareAccess(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("InModHub"), {}, RecapType(K2::PC_Boolean));
    for (auto* Key : {TEXT("Settled"),TEXT("Archived"),TEXT("HubActive"),TEXT("HubReview")})
        G.If(Not(G, G.Get(Key)), [&] { G.Return(TEXT("false")); });
    auto Outer = [&](Pin* Object) { return G.Value(System::StaticClass(), TEXT("GetOuterObject"), {{TEXT("Object"), Object}}); };
    auto* Dock = G.Get(TEXT("ShareDock"));
    G.If(Not(G, G.Valid(Dock)), [&] { G.Return(TEXT("false")); });
    auto* Page = G.Cast(Outer(Outer(Dock)), UWidget::StaticClass());
    G.If(Not(G, G.Valid(Page)), [&] { G.Return(TEXT("false")); });
    auto* Parent = G.Value(UWidget::StaticClass(), TEXT("GetParent"), {}, Page);
    G.If(Not(G, G.Valid(Parent)), [&] { G.Return(TEXT("false")); });
    auto* Host = G.Value(Gameplay::StaticClass(), TEXT("GetObjectClass"), {{TEXT("Object"), Outer(Outer(Parent))}});
    auto* Path = G.Value(System::StaticClass(), TEXT("GetClassDisplayName"), {{TEXT("Class"), Host}});
    G.Return(G.Calc(TEXT("BooleanOR"), EqualText(G, Path, TEXT("ModHub_C")), EqualText(G, Path, TEXT("W_ModHub_C"))));
    CompileRecap(BP);

    auto R = RecapFunction(BP, TEXT("RefreshShare"));
    R.If(Port(R.Local(TEXT("InModHub")), TEXT("Result")), [&] {
        ScreenShow(R, TEXT("ShareGroup"), TEXT("SelfHitTestInvisible"));
        ScreenText(R, TEXT("SaveLabel"), LocalText(R, TEXT("Save mission PNG"), TEXT("生成整局分享图")));
    }, [&] { ScreenShow(R, TEXT("ShareGroup"), TEXT("Collapsed")); });
}

// Each distinct visible source gets one slot. Combine nicknames before ranking.
void CardStats(UBlueprint* BP)
{
    TArray<FString> Keys;
    check(FFileHelper::LoadFileToStringArray(Keys, *(FPaths::ProjectDir() / TEXT("ShareKeys.txt"))));
    auto Key = RecapFunction(BP, TEXT("PublicSource"), {{TEXT("Raw"), RecapType(K2::PC_String)}}, RecapType(K2::PC_Int));
    auto* Raw = RecapInput(Key, TEXT("Raw"));
    auto* Player = Port(Key.Array(TEXT("Array_Contains"), TEXT("PlayerNames"), {{TEXT("ItemToFind"), Raw}}), TEXT("ReturnValue"));
    Key.If(Key.Calc(TEXT("BooleanAND"), Player, Not(Key, Key.Get(TEXT("CardKind")))), [&] { Key.Return(FString::FromInt(Keys.Find(TEXT("Friendly fire")))); });
    for (int32 i = 13; i < Keys.Num(); ++i)
        Key.If(EqualText(Key, Raw, *Keys[i]), [&] { Key.Return(FString::FromInt(i)); });
    Key.Return(TEXT("5"));
    CompileRecap(BP);

    // Keep public labels and original palette indices separate. Several players
    // can share one public row while the review itself remains unmodified.
    for (bool Types : {false, true})
    {
        auto G = RecapFunction(BP, Types ? TEXT("CountKinds") : TEXT("CountSources"));
        auto* Names = Types ? TEXT("Kinds") : TEXT("Sources");
        auto* Ids = Types ? TEXT("KindIds") : TEXT("SourceIds");
        G.Set(TEXT("CardKind"), Types ? TEXT("true") : TEXT("false"));
        for (auto* Field : {TEXT("CardAmounts"),TEXT("CardKeys"),TEXT("CardMap"),TEXT("CardIds")})
            G.Array(TEXT("Array_Clear"), Field);
        G.Loop(TEXT("0"), G.Last(Names), [&](Pin* Id) {
            auto* LabelId = Port(G.Local(TEXT("PublicSource"), {{TEXT("Raw"), G.At(Names, Id)}}), TEXT("Result"));
            auto* Slot = Port(G.Array(TEXT("Array_Find"), TEXT("CardKeys"), {{TEXT("ItemToFind"), LabelId}}), TEXT("ReturnValue"));
            G.If(G.Calc(TEXT("Less_IntInt"), Slot, TEXT("0")), [&] {
                Append(G, TEXT("CardKeys"), LabelId);
                Append(G, TEXT("CardIds"), Id);
                Append(G, TEXT("CardAmounts"), TEXT("0"));
            });
            Append(G, TEXT("CardMap"), Slot);
        });
        const auto Cells = FString::FromInt(BinCount);
        if (!Types)
        {
            G.Set(TEXT("CardPeak"), TEXT("0"));
            for (auto* Field : {TEXT("CardWave"), TEXT("CardBins")}) G.Array(TEXT("Array_Clear"), Field);
            G.Array(TEXT("Array_Resize"), TEXT("CardBins"), {{TEXT("Size"), Cells}});
            auto* Size = G.Calc(TEXT("Multiply_IntInt"), G.Length(TEXT("CardKeys")), Cells);
            G.Array(TEXT("Array_Resize"), TEXT("CardWave"), {{TEXT("Size"), Size}});
        }
        G.Loop(TEXT("0"), G.Last(TEXT("Losses")), [&](Pin* I) {
            auto* Slot = G.At(TEXT("CardMap"), G.At(Ids, I));
            auto* Damage = G.Calc(TEXT("Add_FloatFloat"), Component(G, TEXT("Losses"), I, TEXT("Y")), Component(G, TEXT("Losses"), I, TEXT("Z")));
            auto Accumulate = [&](const TCHAR* Field, Pin* Index) {
                G.Put(Field, Index, G.Calc(TEXT("Add_FloatFloat"), G.At(Field, Index), Damage));
            };
            Accumulate(TEXT("CardAmounts"), Slot);
            if (Types) return;
            auto* Start = G.Get(TEXT("JoinedAt"));
            auto* Duration = G.Calc(TEXT("FMax"), TEXT("0.01"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("BrowseTime")), Start));
            auto* Time = G.Calc(TEXT("Subtract_FloatFloat"), Component(G, TEXT("Losses"), I, TEXT("X")), Start);
            auto* At = G.Calc(TEXT("Divide_FloatFloat"), G.Calc(TEXT("Multiply_FloatFloat"), Time, Cells), Duration);
            auto* Bin = G.Calc(TEXT("Min"), FString::FromInt(BinCount-1), G.Calc(TEXT("Max"), TEXT("0"), G.Calc(TEXT("FTrunc"), At)));
            Accumulate(TEXT("CardBins"), Bin);
            Accumulate(TEXT("CardWave"), StackIndex(G, Bin, Slot));
            G.Set(TEXT("CardPeak"), G.Calc(TEXT("FMax"), G.Get(TEXT("CardPeak")), G.At(TEXT("CardBins"), Bin)));
        });
    }
}

// Author a single Canvas pass. All coordinates are independent of viewport DPI.
struct FCardPainter
{
    FRecapGraph& G;
    Pin* Canvas;

    Pin* XY(FRecapArg X, FRecapArg Y)
    {
        return G.Value(Math::StaticClass(), TEXT("MakeVector2D"), {{TEXT("X"), X}, {TEXT("Y"), Y}});
    }
    Pin* Plus(FRecapArg A, FRecapArg B) { return G.Calc(TEXT("Add_FloatFloat"), A, B); }
    Pin* Times(FRecapArg A, FRecapArg B) { return G.Calc(TEXT("Multiply_FloatFloat"), A, B); }
    Pin* Ratio(FRecapArg A, FRecapArg B) { return G.Calc(TEXT("Divide_FloatFloat"), A, B); }
    Pin* Digits(Pin* Value) { return G.Str(TEXT("Conv_IntToString"), {{TEXT("InInt"), Value}}); }

    void Tile(Pin* Pos, Pin* Size, Pin* UV, Pin* Span, FRecapArg Color, bool Solid = false,
              Pin* Texture = nullptr, FRecapArg Rotation = TEXT("0"))
    {
        auto* Draw = G.Call(UCanvas::StaticClass(), TEXT("K2_DrawTexture"), {
            {TEXT("ScreenPosition"), Pos}, {TEXT("ScreenSize"), Size}, {TEXT("CoordinatePosition"), UV}, {TEXT("CoordinateSize"), Span},
            {TEXT("RenderColor"), Color}, {TEXT("Rotation"), Rotation}, {TEXT("PivotPoint"), XY(TEXT("0.5"), TEXT("0.5"))},
            {TEXT("BlendMode"), Solid ? TEXT("BLEND_Opaque") : TEXT("BLEND_Translucent")}}, Canvas);
        if (!Solid) Link(Texture ? Texture : G.Get(TEXT("CardSheet")), Port(Draw, TEXT("RenderTexture")));
    }

    void Box(FRecapArg X, FRecapArg Y, FRecapArg W, FRecapArg H, FRecapArg Color)
    {
        Tile(XY(X,Y), XY(W,H), XY(TEXT("0"),TEXT("0")), XY(TEXT("1"),TEXT("1")), Color, true);
    }

    void Label(FRecapArg Index, int X, FRecapArg Y, const FLinearColor& Color, bool Small = false)
    {
        auto* Cell = Plus(Times(Index, TEXT("2")), PickNumber(G, G.Get(TEXT("Chinese")), TEXT("1"), TEXT("0")));
        auto* Row = G.Calc(TEXT("FTrunc"), Ratio(Cell, TEXT("4")));
        auto* Col = G.Calc(TEXT("Percent_IntInt"), G.Calc(TEXT("FTrunc"), Cell), TEXT("4"));
        Tile(XY(FString::FromInt(X), Y), Small ? XY(TEXT("300"), TEXT("30")) : XY(TEXT("360"),TEXT("36")),
             XY(Times(Col, TEXT("0.25")), Ratio(Plus(TEXT("1236"), Times(Row, TEXT("36"))), TEXT("4096"))),
             XY(TEXT("0.25"), Ratio(TEXT("36"),TEXT("4096"))), Color.ToString());
    }

    void Write(FRecapArg Line, int X, FRecapArg Y, int Step, FRecapArg Color, bool Right = false, bool Center = false)
    {
        auto* Count = G.Str(TEXT("Len"), {{TEXT("S"), Line}});
        auto* Length = G.Calc(TEXT("Subtract_IntInt"), Count, TEXT("1"));
        G.Loop(TEXT("0"), Length, [&](Pin* I) {
            auto* Char = G.Str(TEXT("GetSubstring"), {{TEXT("SourceString"), Line}, {TEXT("StartIndex"), I}, {TEXT("Length"), TEXT("1")}});
            auto* Digit = G.Str(TEXT("FindSubstring"), {{TEXT("SearchIn"), TEXT("0123456789:%")}, {TEXT("Substring"), Char}});
            auto* Offset = Right ? G.Calc(TEXT("Subtract_IntInt"), I, Count) : I;
            // Use 1:1 numerals for the small text. The colon and percent sign
            // share the same cell width, without stretching the digits.
            const int Width = Step > 25 ? 70 : 44;
            const int Height = Step > 25 ? 84 : Step == 25 ? 48 : Step == 20 ? 40 : 34;
            const int Top = Step == 42 ? 3800 : Step == 30 ? 3884 :
                Step == 25 ? 1188 : Step == 20 ? 1148 : Step == 16 ? 1114 : 1080;
            auto* Left = Plus(FString::FromInt(X-(Width-Step)/2), Times(Offset, FString::FromInt(Step)));
            if (Center) Left = Plus(Left, Times(Count, FString::FromInt(-Step/2)));
            auto* U = Plus(Step > 25 ? TEXT("576") : TEXT("0"), Times(Digit, FString::FromInt(Width)));
            Tile(XY(Left, Plus(Y, FString::FromInt((Step*17/10-Height)/2))), XY(FString::FromInt(Width), FString::FromInt(Height)),
                 XY(Ratio(U,TEXT("1440")), Ratio(FString::FromInt(Top),TEXT("4096"))),
                 XY(Ratio(FString::FromInt(Width),TEXT("1440")), Ratio(FString::FromInt(Height),TEXT("4096"))), Color);
        });
    }

    // Reference the stock UI package. Only the editor needs a placeholder.
    void StatIcon(const TCHAR* Name, int X, int Side, const FLinearColor& Tint)
    {
        auto* Draw = G.Call(UCanvas::StaticClass(), TEXT("K2_DrawTexture"), {
            {TEXT("ScreenPosition"), XY(FString::FromInt(X-Side/2), FString::FromInt(139-Side/2))},
            {TEXT("ScreenSize"), XY(FString::FromInt(Side), FString::FromInt(Side))},
            {TEXT("CoordinatePosition"), XY(TEXT("0"), TEXT("0"))},
            {TEXT("CoordinateSize"), XY(TEXT("1"), TEXT("1"))},
            {TEXT("RenderColor"), Tint.ToString()}, {TEXT("BlendMode"), TEXT("BLEND_Translucent")}}, Canvas);
        Port(Draw, TEXT("RenderTexture"))->DefaultObject = StatTexture(Name);
    }

    // Only the owner can appear in the title. Measure with the same runtime font we draw.
    void PlayerTitle()
    {
        const auto Fallback = [&] {
            Tile(XY(TEXT("725"), TEXT("0")), XY(TEXT("365"), TEXT("64")),
                 XY(Ratio(TEXT("725"), TEXT("1440")), Ratio(TEXT("3980"), TEXT("4096"))),
                 XY(Ratio(TEXT("365"), TEXT("1440")), Ratio(TEXT("64"), TEXT("4096"))), FLinearColor::White.ToString());
            G.Return();
        };
        auto* Owner = G.Value(UUserWidget::StaticClass(), TEXT("GetOwningPlayer"), {}, G.Self());
        G.If(Not(G, G.Valid(Owner)), Fallback);
        auto* State = G.Get(TEXT("PlayerState"), Owner, AController::StaticClass());
        G.If(Not(G, G.Valid(State)), Fallback);
        auto* Name = SingleLineName(G, G.Value(APlayerState::StaticClass(), TEXT("GetPlayerName"), {}, State));
        G.If(Not(G, HasText(G, Name)), Fallback);
        // Canvas rasterizes at LegacyFontSize before scaling. Reference the engine faces
        // at card resolution so short names don't enlarge the small HUD glyphs.
        auto* Stock = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
        check(Stock);
        auto* Font = NewObject<UFont>(G.BP->GetOutermost(), TEXT("CardTitleFont"));
        Font->FontCacheType = EFontCacheType::Runtime;
        Font->CompositeFont = Stock->CompositeFont;
        Font->LegacyFontName = TEXT("Bold");
        Font->LegacyFontSize = 20;
        auto* Measure = G.Call(UCanvas::StaticClass(), TEXT("K2_TextSize"),
            {{TEXT("RenderText"), Name}, {TEXT("Scale"), XY(TEXT("1"), TEXT("1"))}}, Canvas);
        Port(Measure, TEXT("RenderFont"))->DefaultObject = Font;
        auto* Bounds = G.Call(Math::StaticClass(), TEXT("BreakVector2D"), {{TEXT("InVec"), Port(Measure, TEXT("ReturnValue"))}});
        auto* W = Port(Bounds, TEXT("X"));
        auto* H = Port(Bounds, TEXT("Y"));
        G.If(G.Calc(TEXT("BooleanOR"), G.Calc(TEXT("LessEqual_FloatFloat"), W, TEXT("0")),
                    G.Calc(TEXT("LessEqual_FloatFloat"), H, TEXT("0"))), Fallback);
        auto* HasIcon = ForEachDwarfIcon(G, G.Get(TEXT("MissionClass")), [&](const FString& Path, FColor Color) {
            auto* Icon = G.Call(UCanvas::StaticClass(), TEXT("K2_DrawTexture"), {
                {TEXT("ScreenPosition"), XY(TEXT("725"), TEXT("15"))},
                {TEXT("ScreenSize"), XY(TEXT("34"), TEXT("34"))},
                {TEXT("CoordinatePosition"), XY(TEXT("0"), TEXT("0"))},
                {TEXT("CoordinateSize"), XY(TEXT("1"), TEXT("1"))},
                {TEXT("RenderColor"), FLinearColor::FromSRGBColor(Color).ToString()},
                {TEXT("BlendMode"), TEXT("BLEND_Translucent")}}, Canvas);
            Port(Icon, TEXT("RenderTexture"))->DefaultObject = StockTexture(Path);
        });
        auto* Left = PickNumber(G, HasIcon, TEXT("768"), TEXT("725"));
        auto* Scale = G.Calc(TEXT("FMin"), Ratio(PickNumber(G, HasIcon, TEXT("399"), TEXT("442")), W), Ratio(TEXT("32"), H));
        auto* Draw = G.Call(UCanvas::StaticClass(), TEXT("K2_DrawText"), {
            {TEXT("RenderText"), Name}, {TEXT("ScreenPosition"), XY(Left, TEXT("32"))},
            {TEXT("Scale"), XY(Scale, Scale)}, {TEXT("RenderColor"), Soft.ToString()},
            {TEXT("ShadowColor"), FLinearColor::Transparent.ToString()}, {TEXT("bCentreY"), TEXT("true")}}, Canvas);
        Port(Draw, TEXT("RenderFont"))->DefaultObject = Font;
    }

    void Summary(Pin* Height)
    {
        Tile(XY(TEXT("0"),TEXT("0")), XY(TEXT("1440"),Height), XY(TEXT("0"),TEXT("0")),
             XY(TEXT("1"),Ratio(Height,TEXT("4096"))), FLinearColor::White.ToString());
        Label(TEXT("9"), 92, TEXT("14"), Black);
        Label(TEXT("0"), 8, TEXT("252"), Soft);
        auto* Total = Plus(G.Get(TEXT("TotalHp")), G.Get(TEXT("TotalShield")));
        auto* Points = Digits(G.Calc(TEXT("Round"), Total));
        G.If(G.Calc(TEXT("Less_FloatFloat"), Total, TEXT("99999.5")), [&] { Write(Points, 188, TEXT("176"), 42, Ink.ToString(), false, true); },
            [&] { Write(Points, 188, TEXT("187"), 30, Ink.ToString(), false, true); });
        StatIcon(TEXT("Icon_Health"), 418, 44, HealthColor);
        StatIcon(TEXT("Icon_Shield"), 762, 44, ShieldColor);
        StatIcon(TEXT("Icon_Dwarf_Down"), 1108, 44, Accent);
        Label(TEXT("1"), 453, TEXT("121"), Soft);
        Label(TEXT("2"), 796, TEXT("121"), Soft);
        Label(TEXT("3"), 1140, TEXT("121"), Soft);
        Write(Digits(G.Calc(TEXT("Round"), G.Get(TEXT("TotalHp")))), 695, TEXT("118"), 25, HealthColor.ToString(), true);
        Write(Digits(G.Calc(TEXT("Round"), G.Get(TEXT("TotalShield")))), 1045, TEXT("118"), 25, ShieldColor.ToString(), true);
        Write(Digits(G.Length(TEXT("DownTimes"))), 1384, TEXT("118"), 25, Accent.ToString(), true);
        Label(TEXT("4"), 429, TEXT("202"), Accent);
        auto* Span = G.Calc(TEXT("Round"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("BrowseTime")), G.Get(TEXT("JoinedAt"))));
        auto* Seconds = G.Calc(TEXT("Percent_IntInt"), Span, TEXT("60"));
        auto* Clock = Caption(G, {Digits(G.Calc(TEXT("Divide_IntInt"), Span, TEXT("60"))), TEXT(":"),
            PickText(G, G.Calc(TEXT("Less_IntInt"), Seconds, TEXT("10")), TEXT("0"), TEXT("")), Digits(Seconds)});
        Write(Clock, 1411, TEXT("15"), 20, Ink.ToString(), true);
        Write(TEXT("0:00"), 376, TEXT("363"), 15, Soft.ToString());
        Write(Clock, 1408, TEXT("363"), 15, Soft.ToString(), true);
        G.Loop(TEXT("0"), FString::FromInt(BinCount-1), [&](Pin* I) {
            G.Set(TEXT("CardTop"), TEXT("352"));
            G.Loop(TEXT("0"), G.Last(TEXT("CardIds")), [&](Pin* Row) {
                auto* N = G.At(TEXT("CardWave"), StackIndex(G, I, Row));
                G.If(G.Calc(TEXT("Greater_FloatFloat"), N, TEXT("0")), [&] {
                    auto* H = G.Calc(TEXT("FMax"), TEXT("1"), Times(TEXT("96"), Ratio(N, G.Get(TEXT("CardPeak")))));
                    G.Set(TEXT("CardTop"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("CardTop")), H));
                    Box(Plus(TEXT("378"), Times(TEXT("21.5"), I)), G.Get(TEXT("CardTop")), TEXT("18"), H,
                        G.At(TEXT("SourceColors"), G.At(TEXT("CardIds"), Row)));
                });
            });
        });
    }

    void Badge(int X, Pin* Y, Pin* Id, bool Types, Pin* Fold)
    {
        auto* Tone = G.Get(TEXT("CardTone"));
        auto Cell = [&](FRecapArg Slot) {
            auto* U = Plus(TEXT("320"), Times(TEXT("48"), G.Calc(TEXT("Percent_IntInt"), Slot, TEXT("5"))));
            auto* V = Plus(TEXT("3800"), Times(TEXT("48"), G.Calc(TEXT("Divide_IntInt"), Slot, TEXT("5"))));
            Tile(XY(FString::FromInt(X), Y), XY(TEXT("48"),TEXT("48")), XY(Ratio(U,TEXT("1440")),Ratio(V,TEXT("4096"))),
                 XY(Ratio(TEXT("48"),TEXT("1440")), Ratio(TEXT("48"),TEXT("4096"))), Tone);
        };
        auto Stock = [&] {
            auto* Art = G.At(Types ? TEXT("PaletteIcons") : TEXT("SourceIcons"), Id);
            G.If(G.Valid(Art), [&] {
                Tile(XY(FString::FromInt(X+5), Plus(Y,TEXT("5"))), XY(TEXT("38"),TEXT("38")),
                     XY(TEXT("0"),TEXT("0")), XY(TEXT("1"),TEXT("1")), Tone, false, Art);
            }, [&] { Cell(TEXT("19")); });
        };
        G.If(Fold, [&] { Cell(TEXT("21")); }, [&] {
            if (Types) { Stock(); return; }
            auto* Index = G.At(TEXT("SourceBadges"), Id);
            G.If(G.Calc(TEXT("GreaterEqual_IntInt"), Index, TEXT("0")), [&] { Cell(G.At(TEXT("BadgeSlots"), Index)); }, Stock);
        });
    }

    void Ranking(bool Types)
    {
        const int X = Types ? 736 : 32;
        Label(Types ? TEXT("8") : TEXT("7"), X+26, TEXT("447"), Accent);
        Label(TEXT("10"), X+213, TEXT("447"), Soft);
        Label(TEXT("11"), X+431, TEXT("447"), Soft);
        auto* Total = Plus(G.Get(TEXT("TotalHp")), G.Get(TEXT("TotalShield")));
        auto* Limit = G.Calc(TEXT("Min"), G.Length(TEXT("CardKeys")), FString::FromInt(DetailRows));
        G.Set(TEXT("CardRest"), Total);
        G.Set(TEXT("CardLeft"), TEXT("100"));
        G.Set(TEXT("CardPhase"), TEXT("0"));
        G.If(G.Calc(TEXT("LessEqual_FloatFloat"), Total, TEXT("0")), [&] {
            Label(TEXT("6"), X+24, TEXT("531"), Soft);
            G.Return();
        });
        G.Loop(TEXT("0"), G.Calc(TEXT("Subtract_IntInt"), Limit, TEXT("1")), [&](Pin* Row) {
            auto* Max = G.Call(Math::StaticClass(), TEXT("MaxOfFloatArray"), {{TEXT("FloatArray"), G.Get(TEXT("CardAmounts"))}});
            G.Set(TEXT("CardBest"), Port(Max, TEXT("IndexOfMaxValue")));
            auto* Best = G.Get(TEXT("CardBest"));
            auto* Id = G.At(TEXT("CardIds"), Best);
            auto* Fold = G.Calc(TEXT("BooleanAND"), G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("CardKeys")), Limit),
                G.Calc(TEXT("EqualEqual_IntInt"), Row, FString::FromInt(DetailRows-1)));
            auto* Y = Plus(TEXT("512"), Times(Row, TEXT("80")));
            G.If(Fold, [&] {
                G.Set(TEXT("CardTone"), OtherColor.ToString());
                G.Set(TEXT("CardValue"), G.Get(TEXT("CardRest")));
                G.Set(TEXT("CardPoints"), G.Get(TEXT("CardLeft")));
                Label(TEXT("12"), X+66, Plus(Y,TEXT("9")), Ink, true);
            }, [&] {
                G.Set(TEXT("CardTone"), G.At(Types ? TEXT("PaletteColors") : TEXT("SourceColors"), Id));
                G.Set(TEXT("CardValue"), G.At(TEXT("CardAmounts"), Best));
                G.Set(TEXT("CardPoints"), G.At(TEXT("CardShares"), Best));
                Label(G.At(TEXT("CardKeys"), Best), X+66, Plus(Y,TEXT("9")), Ink, true);
            });
            auto* Tone = G.Get(TEXT("CardTone"));
            auto* Amount = G.Get(TEXT("CardValue"));
            auto* Share = G.Get(TEXT("CardPoints"));
            Badge(X+7, Y, Id, Types, Fold);
            Write(Digits(G.Calc(TEXT("Round"), Amount)), X+435, Plus(Y,TEXT("10")), 16, Ink.ToString(), true);
            Box(FString::FromInt(X+454), Plus(Y,TEXT("19")), TEXT("108"), TEXT("10"), HubLine.ToString());
            Box(FString::FromInt(X+454), Plus(Y,TEXT("19")), Times(TEXT("108"), Ratio(Amount,Total)), TEXT("10"), Tone);
            Write(Join(G, Digits(Share), TEXT("%")), X+651, Plus(Y,TEXT("10")), 16, Tone, true);
            G.Put(TEXT("CardAmounts"), Best, TEXT("0"));
            G.Set(TEXT("CardLeft"), G.Calc(TEXT("Subtract_IntInt"), G.Get(TEXT("CardLeft")), Share));
            G.Set(TEXT("CardRest"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("CardRest")), Amount));
            if (Types) return;
            auto* End = G.Calc(TEXT("Round"), G.Calc(TEXT("Subtract_FloatFloat"), TEXT("180"),
                Times(TEXT("180"), Ratio(G.Get(TEXT("CardRest")), Total))));
            G.Loop(G.Get(TEXT("CardPhase")), G.Calc(TEXT("Subtract_IntInt"), End, TEXT("1")), [&](Pin* Segment) {
                Tile(XY(TEXT("43"), TEXT("93")), XY(TEXT("290"),TEXT("290")), XY(Ratio(TEXT("3"),TEXT("1440")),Ratio(TEXT("3803"),TEXT("4096"))),
                     XY(Ratio(TEXT("290"),TEXT("1440")), Ratio(TEXT("290"), TEXT("4096"))), Tone, false, nullptr, Times(Segment, TEXT("2")));
            });
            G.Set(TEXT("CardPhase"), End);
        });
    }
};

void MakeShare(UBlueprint* BP)
{
    RecapTexture(TEXT("Share"), 720, 2048);
    ShareAccess(BP);
    CardStats(BP);
    auto Title = RecapFunction(BP, TEXT("PaintCardTitle"), {{TEXT("Surface"), RecapType(K2::PC_Object, UCanvas::StaticClass())}});
    FCardPainter{Title, RecapInput(Title, TEXT("Surface"))}.PlayerTitle();
    Apportion(BP, true);
    CompileRecap(BP);
    for (bool Types : {false, true})
    {
        auto Rows = RecapFunction(BP, Types ? TEXT("PaintKinds") : TEXT("PaintSources"),
            {{TEXT("Surface"), RecapType(K2::PC_Object, UCanvas::StaticClass())}});
        FCardPainter Painter{Rows, RecapInput(Rows, TEXT("Surface"))};
        Painter.Ranking(Types);
    }
    CompileRecap(BP);
    auto G = RecapFunction(BP, TEXT("SaveMissionCard"));
    G.If(Not(G, Port(G.Local(TEXT("InModHub")), TEXT("Result"))), [&] { G.Return(); });
    const auto Failed = [&] { ScreenText(G, TEXT("SaveLabel"), LocalText(G, TEXT("Save failed"), TEXT("图片保存失败"))); };
    auto* Path = G.Value(System::StaticClass(), TEXT("MakeSoftObjectPath"),
        {{TEXT("PathString"), TEXT("/Game/DownedRecapPak/T_Share.T_Share")}});
    auto* Ref = G.Value(System::StaticClass(), TEXT("Conv_SoftObjPathToSoftObjRef"), {{TEXT("SoftObjectPath"), Path}});
    auto* Sheet = G.Value(System::StaticClass(), TEXT("LoadAsset_Blocking"), {{TEXT("Asset"), Ref}});
    G.Set(TEXT("CardSheet"), G.Cast(Sheet, UTexture2D::StaticClass()));
    G.If(Not(G, G.Valid(G.Get(TEXT("CardSheet")))), [&] { Failed(); G.Return(); });
    G.Local(TEXT("CountSources"));
    G.Local(TEXT("ApportionCard"));
    auto* Count = G.Calc(TEXT("Max"), G.Length(TEXT("CardKeys")), G.Length(TEXT("Kinds")));
    auto* Rows = G.Calc(TEXT("Min"), FString::FromInt(DetailRows), G.Calc(TEXT("Max"), TEXT("3"), Count));
    auto* Height = G.Calc(TEXT("Add_IntInt"), TEXT("520"), G.Calc(TEXT("Multiply_IntInt"), TEXT("80"), Rows));
    auto* Target = G.Value(CardRender::StaticClass(), TEXT("CreateRenderTarget2D"),
        {{TEXT("Width"),TEXT("1440")},{TEXT("Height"),Height},{TEXT("Format"),TEXT("RTF_RGBA8_SRGB")}});
    G.If(G.Valid(Target), [&] {
        auto* Begin = G.Call(CardRender::StaticClass(), TEXT("BeginDrawCanvasToRenderTarget"), {{TEXT("TextureRenderTarget"), Target}});
        auto* Canvas = Port(Begin, TEXT("Canvas"));
        FCardPainter Painter{G,Canvas};
        Painter.Summary(Height);
        auto DrawRows = [&](const TCHAR* Name) { G.Local(Name, {{TEXT("Surface"), Canvas}}); };
        DrawRows(TEXT("PaintCardTitle"));
        DrawRows(TEXT("PaintSources"));
        G.Local(TEXT("CountKinds"));
        G.Local(TEXT("ApportionCard"));
        // Reuse the live type palette, restoring the active tab before returning.
        G.If(G.Get(TEXT("ByKind")), [&] { DrawRows(TEXT("PaintKinds")); }, [&] {
            G.Set(TEXT("ByKind"), TEXT("true"));
            G.Local(TEXT("BuildPalette"));
            DrawRows(TEXT("PaintKinds"));
            G.Set(TEXT("ByKind"), TEXT("false"));
            G.Local(TEXT("BuildPalette"));
        });
        G.Call(CardRender::StaticClass(), TEXT("EndDrawCanvasToRenderTarget"), {{TEXT("Context"),Port(Begin,TEXT("Context"))}});
        auto* Folder = Join(G, G.Value(System::StaticClass(), TEXT("GetProjectSavedDirectory")), TEXT("DamageRecap/"));
        G.Set(TEXT("CardStamp"), G.Value(Math::StaticClass(), TEXT("Now")));
        auto* Stamp = G.Call(Math::StaticClass(), TEXT("BreakDateTime"), {{TEXT("InDateTime"), G.Get(TEXT("CardStamp"))}});
        const auto Pad = [&](const TCHAR* Field) {
            auto* N = Port(Stamp, Field);
            return Join(G, PickText(G, G.Calc(TEXT("Less_IntInt"), N, TEXT("10")), TEXT("0"), TEXT("")), Painter.Digits(N));
        };
        G.Set(TEXT("CardFile"), Caption(G, {TEXT("DamageRecap-"), Pad(TEXT("Year")), Pad(TEXT("Month")), Pad(TEXT("Day")), TEXT("-"),
            Pad(TEXT("Hour")), Pad(TEXT("Minute")), Pad(TEXT("Second")), TEXT("-"), Pad(TEXT("Millisecond")), TEXT(".png")}));
        G.Call(CardRender::StaticClass(), TEXT("ExportRenderTarget"), {{TEXT("TextureRenderTarget"), Target},
            {TEXT("FilePath"), Folder}, {TEXT("FileName"), G.Get(TEXT("CardFile"))}});
        G.Call(CardRender::StaticClass(), TEXT("ReleaseRenderTarget2D"), {{TEXT("TextureRenderTarget"),Target}});
        // The exporter returns void. Confirm that the newly written file decodes.
        auto* Check = G.Value(CardRender::StaticClass(), TEXT("ImportFileAsTexture2D"),
            {{TEXT("Filename"), Join(G, Folder, G.Get(TEXT("CardFile")))}});
        G.If(G.Valid(Check), [&] {
            ScreenText(G, TEXT("SaveLabel"), LocalText(G, TEXT("Saved/DamageRecap"), TEXT("已存至 Saved/DamageRecap")));
        }, Failed);
    }, Failed);
    G.Set(TEXT("CardSheet"), TEXT(""));
}
