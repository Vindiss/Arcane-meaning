#include "SFLoadingSubsystem.h"
#include "SFLoadingWidget.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Widgets/SWidget.h"

/** Ouvre un niveau derrière l'écran de chargement. */
void USFLoadingSubsystem::OpenLevelWithScreen(const UObject* Context, FName Level, TSubclassOf<USFLoadingWidget> WidgetClass, const FText& Title)
{
	UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(Context);
	USFLoadingSubsystem* Loading = GameInstance ? GameInstance->GetSubsystem<USFLoadingSubsystem>() : nullptr;
	if (!Loading || !WidgetClass)
	{
		UGameplayStatics::OpenLevel(Context, Level);
		return;
	}
	Loading->Start(Level, WidgetClass, Title);
}

/** Event : arrêt de la partie. */
void USFLoadingSubsystem::Deinitialize()
{
	Stop();
	Super::Deinitialize();
}

/** Affiche l'écran et démarre les étapes. */
void USFLoadingSubsystem::Start(FName Level, TSubclassOf<USFLoadingWidget> WidgetClass, const FText& Title)
{
	// Un seul chargement à la fois.
	if (Step != EStep::Idle)
	{
		return;
	}
	Widget = CreateWidget<USFLoadingWidget>(GetGameInstance(), WidgetClass);
	if (!Widget)
	{
		UGameplayStatics::OpenLevel(GetGameInstance()->GetWorld(), Level);
		return;
	}
	TargetLevel = Level;
	SlateWidget = Widget->TakeWidget();
	Widget->Setup(Title);
	Attach();
	Widget->OnLoadingStarted();

	Step = EStep::FadeIn;
	StepTime = TotalTime = Shown = 0.f;
	bPackageReady = false;
	MapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &USFLoadingSubsystem::OnMapLoaded);
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &USFLoadingSubsystem::Tick));
}

/** Place l'écran au-dessus de tout. */
void USFLoadingSubsystem::Attach()
{
	UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient();
	if (Viewport && SlateWidget)
	{
		Viewport->RemoveViewportWidgetContent(SlateWidget.ToSharedRef());
		Viewport->AddViewportWidgetContent(SlateWidget.ToSharedRef(), 1000);
	}
}

/** Lance la lecture du niveau en arrière-plan. */
void USFLoadingSubsystem::StartPreload()
{
	FString LongName = TargetLevel.ToString();
	if (FPackageName::IsShortPackageName(LongName))
	{
		FString Found;
		if (!FPackageName::SearchForPackageOnDisk(LongName, &Found))
		{
			// Introuvable : le niveau sera ouvert sans préchargement.
			bPackageReady = true;
			return;
		}
		LongName = Found;
	}
	TargetPackage = FName(*LongName);
	LoadPackageAsync(LongName, FLoadPackageAsyncDelegate::CreateUObject(this, &USFLoadingSubsystem::OnPackageLoaded));
}

/** Event : le niveau a été lu. */
void USFLoadingSubsystem::OnPackageLoaded(const FName& PackageName, UPackage* Package, EAsyncLoadingResult::Type Result)
{
	if (Step != EStep::Preload)
	{
		return;
	}
	PreloadedPackage = Package;
	PreloadedWorld = Package ? UWorld::FindWorldInPackage(Package) : nullptr;
	bPackageReady = true;
}

/** Event : avance le chargement. */
bool USFLoadingSubsystem::Tick(float DeltaTime)
{
	if (Step == EStep::Idle || !Widget)
	{
		return true;
	}
	const float Delta = FMath::Min(DeltaTime, 0.05f);
	StepTime += Delta;
	TotalTime += Delta;

	switch (Step)
	{
	case EStep::FadeIn:
	{
		const float Alpha = Widget->FadeInSeconds > 0.f ? StepTime / Widget->FadeInSeconds : 1.f;
		Widget->SetFade(Alpha, 0.f);
		if (Alpha >= 1.f)
		{
			Step = EStep::Preload;
			StepTime = 0.f;
			StartPreload();
		}
		break;
	}
	case EStep::Preload:
	{
		// L'anneau suit la lecture, sans aller plus vite que la durée minimale.
		const float Percent = bPackageReady ? 1.f : FMath::Max(0.f, GetAsyncLoadPercentage(TargetPackage) / 100.f);
		const float Timed = Widget->MinDisplaySeconds > 0.f ? TotalTime / Widget->MinDisplaySeconds : 1.f;
		Shown = FMath::Max(Shown, FMath::Min3(FMath::Max(Percent, Timed * 0.5f), Timed, 1.f));
		Widget->SetProgress(Shown * 0.95f);
		if (bPackageReady && Timed >= 1.f)
		{
			Widget->SetProgress(1.f);
			Step = EStep::Travel;
			StepTime = 0.f;
			UGameplayStatics::OpenLevel(GetGameInstance()->GetWorld(), TargetLevel);
		}
		break;
	}
	case EStep::Travel:
		// Sécurité : un niveau qui ne s'ouvre pas ne bloque pas l'écran.
		if (StepTime > 30.f)
		{
			Stop();
		}
		break;
	case EStep::Arrive:
		if (--FramesLeft <= 0)
		{
			Step = EStep::FadeOut;
			StepTime = 0.f;
			Widget->OnLoadingFinished();
		}
		break;
	case EStep::FadeOut:
	{
		const float Alpha = Widget->FadeOutSeconds > 0.f ? StepTime / Widget->FadeOutSeconds : 1.f;
		Widget->SetFade(1.f - Alpha * Alpha, FMath::Sin(FMath::Clamp(Alpha, 0.f, 1.f) * PI));
		if (Alpha >= 1.f)
		{
			Stop();
		}
		break;
	}
	default:
		break;
	}
	return true;
}

/** Event : le nouveau niveau est ouvert. */
void USFLoadingSubsystem::OnMapLoaded(UWorld* World)
{
	if (Step != EStep::Travel || !World || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}
	// Le changement de niveau vide l'écran : on repose le cercle, et le préchargement est libéré.
	Attach();
	PreloadedPackage = nullptr;
	PreloadedWorld = nullptr;
	Step = EStep::Arrive;
	StepTime = 0.f;
	FramesLeft = 4;
}

/** Retire l'écran. */
void USFLoadingSubsystem::Stop()
{
	UGameViewportClient* Viewport = GetGameInstance() ? GetGameInstance()->GetGameViewportClient() : nullptr;
	if (Viewport && SlateWidget)
	{
		Viewport->RemoveViewportWidgetContent(SlateWidget.ToSharedRef());
	}
	SlateWidget.Reset();
	Widget = nullptr;
	PreloadedPackage = nullptr;
	PreloadedWorld = nullptr;
	Step = EStep::Idle;
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(MapHandle);
	if (TickHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
		TickHandle.Reset();
	}
}
