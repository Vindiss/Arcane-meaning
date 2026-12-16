// Vue du portail : filme l'autre côté pour que l'on voie à travers, sans coupure.
#pragma once

#include "CoreMinimal.h"
#include "Components/SceneCaptureComponent2D.h"
#include "SFPortalView.generated.h"

class ASFPortal;
class UMeshComponent;
class UMaterialInstanceDynamic;
class UTextureRenderTarget2D;

/**
 * Caméra de capture d'un portail d'entrée. Elle se place à la sortie comme le joueur est placé
 * devant l'entrée, et son image est affichée sur le plan « PortalView » du portail.
 * Dans BP_Portal : BeginPlay -> InitializeView, Tick -> UpdateView.
 */
UCLASS(Blueprintable, ClassGroup = (Portal), meta = (BlueprintSpawnableComponent))
class SPELLFORGE_API USFPortalViewComponent : public USceneCaptureComponent2D
{
	GENERATED_BODY()

public:
	USFPortalViewComponent();

	/** Taille de l'image par rapport à l'écran (1 = pleine résolution). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal View", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float ResolutionScale = 0.6f;

	/** Désactive les effets coûteux dans l'image du portail (GI Lumen, réflexions, AO, brouillard volumétrique, flou). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal View")
	bool bSimplifiedRendering = true;

	/** Au-delà de cette distance, l'image n'est rafraîchie qu'une image sur deux. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal View")
	float ThrottleDistance = 1500.f;

	/** Distance au-delà de laquelle le portail n'est plus filmé. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal View")
	float MaxViewDistance = 4000.f;

	/** Plan proche oblique : la caméra ne filme que ce qui est au-delà du plan du portail de sortie (méthode de Portal 2). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal View")
	bool bUseObliqueClip = true;

	/** Coupe ce qui est derrière le portail de sortie (expérimental : demande r.AllowGlobalClipPlane=True). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal View")
	bool bUseClipPlane = false;

	/** Inverse le côté coupé du plan de coupe. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal View")
	bool bFlipClipPlane = false;

	/** Ne filme que si le plan du portail a été dessiné récemment (économie de performances). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal View")
	bool bOnlyWhenOnScreen = true;

	/** Nom du paramètre texture du matériau du plan. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Portal View")
	FName TextureParameterName = TEXT("ViewTexture");

	/** Branche la caméra sur le plan qui affiche l'image (à appeler au BeginPlay). */
	UFUNCTION(BlueprintCallable, Category = "Portal View")
	void InitializeView(UMeshComponent* InViewSurface);

	/** Place la caméra à la sortie et filme (à appeler à chaque Tick). */
	UFUNCTION(BlueprintCallable, Category = "Portal View")
	void UpdateView();

private:
	/** (Re)crée la cible de rendu à la taille de l'écran. */
	bool EnsureRenderTarget(int32 Width, int32 Height);

	UPROPERTY(Transient)
	TObjectPtr<UMeshComponent> ViewSurface;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ViewMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UTextureRenderTarget2D> ViewTarget;

	/** Vrai si une image du portail peut apparaître à l'écran (test de champ de vision, sans attendre le rendu). */
	bool IsInCameraView(const class APlayerCameraManager* Camera, const FVector& PortalLocation, float AspectRatio) const;

	int32 FramesSinceInit = 0;
	bool bFlagsApplied = false;
};
