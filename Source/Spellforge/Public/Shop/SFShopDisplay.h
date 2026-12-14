// SpellForge - boutique (sf-05) : présentoir d'un article.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFInteractable.h"
#include "Engine/DataTable.h"
#include "Shop/SFShopLibrary.h"
#include "SFShopDisplay.generated.h"

class ASFShopItem;
class USFProgressionSubsystem;
class UStaticMesh;
class UStaticMeshComponent;
class UTextRenderComponent;

/**
 * Présentoir d'un article (un par article et par boutique d'étage). Affiche nom, prix et progression, et fait
 * apparaître l'article quand il est achetable. Viser le socle et interagir rappelle un article égaré.
 */
UCLASS()
class SPELLFORGE_API ASFShopDisplay : public AActor, public ISFInteractable
{
	GENERATED_BODY()

public:
	/** Crée le socle, le point d'apparition et le texte. */
	ASFShopDisplay();

	/**
	 * Fixe la progression utilisée (tests). En jeu, elle vient de la GameInstance.
	 * @param InProgression  Subsystem de progression.
	 */
	void SetProgression(USFProgressionSubsystem* InProgression);

	/** Met à jour le texte et fait apparaître, retire ou rappelle l'article selon son état. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Shop")
	void RefreshDisplay();

	/**
	 * Article actuellement proposé.
	 * @return Acteur sur le présentoir ou emporté, nul s'il n'y en a pas.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Shop")
	ASFShopItem* GetSpawnedItem() const;

	/**
	 * Ramène l'article sur le présentoir. Appelée par le joueur (sf-02).
	 * @param InteractingActor  Acteur qui interagit.
	 */
	virtual void Interact_Implementation(AActor* InteractingActor) override;

	/**
	 * Nom, prix et progression de l'article.
	 * @return Texte affiché quand le joueur vise le socle.
	 */
	virtual FText GetInteractionText_Implementation() const override;

	/**
	 * Indique si un article peut être rappelé.
	 * @param InteractingActor  Acteur qui souhaite interagir.
	 * @return true si l'article existe et n'est pas tenu.
	 */
	virtual bool CanInteract_Implementation(AActor* InteractingActor) const override;

	/**
	 * Actualise périodiquement (article détruit ou égaré).
	 * @param DeltaSeconds  Temps écoulé.
	 */
	virtual void Tick(float DeltaSeconds) override;

	/** Article de DT_ShopItems présenté ici. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop", meta = (RowType = "/Script/Spellforge.SFShopItemRow"))
	FDataTableRowHandle ArticleRow;

	/** Classe de l'article physique (Blueprint enfant de SFShopItem possible). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	TSubclassOf<ASFShopItem> ItemActorClass;

	/** Mesh propre à cet article ; vide : mesh de ItemActorClass. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	TObjectPtr<UStaticMesh> ItemDisplayMesh;

	/** Distance (cm) au-delà de laquelle un article lâché revient au présentoir. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop", meta = (ClampMin = "0"))
	float MaxItemDistance = 3000.f;

protected:
	/** S'abonne à la progression et affiche l'article. */
	virtual void BeginPlay() override;

	/**
	 * Se désabonne de la progression.
	 * @param EndPlayReason  Raison de l'arrêt.
	 */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/**
	 * Event Blueprint : un article vient d'apparaître (effet, son). Déclenché par RefreshDisplay.
	 * @param Item  Article apparu.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "SpellForge|Shop")
	void OnItemAppeared(ASFShopItem* Item);

	/** Socle du présentoir, visé par le joueur. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	TObjectPtr<UStaticMeshComponent> Pedestal;

	/** Point d'apparition de l'article. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	TObjectPtr<USceneComponent> ItemSpawnPoint;

	/** Nom, prix et progression affichés dans le monde. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	TObjectPtr<UTextRenderComponent> Label;

private:
	/**
	 * Construit le texte de l'article (nom, puis prix ou condition manquante).
	 * @return Texte sur plusieurs lignes, vide si la ligne est introuvable.
	 */
	FText BuildLabel() const;

	/**
	 * Handler de USFProgressionSubsystem::OnItemUnlocked.
	 * @param ItemId  Article débloqué.
	 */
	UFUNCTION()
	void HandleItemUnlocked(FName ItemId);

	/**
	 * Handler de USFProgressionSubsystem::OnUpgradeChanged (achat d'un niveau, chargement).
	 * @param UpgradeTag  Amélioration modifiée.
	 * @param NewLevel    Nouveau niveau.
	 */
	UFUNCTION()
	void HandleUpgradeChanged(FGameplayTag UpgradeTag, int32 NewLevel);

	/**
	 * Handler de USFProgressionSubsystem::OnObjectiveProgressChanged.
	 * @param ItemId     Article concerné.
	 * @param Delivered  Unités livrées.
	 * @param Required   Unités demandées.
	 */
	UFUNCTION()
	void HandleObjectiveProgress(FName ItemId, int32 Delivered, int32 Required);

	/** Progression du joueur. */
	UPROPERTY(Transient)
	TObjectPtr<USFProgressionSubsystem> Progression;

	/** Article apparu. */
	TWeakObjectPtr<ASFShopItem> SpawnedItem;
};
