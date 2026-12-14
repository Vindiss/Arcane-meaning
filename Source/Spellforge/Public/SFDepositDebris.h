// Débris de gisement (ancienne logique de BP_DepositDebris).
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFDepositDebris.generated.h"

class UStaticMesh;

UCLASS()
class SPELLFORGE_API ASFDepositDebris : public AActor
{
	GENERATED_BODY()

public:
	/** Active le Tick. */
	ASFDepositDebris();

	/** Débris physique : mesh, impulsion et durée avant enfoncement. */
	void Setup(UStaticMesh* NewMesh, const FVector& Impulse, float LifeSpanSeconds);

	/** Fragment fixe au sol, sans physique. */
	void SetupStatic(UStaticMesh* NewMesh, float Life);

	/** Event : le débris s'enfonce dans le sol en fin de vie. */
	virtual void Tick(float DeltaSeconds) override;

private:
	/** Âge du débris. */
	float Age = 0.f;

	/** Âge à partir duquel il s'enfonce. */
	float LifeTime = 0.f;

	/** Vrai quand l'enfoncement a commencé. */
	bool bSinking = false;
};
