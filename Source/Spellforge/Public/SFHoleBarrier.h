// Barrière invisible autour d'un trou : elle arrête le joueur et laisse tout le reste passer.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFHoleBarrier.generated.h"

class UBoxComponent;

/**
 * Anneau de colliders invisibles centré sur l'acteur, posé autour du trou central d'un étage.
 * Il ne bloque que le joueur (canal Pawn) : le chariot de vente, les minerais, les objets lancés,
 * les rayons de visée et la caméra le traversent.
 */
UCLASS()
class SPELLFORGE_API ASFHoleBarrier : public AActor
{
	GENERATED_BODY()

public:
	ASFHoleBarrier();

	/** Rayon intérieur de l'anneau (le bord du trou), en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Barrier", meta = (ClampMin = "10"))
	float Radius = 300.f;

	/** Épaisseur de l'anneau vers l'extérieur, en cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Barrier", meta = (ClampMin = "5"))
	float Thickness = 40.f;

	/** Hauteur de l'anneau au-dessus de l'acteur, en cm : assez haut pour qu'on ne saute pas par-dessus. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Barrier", meta = (ClampMin = "10"))
	float Height = 250.f;

	/** Nombre de colliders qui forment l'anneau. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Barrier", meta = (ClampMin = "8", ClampMax = "128"))
	int32 Segments = 32;

	virtual void OnConstruction(const FTransform& Transform) override;

private:
	/** Colliders de l'anneau, recréés à chaque construction. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UBoxComponent>> Pieces;
};
