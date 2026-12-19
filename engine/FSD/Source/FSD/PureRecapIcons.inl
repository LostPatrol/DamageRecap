// Reference the game's existing square icons without shipping stock assets.

// Supply a tiny editor-only texture so the cooker records the real package reference.
UTexture2D* StockTexture(const FString& Path)
{
    auto* Package = CreatePackage(*Path);
    const FString Name = FPackageName::GetLongPackageAssetName(Path);
    // HUD and share graphs reference the same placeholder during authoring.
    if (auto* Existing = FindObject<UTexture2D>(Package, *Name)) return Existing;
    auto* Icon = NewObject<UTexture2D>(Package, *Name, RF_Public | RF_Standalone);
    const uint8 Pixel[] = {255, 255, 255, 255};
    Icon->Source.Init(1, 1, 1, 1, TSF_BGRA8, Pixel);
    Icon->PostEditChange();
    FAssetRegistryModule::AssetCreated(Icon);
    const auto Filename = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
    check(UPackage::SavePackage(Package, Icon, RF_Public | RF_Standalone, *Filename));
    return Icon;
}

UTexture2D* StatTexture(const TCHAR* Name)
{
    return StockTexture(FString(TEXT("/Game/UI/Art/Icons/Icons_Misc/")) + Name);
}

#include "PureRecapBadges.inl"

// Use the square family icon when the source has no custom mark.
void UseStockIcon(FRecapGraph& G, const FString& Path, FColor Color)
{
    auto* Icon = StockTexture(Path);
    G.Set(TEXT("BaseTone"), FLinearColor::FromSRGBColor(Color).ToString());
    auto* Return = G.Add<UK2Node_FunctionResult>();
    Return->AllocateDefaultPins();
    Return->CreateUserDefinedPin(TEXT("Result"), G.ResultType, EGPD_Input)->DefaultObject = Icon;
    Link(G.Exec, Port(Return, TEXT("execute")));
}

// Match the cleaned damage class names, including aliases that share a single texture.
void PickDamageIcon(FRecapGraph& G, Pin* Label)
{
    // These paths are in the player's stock game. Each icon is referenced only once.
    const FString State = TEXT("/Game/UI/Art/Icons/Icons_Player_State/Player_State_");
    const FString Upgrade = TEXT("/Game/UI/Art/Icons/Icons_Upgrades/Icon_Upgrade_");
    const FString Manual = TEXT("/Game/UI/Menu_MinersManual/Assets/Icons/");
    const auto Match = [&](const FString& Path, FColor Color, std::initializer_list<const TCHAR*> Labels) {
        Pin* Found = nullptr;
        for (auto* Alias : Labels)
        {
            auto* SameName = EqualText(G, Label, Alias);
            Found = Found ? G.Calc(TEXT("BooleanOR"), Found, SameName) : SameName;
        }
        G.If(Found, [&] { UseStockIcon(G, Path, Color); });
    };
    Match(State + TEXT("Poison"), FColor(193, 232, 87), {TEXT("Poison")});
    Match(State + TEXT("Fire"), FColor(255, 103, 61), {TEXT("Burn"), TEXT("Fire"), TEXT("Heat")});
    Match(State + TEXT("Electricity"), FColor(89, 189, 255), {TEXT("Electric"), TEXT("Electricity")});
    Match(State + TEXT("Freeze"), FColor(126, 231, 255), {TEXT("Cold"), TEXT("Ice"), TEXT("Freezing")});
    Match(State + TEXT("Radioactive"), FColor(242, 231, 83), {TEXT("Radiation")});
    Match(State + TEXT("Corrosive"), FColor(91, 226, 149), {TEXT("Corrosive")});
    Match(State + TEXT("Oxygen"), FColor(122, 210, 235), {TEXT("No Oxygen")});
    Match(Upgrade + TEXT("Explosion"), FColor(255, 181, 56), {TEXT("Explosive"), TEXT("Explosion"), TEXT("Event Explosion")});
    Match(Upgrade + TEXT("DamageMelee"), FColor(255, 144, 106), {TEXT("Physical")});
    Match(Upgrade + TEXT("BulletPenetration"), FColor(220, 172, 255), {TEXT("Piercing")});
    Match(Upgrade + TEXT("FallDamage_Resistance"), FColor(255, 142, 100), {TEXT("Falling"), TEXT("Fall damage")});
    Match(Manual + TEXT("Icon_Damage_Type_Kinetic"), FColor(174, 202, 233), {TEXT("Kinetic")});
    Match(Manual + TEXT("Damage_Type_icons/Icon_DamageType_RockpoxInfection"), FColor(255, 201, 84), {TEXT("Infectious")});
}

template<typename Visitor>
Pin* ForEachDwarfIcon(FRecapGraph& G, Pin* Role, Visitor Draw)
{
    Pin* Known = nullptr;
    const auto ClassIcon = [&](const TCHAR* Pawn, const TCHAR* Class, FColor Color) {
        auto* Match = EqualText(G, Role, Pawn);
        Known = Known ? G.Calc(TEXT("BooleanOR"), Known, Match) : Match;
        G.If(Match, [&] {
            Draw(FString(TEXT("/Game/UI/Art/Icons/Icons_Server/ClassIcons_No_Outline/Class_Icon_Without_Outline_")) + Class, Color);
        });
    };
    // Scout's pawn is named Navigator in the shipping game.
    ClassIcon(TEXT("BP_GunnerCharacter"), TEXT("Gunner"), FColor(118, 220, 83));
    ClassIcon(TEXT("BP_EngineerCharacter"), TEXT("Engineer"), FColor(255, 85, 81));
    ClassIcon(TEXT("BP_DrillerCharacter"), TEXT("Driller"), FColor(255, 215, 57));
    ClassIcon(TEXT("BP_NavigatorCharacter"), TEXT("Scout"), FColor(69, 178, 255));
    return Known;
}

// Prefer a recorded teammate's role over coincidentally matching a stock label.
void PickIcon(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("PickIcon"), {{TEXT("Label"), RecapType(K2::PC_String)}},
        RecapType(K2::PC_Object, UTexture2D::StaticClass()));
    auto* Name = RecapInput(G, TEXT("Label"));
    // Retain legible colors for labels without a dedicated emblem.
    G.Set(TEXT("BaseTone"), FLinearColor::FromSRGBColor(FColor(194, 148, 255)).ToString());
    G.If(EqualText(G, Name, Unknown), [&] {
        G.Set(TEXT("BaseTone"), FLinearColor::FromSRGBColor(FColor(198, 211, 222)).ToString());
        G.Return();
    });
    auto* Player = Port(G.Array(TEXT("Array_Find"), TEXT("PlayerNames"), {{TEXT("ItemToFind"), Name}}), TEXT("ReturnValue"));
    auto* PlayerName = G.Calc(TEXT("GreaterEqual_IntInt"), Player, TEXT("0"));
    G.If(G.Calc(TEXT("BooleanAND"), PlayerName, Not(G, G.Get(TEXT("PaletteKind")))), [&] {
        auto* Role = G.At(TEXT("PlayerClasses"), Player);
        ForEachDwarfIcon(G, Role, [&](const FString& Path, FColor Color) {
            UseStockIcon(G, Path, Color);
        });
        G.Return();
    });
    PickDamageIcon(G, Name);
    G.If(G.Get(TEXT("PaletteKind")), [&] { G.Return(); });
    // Match the actual cleaned actor keys. Keep distinct enemies separate in the ledger.
    const FString Folder = TEXT("/Game/UI/Menu_MinersManual/Assets/Icons/Enemy_Family_Icons/Icon_Enemy_");
    const auto Family = [&](const TCHAR* Key, FColor Color, std::initializer_list<const TCHAR*> Aliases = {}) {
        auto* Match = Starts(G, Name, Key);
        for (auto* Alias : Aliases)
            Match = G.Calc(TEXT("BooleanOR"), Match, EqualText(G, Name, Alias));
        G.If(Match, [&] { UseStockIcon(G, Folder + TEXT("Family_") + Key, Color); });
    };
    // Infected variants have their own category, even with a Glyphid or bomber prefix.
    auto* Plague = G.Str(TEXT("Contains"), {{TEXT("SearchIn"), Name}, {TEXT("Substring"), TEXT("Rockpox")}});
    for (auto* Alias : {TEXT("Plague Larva"), TEXT("Plague Shark"), TEXT("Walking Plagueheart")})
        Plague = G.Calc(TEXT("BooleanOR"), Plague, EqualText(G, Name, Alias));
    G.If(Plague, [&] { UseStockIcon(G, Folder + TEXT("Types_Lithophage"), FColor(237, 204, 67)); });

    // Use the mission warnings without their frames, keeping the family colors.
    const FString MapIcons = TEXT("/Game/UI/Art/Icons/Icons_MissionMap/");
    // Share the warning art without merging Spawn and Swarmer loss records.
    auto* Swarm = G.Calc(TEXT("BooleanOR"), Starts(G, Name, TEXT("Glyphid Swarmer")), EqualText(G, Name, TEXT("Glyphid Spawn")));
    G.If(Swarm, [&] {
        UseStockIcon(G, MapIcons + TEXT("MisMap_Mutator_Swarmageddon"), FColor(255, 152, 99));
    });
    G.If(EqualText(G, Name, TEXT("Cave Leech")), [&] {
        UseStockIcon(G, MapIcons + TEXT("Mismap_Warnings/MisMap_Warning_Icon_Single_Cave_Leach_Cluster"), FColor(177, 199, 221));
    });
    G.If(EqualText(G, Name, TEXT("Pit Jaw")), [&] {
        UseStockIcon(G, TEXT("/Game/GameElements/Missions/Warnings/PitJawColony/Icon_Campaign_PitJawColony"), FColor(228, 158, 119));
    });
    Family(TEXT("Glyphid"), FColor(255, 152, 99), {TEXT("Spider Spawner"), TEXT("Elite Glyphid Slasher")});
    Family(TEXT("Mactera"), FColor(239, 217, 110), {TEXT("Grabber"), TEXT("Bomber"), TEXT("Bomber Child"), TEXT("Bomber Fire"), TEXT("Bomber Ice")});
    Family(TEXT("Naedocyte"), FColor(123, 220, 246), {TEXT("Jelly Breeder Normal"), TEXT("Jelly Breeder Base"),
        TEXT("Jelly Spawn Child"), TEXT("Jelly Swarmer"), TEXT("Jelly Swarmer Child")});
    Family(TEXT("Deeptora"), FColor(235, 166, 234), {TEXT("Insect Swarm"), TEXT("Insect Swarm Spawner"), TEXT("Bough Wasp Swarm"),
        TEXT("Bough Wasp Nest Small"), TEXT("Bough Wasp Nest Medium"), TEXT("Bough Wasp Nest Medium2"), TEXT("Bough Wasp Nest Medium3")});
    Family(TEXT("Qronar"), FColor(155, 221, 184), {TEXT("Woodlouse"), TEXT("Woodlouse Youngling")});
    Family(TEXT("Automaton"), FColor(240, 180, 99), {TEXT("Infected Mule")});
    Family(TEXT("CoreSpawn"), FColor(170, 151, 255), {TEXT("Core Spawn Enemy"), TEXT("Crawler")});
    Family(TEXT("Infector"), FColor(136, 220, 118), {TEXT("Shooting Plant"), TEXT("Barrage Infector")});
    Family(TEXT("Korlok"), FColor(228, 128, 153), {TEXT("Hydra Weed Core"), TEXT("Shooting Plant Small"), TEXT("Small Shooting Plant Regen Pod")});
    Family(TEXT("Nayaka"), FColor(233, 193, 121), {TEXT("Shark")});
    Family(TEXT("Ossiran"), FColor(228, 158, 119), {TEXT("Bone Collector")});
    Family(TEXT("Rvl_Tech"), FColor(255, 117, 87), {TEXT("Patrol Bot"), TEXT("Patrol Bot Caretaker"), TEXT("Prospector"),
        TEXT("Shredder"), TEXT("Shredder Base"), TEXT("Terminator"), TEXT("Terminator Tentacle"),
        TEXT("Facility Caretaker"), TEXT("Facility Turret Barrier"), TEXT("Facility Turret Burst"), TEXT("Facility Turret Sniper"),
        TEXT("Facility Turret Spinning"), TEXT("Facility Tentacle"), TEXT("Facility Tentacle Burrowing"), TEXT("Facility Tentacle End")});
    Family(TEXT("Scalebramble"), FColor(246, 135, 177), {TEXT("Tentacle Plant"), TEXT("Tentacle Node")});
    Family(TEXT("Xynarch"), FColor(211, 173, 249), {TEXT("Parasite")});
    // Use the manual's generic badge only for known creatures, never for unknown damage.
    Family(TEXT("Others"), FColor(177, 199, 221), {TEXT("Stabber Vine Tentacle"),
        TEXT("Stabber Vines"), TEXT("Stabber Vines2"), TEXT("Infestation Larva")});
    G.Return();
}

// Resolve a key only against the unfiltered life, never against its visible rank.
Pin* PaletteIndex(FRecapGraph& G, Pin* Name)
{
    return Port(G.Array(TEXT("Array_Find"), TEXT("PaletteNames"), {{TEXT("ItemToFind"), Name}}), TEXT("ReturnValue"));
}

// Alternate related tones around a shared family or class hue, keeping the first color intact.
void DistinctTone(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("DistinctTone"), {}, RecapType(K2::PC_Struct, TBaseStructure<FLinearColor>::Get()));
    G.Set(TEXT("CandidateTone"), G.Get(TEXT("BaseTone")));
    G.Loop(TEXT("0"), G.Last(TEXT("PaletteColors")), [&](Pin* Step) {
        auto* Used = G.Array(TEXT("Array_Contains"), TEXT("PaletteColors"), {{TEXT("ItemToFind"), G.Get(TEXT("CandidateTone"))}});
        G.If(Not(G, Port(Used, TEXT("ReturnValue"))), [&] { G.Return(G.Get(TEXT("CandidateTone"))); });
        auto* HSV = G.Call(Math::StaticClass(), TEXT("RGBToHSV"), {{TEXT("InColor"), G.Get(TEXT("BaseTone"))}});
        auto* Even = G.Calc(TEXT("EqualEqual_IntInt"), G.Calc(TEXT("Percent_IntInt"), Step, TEXT("2")), TEXT("0"));
        const auto Alternate = [&](const TCHAR* First, const TCHAR* Second) {
            return G.Value(Math::StaticClass(), TEXT("SelectFloat"),
                {{TEXT("A"), First}, {TEXT("B"), Second}, {TEXT("bPickA"), Even}});
        };
        auto* Distance = G.Calc(TEXT("Add_IntInt"), TEXT("1"), G.Calc(TEXT("Divide_IntInt"), Step, TEXT("2")));
        auto* Shift = G.Calc(TEXT("Multiply_FloatFloat"), Distance, Alternate(TEXT("-22"), TEXT("22")));
        auto* Hue = G.Calc(TEXT("Add_FloatFloat"), G.Calc(TEXT("Add_FloatFloat"), Port(HSV, TEXT("H")), TEXT("360")), Shift);
        // Lower saturation for the second member so even two green roles remain distinct.
        G.Set(TEXT("CandidateTone"), G.Value(Math::StaticClass(), TEXT("HSVToRGB"), {
            {TEXT("H"), G.Calc(TEXT("Percent_FloatFloat"), Hue, TEXT("360"))},
            {TEXT("S"), Alternate(TEXT("0.69"), TEXT("0.94"))}, {TEXT("V"), TEXT("1")}, {TEXT("A"), TEXT("1")}}));
    });
    G.Return(G.Get(TEXT("CandidateTone")));
}

// Cache the complete axis in loss order. A group outside the window keeps its slot.
void BuildPalette(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("BuildPalette"));
    auto* SameAxis = G.Calc(TEXT("EqualEqual_BoolBool"), G.Get(TEXT("PaletteKind")), G.Get(TEXT("ByKind")));
    G.If(G.Calc(TEXT("BooleanAND"), SameAxis, G.Get(TEXT("PaletteReady"))), [&] { G.Return(); });
    const auto Resolve = [&](bool Types) {
        const auto* Names = Types ? TEXT("Kinds") : TEXT("Sources");
        G.Set(TEXT("PaletteKind"), Types ? TEXT("true") : TEXT("false"));
        for (auto* Key : {TEXT("PaletteNames"), TEXT("PaletteLabels"), TEXT("PaletteColors"), TEXT("PaletteIcons")})
            G.Array(TEXT("Array_Clear"), Key);
        G.Loop(TEXT("0"), G.Last(Names), [&](Pin* Index) {
            auto* Name = G.At(Names, Index);
            auto* Texture = Port(G.Local(TEXT("PickIcon"), {{TEXT("Label"), Name}}), TEXT("Result"));
            Append(G, TEXT("PaletteIcons"), Texture);
            if (!Types) RememberBadge(G, Name);
            // Assign by permanent dictionary order, never by the current ranking.
            auto* Contrast = G.Calc(TEXT("BooleanAND"), G.Get(TEXT("HighContrast")), Not(G, EqualText(G, Name, Unknown)));
            G.If(Contrast, [&] {
                const FColor Accessible[] = {FColor(86, 180, 233), FColor(230, 159, 0), FColor(0, 200, 151),
                    FColor(232, 142, 198), FColor(240, 228, 66), FColor(233, 108, 48), FColor(119, 148, 255)};
                auto* Key = G.Calc(TEXT("Percent_IntInt"), Index, FString::FromInt(UE_ARRAY_COUNT(Accessible)));
                for (int32 N = 0; N < UE_ARRAY_COUNT(Accessible); ++N)
                    G.If(G.Calc(TEXT("EqualEqual_IntInt"), Key, FString::FromInt(N)), [&] {
                        G.Set(TEXT("BaseTone"), FLinearColor::FromSRGBColor(Accessible[N]).ToString());
                    });
            });
            auto* Color = Port(G.Local(TEXT("DistinctTone")), TEXT("Result"));
            Append(G, TEXT("PaletteColors"), Color);
            Append(G, TEXT("PaletteNames"), Name);
            Append(G, TEXT("PaletteLabels"), RecapName(G, Name, G.Get(TEXT("PaletteKind"))));
        });
    };
    // An archived review resolves both dictionaries once per language or colour change.
    // Ranking the second column must not invalidate the timeline on each drag.
    G.If(G.Get(TEXT("Archived")), [&] {
        G.If(Not(G, G.Get(TEXT("PaletteReady"))), [&] {
            G.Array(TEXT("Array_Clear"), TEXT("SourceBadges"));
            for (bool Types : {false, true})
            {
                Resolve(Types);
                G.Set(Types ? TEXT("KindLabels") : TEXT("SourceLabels"), G.Get(TEXT("PaletteLabels")));
                G.Set(Types ? TEXT("KindIcons") : TEXT("SourceIcons"), G.Get(TEXT("PaletteIcons")));
                G.Set(Types ? TEXT("KindColors") : TEXT("SourceColors"), G.Get(TEXT("PaletteColors")));
            }
            G.Set(TEXT("PaletteReady"), TEXT("true"));
            G.Set(TEXT("WaveReady"), TEXT("false"));
        });
        const auto Select = [&](bool Types) {
            G.Set(TEXT("PaletteKind"), Types ? TEXT("true") : TEXT("false"));
            G.Set(TEXT("PaletteNames"), G.Get(Types ? TEXT("Kinds") : TEXT("Sources")));
            G.Set(TEXT("PaletteLabels"), G.Get(Types ? TEXT("KindLabels") : TEXT("SourceLabels")));
            G.Set(TEXT("PaletteIcons"), G.Get(Types ? TEXT("KindIcons") : TEXT("SourceIcons")));
            G.Set(TEXT("PaletteColors"), G.Get(Types ? TEXT("KindColors") : TEXT("SourceColors")));
        };
        G.If(G.Get(TEXT("ByKind")), [&] { Select(true); }, [&] { Select(false); });
        G.Return();
    });
    // Refresh source styling even if a contrast or language change occurs in type mode.
    auto* NeedSources = G.Calc(TEXT("BooleanOR"), Not(G, G.Get(TEXT("ByKind"))), Not(G, G.Get(TEXT("PaletteReady"))));
    G.If(NeedSources, [&] {
        G.Array(TEXT("Array_Clear"), TEXT("SourceBadges"));
        Resolve(false);
        G.Set(TEXT("SourceIcons"), G.Get(TEXT("PaletteIcons")));
        G.Set(TEXT("SourceColors"), G.Get(TEXT("PaletteColors")));
    });
    G.If(G.Get(TEXT("ByKind")), [&] { Resolve(true); });
    G.Set(TEXT("PaletteReady"), TEXT("true"));
    G.Set(TEXT("WaveReady"), TEXT("false"));
}
