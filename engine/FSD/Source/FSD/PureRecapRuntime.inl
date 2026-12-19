// Bind the owner-local widget to the stock pawn and health lifecycle.

// Match the script baseline's periodic backup samples and discovery cadence.
const TCHAR* const SampleInterval = TEXT("0.075");

// Stop the observed interval before losing the pawn.
void EndStates(FRecapGraph& G, Pin* Time)
{
    G.If(G.Calc(TEXT("Greater_IntInt"), G.Get(TEXT("LastFlags")), TEXT("0")), [&] {
        Append(G, TEXT("States"), G.Value(Math::StaticClass(), TEXT("MakeVector"), {{TEXT("X"), Time}}));
        G.Set(TEXT("LastFlags"), TEXT("0"));
    });
}

// Finalize each down only once, including short downs followed by an immediate revive.
void CommitDown(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("CommitDown"));
    G.Local(TEXT("FlushPending"));
    G.If(G.Calc(TEXT("Less_FloatFloat"), G.Get(TEXT("DownedAt")), TEXT("0")), [&] { G.Return(); });
    G.If(G.Get(TEXT("DownSaved")), [&] { G.Return(); });
    EndStates(G, G.Get(TEXT("DownedAt")));
    Append(G, TEXT("DownTimes"), G.Get(TEXT("DownedAt")));
    Append(G, TEXT("DownNames"), G.Get(TEXT("LastSource")));
    auto* Delay = G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("DownedAt")), G.Get(TEXT("LastLoss")));
    auto* Recent = G.Calc(TEXT("LessEqual_FloatFloat"), Delay, Settle);
    Append(G, TEXT("FightStarts"), PickNumber(G, Recent, G.Get(TEXT("BurstStart")), TEXT("-1")));
    G.Set(TEXT("DownSaved"), TEXT("true"));
}

// Stop UI work without touching the live pawn, pending hits or accumulated losses.
void HideReview(FRecapGraph& G)
{
    for (auto* Key : {TEXT("Playing"), TEXT("HasPlayhead"), TEXT("ShowPrefs"), TEXT("DragHud"), TEXT("Browsing"), TEXT("BrowsePending"), TEXT("Expanded"), TEXT("TimelineOpen"),
        TEXT("AtMarker"), TEXT("PaletteReady"), TEXT("WaveReady"), TEXT("ChartPools"), TEXT("Drilling"), TEXT("ByKind")})
        G.Set(Key, TEXT("false"));
    Visible(G, TEXT("RecapPanel"), false);
}

// Keep the mission index and palette dictionaries across revives and local possession changes.
void ClearLife(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("ClearLife"));
    G.Local(TEXT("CommitDown"));
    EndStates(G, G.Now());
    G.Set(TEXT("DownedAt"), TEXT("-1"));
    G.Set(TEXT("LastSource"), Unknown);
    HideReview(G);
    G.Set(TEXT("HaveSample"), TEXT("false"));
    G.Set(TEXT("LowHp"), TEXT("0"));
    G.Set(TEXT("LifeStart"), G.Now());
    G.Set(TEXT("BurstStart"), TEXT("-1"));
    G.Set(TEXT("LastLoss"), TEXT("-1"));
    G.Set(TEXT("RefilledAt"), TEXT("-1"));
    for (auto* Key : {TEXT("DownSaved"), TEXT("Displayed"), TEXT("WasIron"), TEXT("Protected")})
        G.Set(Key, TEXT("false"));
    G.Set(TEXT("DragStart"), TEXT("true"));
}

// Only effective pool drops can create records. Always rebase during protection and recovery.
void Observe(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("Observe"));
    auto* Health = G.Get(TEXT("TrackedHealth"));
    auto* Pawn = G.Get(TEXT("TrackedPawn"));
    auto* Hp = G.Value(UHealthComponentBase::StaticClass(), TEXT("GetHealth"), {}, Health);
    auto* Shield = G.Value(UHealthComponent::StaticClass(), TEXT("GetArmor"), {}, Health);
    // The replicated flag and getter need not change on the same tick.
    auto* Flag = G.Get(TEXT("IronWillActive"), Health, UPlayerHealthComponent::StaticClass());
    auto* Iron = G.Calc(TEXT("BooleanOR"), Flag, G.Value(UPlayerHealthComponent::StaticClass(), TEXT("GetIronWillActive"), {}, Health));
    auto* CanTake = G.Value(UHealthComponentBase::StaticClass(), TEXT("GetCanTakeDamage"), {}, Health);
    auto* Down = G.Value(APlayerCharacter::StaticClass(), TEXT("IsDown"), {}, Pawn);
    auto* WasDown = G.Calc(TEXT("GreaterEqual_FloatFloat"), G.Get(TEXT("DownedAt")), TEXT("0"));
    auto* Blocked = G.Calc(TEXT("BooleanOR"), Iron, Not(G, CanTake));
    const auto Rebase = [&] {
        auto* ChangedHp = G.Calc(TEXT("NotEqual_FloatFloat"), Hp, G.Get(TEXT("PreviousHp")));
        auto* ChangedShield = G.Calc(TEXT("NotEqual_FloatFloat"), Shield, G.Get(TEXT("PreviousShield")));
        auto* Changed = G.Calc(TEXT("BooleanOR"), ChangedHp, ChangedShield);
        G.If(G.Calc(TEXT("BooleanOR"), Not(G, G.Get(TEXT("HaveSample"))), Changed), [&] {
            G.If(Not(G, G.Get(TEXT("HaveSample"))), [&] {
                Append(G, TEXT("LifeTimes"), G.Now());
                G.Set(TEXT("HaveSample"), TEXT("true"));
            });
            // Record actual observations including healing, recharge and a fresh pawn baseline.
            auto* Time = PickNumber(G, WasDown, G.Get(TEXT("DownedAt")), G.Now());
            Append(G, TEXT("Vitals"), G.Value(Math::StaticClass(), TEXT("MakeVector"),
                {{TEXT("X"), Time}, {TEXT("Y"), Hp}, {TEXT("Z"), Shield}}));
            G.Set(TEXT("HpHigh"), G.Calc(TEXT("FMax"), G.Get(TEXT("HpHigh")), Hp));
            G.Set(TEXT("ShieldHigh"), G.Calc(TEXT("FMax"), G.Get(TEXT("ShieldHigh")), Shield));
        });
        G.Set(TEXT("PreviousHp"), Hp);
        G.Set(TEXT("PreviousShield"), Shield);
        G.Set(TEXT("WasIron"), Iron);
        G.Set(TEXT("Protected"), Blocked);
    };
    auto* Stand = G.Calc(TEXT("BooleanOR"), Iron, Not(G, Down));
    G.If(G.Calc(TEXT("BooleanAND"), Stand, WasDown), [&] {
        G.Local(TEXT("ClearLife"));
        Rebase();
        G.Return();
    });
    G.If(G.Get(TEXT("Displayed")), [&] { G.Return(); });
    G.If(G.Calc(TEXT("NotEqual_BoolBool"), G.Get(TEXT("Protected")), Blocked), [&] {
        G.Local(TEXT("FlushPending"));
    });
    G.If(G.Calc(TEXT("BooleanAND"), Not(G, Stand), Not(G, WasDown)), [&] {
        G.If(G.Get(TEXT("Browsing")), [&] { HideReview(G); });
        G.Set(TEXT("DownedAt"), G.Now());
        G.Set(TEXT("LastSource"), Unknown);
    });
    // The perk can drop the player again by expiring, without a damaging hit.
    G.If(G.Calc(TEXT("BooleanOR"), Blocked, G.Get(TEXT("WasIron"))), [&] {
        G.Set(TEXT("LowHp"), TEXT("0"));
        Rebase();
        G.Return();
    });
    auto* Heal = G.Calc(TEXT("Greater_FloatFloat"), Hp, G.Get(TEXT("PreviousHp")));
    auto* Charge = G.Calc(TEXT("Greater_FloatFloat"), Shield, G.Get(TEXT("PreviousShield")));
    G.If(G.Calc(TEXT("BooleanOR"), Heal, Charge), [&] { G.Set(TEXT("RefilledAt"), G.Now()); });
    auto* HpLost = G.Calc(TEXT("FMax"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("PreviousHp")), Hp), TEXT("0"));
    auto* ShieldLost = G.Calc(TEXT("FMax"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("PreviousShield")), Shield), TEXT("0"));
    auto* Lost = G.Calc(TEXT("BooleanOR"), G.Calc(TEXT("Greater_FloatFloat"), HpLost, Epsilon), G.Calc(TEXT("Greater_FloatFloat"), ShieldLost, Epsilon));
    // A positive low is only eligible after actual healing within this life.
    G.If(G.Calc(TEXT("BooleanAND"), Heal, G.Calc(TEXT("Greater_FloatFloat"), G.Get(TEXT("LowHp")), Epsilon)), [&] {
        auto* None = G.Calc(TEXT("LessEqual_FloatFloat"), G.Get(TEXT("HealedLow")), Epsilon);
        auto* Lower = G.Calc(TEXT("Less_FloatFloat"), G.Get(TEXT("LowHp")), G.Get(TEXT("HealedLow")));
        G.If(G.Calc(TEXT("BooleanOR"), None, Lower), [&] {
            G.Set(TEXT("HealedLow"), G.Get(TEXT("LowHp")));
            G.Set(TEXT("RecoveredAt"), G.Get(TEXT("LowAt")));
        });
        G.Set(TEXT("LowHp"), TEXT("0"));
    });
    G.If(Lost, [&] {
        G.If(G.Calc(TEXT("Greater_FloatFloat"), HpLost, Epsilon), [&] {
            G.Set(TEXT("LowHp"), Hp);
            G.Set(TEXT("LowAt"), G.Now());
        });
        // Start a new fight after four quiet seconds, or 1.5 seconds when a refill was observed.
        auto* Refilled = G.Calc(TEXT("Greater_FloatFloat"), G.Get(TEXT("RefilledAt")), G.Get(TEXT("LastLoss")));
        auto* Gap = G.Calc(TEXT("Subtract_FloatFloat"), G.Now(), G.Get(TEXT("LastLoss")));
        auto* Quiet = G.Calc(TEXT("Greater_FloatFloat"), Gap, PickNumber(G, Refilled, TEXT("1.5"), TEXT("4")));
        auto* Fresh = G.Calc(TEXT("Less_FloatFloat"), G.Get(TEXT("BurstStart")), TEXT("0"));
        G.If(G.Calc(TEXT("BooleanOR"), Quiet, Fresh), [&] {
            auto* Start = G.Calc(TEXT("Subtract_FloatFloat"), G.Now(), TimeStep);
            G.Set(TEXT("BurstStart"), G.Calc(TEXT("FMax"), Start, G.Get(TEXT("LifeStart"))));
        });
        G.Set(TEXT("LastLoss"), G.Now());
        auto* Broke = G.Calc(TEXT("LessEqual_FloatFloat"), Shield, Epsilon);
        G.If(G.Calc(TEXT("BooleanAND"), Broke, G.Calc(TEXT("Greater_FloatFloat"), ShieldLost, Epsilon)), [&] {
            Append(G, TEXT("BreakTimes"), PickNumber(G, WasDown, G.Get(TEXT("DownedAt")), G.Now()));
        });
        G.Local(TEXT("RecordEvent"), {{TEXT("At"), G.Now()}, {TEXT("Hp"), HpLost}, {TEXT("Shield"), ShieldLost}, {TEXT("Source"), TEXT("")}, {TEXT("Kind"), TEXT("")}});
    });
    Rebase();
}

// Use one function reference for both the initial subscription and its removal.
template<class DelegateNode> void ConnectHealthDelegate(FRecapGraph& G, UClass* Owner, const TCHAR* Name, const TCHAR* Handler)
{
    auto* Property = FindFProperty<FMulticastDelegateProperty>(Owner, Name);
    check(Property);
    auto* Binding = G.Add<DelegateNode>();
    Binding->SetFromProperty(Property, false, Owner);
    Binding->AllocateDefaultPins();
    auto* Callback = G.Add<UK2Node_CreateDelegate>();
    Callback->AllocateDefaultPins();
    Link(G.Self(), Callback->GetObjectInPin());
    Link(G.Get(TEXT("TrackedHealth")), Port(Binding, TEXT("self")));
    Link(Callback->GetDelegateOutPin(), Binding->GetDelegatePin());
    Callback->SetFunction(Handler);
    G.Step(Binding);
}

// Mirror the baseline authority/guest split when registering stock hit notifications.
template<class Node> void ConnectHealthDelegates(FRecapGraph& G)
{
    ConnectHealthDelegate<Node>(G, UHealthComponentBase::StaticClass(), TEXT("OnHealthChanged"), TEXT("PoolChanged"));
    ConnectHealthDelegate<Node>(G, UPlayerHealthComponent::StaticClass(), TEXT("OnArmorDamaged"), TEXT("PoolChanged"));
    G.If(G.Value(AActor::StaticClass(), TEXT("HasAuthority"), {}, G.Get(TEXT("TrackedPawn"))), [&] {
        ConnectHealthDelegate<Node>(G, UPlayerHealthComponent::StaticClass(), TEXT("OnPlayerHit"), TEXT("AuthorityHit"));
    }, [&] {
        ConnectHealthDelegate<Node>(G, UHealthComponentBase::StaticClass(), TEXT("OnHit"), TEXT("GuestHit"));
    });
}

// Refresh subscriptions when the local controller acquires, releases or replaces its pawn.
void BindPawn(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("BindPawn"), {{TEXT("Pawn"), RecapType(K2::PC_Object, APlayerCharacter::StaticClass())}});
    auto* Pawn = RecapInput(G, TEXT("Pawn"));
    G.If(G.Valid(G.Get(TEXT("TrackedHealth"))), [&] { ConnectHealthDelegates<UK2Node_RemoveDelegate>(G); });
    G.Local(TEXT("ClearLife"));
    G.Set(TEXT("TrackedPawn"), Pawn);
    G.If(Not(G, G.Valid(Pawn)), [&] {
        G.Set(TEXT("TrackedHealth"), TEXT(""));
        G.Return();
    });
    auto* Health = G.Get(TEXT("HealthComponent"), Pawn, APlayerCharacter::StaticClass());
    G.Set(TEXT("MissionClass"), ActorClassName(G, Pawn));
    G.Set(TEXT("TrackedHealth"), Health);
    G.If(Not(G, G.Valid(Health)), [&] { G.Return(); });
    G.Set(TEXT("PreviousHp"), G.Value(UHealthComponentBase::StaticClass(), TEXT("GetHealth"), {}, Health));
    G.Set(TEXT("PreviousShield"), G.Value(UHealthComponent::StaticClass(), TEXT("GetArmor"), {}, Health));
    G.Local(TEXT("Observe"));
    ConnectHealthDelegates<UK2Node_AddDelegate>(G);
}

// Read the weak references directly in the game's Blueprint VM before they expire.
void MakeHitEvent(UBlueprint* BP, const TCHAR* Handler, bool Guest)
{
    auto* Graph = FBlueprintEditorUtils::FindEventGraph(BP);
    auto* Signature = FindObject<UFunction>(nullptr, TEXT("/Script/FSD.HitSig__DelegateSignature"));
    check(Signature);
    auto* Event = UK2Node_CustomEvent::CreateFromFunction(FVector2D(), Graph, Handler, Signature, false);
    FRecapGraph G{BP, Graph, Port(Event, TEXT("then")), {}};
    auto* Active = G.Calc(TEXT("BooleanAND"), G.Valid(G.Get(TEXT("TrackedHealth"))), Not(G, G.Get(TEXT("Displayed"))));
    G.If(Active, [&] {
        G.Local(TEXT("Observe"));
        G.If(Not(G, G.Get(TEXT("Protected"))), [&] {
            auto* Fields = G.Add<UK2Node_BreakStruct>();
            Fields->StructType = FDamageData::StaticStruct();
            Fields->AllocateDefaultPins();
            Link(Port(Event, TEXT("DamageData")), Port(Fields, TEXT("DamageData")));
            auto* Source = G.Local(TEXT("ResolveSource"), {{TEXT("Causer"), Port(Fields, TEXT("DamageCauser"))},
                {TEXT("Instigator"), Port(Fields, TEXT("Instigator"))}, {TEXT("Kind"), Port(Fields, TEXT("DamageClass"))},
                {TEXT("Friendly"), Port(Fields, TEXT("IsFriendlyFire"))}});
            auto* Kind = Port(Fields, TEXT("DamageClass"));
            auto* Name = G.Value(System::StaticClass(), TEXT("GetObjectName"), {{TEXT("Object"), Kind}});
            auto* Label = Port(G.Local(TEXT("CleanLabel"), {{TEXT("Label"), DropPrefix(G, Name, TEXT("DMG_"))}}), TEXT("Result"));
            auto* Type = G.Value(Math::StaticClass(), TEXT("SelectString"),
                {{TEXT("A"), Label}, {TEXT("B"), Unknown}, {TEXT("bPickA"), G.Valid(Kind)}});
            FRecapArg Amount = Guest ? FRecapArg(Port(Event, TEXT("Damage"))) : FRecapArg(TEXT("0"));
            G.Local(TEXT("RecordEvent"), {{TEXT("At"), G.Now()}, {TEXT("Hp"), Amount}, {TEXT("Shield"), TEXT("0")},
                {TEXT("Source"), Port(Source, TEXT("Result"))}, {TEXT("Kind"), Type}});
        });
    });
}

// Subscribe to both pool-change delegates even when a hit has no source metadata.
void MakePoolEvent(UBlueprint* BP)
{
    auto* Graph = FBlueprintEditorUtils::FindEventGraph(BP);
    auto* Signature = FindObject<UFunction>(nullptr, TEXT("/Script/FSD.HealthChangedSig__DelegateSignature"));
    check(Signature);
    auto* Event = UK2Node_CustomEvent::CreateFromFunction(FVector2D(), Graph, TEXT("PoolChanged"), Signature, false);
    FRecapGraph G{BP, Graph, Port(Event, TEXT("then")), {}};
    G.If(G.Valid(G.Get(TEXT("TrackedHealth"))), [&] { G.Local(TEXT("Observe")); });
}

// Build an override entry point that serializes against the stock Blueprint event.
FRecapGraph Override(UBlueprint* BP, UClass* Class, const TCHAR* Name)
{
    auto* Graph = FBlueprintEditorUtils::FindEventGraph(BP);
    FRecapGraph G{BP, Graph, nullptr, {}};
    auto* Event = G.Add<UK2Node_Event>();
    Event->EventReference.SetExternalMember(Name, Class);
    Event->bOverrideFunction = true;
    Event->AllocateDefaultPins();
    G.Exec = Port(Event, TEXT("then"));
    return G;
}

// Freeze navigation targets along with the review time.
void SaveMoments(FRecapGraph& G)
{
    G.Set(TEXT("SavedHit"), G.Get(TEXT("PeakSample")));
    G.Set(TEXT("SavedHitAt"), G.Get(TEXT("SampleAt")));
    G.Set(TEXT("SavedSecond"), G.Get(TEXT("PeakSecond")));
    G.Set(TEXT("SavedSecondAt"), G.Get(TEXT("SecondAt")));
    G.Set(TEXT("SavedLow"), G.Get(TEXT("HealedLow")));
    G.Set(TEXT("SavedLowAt"), G.Get(TEXT("RecoveredAt")));
}

// Anchor the review to one instant so continued play cannot move a selection under the cursor.
void StartReview(FRecapGraph& G)
{
    SaveMoments(G);
    G.Set(TEXT("SpotIndex"), TEXT("0"));
    // A new review starts on sources. Folding an existing review keeps its axis.
    G.Set(TEXT("ByKind"), TEXT("false"));
    G.Set(TEXT("Chinese"), UsesChinese(G));
    G.Set(TEXT("FarAge"), DefaultWindow);
    G.Set(TEXT("NearAge"), TEXT("0"));
    G.Set(TEXT("MarkIndex"), G.Last(TEXT("DownTimes")));
    G.Set(TEXT("ViewNear"), TEXT("0"));
    G.Set(TEXT("ViewSpan"), History);
    auto* Anchor = ReviewTime(G);
    auto* Age = G.Calc(TEXT("Subtract_FloatFloat"), Anchor, G.Get(TEXT("JoinedAt")));
    G.Set(TEXT("MissionSpan"), Age);
    G.If(G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("DownTimes")), TEXT("0")), [&] {
        auto* First = G.Calc(TEXT("Subtract_FloatFloat"), Anchor, G.At(TEXT("DownTimes"), TEXT("0")));
        G.Set(TEXT("MissionSpan"), G.Calc(TEXT("FMax"), Age, G.Calc(TEXT("Add_FloatFloat"), First, DefaultWindow)));
    });
    // Round up once, keeping the left boundary strictly before the first sample.
    G.If(G.Get(TEXT("Archived")), [&] {
        // Do not make playback wait through a whole blank page before the mission.
        auto* Steps = G.Calc(TEXT("FFloor"), G.Calc(TEXT("Divide_FloatFloat"), G.Get(TEXT("MissionSpan")), TimeStep));
        auto* Width = G.Calc(TEXT("Multiply_FloatFloat"), G.Calc(TEXT("Add_IntInt"), Steps, TEXT("1")), TimeStep);
        G.Set(TEXT("MissionSpan"), G.Calc(TEXT("FMax"), Width, History));
        G.Set(TEXT("ViewSpan"), G.Get(TEXT("MissionSpan")));
        G.Set(TEXT("FarAge"), G.Get(TEXT("MissionSpan")));
    }, [&] {
        auto* Seconds = G.Calc(TEXT("FFloor"), G.Get(TEXT("MissionSpan")));
        auto* Pages = G.Calc(TEXT("Divide_IntInt"), G.Calc(TEXT("Add_IntInt"), Seconds, History), History);
        G.Set(TEXT("MissionSpan"), G.Calc(TEXT("Multiply_IntInt"), Pages, History));
    });
    // The first text measurement needs live Slate leaves before the initial render.
    auto* Standalone = Not(G, G.Get(TEXT("HubReview")));
    G.If(G.Calc(TEXT("BooleanAND"), Standalone, Not(G, G.Value(UUserWidget::StaticClass(), TEXT("IsInViewport"), {}, G.Self()))), [&] {
        G.Call(UUserWidget::StaticClass(), TEXT("AddToViewport"), {{TEXT("ZOrder"), TEXT("20")}}, G.Self());
    });
    G.Local(TEXT("RenderRecap"));
}

// A shortcut toggles details when down, and an independent live snapshot otherwise.
void ToggleDetails(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("ToggleDetails"));
    G.If(G.Calc(TEXT("BooleanOR"), G.Get(TEXT("BlockInput")), G.Get(TEXT("HubActive"))), [&] { G.Return(); });
    G.If(G.Get(TEXT("Displayed")), [&] {
        G.Set(TEXT("Expanded"), Not(G, G.Get(TEXT("Expanded"))));
        G.Set(TEXT("WaveReady"), TEXT("false"));
        G.If(G.Get(TEXT("ChartPools")), [&] {
            G.Set(TEXT("ChartPools"), TEXT("false"));
            G.Set(TEXT("WaveReady"), TEXT("false"));
        });
        G.If(Not(G, G.Get(TEXT("Expanded"))), [&] {
            G.Set(TEXT("ShowPrefs"), TEXT("false"));
            G.Set(TEXT("DragHud"), TEXT("false"));
            G.Set(TEXT("Drilling"), TEXT("false"));
            G.Set(TEXT("WaveReady"), TEXT("false"));
        });
        G.Local(TEXT("RenderRecap"));
        G.Return();
    });
    G.If(G.Get(TEXT("Browsing")), [&] {
        HideReview(G);
        G.Local(TEXT("RefreshTab"));
        G.Return();
    });
    G.If(G.Get(TEXT("Archived")), [&] {
        G.Set(TEXT("RigButton"), TEXT("false"));
        Visible(G, TEXT("ArchiveTab"), false);
    }, [&] {
        G.If(Not(G, G.Valid(G.Get(TEXT("TrackedHealth")))), [&] { G.Return(); });
        G.If(G.Calc(TEXT("GreaterEqual_FloatFloat"), G.Get(TEXT("DownedAt")), TEXT("0")), [&] { G.Return(); });
        G.Set(TEXT("BrowseTime"), G.Now());
        G.Set(TEXT("BrowsePending"), G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("Events")), TEXT("0")));
    });
    G.Set(TEXT("Browsing"), TEXT("true"));
    G.Set(TEXT("Expanded"), TEXT("true"));
    G.Set(TEXT("TimelineOpen"), TEXT("false"));
    StartReview(G);
}

// The rig shares the interactive detail controls, without binding to its pawn.
void UpdateReview(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("UpdateReview"));
    G.If(G.Calc(TEXT("NotEqual_BoolBool"), G.Get(TEXT("Chinese")), UsesChinese(G)), [&] {
        G.Set(TEXT("Chinese"), UsesChinese(G));
        G.If(G.Get(TEXT("Archived")), [&] {
            Label(G, TEXT("ArchiveLabel"), LocalText(G, TEXT("LAST MISSION"), TEXT("上局复盘")));
            G.If(Not(G, G.Get(TEXT("Browsing"))), [&] { G.Return(); });
        });
        G.Set(TEXT("PaletteReady"), TEXT("false"));
        G.If(G.Get(TEXT("HubReview")), [&] { G.Local(TEXT("RefreshShare")); });
        G.Set(TEXT("RefreshingLanguage"), TEXT("true"));
        G.Local(TEXT("RenderRecap"));
        G.Set(TEXT("RefreshingLanguage"), TEXT("false"));
        // A paused playhead needs one fresh readout with zero elapsed time.
        G.If(G.Calc(TEXT("BooleanAND"), G.Get(TEXT("HasPlayhead")), Not(G, G.Get(TEXT("Playing")))), [&] {
            G.Set(TEXT("PlayStamp"), G.Now());
            G.Local(TEXT("AdvancePlay"));
        });
    });
    G.If(G.Get(TEXT("Expanded")), [&] {
        G.If(G.Get(TEXT("DragHud")), [&] {
            G.If(AltHeld(G), [&] { G.Local(TEXT("MovePanel")); }, [&] { G.Local(TEXT("DropPanel")); });
        });
        G.If(G.Get(TEXT("Playing")), [&] { G.Local(TEXT("AdvancePlay")); }, [&] {
            G.If(Not(G, G.Get(TEXT("HasPlayhead"))), [&] { G.Local(TEXT("InspectCursor")); });
        });
    });
}

// Ignore clicks from unrelated Space Rig menus.
void OpenArchive(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("OpenArchive"));
    G.If(G.Calc(TEXT("BooleanAND"), G.Get(TEXT("Archived")), AltHeld(G)), [&] { G.Local(TEXT("ToggleDetails")); });
}

// Advance the rolling history and wait for the final replication group before showing it.
void Sample(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("SampleRecap"), {{TEXT("Owning"), RecapType(K2::PC_Object, APlayerController::StaticClass())}});
    auto* Owning = RecapInput(G, TEXT("Owning"));
    // EndPlay also runs on disconnect. Only stock post-match counts as settled.
    auto* State = G.Cast(G.Value(Gameplay::StaticClass(), TEXT("GetGameState")), AFSDGameState::StaticClass());
    G.If(G.Valid(State), [&] {
        auto* Phase = G.Str(TEXT("Conv_NameToString"), {{TEXT("InName"), G.Get(TEXT("MatchState"), State, AGameState::StaticClass())}});
        G.If(EqualText(G, Phase, TEXT("WaitingPostMatch")), [&] {
            G.Set(TEXT("Settled"), Not(G, G.Get(TEXT("missionAborted"), State, AFSDGameState::StaticClass())));
        });
    });
    G.If(Not(G, G.Get(TEXT("Joined"))), [&] {
        G.Set(TEXT("Joined"), TEXT("true"));
        G.Set(TEXT("JoinedAt"), G.Now());
    });
    G.If(Not(G, G.Valid(Owning)), [&] {
        G.Set(TEXT("BlockInput"), TEXT("true"));
        G.Return();
    });
    auto* Pawn = G.Cast(G.Value(AController::StaticClass(), TEXT("K2_GetPawn"), {}, Owning), APlayerCharacter::StaticClass());
    // FSD removes the player's pawn when it opens mission results. Do not force game-only input on that transition.
    G.Set(TEXT("BlockInput"), Not(G, G.Valid(Pawn)));
    // Possession can arrive a sample before the pawn's health component.
    auto* Missing = G.Calc(TEXT("BooleanAND"), G.Valid(Pawn), Not(G, G.Valid(G.Get(TEXT("TrackedHealth")))));
    G.If(G.Calc(TEXT("BooleanOR"), Missing, Not(G, Same(G, Pawn, G.Get(TEXT("TrackedPawn"))))), [&] {
        G.Local(TEXT("BindPawn"), {{TEXT("Pawn"), Pawn}});
    });
    G.If(Not(G, G.Valid(G.Get(TEXT("TrackedHealth")))), [&] { G.Return(); });
    G.Local(TEXT("Observe"));
    G.Set(TEXT("ObservedUntil"), G.Now());
    G.If(G.Calc(TEXT("BooleanOR"), G.Get(TEXT("Displayed")), G.Get(TEXT("Browsing"))), [&] { G.Local(TEXT("UpdateReview")); });
    G.If(G.Calc(TEXT("Less_FloatFloat"), G.Get(TEXT("DownedAt")), TEXT("0")), [&] { G.Local(TEXT("SampleStates")); });
    G.If(G.Get(TEXT("Displayed")), [&] { G.Return(); });
    auto* DownAt = G.Get(TEXT("DownedAt"));
    auto* Down = G.Calc(TEXT("GreaterEqual_FloatFloat"), DownAt, TEXT("0"));
    auto* Pending = G.Calc(TEXT("Greater_IntInt"), G.Length(TEXT("Events")), TEXT("0"));
    auto* Quiet = G.Calc(TEXT("Greater_FloatFloat"), G.Calc(TEXT("Subtract_FloatFloat"), G.Now(), G.Get(TEXT("PacketEnd"))), PacketGap);
    G.If(G.Calc(TEXT("BooleanAND"), Pending, G.Calc(TEXT("BooleanAND"), Quiet, Not(G, Down))), [&] {
        G.Local(TEXT("FlushPending"));
    });
    // A guest packet can still be waiting at open. Never end that group just for the UI.
    G.If(G.Get(TEXT("BrowsePending")), [&] {
        auto* Age = G.Calc(TEXT("Subtract_FloatFloat"), G.Now(), G.Get(TEXT("BrowseTime")));
        G.If(G.Calc(TEXT("Greater_FloatFloat"), Age, TEXT("0.40")), [&] {
            G.Set(TEXT("BrowsePending"), TEXT("false"));
            SaveMoments(G);
            G.Set(TEXT("PaletteReady"), TEXT("false"));
            G.Set(TEXT("WaveReady"), TEXT("false"));
            G.Local(TEXT("RenderRecap"));
        });
    });
    auto* Elapsed = G.Calc(TEXT("Subtract_FloatFloat"), G.Now(), DownAt);
    G.If(G.Calc(TEXT("BooleanAND"), Down, G.Calc(TEXT("GreaterEqual_FloatFloat"), Elapsed, Settle)), [&] {
        G.Set(TEXT("Expanded"), TEXT("false"));
        G.Local(TEXT("CommitDown"));
        StartReview(G);
        G.Set(TEXT("Displayed"), TEXT("true"));
    });
}
