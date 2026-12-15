// Portail (ancienne logique de BP_Portal), maintenant par paires : une entrée et une sortie.
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "Engine/HitResult.h"
#include "SFPortal.generated.h"

class AActor;
class UMaterialInterface;
class UPrimitiveComponent;
class USceneComponent;

/** Rôle d'un portail dans une paire. */
UENUM(BlueprintType)
enum class ESFPortalRole : uint8
{
	/** Ce qui le traverse ressort par le portail lié, et sa surface montre l'autre côté. */
	Input UMETA(DisplayName = "Entrée"),
	/** Sortie : rien n'y est téléporté, c'est seulement l'endroit où l'on ressort. */
	Output UMETA(DisplayName = "Sortie")
};

/**
 * Portail à paires. La surface du portail est le plan local XZ, sa face avant est le +Y de l'acteur.
 * Le rendu (USFPortalViewComponent) et la traversée (USFPortalTeleportZone) sont dans des composants
 * que BP_Portal relie dans son Event Graph.
 */
UCLASS()
class SPELLFORGE_API ASFPortal : public ASFBuildBase
{
	GENERATED_BODY()

public:
	ASFPortal();

	/** Entrée ou sortie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal")
	ESFPortalRole PortalRole = ESFPortalRole::Input;

	/** L'autre portail de la paire (le lien inverse est posé tout seul au début de la partie). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal")
	TObjectPtr<ASFPortal> LinkedPortal;

	/** Si vrai, les deux portails de la paire sont des entrées ET des sorties (comme dans Portal 2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal")
	bool bBidirectional = true;

	/** Matériau de surface d'une sortie (la surface de l'entrée montre l'autre côté). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal")
	TObjectPtr<UMaterialInterface> OutputSurfaceMaterial;

	/** Opacité du tourbillon de la surface quand on voit à travers (0 = invisible, 0.95 = surface pleine). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SeeThroughOpacity = 0.12f;

	/** Event : met à jour les effets quand l'état change. */
	virtual void Tick(float DeltaSeconds) override;

	/** Relie deux portails : ce portail devient l'entrée et l'autre la sortie. */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void LinkPortals(ASFPortal* OutputPortal);

	/** Portail où l'on ressort, ou nullptr si ce portail n'est pas une entrée liée. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	ASFPortal* GetDestination() const;

	/** Vrai si ce portail est une entrée, allumée, dont la sortie est allumée elle aussi. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	bool IsPortalOpen() const;

	/** Normale de la face avant du portail (le côté d'où l'on entre). */
	UFUNCTION(BlueprintPure, Category = "Portal")
	FVector GetPortalNormal() const;

	/** Transforme une position et une rotation du monde en son équivalent de l'autre côté. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	FTransform ConvertTransformToDestination(const FTransform& WorldTransform) const;

	/** Rotation qui envoie une orientation de ce portail vers la sortie. */
	UFUNCTION(BlueprintPure, Category = "Portal")
	FQuat GetRotationToDestination() const;

	/** Ajoute une onde sur la surface à cet endroit du monde. */
	UFUNCTION(BlueprintCallable, Category = "Portal")
	void AddRippleAtLocation(const FVector& WorldLocation);

protected:
	/** Event : initialise les effets, relie la paire et branche la zone d'ondes. */
	virtual void BeginPlay() override;

private:
	/** Affiche ou cache la surface et la lumière du portail. */
	void UpdatePortalEffects();

	/** Ajoute une onde à l'endroit du composant qui traverse. */
	void AddRipple(const USceneComponent* Comp);

	/** Event : quelque chose entre dans le portail. */
	UFUNCTION()
	void OnRippleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : quelque chose sort du portail. */
	UFUNCTION()
	void OnRippleEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	/** Règle l'opacité du tourbillon : transparent quand le portail laisse voir l'autre côté. */
	void UpdateSurfaceOpacity();

	/** Dernière opacité envoyée au matériau (pour ne la renvoyer que si elle change). */
	float AppliedOpacity = -1.f;

	/** Prochaine onde à utiliser (0 à 3). */
	int32 RippleIndex = 0;
};
