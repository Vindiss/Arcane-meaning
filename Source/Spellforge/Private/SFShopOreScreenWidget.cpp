#include "SFShopOreScreenWidget.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "SFShopSlot.h"
#include "SFShopSubsystem.h"

/** Rassemble les objectifs de tous les emplacements de la boutique, triés par type de minerai puis quantité. */
TArray<FSFShopObjectiveEntry> USFShopOreScreenWidget::GetObjectiveEntries() const
{
	TArray<FSFShopObjectiveEntry> Result;
	UWorld* World = GetWorld();
	if (!World)
	{
		return Result;
	}
	USFShopSubsystem* Shop = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<USFShopSubsystem>() : nullptr;
	for (TActorIterator<ASFShopSlot> It(World); It; ++It)
	{
		// Un emplacement sans objectif est disponible dès le départ : pas de ligne.
		if (It->ObjectiveOreType.IsNone())
		{
			continue;
		}
		FSFShopObjectiveEntry Entry;
		Entry.SlotId = It->SlotId;
		Entry.ItemName = It->ItemName;
		Entry.OreType = It->ObjectiveOreType;
		Entry.Required = It->ObjectiveQuantity;
		Entry.Delivered = Shop ? Shop->GetDelivered(It->ObjectiveOreType) : 0;
		Entry.bUnlocked = It->IsUnlocked();
		Result.Add(Entry);
	}
	Result.Sort([](const FSFShopObjectiveEntry& A, const FSFShopObjectiveEntry& B)
	{
		if (A.OreType != B.OreType)
		{
			return A.OreType.LexicalLess(B.OreType);
		}
		return A.Required < B.Required;
	});
	return Result;
}

/** Event : affiche la liste et écoute les livraisons et déblocages. */
void USFShopOreScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UGameInstance* GI = GetGameInstance())
	{
		if (USFShopSubsystem* Shop = GI->GetSubsystem<USFShopSubsystem>())
		{
			Shop->OnOreDelivered.AddUniqueDynamic(this, &USFShopOreScreenWidget::HandleOreDelivered);
			Shop->OnSlotUnlocked.AddUniqueDynamic(this, &USFShopOreScreenWidget::HandleSlotUnlocked);
		}
	}
	Refresh();
}

/** Event : se désabonne des livraisons et déblocages. */
void USFShopOreScreenWidget::NativeDestruct()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (USFShopSubsystem* Shop = GI->GetSubsystem<USFShopSubsystem>())
		{
			Shop->OnOreDelivered.RemoveDynamic(this, &USFShopOreScreenWidget::HandleOreDelivered);
			Shop->OnSlotUnlocked.RemoveDynamic(this, &USFShopOreScreenWidget::HandleSlotUnlocked);
		}
	}
	Super::NativeDestruct();
}

/** Event : des minerais viennent d'être livrés. */
void USFShopOreScreenWidget::HandleOreDelivered(FName OreType, int32 TotalForType)
{
	Refresh();
}

/** Event : un article vient d'être débloqué. */
void USFShopOreScreenWidget::HandleSlotUnlocked(FName SlotId)
{
	Refresh();
}

/** Recalcule la liste et prévient le Blueprint. */
void USFShopOreScreenWidget::Refresh()
{
	OnEntriesRefreshed(GetObjectiveEntries());
}
