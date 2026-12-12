// Declare the stock reflected interfaces and the editor-only Pak author.
#pragma once

#include "RecapSourceAuthor.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Character.h"
#include "PureRecapAuthor.generated.h"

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
};

UCLASS(BlueprintType)
class APlayerCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    UPROPERTY(BlueprintReadOnly)
    UPlayerHealthComponent* HealthComponent = nullptr;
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
