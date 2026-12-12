// Read actual game-supplied objects and preserve the script's source-label fallbacks.

// Resolve the class or asset name without the Blueprint-generated class suffix.
Pin* ActorClassName(FRecapGraph& G, Pin* Actor)
{
    auto* Class = G.Value(Gameplay::StaticClass(), TEXT("GetObjectClass"), {{TEXT("Object"), Actor}});
    auto* Name = G.Value(System::StaticClass(), TEXT("GetClassDisplayName"), {{TEXT("Class"), Class}});
    auto* Suffix = G.Str(TEXT("FindSubstring"), {{TEXT("SearchIn"), Name}, {TEXT("Substring"), TEXT("_C")}, {TEXT("bSearchFromEnd"), TEXT("true")}});
    auto* HasSuffix = G.Calc(TEXT("EqualEqual_IntInt"), Suffix, G.Calc(TEXT("Subtract_IntInt"), G.Str(TEXT("Len"), {{TEXT("S"), Name}}), TEXT("2")));
    return G.Value(Math::StaticClass(), TEXT("SelectString"),
        {{TEXT("A"), G.Str(TEXT("Left"), {{TEXT("SourceString"), Name}, {TEXT("Count"), Suffix}})}, {TEXT("B"), Name}, {TEXT("bPickA"), HasSuffix}});
}

// Remove a known asset prefix without affecting the rest of the name.
Pin* DropPrefix(FRecapGraph& G, Pin* Value, const TCHAR* Prefix, const TCHAR* Replacement = TEXT(""))
{
    auto* Suffix = G.Str(TEXT("RightChop"), {{TEXT("SourceString"), Value}, {TEXT("Count"), FString::FromInt(FCString::Strlen(Prefix))}});
    return G.Value(Math::StaticClass(), TEXT("SelectString"),
        {{TEXT("A"), Join(G, Replacement, Suffix)}, {TEXT("B"), Value}, {TEXT("bPickA"), Starts(G, Value, Prefix)}});
}

// Turn underscores and lower-to-upper transitions into readable labels.
void CleanLabel(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("CleanLabel"), {{TEXT("Label"), RecapType(K2::PC_String)}}, RecapType(K2::PC_String));
    auto* Label = G.Str(TEXT("Replace"), {{TEXT("SourceString"), RecapInput(G, TEXT("Label"))},
        {TEXT("From"), TEXT("_")}, {TEXT("To"), TEXT(" ")}});
    G.Set(TEXT("CleanedLabel"), TEXT(""));
    G.Set(TEXT("PreviousLower"), TEXT("false"));
    G.Loop(TEXT("0"), G.Calc(TEXT("Subtract_IntInt"), G.Str(TEXT("Len"), {{TEXT("S"), Label}}), TEXT("1")), [&](Pin* Index) {
        auto* Character = G.Str(TEXT("GetSubstring"), {{TEXT("SourceString"), Label}, {TEXT("StartIndex"), Index}, {TEXT("Length"), TEXT("1")}});
        auto* Lower = G.Str(TEXT("ToLower"), {{TEXT("SourceString"), Character}});
        auto* Upper = G.Str(TEXT("ToUpper"), {{TEXT("SourceString"), Character}});
        auto* IsUpper = G.Str(TEXT("NotEqual_StrStr"), {{TEXT("A"), Character}, {TEXT("B"), Lower}});
        G.If(G.Calc(TEXT("BooleanAND"), G.Get(TEXT("PreviousLower")), IsUpper), [&] {
            G.Set(TEXT("CleanedLabel"), Join(G, G.Get(TEXT("CleanedLabel")), TEXT(" ")));
        });
        G.Set(TEXT("CleanedLabel"), Join(G, G.Get(TEXT("CleanedLabel")), Character));
        G.Set(TEXT("PreviousLower"), G.Str(TEXT("NotEqual_StrStr"), {{TEXT("A"), Character}, {TEXT("B"), Upper}}));
    });
    G.Return(G.Get(TEXT("CleanedLabel")));
}

// Remember the class while the player is still present for later icon lookup.
void PlayerLabel(FRecapGraph& G, Pin* Trimmed, Pin* Pawn)
{
    G.If(HasText(G, Trimmed), [&] {
        auto* Known = Port(G.Array(TEXT("Array_Contains"), TEXT("PlayerNames"), {{TEXT("ItemToFind"), Trimmed}}), TEXT("ReturnValue"));
        G.If(G.Calc(TEXT("BooleanAND"), G.Valid(Pawn), Not(G, Known)), [&] {
            Append(G, TEXT("PlayerNames"), Trimmed);
            Append(G, TEXT("PlayerClasses"), ActorClassName(G, Pawn));
        });
        G.Return(Trimmed);
    });
}

// Walk the same bounded set of replicated owner/instigator references as the JS reader.
void ResolveSource(UBlueprint* BP)
{
    auto G = RecapFunction(BP, TEXT("ResolveSource"), {{TEXT("Causer"), RecapType(K2::PC_Object, AActor::StaticClass())},
        {TEXT("Instigator"), RecapType(K2::PC_Object, AController::StaticClass())}, {TEXT("Kind"), RecapType(K2::PC_Object, UDamageClass::StaticClass())},
        {TEXT("Friendly"), RecapType(K2::PC_Boolean)}}, RecapType(K2::PC_String));
    auto* Cause = RecapInput(G, TEXT("Causer"));
    auto* Kind = G.Value(System::StaticClass(), TEXT("GetObjectName"), {{TEXT("Object"), RecapInput(G, TEXT("Kind"))}});
    G.If(EqualText(G, Kind, TEXT("DMG_Falling")), [&] { G.Return(TEXT("Fall damage")); });
    G.Array(TEXT("Array_Clear"), TEXT("ActorQueue"));
    G.Array(TEXT("Array_Clear"), TEXT("SeenActors"));
    Append(G, TEXT("ActorQueue"), Cause);
    Append(G, TEXT("ActorQueue"), RecapInput(G, TEXT("Instigator")));
    G.Loop(TEXT("0"), TEXT("9"), [&](Pin* Index) {
        auto* HasIndex = G.Calc(TEXT("Less_IntInt"), Index, G.Length(TEXT("ActorQueue")));
        G.If(HasIndex, [&] {
            auto* Actor = G.At(TEXT("ActorQueue"), Index);
            auto* Seen = Port(G.Array(TEXT("Array_Contains"), TEXT("SeenActors"), {{TEXT("ItemToFind"), Actor}}), TEXT("ReturnValue"));
            G.If(G.Calc(TEXT("BooleanAND"), G.Valid(Actor), Not(G, Seen)), [&] {
                Append(G, TEXT("SeenActors"), Actor);
                auto* Name = ActorClassName(G, Actor);
                G.If(Starts(G, Name, TEXT("ENE_")), [&] {
                    G.If(EqualText(G, Name, TEXT("ENE_Spider_Grunt_Normal")), [&] { G.Return(TEXT("Glyphid Grunt")); });
                    G.If(EqualText(G, Name, TEXT("ENE_Spider_Grunt_Guard")), [&] { G.Return(TEXT("Glyphid Guard")); });
                    G.If(EqualText(G, Name, TEXT("ENE_Spider_Grunt_Attacker")), [&] { G.Return(TEXT("Glyphid Slasher")); });
                    G.If(EqualText(G, Name, TEXT("ENE_Spider_Tank_Normal")), [&] { G.Return(TEXT("Glyphid Praetorian")); });
                    G.If(EqualText(G, Name, TEXT("ENE_Spider_ShieldTank")), [&] { G.Return(TEXT("Glyphid Oppressor")); });
                    G.If(EqualText(G, Name, TEXT("ENE_Spider_Exploding")), [&] { G.Return(TEXT("Glyphid Exploder")); });
                    G.If(EqualText(G, Name, TEXT("ENE_Spider_Buffer")), [&] { G.Return(TEXT("Glyphid Warden")); });
                    auto* Label = DropPrefix(G, DropPrefix(G, Name, TEXT("ENE_")), TEXT("Spider_"), TEXT("Glyphid_"));
                    G.Return(Port(G.Local(TEXT("CleanLabel"), {{TEXT("Label"), Label}}), TEXT("Result")));
                });
                auto* Player = G.Cast(Actor, APlayerCharacter::StaticClass());
                G.If(G.Valid(Player), [&] {
                    G.If(Same(G, Player, G.Get(TEXT("TrackedPawn"))), [&] { G.Return(TEXT("Self damage")); });
                    auto* PlayerName = G.Value(APlayerCharacter::StaticClass(), TEXT("GetPlayerName"), {}, Player);
                    auto* Trimmed = G.Str(TEXT("Trim"), {{TEXT("SourceString"), PlayerName}});
                    PlayerLabel(G, Trimmed, Player);
                });
                G.If(G.Calc(TEXT("EqualEqual_IntInt"), Index, TEXT("1")), [&] {
                    auto* Controller = G.Cast(Actor, AController::StaticClass());
                    G.If(G.Valid(Controller), [&] {
                        auto* Pawn = G.Value(AController::StaticClass(), TEXT("K2_GetPawn"), {}, Controller);
                        G.If(Same(G, Pawn, G.Get(TEXT("TrackedPawn"))), [&] { G.Return(TEXT("Self damage")); });
                        auto* State = G.Get(TEXT("PlayerState"), Controller, AController::StaticClass());
                        G.If(G.Valid(State), [&] {
                            auto* Name = G.Value(APlayerState::StaticClass(), TEXT("GetPlayerName"), {}, State);
                            auto* Trimmed = G.Str(TEXT("Trim"), {{TEXT("SourceString"), Name}});
                            PlayerLabel(G, Trimmed, Pawn);
                        });
                        Append(G, TEXT("ActorQueue"), Pawn);
                    });
                });
                Append(G, TEXT("ActorQueue"), G.Value(AActor::StaticClass(), TEXT("GetInstigator"), {}, Actor));
                Append(G, TEXT("ActorQueue"), G.Value(AActor::StaticClass(), TEXT("GetOwner"), {}, Actor));
            });
        });
    });
    G.If(RecapInput(G, TEXT("Friendly")), [&] { G.Return(TEXT("Friendly fire")); });
    G.If(G.Valid(Cause), [&] {
        auto* Label = ActorClassName(G, Cause);
        // The stock puddle survives its instigator. Only use specific causers after the live owner chain.
        const TCHAR* const ResidualSources[][2] = {
            {TEXT("BP_Spider_Lobber_Puddle"), TEXT("Glyphid Lobber")},
            {TEXT("PRJ_Spider_Lobber_Projectile"), TEXT("Glyphid Lobber")},
            {TEXT("PRJ_Spider_Lobber_Projectile_Fragment"), TEXT("Glyphid Lobber")},
            {TEXT("PRJ_StaticBomber"), TEXT("Barrage Infector")},
            {TEXT("PRJ_TentaclePlant_New"), TEXT("Tentacle Plant")},
            {TEXT("BP_StabberVine_Claw"), TEXT("Stabber Vines")}
        };
        for (const auto& Source : ResidualSources)
            G.If(EqualText(G, Label, Source[0]), [&] { G.Return(Source[1]); });
        for (auto* Prefix : {TEXT("BP_"), TEXT("WPN_"), TEXT("PRJ_"), TEXT("ENE_")}) Label = DropPrefix(G, Label, Prefix);
        G.Return(Port(G.Local(TEXT("CleanLabel"), {{TEXT("Label"), Label}}), TEXT("Result")));
    });
    G.If(G.Valid(RecapInput(G, TEXT("Kind"))), [&] {
        G.Return(Port(G.Local(TEXT("CleanLabel"), {{TEXT("Label"), DropPrefix(G, Kind, TEXT("DMG_"))}}), TEXT("Result")));
    });
    G.Return(Unknown);
}
