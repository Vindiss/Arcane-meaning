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

	/** Vrai si l'objet appartient à un monde en cours de destruction (son état a déjà été collecté avant EndPlay). */
	static bool IsInTearingDownWorld(const UObject* Object)
	{
		const UWorld* World = Object ? Object->GetWorld() : nullptr;
		return World && World->bIsTearingDown;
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
	// Les acteurs du monde fermé ne sont pas recollectés : HandleWorldBeginTearDown les a copiés avant leur EndPlay.
	if (!bPendingInitialApply)
	{
		SaveGame();
	}

	RegisteredSaveables.Reset();
	Super::Deinitialize();
}

bool USFSaveSubsystem::SaveGame()
{
	const USFCoreSettings* Settings = GetDefault<USFCoreSettings>();

	if (bWriteBlocked)
	{
		UE_LOG(LogSFSave, Error, TEXT("Sauvegarde '%s' bloquée : le fichier existant est illisible et n'a pas pu être copié en secours."), *Settings->SaveSlotName);
		OnSaveCompleted.Broadcast(CurrentSave, false);
		return false;
	}

	if (bPendingInitialApply)
	{
		// Évite d'écraser la sauvegarde disque avec l'état vierge des subsystems.
		ApplyToSubsystemsAndRegistered();
	}

	OnBeforeSave.Broadcast(CurrentSave);

	CollectFromSubsystems();
	CollectFromRegistered(/*bSkipTearingDownWorlds*/ true);
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		UWorld* World = GameInstance->GetWorld();
		if (IsOurGameWorld(World) && !World->bIsTearingDown)
		{
			CollectFromWorldActors(World);
		}
	}

	CurrentSave->SaveVersion = USFSaveGame::CurrentSaveVersion;
	CurrentSave->SavedAtUtc = FDateTime::UtcNow();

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
		if (IsOurGameWorld(World) && !World->bIsTearingDown)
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
	if (HasSaveGame())
	{
		UGameplayStatics::DeleteGameInSlot(Settings->SaveSlotName, Settings->SaveUserIndex);
	}
	const bool bNoFileLeft = !HasSaveGame();

	// Nouvelle partie : une sauvegarde vierge, appliquée partout, ramène chaque objet ISFSaveable à son état initial.
	// Sans cela, la sauvegarde suivante réécrirait l'ancienne progression encore présente en mémoire.
	CurrentSave = NewObject<USFSaveGame>(this);
	bWriteBlocked = false;
	TimeSinceLastSave = 0.f;

	ApplyToSubsystemsAndRegistered();
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		UWorld* World = GameInstance->GetWorld();
		if (IsOurGameWorld(World) && !World->bIsTearingDown)
		{
			ApplyToWorldActors(World);
		}
	}

	UE_LOG(LogSFSave, Log, TEXT("Nouvelle partie : sauvegarde '%s' %s, état remis à zéro."), *Settings->SaveSlotName, bNoFileLeft ? TEXT("supprimée") : TEXT("NON supprimée"));
	return bNoFileLeft;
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
	bWriteBlocked = false;

	USFSaveGame* Loaded = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(Settings->SaveSlotName, Settings->SaveUserIndex))
	{
		Loaded = Cast<USFSaveGame>(UGameplayStatics::LoadGameFromSlot(Settings->SaveSlotName, Settings->SaveUserIndex));
		if (!Loaded)
		{
			BackupUnreadableSave(TEXT("fichier illisible"));
		}
		else if (Loaded->SaveVersion > USFSaveGame::CurrentSaveVersion)
		{
			// Format plus récent que ce build : le relire partiellement puis le réécrire détruirait des données.
			BackupUnreadableSave(*FString::Printf(TEXT("version %d plus récente que %d"), Loaded->SaveVersion, USFSaveGame::CurrentSaveVersion));
			Loaded = nullptr;
		}
		else if (Loaded->SaveVersion < USFSaveGame::CurrentSaveVersion)
		{
			// Point d'entrée des futures migrations de format.
			UE_LOG(LogSFSave, Log, TEXT("Sauvegarde '%s' en version %d, format actuel %d : aucune migration nécessaire pour l'instant."),
				*Settings->SaveSlotName, Loaded->SaveVersion, USFSaveGame::CurrentSaveVersion);
		}
	}

	CurrentSave = Loaded ? Loaded : NewObject<USFSaveGame>(this);
	return Loaded != nullptr;
}

bool USFSaveSubsystem::BackupUnreadableSave(const TCHAR* Reason)
{
	const USFCoreSettings* Settings = GetDefault<USFCoreSettings>();
	const FString BackupSlot = FString::Printf(TEXT("%s_Illisible_%s"), *Settings->SaveSlotName, *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));

	TArray<uint8> RawData;
	const bool bCopied = UGameplayStatics::LoadDataFromSlot(RawData, Settings->SaveSlotName, Settings->SaveUserIndex)
		&& UGameplayStatics::SaveDataToSlot(RawData, BackupSlot, Settings->SaveUserIndex);

	if (bCopied)
	{
		UE_LOG(LogSFSave, Warning, TEXT("Sauvegarde '%s' non chargée (%s) : copie de secours '%s', la partie repart de zéro."),
			*Settings->SaveSlotName, Reason, *BackupSlot);
	}
	else
	{
		bWriteBlocked = true;
		UE_LOG(LogSFSave, Error, TEXT("Sauvegarde '%s' non chargée (%s) et copie de secours impossible : écriture bloquée pour la session."),
			*Settings->SaveSlotName, Reason);
	}
	return bCopied;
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

void USFSaveSubsystem::CollectFromSubsystems()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		for (UGameInstanceSubsystem* Subsystem : GameInstance->GetSubsystemArrayCopy<UGameInstanceSubsystem>())
		{
			if (Subsystem != this && SFSave::IsSaveable(Subsystem))
			{
				ISFSaveable::Execute_WriteToSave(Subsystem, CurrentSave);
			}
		}
	}
}

void USFSaveSubsystem::CollectFromRegistered(bool bSkipTearingDownWorlds)
{
	RegisteredSaveables.RemoveAll([](const TWeakObjectPtr<UObject>& Ptr) { return !Ptr.IsValid(); });
	for (const TWeakObjectPtr<UObject>& Ptr : TArray<TWeakObjectPtr<UObject>>(RegisteredSaveables))
	{
		UObject* Object = Ptr.Get();
		if (!SFSave::IsSaveable(Object) || Object->IsA<UGameInstanceSubsystem>())
		{
			// Un subsystem inscrit par erreur est déjà collecté par CollectFromSubsystems.
			continue;
		}
		if (bSkipTearingDownWorlds && SFSave::IsInTearingDownWorld(Object))
		{
			continue;
		}
		ISFSaveable::Execute_WriteToSave(Object, CurrentSave);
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
		// Copie en mémoire uniquement, avant EndPlay : l'écriture disque a lieu à la prochaine SaveGame.
		// bIsTearingDown est déjà vrai ici : on ne filtre pas, c'est justement la dernière collecte de ce monde.
		CollectFromRegistered(/*bSkipTearingDownWorlds*/ false);
		CollectFromWorldActors(World);
	}
}

bool USFSaveSubsystem::TickAutoSave(float DeltaTime)
{
	if (!bAutoSaveEnabled || bPendingInitialApply || bWriteBlocked)
	{
		return true;
	}

	const UGameInstance* GameInstance = GetGameInstance();
	const UWorld* World = GameInstance ? GameInstance->GetWorld() : nullptr;
	if (!IsOurGameWorld(World) || World->IsPaused() || World->bIsTearingDown)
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
