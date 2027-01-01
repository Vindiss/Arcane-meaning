#include "SFMineElevator.h"
#include "SFElevatorButton.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

namespace
{
	/** Cabine : demi-profondeur, demi-largeur et hauteur intérieures (cm). Les modèles suivent ces mesures. */
	constexpr float GCabinHalf = 115.f;
	constexpr float GCabinHeight = 250.f;

	/** Plans des grilles de la cabine et des étages, et de l'encadrement des portes. */
	constexpr float GCabinGateX = 121.f;
	constexpr float GFloorGateX = 138.f;
	constexpr float GPortalX = 215.f;

	/** Rayon de la poulie. */
	constexpr float GWheelRadius = 60.f;

	/** Tableau des boutons, sur le mur de côté : trois colonnes, l'étage 1 en haut à gauche. Le modèle suit ces mesures. */
	constexpr int32 GPanelSlots = 9;
	constexpr int32 GPanelColumns = 3;
	constexpr float GPanelHeight = 148.f;
	constexpr float GPanelPitchY = 26.f;
	constexpr float GPanelPitchZ = 15.5f;

	/** Dans sa case, le bouton est à droite de sa plaque noire. */
	constexpr float GPanelButtonY = 6.f;

	/** Les chiffres des pancartes sont ceux des boutons, agrandis. */
	constexpr float GSignScale = 4.84f;
}

ASFMineElevator::ASFMineElevator()
{
	PrimaryActorTick.bCanEverTick = true;
	// Avant la physique : les objets posés dans la cabine suivent son mouvement sans retard.
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Cabin = CreateDefaultSubobject<USceneComponent>(TEXT("Cabin"));
	Cabin->SetupAttachment(RootComponent);

	const auto MakeMesh = [this](const TCHAR* Name, USceneComponent* Parent)
	{
		UStaticMeshComponent* Mesh = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Mesh->SetupAttachment(Parent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		return Mesh;
	};
	CabinMesh = MakeMesh(TEXT("CabinMesh"), Cabin);
	CabinGate = MakeMesh(TEXT("CabinGate"), CabinMesh);
	Lantern = MakeMesh(TEXT("Lantern"), CabinMesh);
	Lantern->SetRelativeLocation(FVector(0.f, 0.f, GCabinHeight));
	Lantern->SetCastShadow(false);
	Rope = MakeMesh(TEXT("Rope"), RootComponent);
	Wheel = MakeMesh(TEXT("Wheel"), RootComponent);
	Headframe = MakeMesh(TEXT("Headframe"), RootComponent);

	LanternLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LanternLight"));
	LanternLight->SetupAttachment(Lantern);
	LanternLight->SetRelativeLocation(FVector(0.f, 0.f, -35.f));
	LanternLight->SetIntensityUnits(ELightUnits::Candelas);
	LanternLight->SetIntensity(3.f);
	LanternLight->SetLightColor(FLinearColor(1.f, 0.62f, 0.28f));
	LanternLight->SetAttenuationRadius(450.f);
	LanternLight->SetCastShadows(false);

	const auto MakeInstances = [this](const TCHAR* Name)
	{
		UInstancedStaticMeshComponent* Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		return Mesh;
	};
	Posts = MakeInstances(TEXT("Posts"));
	Rings = MakeInstances(TEXT("Rings"));

	// Collisions simples : un sol, un toit et trois murs, plus le devant quand la cabine est fermée.
	const float Outer = GCabinHalf + 10.f;
	const float Middle = GCabinHeight * 0.5f;
	MakeWall(TEXT("FloorBox"), FVector(0.f, 0.f, -10.f), FVector(Outer, Outer, 10.f));
	MakeWall(TEXT("RoofBox"), FVector(0.f, 0.f, GCabinHeight + 10.f), FVector(Outer, Outer, 10.f));
	MakeWall(TEXT("BackBox"), FVector(-GCabinHalf - 5.f, 0.f, Middle), FVector(5.f, Outer, Middle));
	MakeWall(TEXT("LeftBox"), FVector(0.f, -GCabinHalf - 5.f, Middle), FVector(Outer, 5.f, Middle));
	MakeWall(TEXT("RightBox"), FVector(0.f, GCabinHalf + 5.f, Middle), FVector(Outer, 5.f, Middle));
	CabinFront = MakeWall(TEXT("FrontBox"), FVector(GCabinGateX, 0.f, Middle), FVector(4.f, Outer, Middle));

	MoveAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("MoveAudio"));
	MoveAudio->SetupAttachment(Cabin);
	MoveAudio->SetRelativeLocation(FVector(0.f, 0.f, GCabinHeight));
	MoveAudio->bAutoActivate = false;
}

UBoxComponent* ASFMineElevator::MakeWall(const TCHAR* Name, const FVector& Center, const FVector& Extent)
{
	UBoxComponent* Box = CreateDefaultSubobject<UBoxComponent>(Name);
	Box->SetupAttachment(Cabin);
	Box->SetRelativeLocation(Center);
	Box->SetBoxExtent(Extent);
	Box->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	return Box;
}

UStaticMeshComponent* ASFMineElevator::AddPiece(UStaticMesh* Mesh, USceneComponent* Parent, const FTransform& Where)
{
	UStaticMeshComponent* Piece = NewObject<UStaticMeshComponent>(this);
	Piece->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Piece->SetStaticMesh(Mesh);
	Piece->SetupAttachment(Parent);
	Piece->SetRelativeTransform(Where);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetCanEverAffectNavigation(false);
	Piece->RegisterComponent();
	Pieces.Add(Piece);
	return Piece;
}

/** Event : construit les portes, le puits et les emplacements. */
void ASFMineElevator::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	for (UStaticMeshComponent* Piece : Pieces)
	{
		if (Piece)
		{
			Piece->DestroyComponent();
		}
	}
	Pieces.Reset();
	Gates.Reset();
	Sockets.Reset();
	CallPlates.Reset();
	Posts->ClearInstances();
	Rings->ClearInstances();
	Posts->SetStaticMesh(PostMesh);
	Rings->SetStaticMesh(RingMesh);
	CabinGate->SetStaticMesh(GateMesh);
	Wheel->SetRelativeLocation(FVector(-GWheelRadius, 0.f, WheelHeight));
	Headframe->SetRelativeLocation(FVector(0.f, 0.f, WheelHeight));
	if (Stops.Num() == 0)
	{
		return;
	}

	float Lowest = Stops[0];
	for (int32 Index = 0; Index < Stops.Num(); ++Index)
	{
		const float Height = Stops[Index];
		Lowest = FMath::Min(Lowest, Height);
		AddPiece(PortalMesh, RootComponent, FTransform(FVector(GPortalX, 0.f, Height)))->SetCollisionProfileName(TEXT("BlockAll"));
		if (SignDigits.IsValidIndex(Index))
		{
			// Le chiffre est modelé pour le dessus d'un bouton, à 5,2 cm de son origine.
			AddPiece(SignDigits[Index], RootComponent, FTransform(FRotator::ZeroRotator, FVector(GPortalX - 4.5f, 0.f, Height + 318.f), FVector(GSignScale)));
		}
		UStaticMeshComponent* Gate = AddPiece(GateMesh, RootComponent, FTransform(FVector(GFloorGateX, 0.f, Height)));
		Gate->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		Gates.Add(Gate);
		// Le bouton d'appel est sur le montant de droite, face à la salle.
		CallPlates.Add(AddPiece(CallPlateMesh, RootComponent, FTransform(FVector(GPortalX + 19.f, 148.f, Height + 130.f))));
	}

	// Tableau : à droite en entrant, tourné vers l'intérieur.
	const FTransform Panel(FRotator(0.f, -90.f, 0.f), FVector(30.f, GCabinHalf - 1.5f, GPanelHeight));
	AddPiece(PanelMesh, CabinMesh, Panel);
	for (int32 Slot = 0; Slot < GPanelSlots; ++Slot)
	{
		// La droite de celui qui regarde le tableau est l'axe -Y du modèle.
		const FVector Place(0.f, (1 - Slot % GPanelColumns) * GPanelPitchY - GPanelButtonY, (1 - Slot / GPanelColumns) * GPanelPitchZ);
		Sockets.Add(AddPiece(SocketMesh, CabinMesh, FTransform(Place) * Panel));
	}

	// Le boisage du puits s'interrompt devant les portes.
	for (float Height = Lowest; Height < WheelHeight; Height += PostLength)
	{
		Posts->AddInstance(FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, Height), FVector(1.f, 1.f, FMath::Min((WheelHeight - Height) / PostLength, 1.f))));
		const bool bAtDoor = Stops.ContainsByPredicate([Height](float Stop) { return Height > Stop - 30.f && Height < Stop + 330.f; });
		if (!bAtDoor)
		{
			Rings->AddInstance(FTransform(FVector(0.f, 0.f, Height)));
		}
	}
	CurrentFloor = TargetFloor = FMath::Clamp(StartFloor, 1, Stops.Num());
	SetCabinHeight(GetStop(CurrentFloor));
	SetGates(1.f);
}

/** Event : pose les boutons de départ et les boutons d'appel. */
void ASFMineElevator::BeginPlay()
{
	Super::BeginPlay();
	MoveAudio->SetSound(MoveLoop);
	MoveAudio->AttenuationSettings = Attenuation;
	Buttons.SetNum(Sockets.Num());
	for (int32 Index = 0; Index < GPanelSlots; ++Index)
	{
		if (CallPlates.IsValidIndex(Index))
		{
			SpawnButton(Index + 1, CallPlates[Index], true);
		}
		if (StartButtons.Contains(Index + 1) && Sockets.IsValidIndex(Index))
		{
			Buttons[Index] = SpawnButton(Index + 1, Sockets[Index], false);
		}
	}
	CurrentFloor = TargetFloor = FMath::Clamp(StartFloor, 1, FMath::Max(Stops.Num(), 1));
	SetCabinHeight(GetStop(CurrentFloor));
	SetGates(1.f);
}

ASFElevatorButton* ASFMineElevator::SpawnButton(int32 Floor, USceneComponent* Socket, bool bCall)
{
	if (!ButtonClass || !Socket)
	{
		return nullptr;
	}
	const FTransform Where = Socket->GetComponentTransform();
	ASFElevatorButton* Button = GetWorld()->SpawnActorDeferred<ASFElevatorButton>(ButtonClass, Where, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Button)
	{
		Button->FloorNumber = Floor;
		Button->FinishSpawning(Where);
		Button->Install(this, Socket, bCall, false);
	}
	return Button;
}

float ASFMineElevator::GetStop(int32 Floor) const
{
	return Stops.IsValidIndex(Floor - 1) ? Stops[Floor - 1] : 0.f;
}

bool ASFMineElevator::HasButton(int32 Floor) const
{
	return Buttons.IsValidIndex(Floor - 1) && IsValid(Buttons[Floor - 1]);
}

USceneComponent* ASFMineElevator::GetFreeSocket(int32 Floor) const
{
	return Sockets.IsValidIndex(Floor - 1) && !HasButton(Floor) ? Sockets[Floor - 1] : nullptr;
}

/** Fixe ce bouton dans la cabine. */
bool ASFMineElevator::InstallButton(ASFElevatorButton* Button)
{
	USceneComponent* Socket = Button && !Button->IsInstalled() ? GetFreeSocket(Button->FloorNumber) : nullptr;
	if (!Socket || !Buttons.IsValidIndex(Button->FloorNumber - 1))
	{
		return false;
	}
	Buttons[Button->FloorNumber - 1] = Button;
	Button->Install(this, Socket, false, true);
	return true;
}

/** Un bouton vient de finir sa pose. */
void ASFMineElevator::OnButtonPlaced(ASFElevatorButton* Button)
{
	UGameplayStatics::PlaySoundAtLocation(this, PlaceSound, Button->GetActorLocation(), 1.f, 1.f, 0.f, Attenuation);
}

/** Un bouton fixé vient d'être appuyé. */
void ASFMineElevator::PressButton(ASFElevatorButton* Button)
{
	const bool bAccepted = GoToFloor(Button->FloorNumber);
	// Un bouton sans effet sonne plus sourd.
	UGameplayStatics::PlaySoundAtLocation(this, PressSound, Button->GetActorLocation(), bAccepted ? 1.f : 0.6f, bAccepted ? 1.f : 0.7f, 0.f, Attenuation);
}

/** Envoie la cabine à cet étage. */
bool ASFMineElevator::GoToFloor(int32 Floor)
{
	if (State != ESFElevatorState::Idle || Floor == CurrentFloor || !Stops.IsValidIndex(Floor - 1))
	{
		return false;
	}
	TargetFloor = Floor;
	SetState(ESFElevatorState::Closing);
	return true;
}

FVector ASFMineElevator::GetCabinLocation() const
{
	return Cabin->GetComponentLocation();
}

void ASFMineElevator::PlayAt(USoundBase* Sound, float Volume, float Pitch) const
{
	UGameplayStatics::PlaySoundAtLocation(this, Sound, Cabin->GetComponentLocation() + FVector(0.f, 0.f, 120.f), Volume, Pitch, 0.f, Attenuation);
}

void ASFMineElevator::SetState(ESFElevatorState NewState)
{
	State = NewState;
	Elapsed = 0.f;
	switch (State)
	{
	case ESFElevatorState::Closing:
	case ESFElevatorState::Opening:
		PlayAt(GateSound, 1.f, State == ESFElevatorState::Closing ? 1.f : 0.92f);
		break;
	case ESFElevatorState::Moving:
		StartHeight = CabinHeight;
		PlayAt(ClunkSound);
		MoveAudio->FadeIn(0.4f);
		break;
	default:
		break;
	}
}

/** Place la cabine, et tend la corde jusqu'à la poulie. */
void ASFMineElevator::SetCabinHeight(float Height)
{
	const float Moved = Height - CabinHeight;
	CabinHeight = Height;
	Cabin->SetRelativeLocation(FVector(0.f, 0.f, Height));
	// Le modèle de la corde mesure 100 cm et pend vers le bas.
	const float Top = WheelHeight;
	Rope->SetRelativeLocation(FVector(0.f, 0.f, Top));
	Rope->SetRelativeScale3D(FVector(1.f, 1.f, FMath::Max(Top - Height - GCabinHeight - 45.f, 1.f) / 100.f));
	Wheel->AddLocalRotation(FRotator(FMath::RadiansToDegrees(Moved / GWheelRadius), 0.f, 0.f));
}

/** Lève la grille de la cabine et celle de son étage ; les autres restent fermées. */
void ASFMineElevator::SetGates(float Opening)
{
	GateOpening = Opening;
	const float Lift = GateLift * FMath::SmoothStep(0.f, 1.f, Opening);
	CabinGate->SetRelativeLocation(FVector(GCabinGateX, 0.f, Lift));
	CabinFront->SetCollisionEnabled(Opening > 0.95f ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	for (int32 Index = 0; Index < Gates.Num(); ++Index)
	{
		if (Gates[Index])
		{
			Gates[Index]->SetRelativeLocation(FVector(GFloorGateX, 0.f, GetStop(Index + 1) + (Index + 1 == CurrentFloor ? Lift : 0.f)));
		}
	}
}

/** Vrai si un personnage est dans le passage. */
bool ASFMineElevator::IsDoorwayBlocked() const
{
	const FVector Center = GetActorTransform().TransformPosition(FVector((GCabinGateX + GFloorGateX) * 0.5f, 0.f, CabinHeight + 110.f));
	return GetWorld()->OverlapAnyTestByObjectType(Center, GetActorQuat(), FCollisionObjectQueryParams(ECC_Pawn),
		FCollisionShape::MakeBox(FVector(22.f, GCabinHalf, 100.f)));
}

/** Event : grilles, trajet, corde et secousses. */
void ASFMineElevator::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	FVector Jolt = FVector::ZeroVector;
	switch (State)
	{
	case ESFElevatorState::Closing:
		if (GateOpening >= 1.f && IsDoorwayBlocked())
		{
			Elapsed = 0.f;
			break;
		}
		SetGates(FMath::Max(1.f - Elapsed / GateTime, 0.f));
		if (GateOpening <= 0.f)
		{
			SetState(ESFElevatorState::Moving);
		}
		break;
	case ESFElevatorState::Moving:
	{
		const float Target = GetStop(TargetFloor);
		const float Duration = FMath::Max(FMath::Abs(Target - StartHeight) / FMath::Max(Speed, 1.f), 1.f);
		const float Alpha = FMath::Min(Elapsed / Duration, 1.f);
		SetCabinHeight(FMath::Lerp(StartHeight, Target, FMath::SmoothStep(0.f, 1.f, Alpha)));
		const float Time = GetWorld()->GetTimeSeconds();
		Jolt = FVector(FMath::Sin(Time * 9.1f), FMath::Sin(Time * 11.7f + 1.f), FMath::Sin(Time * 23.f) * 0.5f) * Shake * FMath::Sin(Alpha * UE_PI);
		if (Alpha >= 1.f)
		{
			CurrentFloor = TargetFloor;
			MoveAudio->FadeOut(0.3f, 0.f);
			PlayAt(ClunkSound, 1.f, 0.85f);
			SetState(ESFElevatorState::Opening);
		}
		break;
	}
	case ESFElevatorState::Opening:
		SetGates(FMath::Min(Elapsed / GateTime, 1.f));
		if (GateOpening >= 1.f)
		{
			SetState(ESFElevatorState::Idle);
		}
		break;
	default:
		return;
	}
	CabinMesh->SetRelativeLocation(Jolt);
}
