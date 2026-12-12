// Observe verified player states at the normal sampling cadence, independently of hit attribution.

// Low bits are observed protection, high bits are native affliction flags.
const TCHAR* const StateNames[] = {TEXT("Iron Will"), TEXT("Protected"), TEXT("Frozen"), TEXT("Slow"),
    TEXT("Burn"), TEXT("Poison"), TEXT("Webbed"), TEXT("Electric")};

// Localized state labels are display-only.
const TCHAR* const ChineseStates[] = {TEXT("钢铁意志"), TEXT("保护"), TEXT("冰冻"), TEXT("减速"),
    TEXT("燃烧"), TEXT("中毒"), TEXT("蛛网"), TEXT("触电")};

// Keep the exact stock spelling. The editor stub is never shipped.
UPawnAffliction* EffectAsset(const TCHAR* Name)
{
    const FString Path = FString(TEXT("/Game/GameElements/PawnAffliction/PAF_")) + Name;
    auto* Package = CreatePackage(*Path);
    auto* Effect = NewObject<UPawnAffliction>(Package, *FPackageName::GetLongPackageAssetName(Path), RF_Public | RF_Standalone);
    FAssetRegistryModule::AssetCreated(Effect);
    auto Filename = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
    check(UPackage::SavePackage(Package, Effect, RF_Public | RF_Standalone, *Filename));
    return Effect;
}

// Record transitions only. Never infer a state from a damage class.
void SampleStates(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("SampleStates"));
    auto* Pawn = G.Get(TEXT("TrackedPawn"));
    auto* Effects = G.Get(TEXT("PawnAfflictionComponent"), Pawn, APlayerCharacter::StaticClass());
    const auto Bit = [&](Pin* Test, int32 Index) {
        return G.Value(Math::StaticClass(), TEXT("SelectInt"), {{TEXT("A"), FString::FromInt(1 << Index)},
            {TEXT("B"), TEXT("0")}, {TEXT("bPickA"), Test}});
    };
    auto* Guard = Bit(G.Calc(TEXT("BooleanAND"), G.Get(TEXT("Protected")), Not(G, G.Get(TEXT("WasIron")))), 1);
    auto* Iron = Bit(G.Get(TEXT("WasIron")), 0);
    auto* Frozen = Bit(G.Value(APlayerCharacter::StaticClass(), TEXT("IsFrozen"), {}, Pawn), 2);
    G.Set(TEXT("Flags"), G.Calc(TEXT("Add_IntInt"), Frozen, G.Calc(TEXT("Add_IntInt"), Guard, Iron)));
    G.If(G.Valid(Effects), [&] {
        auto* Mask = G.Get(TEXT("Flags"));
        int32 Index = 3;
        for (auto* Id : {TEXT("Slowed"), TEXT("Fire"), TEXT("Poison"), TEXT("Webbed"), TEXT("Electicity")})
        {
            auto* Test = G.Call(UPawnAfflictionComponent::StaticClass(), TEXT("IsAfflictedBy"), {}, Effects);
            Port(Test, TEXT("Affliction"))->DefaultObject = EffectAsset(Id);
            Mask = G.Calc(TEXT("Add_IntInt"), Mask, Bit(Port(Test, TEXT("ReturnValue")), Index++));
        }
        G.Set(TEXT("Flags"), Mask);
    });
    auto* Flags = G.Get(TEXT("Flags"));
    G.If(G.Calc(TEXT("NotEqual_IntInt"), Flags, G.Get(TEXT("LastFlags"))), [&] {
        G.Set(TEXT("LastFlags"), Flags);
        Append(G, TEXT("States"), G.Value(Math::StaticClass(), TEXT("MakeVector"), {{TEXT("X"), G.Now()}, {TEXT("Y"), Flags}}));
    });
}

// Decode the most recent sampled state at a given world timestamp.
void StateAt(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("StateAt"), {{TEXT("At"), RecapType(K2::PC_Float)}}, RecapType(K2::PC_Int));
    auto* End = Port(G.Local(TEXT("FindState"), {{TEXT("At"), RecapInput(G, TEXT("At"))}}), TEXT("Result"));
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), End, TEXT("0")), [&] { G.Return(TEXT("0")); });
    auto* Id = G.Calc(TEXT("Subtract_IntInt"), End, TEXT("1"));
    G.Return(G.Calc(TEXT("Round"), Component(G, TEXT("States"), Id, TEXT("Y"))));
}

// Present all simultaneous observed flags in the time readout.
void DescribeStates(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("DescribeStates"), {{TEXT("At"), RecapType(K2::PC_Float)}}, RecapType(K2::PC_String));
    auto* Flags = Port(G.Local(TEXT("StateAt"), {{TEXT("At"), RecapInput(G, TEXT("At"))}}), TEXT("Result"));
    G.Set(TEXT("StateText"), TEXT(""));
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(StateNames); ++Index)
    {
        auto* Mask = G.Calc(TEXT("And_IntInt"), Flags, FString::FromInt(1 << Index));
        G.If(G.Calc(TEXT("Greater_IntInt"), Mask, TEXT("0")), [&] {
            G.Set(TEXT("StateText"), Caption(G, {G.Get(TEXT("StateText")), TEXT("  · "), LocalText(G, StateNames[Index], ChineseStates[Index])}));
        });
    }
    G.Return(G.Get(TEXT("StateText")));
}
