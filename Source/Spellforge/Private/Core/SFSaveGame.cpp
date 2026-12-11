// SpellForge - contrat partagé (sf-01-core) : contenu de la sauvegarde.

#include "Core/SFSaveGame.h"
#include "GameFramework/Actor.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"

bool USFSaveGame::SetRecord(const FSFSaveRecord& Record)
{
	if (Record.RecordId.IsNone())
	{
		return false;
	}
	Records.Add(Record.RecordId, Record);
	return true;
}

bool USFSaveGame::FindRecord(FName RecordId, FSFSaveRecord& OutRecord) const
{
	if (const FSFSaveRecord* Found = Records.Find(RecordId))
	{
		OutRecord = *Found;
		return true;
	}
	return false;
}

bool USFSaveGame::RemoveRecord(FName RecordId)
{
	return Records.Remove(RecordId) > 0;
}

TArray<FSFSaveRecord> USFSaveGame::GetRecordsInCategory(FName Category) const
{
	TArray<FSFSaveRecord> Result;
	for (const TPair<FName, FSFSaveRecord>& Pair : Records)
	{
		if (Pair.Value.Category == Category)
		{
			Result.Add(Pair.Value);
		}
	}
	return Result;
}

int32 USFSaveGame::RemoveRecordsInCategory(FName Category)
{
	int32 Removed = 0;
	for (auto It = Records.CreateIterator(); It; ++It)
	{
		if (It->Value.Category == Category)
		{
			It.RemoveCurrent();
			++Removed;
		}
	}
	return Removed;
}

FName USFSaveGame::MakeActorRecordId(const AActor* Actor)
{
	if (!Actor)
	{
		return NAME_None;
	}

	// Le préfixe PIE (UEDPIE_0_…) est retiré pour que l'identifiant soit le même en PIE et en jeu packagé.
	const ULevel* Level = Actor->GetLevel();
	FString LevelName = Level && Level->GetOutermost() ? Level->GetOutermost()->GetName() : FString();
	LevelName = UWorld::RemovePIEPrefix(LevelName);

	return FName(*FString::Printf(TEXT("%s.%s"), *LevelName, *Actor->GetName()));
}

TArray<uint8> USFSaveGame::SerializeSaveGameProperties(UObject* Object)
{
	TArray<uint8> Bytes;
	if (Object)
	{
		FMemoryWriter MemoryWriter(Bytes, /*bIsPersistent*/ true);
		FObjectAndNameAsStringProxyArchive Archive(MemoryWriter, /*bInLoadIfFindFails*/ false);
		Archive.ArIsSaveGame = true;
		Object->Serialize(Archive);
	}
	return Bytes;
}

bool USFSaveGame::DeserializeSaveGameProperties(UObject* Object, const TArray<uint8>& Payload)
{
	if (!Object || Payload.Num() == 0)
	{
		return false;
	}

	FMemoryReader MemoryReader(Payload, /*bIsPersistent*/ true);
	FObjectAndNameAsStringProxyArchive Archive(MemoryReader, /*bInLoadIfFindFails*/ true);
	Archive.ArIsSaveGame = true;
	Object->Serialize(Archive);
	return !Archive.IsError();
}
