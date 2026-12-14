// Données conservées entre les niveaux (ancienne logique de BP_GameInstance).
#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "SFTypes.h"
#include "SFGameInstance.generated.h"

UCLASS()
class SPELLFORGE_API USFGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** Argent disponible. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Money")
	int32 Money = 0;

	/** Total servant à débloquer les articles. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Money")
	int32 AllMoneyInGame = 0;

	/** Artéfacts de la boutique. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	TArray<FSFShopItem> ShopArtefacts;

	/** Améliorations de la boutique. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	TArray<FSFShopItem> ShopUpgrades;

	/** Ajoute de l'argent. */
	UFUNCTION(BlueprintCallable, Category = "Money")
	void MoneyAdd(int32 Amount);

	/** Retire de l'argent. */
	UFUNCTION(BlueprintCallable, Category = "Money")
	void MoneySubtract(int32 Amount);
};
