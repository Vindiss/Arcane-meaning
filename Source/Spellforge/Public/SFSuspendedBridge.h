// Pont suspendu tendu entre deux points : planches, cordes et poteaux générés en instances.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "SFSuspendedBridge.generated.h"

class UInstancedStaticMeshComponent;
class UPointLightComponent;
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

	/** Vrai : les meshes sont modélisés à leur taille réelle (seule la longueur s'adapte). Faux : greybox étiré. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Modele")
	bool bAuthoredMeshes = false;

	/** Mesh d'une suspente verticale, pivot en bas (vide : mesh de corde étiré). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Modele")
	TObjectPtr<UStaticMesh> HangerMesh;

	/** Variante de planche, intercalée régulièrement (facultative). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Modele")
	TObjectPtr<UStaticMesh> PlankMeshAlt;

	/** Une planche sur N utilise la variante. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Modele", meta = (ClampMin = "2"))
	int32 AltPlankEvery = 4;

	/** Variante de poteau (lanterne), posée sur un poteau par rive, en diagonale (facultative). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Modele")
	TObjectPtr<UStaticMesh> PostMeshAlt;

	/** Intensité des lumières de poteau en candelas (0 : aucune). Avec une variante, seuls ses poteaux s'éclairent. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Lumiere", meta = (ClampMin = "0"))
	float PostLightIntensity = 0.f;

	/** Couleur des lumières de poteau. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Lumiere")
	FLinearColor PostLightColor = FLinearColor(1.f, 0.55f, 0.2f);

	/** Position de la lumière par rapport au pied du poteau (cm, repère du poteau). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Lumiere")
	FVector PostLightOffset = FVector(0.f, -20.f, 85.f);

	/** Portée des lumières de poteau (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bridge|Lumiere", meta = (ClampMin = "10"))
	float PostLightRadius = 350.f;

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

	/** Ajoute une instance d'un mesh modélisé à taille réelle, placé sur son pivot. */
	static void AddPlaced(UInstancedStaticMeshComponent* Component, const FVector& Location, const FQuat& Rotation, const FVector& Scale);

	/** Renvoie le composant d'instances facultatif, créé au premier besoin, avec son mesh. */
	UInstancedStaticMeshComponent* PrepareExtra(TObjectPtr<UInstancedStaticMeshComponent>& Slot, UStaticMesh* Mesh, bool bCollision);

	/** Crée une lumière de poteau sans ombre. */
	void AddPostLight(const FVector& Location);

	/** Suspentes, variantes de planche et de poteau (créées à la demande). */
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Hangers;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> PlanksAlt;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> PostsAlt;

	/** Lumières de poteau du pont posé. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UPointLightComponent>> PostLights;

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
