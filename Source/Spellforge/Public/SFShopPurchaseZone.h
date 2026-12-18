// Cercle magique d'achat : compte les sphères jetées dedans et affiche le total flottant.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFShopPurchaseZone.generated.h"

class ASFShopSphere;
class UBoxComponent;
class UPrimitiveComponent;
class UTextRenderComponent;
struct FHitResult;

/** Résultat d'une tentative de paiement à la clochette. */
UENUM(BlueprintType)
enum class ESFShopPayResult : uint8
{
	/** Paiement accepté : les sphères du cercle sont devenues payées. */
	Paid,
	/** Aucune sphère non payée dans le cercle. */
	NothingToPay,
	/** Le joueur n'a pas assez d'argent. */
	NotEnoughMoney
};

UCLASS()
class SPELLFORGE_API ASFShopPurchaseZone : public AActor
{
	GENERATED_BODY()

public:
	/** Crée le volume du cercle et le panneau de prix flottant. */
	ASFShopPurchaseZone();

	/** Hauteur du prix flottant au-dessus du cercle (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = "0"))
	float TotalHeight = 160.f;

	/** Somme à payer : prix des sphères non payées présentes dans le cercle. */
	UFUNCTION(BlueprintPure, Category = "Shop")
	int32 GetUnpaidTotal() const;

	/** Tente de payer : débite l'argent et marque toutes les sphères non payées du cercle comme payées. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	ESFShopPayResult TryPay();

	/** Event : oriente le prix flottant vers la caméra du joueur. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : branche la détection des sphères et initialise le texte. */
	virtual void BeginPlay() override;

private:
	/** Event : une sphère entre dans le cercle. */
	UFUNCTION()
	void OnZoneBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : une sphère sort du cercle. */
	UFUNCTION()
	void OnZoneEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	/** Met à jour le texte du total (masqué quand il n'y a rien à payer). */
	void RefreshTotalText();

	/** Sphères actuellement dans le cercle. */
	TArray<TWeakObjectPtr<ASFShopSphere>> SpheresInZone;

	/** Volume du cercle magique. */
	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<UBoxComponent> Zone;

	/** Prix total flottant. */
	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<UTextRenderComponent> TotalText;
};
