#include "SFSpatialRift.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

/** Crée le panneau et active le Tick. */
ASFSpatialRift::ASFSpatialRift()
{
	PrimaryActorTick.bCanEverTick = true;
	Plane = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plane"));
	SetRootComponent(Plane);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Plane->SetStaticMesh(PlaneMesh.Object);
	Plane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Plane->SetCastShadow(false);
}

/** Ouvre la faille. */
void ASFSpatialRift::Open(UMaterialInterface* Material, float Diameter, float Duration, float SpinDirection)
{
	Size = Diameter;
	Life = FMath::Max(Duration, 0.1f);
	Spiral = Plane->CreateDynamicMaterialInstance(0, Material);
	if (Spiral)
	{
		Spiral->SetScalarParameterValue(TEXT("Spin"), SpinDirection);
	}
	// Invisible jusqu'au premier Tick, qui lui donne sa taille et son orientation.
	SetActorScale3D(FVector(0.001f));
}

/** Event : ouvre, referme et oriente la spirale vers la caméra. */
void ASFSpatialRift::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float Alpha = Age / Life;
	if (Alpha >= 1.f)
	{
		Destroy();
		return;
	}
	const float Opening = FMath::InterpEaseOut(0.f, 1.f, FMath::Clamp(Alpha / 0.25f, 0.f, 1.f), 2.5f);
	const float Closing = 1.f - FMath::SmoothStep(0.65f, 1.f, Alpha);
	SetActorScale3D(FVector(FMath::Max(Size / 100.f * Opening * Closing, 0.001f)));
	if (Spiral)
	{
		Spiral->SetScalarParameterValue(TEXT("Fade"), Closing);
	}
	// Le plan du moteur est horizontal : sa normale (Z) est tournée vers la caméra.
	if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
	{
		const FVector ToCamera = (Camera->GetCameraLocation() - GetActorLocation()).GetSafeNormal();
		SetActorRotation(FRotationMatrix::MakeFromZX(ToCamera, Camera->GetActorRightVector()).Rotator());
	}
}
