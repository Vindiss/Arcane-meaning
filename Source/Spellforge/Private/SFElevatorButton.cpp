#include "SFElevatorButton.h"
#include "SFCharacter.h"
#include "SFMineElevator.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	/** Durée de la pose et de l'appui (s), enfoncement (cm). */
	constexpr float GPlaceTime = 0.3f;
	constexpr float GPressTime = 0.35f;
	constexpr float GPressDepth = 1.5f;
}

ASFElevatorButton::ASFElevatorButton()
{
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StaticMesh"));
	RootComponent = Body;
	Body->SetCollisionProfileName(TEXT("PhysicsActor"));
	Body->SetCanEverAffectNavigation(false);
	Digit = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Digit"));
	Digit->SetupAttachment(Body);
	Digit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Digit->SetCastShadow(false);
}

/** Event : met le bon chiffre sur le bouton. */
void ASFElevatorButton::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Digit->SetStaticMesh(DigitMeshes.IsValidIndex(FloorNumber - 1) ? DigitMeshes[FloorNumber - 1] : nullptr);
	if (DigitMaterial)
	{
		Digit->SetMaterial(0, DigitMaterial);
	}
}

void ASFElevatorButton::BeginPlay()
{
	Super::BeginPlay();
	if (DigitMaterial)
	{
		DigitGlow = Digit->CreateDynamicMaterialInstance(0, DigitMaterial);
	}
	if (!Elevator)
	{
		Body->SetSimulatePhysics(true);
	}
}

/** Fixe le bouton : il suit ce composant et ne se ramasse plus. */
void ASFElevatorButton::Install(ASFMineElevator* NewElevator, USceneComponent* Socket, bool bCall, bool bAnimate)
{
	Elevator = NewElevator;
	bCallButton = bCall;
	bGrabable = false;
	bEquippable = false;
	// On l'appuie en le visant, mais il ne gêne ni le joueur ni les objets.
	Body->SetSimulatePhysics(false);
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	AttachToComponent(Socket, FAttachmentTransformRules::KeepWorldTransform);
	PlacedFrom = Body->GetRelativeTransform();
	PlacedFor = bAnimate ? 0.f : GPlaceTime;
	if (!bAnimate)
	{
		SetActorRelativeTransform(FTransform::Identity);
	}
}

/** Cherche un emplacement libre à portée. */
void ASFElevatorButton::LookForSocket()
{
	for (TActorIterator<ASFMineElevator> It(GetWorld()); It; ++It)
	{
		USceneComponent* Socket = It->GetFreeSocket(FloorNumber);
		if (!Socket || FVector::DistSquared(Socket->GetComponentLocation(), GetActorLocation()) > FMath::Square(SnapDistance))
		{
			continue;
		}
		// Le joueur le tient encore : on le lui prend des mains.
		ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		if (Player && Player->GrabbedActor == this)
		{
			Player->ReleaseObject(false);
		}
		It->InstallButton(this);
		return;
	}
}

/** Event : cherche son emplacement, ou anime l'appui. */
void ASFElevatorButton::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Elevator)
	{
		LookForSocket();
	}
	else if (PlacedFor >= 0.f && PlacedFor < GPlaceTime)
	{
		PlacedFor += DeltaSeconds;
		const float Alpha = FMath::SmoothStep(0.f, 1.f, FMath::Min(PlacedFor / GPlaceTime, 1.f));
		FTransform Now;
		Now.Blend(PlacedFrom, FTransform::Identity, Alpha);
		SetActorRelativeTransform(Now);
		if (PlacedFor >= GPlaceTime)
		{
			Elevator->OnButtonPlaced(this);
		}
	}
	else if (PressedFor >= 0.f)
	{
		PressedFor += DeltaSeconds;
		const float Alpha = FMath::Min(PressedFor / GPressTime, 1.f);
		// L'axe X du bouton sort du panneau.
		SetActorRelativeLocation(FVector(-GPressDepth * FMath::Sin(Alpha * UE_PI), 0.f, 0.f));
		if (Alpha >= 1.f)
		{
			PressedFor = -1.f;
		}
	}
	const bool bLit = Elevator && Elevator->IsGoingTo(FloorNumber);
	Glow = FMath::FInterpTo(Glow, bLit ? PressedGlow : IdleGlow, DeltaSeconds, 8.f);
	if (DigitGlow)
	{
		DigitGlow->SetScalarParameterValue(TEXT("Glow"), Glow);
	}
}

/** Event : appuie sur le bouton. */
void ASFElevatorButton::ToggleOnOff()
{
	// La touche peut rester enfoncée plusieurs images : un seul appui à la fois.
	if (!Elevator || PressedFor >= 0.f || PlacedFor < GPlaceTime)
	{
		return;
	}
	PressedFor = 0.f;
	Elevator->PressButton(this);
}
