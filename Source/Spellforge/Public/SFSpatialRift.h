// Faille spatiale : spirale éphémère ouverte par le sac spatial.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFSpatialRift.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMeshComponent;

/** Un seul panneau face à la caméra : il s'ouvre, tourne, se referme et se détruit. */
UCLASS()
class SPELLFORGE_API ASFSpatialRift : public AActor
{
	GENERATED_BODY()

public:
	/** Crée le panneau et active le Tick. */
	ASFSpatialRift();

	/** Ouvre la faille. SpinDirection vaut 1 pour aspirer (rangement) et -1 pour recracher (sortie). */
	void Open(UMaterialInterface* Material, float Diameter, float Duration, float SpinDirection);

	/** Event : ouvre, referme et oriente la spirale vers la caméra. */
	virtual void Tick(float DeltaSeconds) override;

private:
	/** Panneau qui porte la spirale. */
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Plane;

	/** Matériau propre à cette faille. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Spiral;

	/** Taille une fois grande ouverte (cm). */
	float Size = 100.f;

	/** Durée totale de l'effet (s). */
	float Life = 1.f;

	/** Temps écoulé depuis l'ouverture (s). */
	float Age = 0.f;
};
