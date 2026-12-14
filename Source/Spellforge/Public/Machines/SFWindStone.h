// SpellForge - Pierre de vent (sf-06).

#pragma once

#include "CoreMinimal.h"
#include "Building/SFBuildable.h"
#include "SFWindStone.generated.h"

class UArrowComponent;

/**
 * Diffusé quand la Pierre de vent se met à souffler ou s'arrête.
 * Déclenché par ASFWindStone (touche E, prise, relâchement, début de jeu). Écouté par le Blueprint (sons, VFX).
 * @param bBlowing  true si elle souffle.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSFOnWindChangedSignature, bool, bBlowing);

/**
 * Pousse les objets physiques situés dans un cône devant elle (GDD §12.1). Elle ne pousse ni le joueur ni les plaques,
 * et les murs, les objets figés et les plaques arrêtent son souffle. Allumée et éteinte avec E ; muette quand on la porte.
 */
UCLASS(Blueprintable)
class SPELLFORGE_API ASFWindStone : public ASFBuildable
{
	GENERATED_BODY()

public:
	/** Constructeur : crée la flèche qui donne l'origine et la direction du souffle. */
	ASFWindStone();

	/** Applique l'état initial. */
	virtual void BeginPlay() override;

	/**
	 * Pousse les objets tant que la pierre souffle.
	 * @param DeltaSeconds  Durée de l'image.
	 */
	virtual void Tick(float DeltaSeconds) override;

	/**
	 * La Pierre de vent s'allume et s'éteint.
	 * @return true.
	 */
	virtual bool CanToggleActivation() const override { return true; }

	/** Allume ou éteint la pierre (touche E). */
	virtual void ToggleActivation() override;

	/**
	 * Indique si la pierre souffle.
	 * @return true si allumée et non portée.
	 */
	UFUNCTION(BlueprintPure, Category = "SpellForge|Wind")
	bool IsBlowing() const { return bActivated && !IsHeld(); }

	/**
	 * Indique si un point est dans un cône.
	 * @param Origin     Sommet du cône.
	 * @param Direction  Axe unitaire.
	 * @param Point      Point testé.
	 * @param Length     Longueur (cm).
	 * @param ConeHalfAngle  Demi-angle (degrés).
	 * @return true si le point est dans le cône.
	 */
	static bool IsInCone(const FVector& Origin, const FVector& Direction, const FVector& Point, float Length, float ConeHalfAngle);

	/** Diffusé quand le souffle démarre ou s'arrête (voir FSFOnWindChangedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Wind")
	FSFOnWindChangedSignature OnWindChanged;

	/** Longueur du cône. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Wind", meta = (ClampMin = "0", Units = "cm"))
	float Range = 500.f;

	/** Demi-angle du cône. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Wind", meta = (ClampMin = "1", ClampMax = "89", Units = "deg"))
	float HalfAngle = 25.f;

	/** Poussée près de la pierre : accélération (cm/s²) ou force selon bIgnoreMass. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Wind", meta = (ClampMin = "0"))
	float Strength = 1500.f;

	/** Part de la poussée restant au bout du cône. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Wind", meta = (ClampMin = "0", ClampMax = "1"))
	float StrengthAtMaxRange = 0.6f;

	/** true : même poussée quelle que soit la masse. */
	// TODO-DESIGN : valeur provisoire
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Wind")
	bool bIgnoreMass = true;

	/** true : la pierre souffle dès son apparition. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SpellForge|Wind")
	bool bStartsActivated = true;

protected:
	/** Coupe ou reprend le souffle quand la pierre est prise ou lâchée. */
	virtual void OnHeldStateChanged() override;

private:
	/** Active le tick selon l'état et diffuse OnWindChanged au changement. */
	void RefreshBlowing();

	/**
	 * Indique si rien n'arrête le souffle entre la pierre et une cible.
	 * @param Start   Origine du souffle.
	 * @param Target  Corps visé.
	 * @return true si le souffle atteint la cible.
	 */
	bool IsReachedByWind(const FVector& Start, const UPrimitiveComponent& Target) const;

	/** Origine et direction (axe X) du souffle, à orienter dans le Blueprint. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SpellForge|Components", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UArrowComponent> WindOrigin;

	/** Allumée par le joueur. */
	bool bActivated = false;

	/** Dernier état diffusé. */
	bool bWasBlowing = false;
};
