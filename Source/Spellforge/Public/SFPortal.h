// Portail (ancienne logique de BP_Portal).
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "Engine/HitResult.h"
#include "SFPortal.generated.h"

class AActor;
class UPrimitiveComponent;
class USceneComponent;

UCLASS()
class SPELLFORGE_API ASFPortal : public ASFBuildBase
{
	GENERATED_BODY()

public:
	/** Event : met à jour les effets quand l'état change. */
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Event : initialise les effets et branche la zone d'ondes. */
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

	/** Prochaine onde à utiliser (0 à 3). */
	int32 RippleIndex = 0;
};
