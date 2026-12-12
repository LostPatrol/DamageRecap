// Bind the owner-local widget to the stock pawn and health lifecycle.

// Match the script baseline's periodic backup samples and discovery cadence.
const TCHAR* const SampleInterval = TEXT("0.075");

// Reset the current life and close the panel immediately on recovery.
void ClearLife(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("ClearLife"));
    G.Set(TEXT("DownedAt"), TEXT("-1"));
    G.Set(TEXT("Displayed"), TEXT("false"));
    G.Set(TEXT("Expanded"), TEXT("false"));
    G.Array(TEXT("Array_Clear"), TEXT("Events"));
    G.Array(TEXT("Array_Clear"), TEXT("EventNames"));
    Visible(G, TEXT("RecapPanel"), false);
}

// Sample effective HP and shields once, without mistaking a refill for damage.
void Observe(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("Observe"));
    auto* Health = G.Get(TEXT("TrackedHealth"));
    auto* Pawn = G.Get(TEXT("TrackedPawn"));
    auto* Hp = G.Value(UHealthComponentBase::StaticClass(), TEXT("GetHealth"), {}, Health);
    auto* Shield = G.Value(UHealthComponent::StaticClass(), TEXT("GetArmor"), {}, Health);
    auto* Down = G.Value(APlayerCharacter::StaticClass(), TEXT("IsDown"), {}, Pawn);
    auto* WasDown = G.Calc(TEXT("GreaterEqual_FloatFloat"), G.Get(TEXT("DownedAt")), TEXT("0"));
    G.If(G.Calc(TEXT("BooleanAND"), Not(G, Down), WasDown), [&] {
        G.Local(TEXT("ClearLife"));
        G.Set(TEXT("PreviousHp"), Hp);
        G.Set(TEXT("PreviousShield"), Shield);
        G.Return();
    });
    G.If(G.Calc(TEXT("BooleanAND"), Down, Not(G, WasDown)), [&] { G.Set(TEXT("DownedAt"), G.Now()); });
    auto* HpLost = G.Calc(TEXT("FMax"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("PreviousHp")), Hp), TEXT("0"));
    auto* ShieldLost = G.Calc(TEXT("FMax"), G.Calc(TEXT("Subtract_FloatFloat"), G.Get(TEXT("PreviousShield")), Shield), TEXT("0"));
    auto* Lost = G.Calc(TEXT("BooleanOR"), G.Calc(TEXT("Greater_FloatFloat"), HpLost, Epsilon), G.Calc(TEXT("Greater_FloatFloat"), ShieldLost, Epsilon));
    G.If(G.Calc(TEXT("BooleanAND"), Not(G, G.Get(TEXT("Displayed"))), Lost), [&] {
        G.Local(TEXT("RecordEvent"), {{TEXT("At"), G.Now()}, {TEXT("Hp"), HpLost}, {TEXT("Shield"), ShieldLost}, {TEXT("Source"), TEXT("")}});
    });
    G.Set(TEXT("PreviousHp"), Hp);
    G.Set(TEXT("PreviousShield"), Shield);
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
    G.Set(TEXT("TrackedHealth"), Health);
    G.If(Not(G, G.Valid(Health)), [&] { G.Return(); });
    G.Set(TEXT("PreviousHp"), G.Value(UHealthComponentBase::StaticClass(), TEXT("GetHealth"), {}, Health));
    G.Set(TEXT("PreviousShield"), G.Value(UHealthComponent::StaticClass(), TEXT("GetArmor"), {}, Health));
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
        auto* Fields = G.Add<UK2Node_BreakStruct>();
        Fields->StructType = FDamageData::StaticStruct();
        Fields->AllocateDefaultPins();
        Link(Port(Event, TEXT("DamageData")), Port(Fields, TEXT("DamageData")));
        auto* Source = G.Local(TEXT("ResolveSource"), {{TEXT("Causer"), Port(Fields, TEXT("DamageCauser"))},
            {TEXT("Instigator"), Port(Fields, TEXT("Instigator"))}, {TEXT("Kind"), Port(Fields, TEXT("DamageClass"))},
            {TEXT("Friendly"), Port(Fields, TEXT("IsFriendlyFire"))}});
        FRecapArg Amount = Guest ? FRecapArg(Port(Event, TEXT("Damage"))) : FRecapArg(TEXT("0"));
        G.Local(TEXT("RecordEvent"), {{TEXT("At"), G.Now()}, {TEXT("Hp"), Amount}, {TEXT("Shield"), TEXT("0")}, {TEXT("Source"), Port(Source, TEXT("Result"))}});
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

// Expose the same compact/detail toggle to the owning player's F7 key.
void ToggleDetails(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("ToggleDetails"));
    G.If(G.Get(TEXT("Displayed")), [&] {
        G.Set(TEXT("Expanded"), Not(G, G.Get(TEXT("Expanded"))));
        G.Local(TEXT("RenderRecap"));
    });
}

// Advance the rolling history and wait for the final replication group before showing it.
void Sample(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("SampleRecap"), {{TEXT("Owning"), RecapType(K2::PC_Object, APlayerController::StaticClass())}});
    auto* Owning = RecapInput(G, TEXT("Owning"));
    G.If(Not(G, G.Valid(Owning)), [&] { G.Return(); });
    auto* Pawn = G.Cast(G.Value(AController::StaticClass(), TEXT("K2_GetPawn"), {}, Owning), APlayerCharacter::StaticClass());
    // Possession can arrive a sample before the pawn's health component.
    auto* Missing = G.Calc(TEXT("BooleanAND"), G.Valid(Pawn), Not(G, G.Valid(G.Get(TEXT("TrackedHealth")))));
    G.If(G.Calc(TEXT("BooleanOR"), Missing, Not(G, Same(G, Pawn, G.Get(TEXT("TrackedPawn"))))), [&] {
        G.Local(TEXT("BindPawn"), {{TEXT("Pawn"), Pawn}});
    });
    G.If(Not(G, G.Valid(G.Get(TEXT("TrackedHealth")))), [&] { G.Return(); });
    G.Local(TEXT("Observe"));
    G.If(G.Get(TEXT("Displayed")), [&] { G.Return(); });
    auto* DownAt = G.Get(TEXT("DownedAt"));
    auto* Down = G.Calc(TEXT("GreaterEqual_FloatFloat"), DownAt, TEXT("0"));
    auto* Anchor = G.Value(Math::StaticClass(), TEXT("SelectFloat"), {{TEXT("A"), DownAt}, {TEXT("B"), G.Now()}, {TEXT("bPickA"), Down}});
    G.Local(TEXT("TrimHistory"), {{TEXT("Cutoff"), G.Calc(TEXT("Subtract_FloatFloat"), Anchor, Window)}});
    auto* Elapsed = G.Calc(TEXT("Subtract_FloatFloat"), G.Now(), DownAt);
    G.If(G.Calc(TEXT("BooleanAND"), Down, G.Calc(TEXT("GreaterEqual_FloatFloat"), Elapsed, Settle)), [&] {
        G.Set(TEXT("Expanded"), TEXT("false"));
        G.Local(TEXT("BuildSnapshot"));
        G.Local(TEXT("RenderRecap"));
        G.Set(TEXT("Displayed"), TEXT("true"));
    });
}
