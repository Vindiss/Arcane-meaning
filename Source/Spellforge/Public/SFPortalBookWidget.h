// Carnet des portails : liste les marques des portails déjà appelés et les règle sur le cadran en un clic.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "SFPortalBookWidget.generated.h"

class ASFPortal;
class APlayerController;
class USFPortalBookWidget;

/** Bouton du carnet : porte le numéro à régler (0 = fermer). */
UCLASS()
class SPELLFORGE_API USFPortalBookButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(USFPortalBookWidget* InBook, int32 InCode);

private:
	UFUNCTION()
	void HandleClicked();

	UPROPERTY(Transient)
	TObjectPtr<USFPortalBookWidget> Book;

	int32 Code = 0;
};

/** Fenêtre construite en C++, ouverte par la touche E sur le cadre d'un portail. */
UCLASS()
class SPELLFORGE_API USFPortalBookWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Ouvre le carnet pour ce portail et donne la souris au joueur. */
	static void Open(APlayerController* Player, ASFPortal* Portal);

	/** Règle le cadran sur ce numéro (si non nul) puis ferme. */
	void Choose(int32 Code);

protected:
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	/** Construit la fenêtre. */
	void Build();

	void Close();

	UPROPERTY(Transient)
	TObjectPtr<ASFPortal> Portal;
};
