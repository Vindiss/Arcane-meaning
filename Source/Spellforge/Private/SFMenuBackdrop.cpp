#include "SFMenuBackdrop.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/SkyLightComponent.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/TextRenderActor.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

/** Constructeur : caméra du menu. */
ASFMenuBackdrop::ASFMenuBackdrop()
{
	PrimaryActorTick.bCanEverTick = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("MenuCamera"));
	Camera->bConstrainAspectRatio = false;
	RootComponent = Camera;
}

/** Event : démarre la visite. */
void ASFMenuBackdrop::BeginPlay()
{
	Super::BeginPlay();
	if (Stages.Num() > 0)
	{
		LoadStage(0);
	}
}

/** Event : avance la caméra et enchaîne les étages. */
void ASFMenuBackdrop::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Stages.IsValidIndex(StageIndex))
	{
		return;
	}

	// Le menu n'a pas de personnage jouable : on garde la vue sur notre caméra et on cache le pion créé par le GameMode.
	if (APlayerController* Player = GetWorld()->GetFirstPlayerController())
	{
		if (Player->GetViewTarget() != this)
		{
			Player->SetViewTarget(this);
		}
		if (APawn* Pawn = Player->GetPawn())
		{
			Pawn->SetActorHiddenInGame(true);
			Pawn->SetActorEnableCollision(false);
			Pawn->DisableInput(Player);
		}
	}

	if (bLoading)
	{
		Fade(1.f, 1.f, 0.f);
		if (!CurrentLevel || CurrentLevel->IsLevelVisible())
		{
			SettleTime += DeltaSeconds;
			if (SettleTime >= SettleSeconds)
			{
				ShowStage();
			}
		}
		return;
	}

	StageTime += DeltaSeconds;
	UpdateCamera(FMath::Clamp(StageTime / SecondsPerStage, 0.f, 1.f));

	if (Stages.Num() > 1)
	{
		if (!bFadingOut && StageTime >= SecondsPerStage - FadeSeconds)
		{
			bFadingOut = true;
			Fade(0.f, 1.f, FadeSeconds);
		}
		if (StageTime >= SecondsPerStage)
		{
			LoadStage((StageIndex + 1) % Stages.Num());
		}
	}
	else if (StageTime >= SecondsPerStage)
	{
		// Un seul étage : le trajet recommence.
		StageTime = 0.f;
	}
}

/** Retire l'étage en cours et charge le suivant. */
void ASFMenuBackdrop::LoadStage(int32 Index)
{
	if (CurrentLevel)
	{
		CurrentLevel->SetIsRequestingUnloadAndRemoval(true);
		CurrentLevel = nullptr;
	}
	StageIndex = Index;
	StageTime = 0.f;
	SettleTime = 0.f;
	bLoading = true;
	bFadingOut = false;
	Fade(1.f, 1.f, 0.f);
	UpdateCamera(0.f);

	bool bSuccess = false;
	ULevelStreamingDynamic* Loaded = ULevelStreamingDynamic::LoadLevelInstanceBySoftObjectPtr(
		this, Stages[Index].Level, FVector::ZeroVector, FRotator::ZeroRotator, bSuccess);
	CurrentLevel = bSuccess ? Loaded : nullptr;
}

/** Montre l'étage chargé : masque ce qui sort du cadre puis lance le fondu d'entrée. */
void ASFMenuBackdrop::ShowStage()
{
	const FSFMenuStage& Stage = Stages[StageIndex];
	ULevel* Level = CurrentLevel ? CurrentLevel->GetLoadedLevel() : nullptr;
	if (Level)
	{
		for (AActor* Actor : Level->Actors)
		{
			if (!Actor)
			{
				continue;
			}
			// Les étiquettes des kits ne doivent jamais apparaître dans le menu.
			if (Actor->IsA<ATextRenderActor>())
			{
				Actor->SetActorHiddenInGame(true);
				continue;
			}
			if (Stage.VisibleArea.bIsValid && !Stage.VisibleArea.IsInside(FVector2D(Actor->GetActorLocation())))
			{
				// Les dalles de sol restent : seuls les objets posés en dehors de la zone disparaissent.
				const FBox Bounds = Actor->GetComponentsBoundingBox(true);
				if (Bounds.IsValid && Bounds.Max.Z > 10.f)
				{
					Actor->SetActorHiddenInGame(true);
				}
			}
			// Le ciel capturé doit être refait après un chargement en cours de jeu.
			if (USkyLightComponent* Sky = Actor->FindComponentByClass<USkyLightComponent>())
			{
				Sky->RecaptureSky();
			}
		}
	}
	bLoading = false;
	Fade(1.f, 0.f, FadeSeconds);
	OnStageShown(Stage.Name);
}

/** Place la caméra sur le trajet (0 = début, 1 = fin). */
void ASFMenuBackdrop::UpdateCamera(float Alpha)
{
	const FSFMenuStage& Stage = Stages[StageIndex];
	const TArray<FSFMenuCameraPoint>& Path = Stage.CameraPath;
	const int32 Count = Path.Num();
	if (Count == 0)
	{
		return;
	}

	// Courbe de Catmull-Rom : la caméra passe par chaque point sans à-coup.
	const float Position = Alpha * (Count - 1);
	const int32 Segment = FMath::Clamp(FMath::FloorToInt32(Position), 0, FMath::Max(Count - 2, 0));
	const float Local = Position - Segment;
	const FSFMenuCameraPoint& P0 = Path[FMath::Max(Segment - 1, 0)];
	const FSFMenuCameraPoint& P1 = Path[Segment];
	const FSFMenuCameraPoint& P2 = Path[FMath::Min(Segment + 1, Count - 1)];
	const FSFMenuCameraPoint& P3 = Path[FMath::Min(Segment + 2, Count - 1)];

	const FVector Location = FMath::CubicInterp(P1.Location, (P2.Location - P0.Location) * 0.5f,
		P2.Location, (P3.Location - P1.Location) * 0.5f, Local);
	const FVector LookAt = FMath::CubicInterp(P1.LookAt, (P2.LookAt - P0.LookAt) * 0.5f,
		P2.LookAt, (P3.LookAt - P1.LookAt) * 0.5f, Local);

	Camera->SetWorldLocationAndRotation(Location, (LookAt - Location).Rotation());
	Camera->SetFieldOfView(Stage.FieldOfView);
}

/** Lance un fondu de l'image 3D (le menu reste affiché par-dessus). */
void ASFMenuBackdrop::Fade(float From, float To, float Duration)
{
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	if (!Player || !Player->PlayerCameraManager)
	{
		return;
	}
	if (Duration <= 0.f)
	{
		Player->PlayerCameraManager->SetManualCameraFade(To, FLinearColor::Black, false);
	}
	else
	{
		Player->PlayerCameraManager->StartCameraFade(From, To, Duration, FLinearColor::Black, false, true);
	}
}
