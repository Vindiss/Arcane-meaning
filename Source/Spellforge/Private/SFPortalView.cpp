#include "SFPortalView.h"
#include "SFPortal.h"
#include "Components/MeshComponent.h"
#include "EngineGlobals.h"
#include "Math/PerspectiveMatrix.h"
#include "Engine/TextureRenderTarget2D.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Materials/MaterialInstanceDynamic.h"

/** La caméra ne filme que sur demande (UpdateView), jamais toute seule. */
USFPortalViewComponent::USFPortalViewComponent()
{
	bCaptureEveryFrame = false;
	bCaptureOnMovement = false;
	bAlwaysPersistRenderingState = true;
	CaptureSource = SCS_FinalColorLDR;
	ShowFlags.SetMotionBlur(false);
}

/** Branche la caméra sur le plan qui affiche l'image (à appeler au BeginPlay). */
void USFPortalViewComponent::InitializeView(UMeshComponent* InViewSurface)
{
	ViewSurface = InViewSurface;
	FramesSinceInit = 0;
	if (ViewSurface)
	{
		ViewMaterial = ViewSurface->CreateDynamicMaterialInstance(0);
		ViewSurface->SetVisibility(false);
		HideComponent(ViewSurface);
	}
}

/** Vrai si le portail (une sphère autour de son centre) peut se trouver dans le champ de vision de la caméra. */
bool USFPortalViewComponent::IsInCameraView(const APlayerCameraManager* Camera, const FVector& PortalLocation, float AspectRatio) const
{
	const FVector ToPortal = PortalLocation - Camera->GetCameraLocation();
	const float Distance = ToPortal.Size();
	if (Distance < 250.f)
	{
		return true; // collé au portail : toujours filmer
	}
	const float HalfHorizontal = FMath::DegreesToRadians(Camera->GetFOVAngle() * 0.5f);
	const float HalfDiagonal = FMath::Atan(FMath::Tan(HalfHorizontal) * FMath::Sqrt(1.f + 1.f / FMath::Square(FMath::Max(AspectRatio, 0.1f))));
	const float PortalRadius = FMath::Asin(FMath::Min(1.f, 150.f / Distance));
	const float Angle = FMath::Acos(FMath::Clamp(FVector::DotProduct(ToPortal / Distance, Camera->GetCameraRotation().Vector()), -1.f, 1.f));
	return Angle <= HalfDiagonal + PortalRadius;
}

/** (Re)crée la cible de rendu à la taille de l'écran. */
bool USFPortalViewComponent::EnsureRenderTarget(int32 Width, int32 Height)
{
	Width = FMath::Max(16, FMath::RoundToInt(Width * ResolutionScale));
	Height = FMath::Max(16, FMath::RoundToInt(Height * ResolutionScale));
	if (ViewTarget && ViewTarget->SizeX == Width && ViewTarget->SizeY == Height)
	{
		return true;
	}
	if (!ViewTarget)
	{
		ViewTarget = NewObject<UTextureRenderTarget2D>(this);
		ViewTarget->RenderTargetFormat = RTF_RGBA8;
		ViewTarget->bAutoGenerateMips = false;
	}
	ViewTarget->InitAutoFormat(Width, Height);
	ViewTarget->UpdateResourceImmediate(true);
	TextureTarget = ViewTarget;
	if (ViewMaterial)
	{
		ViewMaterial->SetTextureParameterValue(TextureParameterName, ViewTarget);
	}
	return true;
}

/** Place la caméra à la sortie et filme (à appeler à chaque Tick). */
void USFPortalViewComponent::UpdateView()
{
	const ASFPortal* Portal = Cast<ASFPortal>(GetOwner());
	const ASFPortal* Destination = Portal ? Portal->GetDestination() : nullptr;
	if (!ViewSurface && Portal)
	{
		// Branchement automatique si le Blueprint n'a pas appelé InitializeView.
		TArray<UMeshComponent*> Meshes;
		Portal->GetComponents<UMeshComponent>(Meshes);
		for (UMeshComponent* Mesh : Meshes)
		{
			if (Mesh && Mesh->GetFName() == TEXT("PortalView"))
			{
				InitializeView(Mesh);
				break;
			}
		}
	}
	if (!ViewSurface || !Portal)
	{
		return;
	}
	const bool bOpen = Portal->IsPortalOpen() && Destination;
	ViewSurface->SetVisibility(bOpen);
	APlayerController* Player = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!bOpen || !Player || !Player->PlayerCameraManager)
	{
		return;
	}
	++FramesSinceInit;
	const APlayerCameraManager* Camera = Player->PlayerCameraManager;
	const FVector CameraLocation = Camera->GetCameraLocation();
	const FVector ToCamera = CameraLocation - Portal->GetActorLocation();

	int32 ViewportX = 0;
	int32 ViewportY = 0;
	Player->GetViewportSize(ViewportX, ViewportY);
	const float Aspect = (ViewportY > 0) ? static_cast<float>(ViewportX) / ViewportY : 1.78f;

	// Rien à filmer si l'on est trop loin ou si le portail est hors du champ de vision (les deux faces comptent).
	const float DistanceSquared = ToCamera.SizeSquared();
	if (DistanceSquared > FMath::Square(MaxViewDistance) ||
		(bOnlyWhenOnScreen && !IsInCameraView(Camera, Portal->GetActorLocation() + FVector(0.f, 0.f, 125.f), Aspect)))
	{
		return;
	}
	// Loin, l'image se rafraîchit une image sur deux.
	if (DistanceSquared > FMath::Square(ThrottleDistance) && (FramesSinceInit & 1))
	{
		return;
	}
	if (bSimplifiedRendering && !bFlagsApplied)
	{
		bFlagsApplied = true;
		ShowFlags.SetLumenGlobalIllumination(false);
		ShowFlags.SetLumenReflections(false);
		ShowFlags.SetAmbientOcclusion(false);
		ShowFlags.SetScreenSpaceReflections(false);
		ShowFlags.SetVolumetricFog(false);
		ShowFlags.SetDepthOfField(false);
		ShowFlags.SetMotionBlur(false);
		bUseRayTracingIfEnabled = false;
	}
	if (!ViewMaterial)
	{
		ViewMaterial = ViewSurface->CreateDynamicMaterialInstance(0);
	}
	if (ViewportX <= 0 || ViewportY <= 0 || !EnsureRenderTarget(ViewportX, ViewportY))
	{
		return;
	}

	// Le matériau doit toujours pointer vers la cible de rendu actuelle.
	if (ViewMaterial)
	{
		ViewMaterial->SetTextureParameterValue(TextureParameterName, ViewTarget);
	}

	// La caméra virtuelle est à la sortie comme la vraie est devant l'entrée.
	const FTransform CameraTransform(Camera->GetCameraRotation(), CameraLocation);
	const FTransform Virtual = Portal->ConvertTransformToDestination(CameraTransform);
	SetWorldLocationAndRotation(Virtual.GetLocation(), Virtual.GetRotation());
	FOVAngle = Camera->GetFOVAngle();

	// Le portail de sortie lui-même n'apparaît pas dans l'image ; tout ce qui est derrière son plan (mur, décor) est coupé.
	HiddenActors.Reset();
	HiddenActors.Add(const_cast<ASFPortal*>(Destination));
	const FVector ExitNormal = Destination->GetPortalNormal();
	bEnableClipPlane = bUseClipPlane;
	ClipPlaneNormal = bFlipClipPlane ? ExitNormal : -ExitNormal;
	ClipPlaneBase = Destination->GetActorLocation() + ExitNormal * 2.f;

	// Plan proche oblique (Lengyel) : on remplace le plan proche par le plan du portail de sortie.
	bUseCustomProjectionMatrix = false;
	const FVector PlanePoint = Destination->GetActorLocation();
	const float SideDistance = FVector::DotProduct(Virtual.GetLocation() - PlanePoint, ExitNormal);
	if (bUseObliqueClip && FMath::Abs(SideDistance) > 5.f && ViewTarget)
	{
		const FVector Keep = (SideDistance > 0.f) ? -ExitNormal : ExitNormal; // côté opposé à la caméra
		const FQuat Rotation = Virtual.GetRotation();
		const FVector ViewNormal(FVector::DotProduct(Keep, Rotation.GetAxisY()),
			FVector::DotProduct(Keep, Rotation.GetAxisZ()), FVector::DotProduct(Keep, Rotation.GetAxisX()));
		const float ViewDistance = -FVector::DotProduct(Keep, PlanePoint - Virtual.GetLocation());

		const float HalfFov = FMath::DegreesToRadians(FOVAngle * 0.5f);
		const float TanH = FMath::Tan(HalfFov);
		const float TanV = TanH * ViewTarget->SizeY / FMath::Max(1, ViewTarget->SizeX);
		float Largest = 0.f;
		for (const float X : {-TanH, TanH})
		{
			for (const float Y : {-TanV, TanV})
			{
				Largest = FMath::Max(Largest, ViewNormal.X * X + ViewNormal.Y * Y + ViewNormal.Z);
			}
		}
		const float Scale = (Largest > 0.01f) ? FMath::Min(1.f, 0.9f / Largest) : 1.f;

		FMatrix Projection = FReversedZPerspectiveMatrix(HalfFov, ViewTarget->SizeX, ViewTarget->SizeY, GNearClippingPlane);
		Projection.M[0][2] = -Scale * ViewNormal.X;
		Projection.M[1][2] = -Scale * ViewNormal.Y;
		Projection.M[2][2] = 1.f - Scale * ViewNormal.Z;
		Projection.M[3][2] = -Scale * ViewDistance;
		CustomProjectionMatrix = Projection;
		bUseCustomProjectionMatrix = true;
	}

	CaptureScene();
}
