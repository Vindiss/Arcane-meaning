// Emplacement d'exposition d'une étagère : n'affiche son article qu'une fois débloqué, puis en fournit à l'infini.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Templates/SubclassOf.h"
#include "SFShopSlot.generated.h"

class ASFShopSphere;
class UNiagaraSystem;
class USceneComponent;
class USoundBase;
class UStaticMesh;
class UTextRenderComponent;

UCLASS()
class SPELLFORGE_API ASFShopSlot : public AActor
{
	GENERATED_BODY()

public:
	/** Crée la racine et le présentoir (nom et prix). */
	ASFShopSlot();

	/** Identifiant unique de l'emplacement (sert à mémoriser son déblocage). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	FName SlotId;

	/** Nom affiché sur le présentoir. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	FText ItemName;

	/** Prix de l'article. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot", meta = (ClampMin = "0"))
	int32 Price = 0;

	/** Objet réel libéré quand la sphère payée se brise (inutile pour une potion). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	TSubclassOf<AActor> ItemClass;

	/** Mesh miniature affiché dans la sphère (ou dans la fiole d'une potion). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	TObjectPtr<UStaticMesh> MiniatureMesh;

	/** Vrai si l'article est une potion (amélioration à achat unique). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot|Potion")
	bool bPotion = false;

	/** Identifiant de l'amélioration achetée avec la potion. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot|Potion")
	FName UpgradeId;

	/** Type de minerai à livrer pour débloquer l'article (vide : disponible dès le départ). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot|Unlock")
	FName ObjectiveOreType;

	/** Quantité cumulée de ce minerai à livrer à la trémie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot|Unlock", meta = (ClampMin = "1"))
	int32 ObjectiveQuantity = 1;

	/** Classe de sphère à créer (pour régler matériaux et effets dans un Blueprint). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot")
	TSubclassOf<ASFShopSphere> SphereClass;

	/** Hauteur d'apparition de la sphère au-dessus de l'emplacement (cm) : son centre, posée sur l'étagère. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot")
	float SpawnHeightOffset = 20.f;

	/** Délai avant qu'une nouvelle sphère remplace celle que le joueur a prise (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot", meta = (ClampMin = "0.1"))
	float RespawnDelay = 1.5f;

	/** Distance à partir de laquelle la sphère est considérée comme prise (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot", meta = (ClampMin = "10"))
	float TakenDistance = 40.f;

	/** Nuage de fumée joué à l'apparition de l'article. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot|Effects")
	TObjectPtr<UNiagaraSystem> SmokeEffect;

	/** Son d'apparition (type « Animal Crossing »). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot|Effects")
	TObjectPtr<USoundBase> AppearSound;

	/** Vrai une fois l'article débloqué (visible et prélevable). */
	UFUNCTION(BlueprintPure, Category = "Slot")
	bool IsUnlocked() const { return bUnlocked; }

	/** Event : fournit une nouvelle sphère quand le joueur a pris la précédente. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : lit l'état mémorisé et écoute les livraisons de minerais. */
	virtual void BeginPlay() override;

	/** Event : se désabonne des livraisons. */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	/** Event : des minerais ont été livrés ; débloque l'article si l'objectif est atteint. */
	UFUNCTION()
	void OnOreDelivered(FName OreType, int32 TotalForType);

	/** Débloque l'article : affiche le présentoir et fait apparaître la sphère (fumée et son si demandé). */
	void Unlock(bool bAnimate);

	/** Crée une sphère sur l'emplacement. */
	void SpawnSphere();

	/** Vrai si la potion de cet emplacement a déjà été achetée. */
	bool IsPotionAlreadyBought() const;

	/** Présentoir : nom et prix de l'article. */
	UPROPERTY(VisibleAnywhere, Category = "Slot")
	TObjectPtr<UTextRenderComponent> LabelText;

	/** Sphère actuellement posée sur l'emplacement. */
	TWeakObjectPtr<ASFShopSphere> CurrentSphere;

	/** Compte à rebours avant la prochaine sphère (s), négatif quand aucune n'est attendue. */
	float RespawnTimer = -1.f;

	/** Vrai une fois l'article débloqué. */
	bool bUnlocked = false;
};
