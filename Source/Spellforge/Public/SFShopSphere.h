// Sphère de cristal de la boutique : objet physique à part entière (achat par jet dans le cercle, bris par jet puissant).
#pragma once

#include "CoreMinimal.h"
#include "SFItemBase.h"
#include "Templates/SubclassOf.h"
#include "SFShopSphere.generated.h"

class UMaterialInterface;
class UNiagaraSystem;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Cycle d'une sphère : non payée (transparente) -> jetée dans le cercle -> payée à la clochette (jaune)
 * -> jetée avec au moins 75 % de la force max -> se brise et libère l'objet.
 * Une potion (bPotion) applique son amélioration dès le paiement et disparaît.
 */
UCLASS()
class SPELLFORGE_API ASFShopSphere : public ASFItemBase
{
	GENERATED_BODY()

public:
	/** Crée le mesh physique (sphère) et le mesh miniature qu'elle contient. */
	ASFShopSphere();

	/** Classe de l'objet réel libéré quand la sphère payée se brise. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	TSubclassOf<AActor> ItemClass;

	/** Prix de l'article. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop", meta = (ClampMin = "0"))
	int32 Price = 0;

	/** Vrai pour une potion (amélioration à achat unique, sans bris). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	bool bPotion = false;

	/** Identifiant de l'amélioration appliquée au paiement (potions). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	FName UpgradeId;

	/** Vrai une fois l'achat validé à la clochette. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Shop")
	bool bPaid = false;

	/** Part de la force de jet maximale à atteindre pour briser la sphère (0.75 = 75 %). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Break", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float BreakThresholdRatio = 0.75f;

	/** Durée pendant laquelle un jet puissant reste « armé » en attendant l'impact (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Break", meta = (ClampMin = "0.1"))
	float ArmDuration = 4.f;

	/** Durée avant disparition d'une sphère non payée laissée à terre (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Vanish", meta = (ClampMin = "1.0"))
	float UnpaidLifetime = 30.f;

	/** Matériau de la sphère non payée (cristal transparent). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Visual")
	TObjectPtr<UMaterialInterface> UnpaidMaterial;

	/** Matériau de la sphère payée (jaune semi-transparent). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Visual")
	TObjectPtr<UMaterialInterface> PaidMaterial;

	/** Effet joué au bris de la sphère. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Visual")
	TObjectPtr<UNiagaraSystem> BreakEffect;

	/** Effet de fumée joué quand la sphère disparaît (temps écoulé). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Visual")
	TObjectPtr<UNiagaraSystem> VanishEffect;

	/** Effet d'éclair joué quand la sphère non payée sort de la boutique. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Visual")
	TObjectPtr<UNiagaraSystem> LightningEffect;

	/** Son du bris. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Audio")
	TObjectPtr<USoundBase> BreakSound;

	/** Son de l'éclair. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop|Audio")
	TObjectPtr<USoundBase> LightningSound;

	/** Renseigne l'article contenu : objet libéré, prix, potion, miniature. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void InitSphere(TSubclassOf<AActor> InItemClass, int32 InPrice, bool bInPotion, FName InUpgradeId,
		UStaticMesh* InMiniature);

	/** Valide le paiement : la sphère devient jaune (ou la potion applique son amélioration et disparaît). */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void MarkPaid();

	/** Brise la sphère : libère l'objet si elle est payée, sinon rien n'en sort. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void BreakSphere();

	/** Fait disparaître la sphère non payée, avec un éclair (sortie de boutique) ou de la fumée (temps écoulé). */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void VanishUnpaid(bool bWithLightning);

	/** Signale que la sphère est (ou n'est plus) dans le cercle magique : elle ne s'évapore pas tant qu'elle y est. */
	void SetInPurchaseZone(bool bInZone);

	/** Maintient la sphère immobile sur son étagère (sans gravité, sans roulis) jusqu'à ce que le joueur la saisisse. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void PinToShelf(const FTransform& Home);

	/** Event : lancée par le joueur ; arme le bris si la force atteint le seuil. */
	virtual void ThrowObject(float ThrowForce) override;

	/** Event : décompte la disparition d'une sphère non payée laissée à terre et le délai d'armement. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : branche la détection d'impact et applique le matériau non payé. */
	virtual void BeginPlay() override;

private:
	/** Event : impact de la sphère ; la brise si un jet puissant l'a armée. */
	UFUNCTION()
	void OnSphereHit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		FVector NormalImpulse, const FHitResult& Hit);

	/** Lâche la sphère si le joueur la tient en main. */
	void ReleaseFromPlayer();

	/** Vrai si le joueur tient cette sphère. */
	bool IsHeldByPlayer() const;

	/** Applique le matériau selon l'état payé ou non. */
	void RefreshMaterial();

	/** Mesh miniature affiché à l'intérieur de la sphère. */
	UPROPERTY(VisibleAnywhere, Category = "Shop")
	TObjectPtr<UStaticMeshComponent> MiniatureComp;

	/** Vrai tant qu'un jet puissant attend l'impact pour briser la sphère. */
	bool bBreakArmed = false;

	/** Temps restant avant la fin de l'armement (s). */
	float ArmTimeLeft = 0.f;

	/** Temps passé non payée, hors du cercle et hors des mains (s). */
	float UnpaidElapsed = 0.f;

	/** Vrai tant que la sphère est dans le cercle magique. */
	bool bInPurchaseZone = false;

	/** Évite de traiter deux fois la destruction de la sphère. */
	bool bConsumed = false;

	/** Vrai tant que la sphère est posée sur l'étagère et n'a pas encore été saisie. */
	bool bPinnedOnShelf = false;

	/** Position et orientation de la sphère sur l'étagère. */
	FTransform ShelfHome;

	/** Fin de l'épinglage : rend la gravité à la sphère (elle vient d'être saisie ou déplacée). */
	void UnpinFromShelf();
};
