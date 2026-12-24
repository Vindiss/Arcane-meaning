// Pont suspendu tendu entre deux points : planches, cordes et poteaux générés en instances.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFSuspendedBridge.generated.h"

class UInstancedStaticMeshComponent;
class USoundBase;
class UStaticMesh;

UCLASS()
class SPELLFORGE_API ASFSuspendedBridge : public AActor
{
	GENERATED_BODY()

public:
	/** Crée les trois composants d'instances (planches, cordes, poteaux) et les meshes par défaut. */
	ASFSuspendedBridge();

	/** Mesh d'une planche (étiré à la taille voulue). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Visuals")
	TObjectPtr<UStaticMesh> PlankMesh;

	/** Mesh d'un tronçon de corde. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Visuals")
	TObjectPtr<UStaticMesh> RopeMesh;

	/** Mesh d'un poteau d'ancrage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Visuals")
	TObjectPtr<UStaticMesh> PostMesh;

	/** Son joué quand le pont est posé. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Audio")
	TObjectPtr<USoundBase> BuildSound;

	/** Longueur d'une planche dans le sens de la marche (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Shape", meta = (ClampMin = "10"))
	float PlankLength = 40.f;

	/** Épaisseur d'une planche (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Shape", meta = (ClampMin = "2"))
	float PlankThickness = 8.f;

	/** Largeur du tablier (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Shape", meta = (ClampMin = "60"))
	float Width = 150.f;

	/** Flèche du pont, en proportion de sa longueur (0 : tendu). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Shape", meta = (ClampMin = "0", ClampMax = "0.2"))
	float SagRatio = 0.04f;

	/** Hauteur des cordes garde-corps au-dessus du tablier (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Shape", meta = (ClampMin = "20"))
	float RailHeight = 100.f;

	/** Construit (ou reconstruit) le pont entre deux points ; bCollision faux pour un aperçu. */
	UFUNCTION(BlueprintCallable, Category = "Bridge")
	void Build(const FVector& Start, const FVector& End, bool bCollision);

	/** Joue le son et prévient le Blueprint que le pont est définitivement posé. */
	void NotifyBuilt();

	/** Event Blueprint : retour visuel ou sonore à la pose (aucune logique). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Bridge")
	void OnBuilt(const FVector& Start, const FVector& End);

private:
	/** Ajoute une instance d'un mesh étiré à la taille demandée (cm), centrée sur Center. */
	static void AddSized(UInstancedStaticMeshComponent* Component, const FVector& Center, const FQuat& Rotation, const FVector& Size);

	/** Point du tablier à la fraction Alpha (0..1), affaissement compris. */
	FVector PointAt(float Alpha) const;

	UPROPERTY(VisibleAnywhere, Category = "Bridge")
	TObjectPtr<UInstancedStaticMeshComponent> Planks;

	UPROPERTY(VisibleAnywhere, Category = "Bridge")
	TObjectPtr<UInstancedStaticMeshComponent> Ropes;

	UPROPERTY(VisibleAnywhere, Category = "Bridge")
	TObjectPtr<UInstancedStaticMeshComponent> Posts;

	/** Extrémités du pont (monde). */
	FVector StartPoint = FVector::ZeroVector;
	FVector EndPoint = FVector::ZeroVector;
};
