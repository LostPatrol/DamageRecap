// Declare the stock reflected interfaces and the editor-only Pak author.
#pragma once

#include "RecapSourceAuthor.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Character.h"
#include "Engine/DataAsset.h"
#include "GameFramework/GameState.h"
#include "PureRecapAuthor.generated.h"

// Editor declaration only. The cooked graph reads the local replica.
UCLASS(BlueprintType)
class AFSDGameState : public AGameState
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly)
    bool missionAborted = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHealthChangedSig, float, Health);

UCLASS(BlueprintType)
class UHealthComponentBase : public UActorComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintAssignable)
    FHitSig OnHit;
    UPROPERTY(BlueprintAssignable)
    FHealthChangedSig OnHealthChanged;
    // Link the cooked graph to the game's effective health getter.
    UFUNCTION(BlueprintPure)
    float GetHealth() const { return 0.f; }
    // The authority disables damage during spawn and scripted protection.
    UFUNCTION(BlueprintPure)
    bool GetCanTakeDamage() const { return true; }
};

UCLASS(BlueprintType)
class UHealthComponent : public UHealthComponentBase
{
    GENERATED_BODY()
public:
    // Link the cooked graph to the game's effective shield getter.
    UFUNCTION(BlueprintPure)
    float GetArmor() const { return 0.f; }
};

UCLASS(BlueprintType)
class UPlayerHealthComponent : public UHealthComponent
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintAssignable)
    FHitSig OnPlayerHit;
    UPROPERTY(BlueprintAssignable)
    FHealthChangedSig OnArmorDamaged;
    // Read the reflected perk flag as well as the computed status.
    UPROPERTY(BlueprintReadOnly)
    bool IronWillActive = false;
    // Exclude perk transitions even when health counters are reset.
    UFUNCTION(BlueprintPure)
    bool GetIronWillActive() const { return false; }
};

UCLASS(BlueprintType)
class UPawnAffliction : public UDataAsset
{
    GENERATED_BODY()
};

UCLASS(BlueprintType)
class UPawnAfflictionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    // Only the native flag establishes that an effect is present.
    UFUNCTION(BlueprintPure)
    bool IsAfflictedBy(UPawnAffliction* Affliction) const { return false; }
};

UCLASS(BlueprintType)
class UPlayerAfflictionComponent : public UPawnAfflictionComponent
{
    GENERATED_BODY()
};

UCLASS(BlueprintType)
class APlayerCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly)
    UPlayerHealthComponent* HealthComponent = nullptr;
    UPROPERTY(BlueprintReadOnly)
    UPlayerAfflictionComponent* PawnAfflictionComponent = nullptr;
    // Use the player's actual freeze state.
    UFUNCTION(BlueprintPure)
    bool IsFrozen() const { return false; }
    // Read the local downed state through the stock reflected function.
    UFUNCTION(BlueprintPure)
    bool IsDown() const { return false; }
    // Use the attacker's displayed name for friendly damage.
    UFUNCTION(BlueprintPure)
    FString GetPlayerName() const { return FString(); }
};

UCLASS()
class UPureRecapAuthorCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    // Author the initializer and the local recap widget.
    virtual int32 Main(const FString& Params) override;
};
