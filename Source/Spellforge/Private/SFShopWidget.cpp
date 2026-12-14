#include "SFShopWidget.h"
#include "Components/Button.h"
#include "Components/PanelWidget.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

/** Event : affiche la souris, crée les listes et branche les boutons. */
void USFShopWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->SetInputMode(FInputModeUIOnly());
		PlayerController->bShowMouseCursor = true;
	}
	ArtefactList = CreateWidget<UUserWidget>(GetOwningPlayer(), ArtefactListClass);
	UpgradeList = CreateWidget<UUserWidget>(GetOwningPlayer(), UpgradeListClass);

	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("Artefacte_B"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFShopWidget::OnArtefactClicked);
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("Amelioration_B"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFShopWidget::OnUpgradeClicked);
	}
	if (UButton* Button = Cast<UButton>(GetWidgetFromName(TEXT("QuitterShop_B"))))
	{
		Button->OnClicked.AddUniqueDynamic(this, &USFShopWidget::OnQuitClicked);
	}
}

/** Retire une liste de l'écran et vide ses lignes. */
void USFShopWidget::CloseList(UUserWidget* List, const TCHAR* BoxName) const
{
	if (!List)
	{
		return;
	}
	List->RemoveFromParent();
	if (UPanelWidget* Box = Cast<UPanelWidget>(List->GetWidgetFromName(BoxName)))
	{
		Box->ClearChildren();
	}
}

/** Event : onglet artéfacts. */
void USFShopWidget::OnArtefactClicked()
{
	CloseList(UpgradeList, TEXT("Listeamelioration"));
	if (ArtefactList)
	{
		ArtefactList->AddToViewport(0);
	}
}

/** Event : onglet améliorations. */
void USFShopWidget::OnUpgradeClicked()
{
	CloseList(ArtefactList, TEXT("Listearticle"));
	if (UpgradeList)
	{
		UpgradeList->AddToViewport(0);
	}
}

/** Event : quitte la boutique. */
void USFShopWidget::OnQuitClicked()
{
	APlayerController* PlayerController = GetOwningPlayer();
	RemoveFromParent();
	CloseList(UpgradeList, TEXT("Listeamelioration"));
	CloseList(ArtefactList, TEXT("Listearticle"));
	if (PlayerController)
	{
		PlayerController->bShowMouseCursor = false;
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
}
