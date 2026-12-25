// Écran Options (GDD 18.3) : réglages et touches. La mise en page est dans WBP_Options.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Templates/SubclassOf.h"
#include "SFOptionsWidget.generated.h"

class APlayerController;
class USFKeyRowWidget;

class USFUIFeedback;
class USFUIFeedbackStyle;
class UTextBlock;

/** Un texte en cours de transformation en runes. */
struct FSFRuneText
{
	/** Bloc de texte animé. */
	TWeakObjectPtr<UTextBlock> Block;

	/** Texte d'origine (localisé), remis en place à la fin. */
	FText Text;

	/** Caractères de la phase en cours. */
	FString Shown;

	/** Texte affiché avant le changement de langue (longueur et espaces de départ). */
	FString Previous;
};

UCLASS()
class SPELLFORGE_API USFOptionsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Sons et animations du menu (DA_MenuFeedback). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Menu")
	TObjectPtr<USFUIFeedbackStyle> FeedbackStyle;

	/** Classe d'une ligne de touche (WBP_KeyRow). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Options")
	TSubclassOf<USFKeyRowWidget> KeyRowClass;

	/** Texte affiché pendant l'attente d'une nouvelle touche. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Options")
	FText PressKeyText = NSLOCTEXT("SFOptions", "PressKey", "Appuyez...");

	/** Vitesse de rotation du cercle « CercleImage » (degrés par seconde). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Options")
	float CircleDegreesPerSecond = 4.f;

	/** Durée de la transformation des textes en runes au changement de langue (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Options|Runes")
	float RuneTransitionDuration = 1.1f;

	/** Part de la recomposition pendant laquelle le nombre de lettres passe de l'ancien texte au nouveau (0 à 1). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Options|Runes", meta = (ClampMin = "0.1", ClampMax = "1.0"))
	float RuneLengthPortion = 0.8f;

	/** Délai entre deux tirages de runes (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Options|Runes")
	float RuneStepSeconds = 0.045f;

	/** Runes tirées au hasard ; la police des menus doit les contenir. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Options|Runes")
	FString RuneGlyphs = TEXT("\u16A0\u16A2\u16A6\u16A8\u16B1\u16B2\u16B7\u16B9\u16BA\u16BE\u16C1\u16C3\u16C7\u16C8\u16C9\u16CA\u16CF\u16D2\u16D6\u16D7\u16DA\u16DC\u16DE\u16DF");

	/** Ouvre l'écran Options ; le menu appelant est masqué tant qu'il est ouvert. */
	static USFOptionsWidget* Open(APlayerController* Owner, TSubclassOf<USFOptionsWidget> WidgetClass, UUserWidget* Caller = nullptr);

protected:
	/** Event : branche les contrôles et crée les lignes de touches. */
	virtual void NativeOnInitialized() override;

	/** Event : affiche les réglages actuels. */
	virtual void NativeConstruct() override;

	/** Event : enregistre et réaffiche le menu appelant. */
	virtual void NativeDestruct() override;

	/** Event : fait tourner le cercle. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Event : saisie d'une nouvelle touche au clavier, ou Échap pour revenir. */
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/** Event : saisie d'un bouton de souris. */
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	/** Crée une ligne par commande dans « KeyColumnLeft » et « KeyColumnRight ». */
	void BuildKeyRows();

	/** Recopie les réglages dans les contrôles. */
	void RefreshControls();

	/** Met à jour les textes de valeur. */
	void RefreshValueTexts();

	/** Met à jour le nom de chaque touche. */
	void RefreshKeyRows();

	/** Attend une nouvelle touche pour la commande. */
	void StartCapture(FName Command);

	/** Termine la saisie ; une touche valide est attribuée. */
	void FinishCapture(const FKey& Key);

	/** Rebond sur le texte nommé et son de cran ou de clic. */
	void PopValue(FName Name, bool bSlider);

	/** Relève les textes affichés et lance leur transformation en runes. */
	void StartLanguageTransition();

	/** Fait avancer la transformation ; la langue change quand tout est en runes. */
	void TickLanguageTransition(float DeltaTime);

	/** Change la langue pendant que les runes masquent le rechargement. */
	void SwitchLanguage();

	/** Remet les vrais textes et termine la transformation. */
	void FinishLanguageTransition();

	/** Affiche les textes de la nouvelle langue et les retient pour la recomposition. */
	void CompleteLanguageSwitch();

	/** Tire une rune au hasard. */
	TCHAR RandomRune() const;

	/** Affiche les runes : progression 0..1, vers les runes ou vers le texte. */
	void DrawRunes(float Progress, bool bToRunes);

	/** Écrit un texte dans le TextBlock nommé. */
	void SetText(FName Name, const FText& Value);

	/** Affiche l'onglet 0 (réglages) ou 1 (touches). */
	void ShowPage(int32 Index);

	/** Event : sensibilité modifiée. */
	UFUNCTION()
	void OnSensitivityChanged(float Value);

	/** Event : champ de vision modifié. */
	UFUNCTION()
	void OnFovChanged(float Value);

	/** Event : volume de la musique modifié. */
	UFUNCTION()
	void OnMusicChanged(float Value);

	/** Event : volume des effets modifié. */
	UFUNCTION()
	void OnSfxChanged(float Value);

	/** Event : langue précédente ou suivante (deux langues : même action). */
	UFUNCTION()
	void OnLanguageClicked();

	/** Event : qualité précédente. */
	UFUNCTION()
	void OnQualityPrevious();

	/** Event : qualité suivante. */
	UFUNCTION()
	void OnQualityNext();

	/** Event : réduction des effets basculée. */
	UFUNCTION()
	void OnReduceClicked();

	/** Event : onglet Réglages. */
	UFUNCTION()
	void OnSettingsTab();

	/** Event : onglet Touches. */
	UFUNCTION()
	void OnKeysTab();

	/** Event : valeurs par défaut de l'onglet affiché. */
	UFUNCTION()
	void OnResetClicked();

	/** Event : bouton « Retour ». */
	UFUNCTION()
	void OnBackClicked();

	/** Lignes de touches créées. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USFKeyRowWidget>> KeyRows;

	/** Menu masqué pendant que les options sont ouvertes. */
	TWeakObjectPtr<UUserWidget> HiddenCaller;

	/** Commande en attente d'une touche (None sinon). */
	FName PendingCommand;

	/** Onglet affiché. */
	int32 PageIndex = 0;

	/** Vrai pendant la recopie, pour ignorer les événements des curseurs. */
	bool bRefreshing = false;

private:
	/** Textes en cours de transformation. */
	TArray<FSFRuneText> RuneTexts;

	/** Temps écoulé de la transformation (négatif : aucune en cours). */
	float RuneElapsed = -1.f;

	/** Temps depuis le dernier tirage de runes. */
	float RuneSinceStep = 0.f;

	/** Vrai quand un écran entièrement en runes a été affiché. */
	bool bRunesShown = false;

	/** Vrai quand la langue a déjà changé. */
	bool bLanguageSwitched = false;

	/** Vrai pendant la lecture de la traduction en arrière-plan. */
	bool bLanguageLoading = false;

	/** Numéro du changement en cours, pour ignorer une réponse périmée. */
	int32 LanguageTicket = 0;

	/** Gestionnaire des retours audio et visuels. */
	UPROPERTY(Transient)
	TObjectPtr<USFUIFeedback> Feedback;
};
