// Poubelle du néant (ancienne logique de BP_VoidTrashCan).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFVoidTrashCan.generated.h"

class UStaticMeshComponent;

UCLASS()
class SPELLFORGE_API ASFVoidTrashCan : public ASFBuildBase
{
	GENERATED_BODY()

public:
	/** Durée de croissance du trou noir à l'allumage (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Void", meta = (ClampMin = "0.05"))
	float GrowDuration = 1.2f;

	/** Durée d'aspiration d'un objet avant sa destruction (s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Void", meta = (ClampMin = "0.1"))
	float SuckDuration = 0.9f;

	/** Étirement maximal d'un objet aspiré (spaghettification). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Void", meta = (ClampMin = "1"))
	float SpaghettiStretch = 3.2f;

	/** Longueur maximale du filament : les grands objets s'étirent moins (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Void", meta = (ClampMin = "10"))
	float MaxStrandLength = 220.f;

	/** Event : fait grandir le trou noir, capture et aspire les objets. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : mémorise la taille finale du trou noir et initialise ses effets. */
	virtual void BeginPlay() override;

private:
	/** Objet en cours d'aspiration. */
	struct FVictim
	{
		TWeakObjectPtr<AActor> Actor;
		TWeakObjectPtr<USceneComponent> Component;
		FTransform Start;
		FQuat Aligned = FQuat::Identity;
		FVector LocalCenter = FVector::ZeroVector;
		FVector StartCenter = FVector::ZeroVector;
		int32 StretchAxis = 0;
		float Stretch = 1.f;
		float Time = 0.f;
	};

	/** Affiche le trou noir et sa lumière à la taille correspondant à la croissance. */
	void UpdateVoidEffects();

	/** Cherche les objets qui touchent le trou noir. */
	void CaptureTouchingObjects();

	/** Retire l'objet au joueur et à la physique, puis lance son aspiration. */
	void Capture(AActor* Actor, UPrimitiveComponent* Touched);

	/** Étire, attire et détruit les objets capturés. */
	void UpdateVictims(float DeltaSeconds);

	/** Composant « BlackHole » du Blueprint. */
	TWeakObjectPtr<UStaticMeshComponent> Hole;

	/** Échelle finale du trou noir, réglée dans le Blueprint. */
	FVector HoleScale = FVector::OneVector;

	/** Intensité finale de la lumière « VoidLight ». */
	float LightIntensity = 0.f;

	/** Croissance du trou noir, de 0 (éteint) à 1 (taille finale). */
	float Growth = 0.f;

	TArray<FVictim> Victims;
};
