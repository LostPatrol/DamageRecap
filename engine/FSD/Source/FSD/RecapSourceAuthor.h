// Editor declarations for reading the stock hit delegate's weak object fields.
#pragma once

#include "Commandlets/Commandlet.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "RecapSourceAuthor.generated.h"

UCLASS(BlueprintType)
class UDamageClass : public UDataAsset
{
    GENERATED_BODY()
};

USTRUCT(BlueprintType)
struct FDamageData
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadWrite)
    UDamageClass* DamageClass = nullptr;

    UPROPERTY(BlueprintReadWrite)
    TWeakObjectPtr<AController> Instigator;

    UPROPERTY(BlueprintReadWrite)
    TWeakObjectPtr<AActor> DamageCauser;

    UPROPERTY(BlueprintReadWrite)
    bool IsFriendlyFire = false;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FHitSig, float, Damage, const FDamageData&, DamageData, bool, anyHealthLost);

UCLASS()
class URecapSourceAuthorCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    // Author the single cooked reader Blueprint.
    virtual int32 Main(const FString& Params) override;
};
