// Carry one local, read-only mission across the travel to the Space Rig.

// Keep the archive independent from HUD settings and the game's profile.
const TCHAR* const ArchivePath = TEXT("/Game/DownedRecapPak/BP_LastRecap");
// Invalidate on cave entry, even if the next mission records zero damage.
const TCHAR* const ArchiveSlot = TEXT("LostPatrol_DownedRecap_Last_1");
// Only value data needed by the query and replay graphs. Never retain world or UI objects.
const TCHAR* const ArchiveFields[] = {
    TEXT("Settled"), TEXT("MissionClass"), TEXT("JoinedAt"), TEXT("BrowseTime"), TEXT("Losses"), TEXT("SourceIds"), TEXT("KindIds"),
    TEXT("Sources"), TEXT("Kinds"), TEXT("PlayerNames"), TEXT("PlayerClasses"),
    TEXT("TotalHp"), TEXT("TotalShield"), TEXT("HpPrefix"), TEXT("ShieldPrefix"),
    TEXT("SourcePrefix"), TEXT("KindPrefix"), TEXT("SourceEnds"), TEXT("KindEnds"),
    TEXT("Pairs"), TEXT("PairPrefix"), TEXT("PairEnds"),
    TEXT("LifeTimes"), TEXT("DownTimes"), TEXT("DownNames"), TEXT("FightStarts"),
    TEXT("BreakTimes"), TEXT("Vitals"), TEXT("States"), TEXT("HpHigh"), TEXT("ShieldHigh"),
    TEXT("PeakSample"), TEXT("SampleAt"), TEXT("PeakSecond"), TEXT("SecondAt"),
    TEXT("HealedLow"), TEXT("RecoveredAt")
};

// Mirror selected widget members so the stored indexes have exactly the same K2 types.
UClass* MakeArchive(UBlueprint* Widget)
{
    auto* BP = FKismetEditorUtilities::CreateBlueprint(USaveGame::StaticClass(), CreatePackage(ArchivePath),
        TEXT("BP_LastRecap"), BPTYPE_Normal, UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("DownedRecap"));
    for (auto* Key : ArchiveFields)
    {
        const int32 Index = FBlueprintEditorUtils::FindNewVariableIndex(Widget, FName(Key));
        check(Index != INDEX_NONE);
        check(FBlueprintEditorUtils::AddMemberVariable(BP, Key, Widget->NewVariables[Index].VarType));
    }
    CompileRecap(BP);
    SaveBlueprint(BP, ArchivePath);
    return BP->GeneratedClass;
}

// Flush the final replication group before the pawn and its delegates are released.
void ArchiveMission(UBlueprint* BP, UClass* Class)
{
    auto G = RecapFunction(BP, TEXT("ArchiveMission"));
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("LifeTimes")), TEXT("0")), [&] { G.Return(); });
    G.Local(TEXT("CommitDown"));
    // During teardown the widget can lose its world before the owning actor.
    G.Set(TEXT("BrowseTime"), G.Calc(TEXT("FMax"), G.Get(TEXT("ObservedUntil")), G.Now()));
    auto* Create = G.Call(Gameplay::StaticClass(), TEXT("CreateSaveGameObject"));
    Port(Create, TEXT("SaveGameClass"))->DefaultObject = Class;
    auto* Data = G.Cast(Port(Create, TEXT("ReturnValue")), Class);
    G.If(G.Valid(Data), [&] {
        for (auto* Key : ArchiveFields) G.Set(Key, G.Get(Key), Data, Class);
        G.Call(Gameplay::StaticClass(), TEXT("SaveGameToSlot"), {{TEXT("SaveGameObject"), Data}, {TEXT("SlotName"), ArchiveSlot}});
    });
}

// Restore once on the rig. Opening, closing and replaying never rewrite the archive.
void RestoreMission(UBlueprint* BP, UClass* Class)
{
    auto G = RecapFunction(BP, TEXT("RestoreMission"));
    auto* Data = G.Cast(G.Value(Gameplay::StaticClass(), TEXT("LoadGameFromSlot"), {{TEXT("SlotName"), ArchiveSlot}}), Class);
    G.If(Not(G, G.Valid(Data)), [&] { G.Return(); });
    for (auto* Key : ArchiveFields) G.Set(Key, G.Get(Key, Data, Class));
    G.If(G.Calc(TEXT("EqualEqual_IntInt"), G.Length(TEXT("LifeTimes")), TEXT("0")), [&] { G.Return(); });
    // Unpossessing on departure can clear LifeStart. Recover the last measured life.
    G.Set(TEXT("LifeStart"), G.At(TEXT("LifeTimes"), G.Last(TEXT("LifeTimes"))));
    G.Set(TEXT("Archived"), TEXT("true"));
    G.Set(TEXT("Chinese"), UsesChinese(G));
    Label(G, TEXT("ArchiveLabel"), LocalText(G, TEXT("LAST MISSION"), TEXT("上局复盘")));
    G.Local(TEXT("RefreshTab"));
}
