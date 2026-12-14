// SpellForge - boutique (sf-05) : article physique posé sur un présentoir.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/SFGrabbable.h"
#include "Engine/DataTable.h"
#include "SFShopItem.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

/**
 * Article à porter du présentoir à la zone d'achat (amélioration ou machine). Ce n'est pas l'objet acheté :
 * il disparaît au paiement. N'est pas sauvegardé, le présentoir le recrée.
 */
UCLASS()
class SPELLFORGE_API ASFShopItem : public AActor, public ISFGrabbable
{
	GENERATED_BODY()

public:
	/** Crée le mesh physique (cube du moteur par défaut, profil SF_Grabbable). */
	ASFShopItem();

	/**
	 * Associe l'article à une ligne de DT_ShopItems.
	 * @param Handle  Table et ligne de l'article.
	 * @param Mesh    Mesh à afficher ; nul : le mesh de la classe est gardé.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Shop")
	void InitializeItem(const FDataTableRowHandle& Handle, UStaticMesh* Mesh);

	/**
	 * Ligne de l'article.
	 * @return Handle donné à InitializeItem.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Shop")
	FDataTableRowHandle GetRowHandle() const { return RowHandle; }

	/**
	 * Indique si quelqu'un tient l'article.
	 * @return true entre OnGrabbed et OnGrabReleased.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Shop")
	bool IsHeld() const { return Holder.IsValid(); }

	/**
	 * Replace l'article (rappel au présentoir) et annule sa vitesse.
	 * @param Location  Position cible.
	 */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Shop")
	void ResetTo(const FVector& Location);

	/**
	 * Indique si l'article peut être saisi.
	 * @return true si personne ne le tient.
	 */
	virtual bool CanBeGrabbed_Implementation() const override;

	/**
	 * Mémorise le porteur. Déclenché par le joueur (sf-02) à la prise.
	 * @param Grabber  Acteur qui tient l'article.
	 */
	virtual void OnGrabbed_Implementation(AActor* Grabber) override;

	/**
	 * Libère l'article. Déclenché par le joueur (sf-02) au relâchement (la vitesse est appliquée par lui).
	 * @param Velocity  Vitesse de lancer en cm/s.
	 */
	virtual void OnGrabReleased_Implementation(FVector Velocity) override;

protected:
	/** Mesh et corps physique. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Shop")
	TObjectPtr<UStaticMeshComponent> ItemMesh;

private:
	/** Ligne de l'article. */
	UPROPERTY(Transient)
	FDataTableRowHandle RowHandle;

	/** Acteur qui tient l'article (nul si libre). */
	TWeakObjectPtr<AActor> Holder;
};
