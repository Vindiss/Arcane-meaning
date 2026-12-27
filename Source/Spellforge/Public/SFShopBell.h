// Clochette du comptoir : valide le paiement des sphères présentes dans le cercle magique.
#pragma once

#include "CoreMinimal.h"
#include "SFItemBase.h"
#include "SFShopBell.generated.h"

class ASFShopPurchaseZone;
class USoundBase;
class UStaticMeshComponent;

UCLASS()
class SPELLFORGE_API ASFShopBell : public ASFItemBase
{
	GENERATED_BODY()

public:
	/** Crée le mesh de la clochette (à renseigner) ; elle n'est pas ramassable. */
	ASFShopBell();

	/** Cercle magique dont la clochette valide le paiement (à renseigner sur l'instance placée). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Shop")
	TObjectPtr<ASFShopPurchaseZone> LinkedZone;

	/** Son d'un paiement accepté. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Audio")
	TObjectPtr<USoundBase> RingSound;

	/** Son d'un paiement refusé (pas assez d'argent). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Audio")
	TObjectPtr<USoundBase> DenySound;

	/** Son quand le cercle est vide (rien à payer). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Audio")
	TObjectPtr<USoundBase> EmptySound;

	/** Délai minimal entre deux coups de clochette (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = "0.1"))
	float Cooldown = 0.8f;

	/** Amplitude du balancement de la clochette quand elle sonne (degrés). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	float SwingAmplitude = 12.f;

	/** Event : le joueur actionne la clochette (touche d'activation) ; tente le paiement. */
	virtual void ToggleOnOff() override;

	/** Event : anime le balancement de la clochette. */
	virtual void Tick(float DeltaSeconds) override;

private:
	/** Mesh de la clochette, à renseigner dans BP_ShopBell (la propriété permet d'enregistrer ce réglage). */
	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<UStaticMeshComponent> BellMesh;

	/** Temps écoulé depuis le dernier coup, négatif au repos (s). */
	float SwingElapsed = -1.f;

	/** Instant du dernier coup (s). */
	float LastRingTime = -100.f;
};
