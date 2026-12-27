// Emplacement d'exposition d'une étagère : n'affiche son article qu'une fois débloqué, puis en fournit à l'infini.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Templates/SubclassOf.h"
#include "SFShopItemTypes.h"
#include "SFShopObjectiveTypes.h"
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

	/** Table des articles (DT_ShopItems), à régler dans les Class Defaults de BP_ShopSlot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot|Table")
	TObjectPtr<UDataTable> ShopTable;

	/** Étage de la boutique où se trouve l'emplacement ; 0 : emplacement réglé à la main, sans la table. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot|Table", meta = (ClampMin = "0"))
	int32 ShopFloor = 0;

	/** Étagère où se trouve l'emplacement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot|Table")
	ESFShopShelf Shelf = ESFShopShelf::LeftEntrance;

	/** Rangée de l'emplacement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot|Table")
	ESFShopRow Row = ESFShopRow::Bottom;

	/** Place sur la rangée (1 à 3, de gauche à droite face à l'étagère). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Slot|Table", meta = (ClampMin = "1", ClampMax = "3"))
	int32 Place = 1;

	/** Vrai si l'emplacement prend son article dans la table. */
	UFUNCTION(BlueprintPure, Category = "Slot|Table")
	bool UsesTable() const { return ShopTable != nullptr && ShopFloor > 0; }

	/** Rang de l'article dans le chaudron (lu dans la table). */
	UFUNCTION(BlueprintPure, Category = "Slot|Table")
	int32 GetCauldronOrder() const { return CauldronOrder; }

	/** Lit dans la table l'article placé ici ; faux si aucune ligne ne vise cet emplacement. */
	UFUNCTION(BlueprintCallable, Category = "Slot|Table")
	bool ApplyTableRow();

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

	/** Exigences de l'objectif qui débloque l'article (vide : voir ObjectiveOreType ; sinon disponible dès le départ). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot|Unlock")
	TArray<FSFShopRequirement> Requirements;

	/** Raccourci d'une seule exigence, utilisé seulement si Requirements est vide : type de minerai (vide : aucun objectif). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Slot|Unlock")
	FName ObjectiveOreType;

	/** Raccourci d'une seule exigence : quantité de géodes à livrer (sans pureté minimale). */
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

	/** Exigences effectives de l'objectif : Requirements, sinon l'exigence unique du raccourci, sinon aucune. */
	UFUNCTION(BlueprintPure, Category = "Slot")
	TArray<FSFShopRequirement> GetEffectiveRequirements() const;

	/** Vrai si un objectif de livraison est nécessaire pour débloquer l'article. */
	UFUNCTION(BlueprintPure, Category = "Slot")
	bool HasObjective() const;

	/** Objectif atteint : débloque l'article avec fumée et son (appelé par la trémie). */
	UFUNCTION(BlueprintCallable, Category = "Slot")
	void CompleteObjective();

	/** Event : fournit une nouvelle sphère quand le joueur a pris la précédente. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : lit l'état mémorisé (le déblocage par objectif est piloté par la trémie). */
	virtual void BeginPlay() override;

private:
	/** Débloque l'article : affiche le présentoir et fait apparaître la sphère (fumée et son si demandé). */
	void Unlock(bool bAnimate);

	/** Crée une sphère sur l'emplacement. */
	void SpawnSphere();

	/** Vrai si la potion de cet emplacement a déjà été achetée. */
	bool IsPotionAlreadyBought() const;

	/** Rang dans le chaudron, copié depuis la ligne de la table. */
	int32 CauldronOrder = 0;

	/** Vrai si la table n'a aucun article pour cet emplacement. */
	bool bEmpty = false;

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
