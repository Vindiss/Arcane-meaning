// SpellForge - contrat partagé (sf-01-core) : sauvegarde (GDD §18.1).

#include "Core/SFSaveSubsystem.h"
#include "Core/SFCoreSettings.h"
#include "Core/SFEconomySubsystem.h"
#include "Core/SFProgressionSubsystem.h"
#include "Core/SFSaveable.h"
#include "Core/SFSaveGame.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY_STATIC(LogSFSave, Log, All);

namespace SFSave
{
	/** Vrai si l'objet implémente ISFSaveable (en C++ ou en Blueprint). */
	static bool IsSaveable(const UObject* Object)
	{
		return IsValid(Object) && Object->GetClass()->ImplementsInterface(USFSaveable::StaticClass());
	}
}

void USFSaveSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	// Garantit que les subsystems sauvegardés par le socle existent avant nous.
	Collection.InitializeDependency<USFEconomySubsystem>();
	Collection.InitializeDependency<USFProgressionSubsystem>();

	Super::Initialize(Collection);

	ReadSaveFromDisk();
	bPendingInitialApply = true;
	TimeSinceLastSave = 0.f;

	WorldInitializedHandle = FWorldDelegates::OnWorldInitializedActors.AddUObject(this, &USFSaveSubsystem::HandleWorldInitializedActors);
	WorldTearDownHandle = FWorldDelegates::OnWorldBeginTearDown.AddUObject(this, &USFSaveSubsystem::HandleWorldBeginTearDown);
	AutoSaveTickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &USFSaveSubsystem::TickAutoSave));
}

void USFSaveSubsystem::Deinitialize()
{
	FTSTicker::RemoveTicker(AutoSaveTickerHandle);
	FWorldDelegates::OnWorldInitializedActors.Remove(WorldInitializedHandle);
	FWorldDelegates::OnWorldBeginTearDown.Remove(WorldTearDownHandle);

	// Sauvegarde à la fermeture. Si le premier monde n'a jamais démarré, on n'écrase pas le fichier avec un état vide.
	if (!bPendingInitialApply)
	{
		SaveGame();
	}

	RegisteredSaveables.Reset();
	Super::Deinitialize();
}

bool USFSaveSubsystem::SaveGame()
{
	if (bPendingInitialApply)
	{
		// Évite d'écraser la sauvegarde disque avec l'état vierge des subsystems.
		ApplyToSubsystemsAndRegistered();
	}

	OnBeforeSave.Broadcast(CurrentSave);

	CollectFromSubsystemsAndRegistered();
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		UWorld* World = GameInstance->GetWorld();
		if (IsOurGameWorld(World))
		{
			CollectFromWorldActors(World);
		}
	}

	CurrentSave->SaveVersion = USFSaveGame::CurrentSaveVersion;
	CurrentSave->SavedAtUtc = FDateTime::UtcNow();

	const USFCoreSettings* Settings = GetDefault<USFCoreSettings>();
	const bool bSuccess = UGameplayStatics::SaveGameToSlot(CurrentSave, Settings->SaveSlotName, Settings->SaveUserIndex);
	TimeSinceLastSave = 0.f;

	UE_LOG(LogSFSave, Log, TEXT("Sauvegarde '%s' : %s"), *Settings->SaveSlotName, bSuccess ? TEXT("réussie") : TEXT("ÉCHEC"));
	OnSaveCompleted.Broadcast(CurrentSave, bSuccess);
	return bSuccess;
}

bool USFSaveSubsystem::LoadGame()
{
	const bool bFound = ReadSaveFromDisk();
	ApplyToSubsystemsAndRegistered();

	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		UWorld* World = GameInstance->GetWorld();
		if (IsOurGameWorld(World))
		{
			ApplyToWorldActors(World);
		}
	}
	return bFound;
}

bool USFSaveSubsystem::HasSaveGame() const
{
	const USFCoreSettings* Settings = GetDefault<USFCoreSettings>();
	return UGameplayStatics::DoesSaveGameExist(Settings->SaveSlotName, Settings->SaveUserIndex);
}

bool USFSaveSubsystem::DeleteSaveGame()
{
	const USFCoreSettings* Settings = GetDefault<USFCoreSettings>();
	const bool bDeleted = UGameplayStatics::DeleteGameInSlot(Settings->SaveSlotName, Settings->SaveUserIndex);
	CurrentSave = NewObject<USFSaveGame>(this);
	return bDeleted;
}

void USFSaveSubsystem::RegisterSaveable(UObject* Saveable)
{
	if (!SFSave::IsSaveable(Saveable))
	{
		UE_LOG(LogSFSave, Warning, TEXT("RegisterSaveable : %s n'implémente pas ISFSaveable."), *GetNameSafe(Saveable));
		return;
	}

	RegisteredSaveables.AddUnique(Saveable);
	if (!bPendingInitialApply)
	{
		RestoreObject(Saveable);
	}
}

void USFSaveSubsystem::UnregisterSaveable(UObject* Saveable)
{
	RegisteredSaveables.Remove(Saveable);
}

bool USFSaveSubsystem::RestoreObject(UObject* Saveable)
{
	if (!SFSave::IsSaveable(Saveable) || !CurrentSave)
	{
		return false;
	}
	ISFSaveable::Execute_ReadFromSave(Saveable, CurrentSave);
	return true;
}

void USFSaveSubsystem::SetAutoSaveEnabled(bool bEnabled)
{
	bAutoSaveEnabled = bEnabled;
}

float USFSaveSubsystem::GetTimeUntilAutoSave() const
{
	return FMath::Max(0.f, GetDefault<USFCoreSettings>()->AutoSaveIntervalSeconds - TimeSinceLastSave);
}

bool USFSaveSubsystem::ReadSaveFromDisk()
{
	const USFCoreSettings* Settings = GetDefault<USFCoreSettings>();

	USFSaveGame* Loaded = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(Settings->SaveSlotName, Settings->SaveUserIndex))
	{
		Loaded = Cast<USFSaveGame>(UGameplayStatics::LoadGameFromSlot(Settings->SaveSlotName, Settings->SaveUserIndex));
		if (!Loaded)
		{
			UE_LOG(LogSFSave, Warning, TEXT("Sauvegarde '%s' illisible : une sauvegarde vide est utilisée."), *Settings->SaveSlotName);
		}
	}

	CurrentSave = Loaded ? Loaded : NewObject<USFSaveGame>(this);
	return Loaded != nullptr;
}

void USFSaveSubsystem::ApplyToSubsystemsAndRegistered()
{
	bPendingInitialApply = false;

	TSet<UObject*> Visited;
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		for (UGameInstanceSubsystem* Subsystem : GameInstance->GetSubsystemArrayCopy<UGameInstanceSubsystem>())
		{
			if (Subsystem != this && SFSave::IsSaveable(Subsystem))
			{
				Visited.Add(Subsystem);
				ISFSaveable::Execute_ReadFromSave(Subsystem, CurrentSave);
			}
		}
	}

	RegisteredSaveables.RemoveAll([](const TWeakObjectPtr<UObject>& Ptr) { return !Ptr.IsValid(); });
	for (const TWeakObjectPtr<UObject>& Ptr : TArray<TWeakObjectPtr<UObject>>(RegisteredSaveables))
	{
		UObject* Object = Ptr.Get();
		if (SFSave::IsSaveable(Object) && !Visited.Contains(Object))
		{
			ISFSaveable::Execute_ReadFromSave(Object, CurrentSave);
		}
	}

	OnAfterLoad.Broadcast(CurrentSave);
}

void USFSaveSubsystem::ApplyToWorldActors(UWorld* World)
{
	if (!World)
	{
		return;
	}

	TArray<AActor*> Saveables;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (SFSave::IsSaveable(*It) && !RegisteredSaveables.Contains(*It))
		{
			Saveables.Add(*It);
		}
	}

	// Copie préalable : ReadFromSave peut créer ou détruire des acteurs.
	for (AActor* Actor : Saveables)
	{
		if (IsValid(Actor))
		{
			ISFSaveable::Execute_ReadFromSave(Actor, CurrentSave);
		}
	}
}

void USFSaveSubsystem::CollectFromSubsystemsAndRegistered()
{
	TSet<UObject*> Visited;
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		for (UGameInstanceSubsystem* Subsystem : GameInstance->GetSubsystemArrayCopy<UGameInstanceSubsystem>())
		{
			if (Subsystem != this && SFSave::IsSaveable(Subsystem))
			{
				Visited.Add(Subsystem);
				ISFSaveable::Execute_WriteToSave(Subsystem, CurrentSave);
			}
		}
	}

	RegisteredSaveables.RemoveAll([](const TWeakObjectPtr<UObject>& Ptr) { return !Ptr.IsValid(); });
	for (const TWeakObjectPtr<UObject>& Ptr : TArray<TWeakObjectPtr<UObject>>(RegisteredSaveables))
	{
		UObject* Object = Ptr.Get();
		if (SFSave::IsSaveable(Object) && !Visited.Contains(Object))
		{
			ISFSaveable::Execute_WriteToSave(Object, CurrentSave);
		}
	}
}

void USFSaveSubsystem::CollectFromWorldActors(UWorld* World)
{
	if (!World)
	{
		return;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (SFSave::IsSaveable(*It) && !RegisteredSaveables.Contains(*It))
		{
			ISFSaveable::Execute_WriteToSave(*It, CurrentSave);
		}
	}
}

bool USFSaveSubsystem::IsOurGameWorld(const UWorld* World) const
{
	return World && World->IsGameWorld() && World->GetGameInstance() == GetGameInstance();
}

void USFSaveSubsystem::HandleWorldInitializedActors(const FActorsInitializedParams& Params)
{
	if (!IsOurGameWorld(Params.World))
	{
		return;
	}

	// Tous les subsystems de la GameInstance existent désormais : première application de la sauvegarde lue au démarrage.
	if (bPendingInitialApply)
	{
		ApplyToSubsystemsAndRegistered();
	}
	ApplyToWorldActors(Params.World);
}

void USFSaveSubsystem::HandleWorldBeginTearDown(UWorld* World)
{
	if (!bPendingInitialApply && IsOurGameWorld(World))
	{
		// Copie en mémoire uniquement : l'écriture disque a lieu à la prochaine SaveGame (auto, manuelle ou fermeture).
		CollectFromWorldActors(World);
	}
}

bool USFSaveSubsystem::TickAutoSave(float DeltaTime)
{
	if (!bAutoSaveEnabled || bPendingInitialApply)
	{
		return true;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	if (!IsOurGameWorld(World) || World->IsPaused())
	{
		return true;
	}

	TimeSinceLastSave += DeltaTime;
	if (TimeSinceLastSave >= GetDefault<USFCoreSettings>()->AutoSaveIntervalSeconds)
	{
		SaveGame();
	}
	return true;
}
