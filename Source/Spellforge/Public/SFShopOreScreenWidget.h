// Écran de la trémie (chaudron) : affiche l'objectif en cours (ses exigences et leur progression), rempli par le C++.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SFShopObjectiveTypes.h"
#include "SFShopOreScreenWidget.generated.h"

class ASFShopOreHopper;
class UCanvasPanel;
class UHorizontalBox;
class UImage;
class UScrollBox;
class UTextBlock;
class USFShopOreEntryWidget;

UCLASS(Abstract)
class SPELLFORGE_API USFShopOreScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Classe de la ligne à créer pour chaque exigence (WBP_ShopOreEntry, à choisir dans les Class Defaults). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	TSubclassOf<USFShopOreEntryWidget> EntryWidgetClass;

	/** Texte affiché à la place du nom d'article quand tous les objectifs sont terminés. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop")
	FText AllDoneText = NSLOCTEXT("SFShop", "AllDone", "Tout est débloqué");

	/** Nombre de cercles visibles en même temps ; au-delà, ils défilent en carrousel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel", meta = (ClampMin = "1"))
	int32 VisibleCount = 3;

	/** Largeur réservée à un cercle (pixels) ; le cadre CarouselTrack doit mesurer VisibleCount fois cette largeur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel", meta = (ClampMin = "1"))
	float SlotWidth = 380.f;

	/** Hauteur d'une carte (pixels). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel", meta = (ClampMin = "1"))
	float SlotHeight = 450.f;

	/** Pause entre deux glissements (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel", meta = (ClampMin = "0.1"))
	float PauseSeconds = 3.f;

	/** Durée d'un glissement d'un cran (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel", meta = (ClampMin = "0.05"))
	float SlideSeconds = 0.6f;

	/** Arrêt sur le cercle du minerai qui vient d'être livré (secondes). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel", meta = (ClampMin = "0"))
	float FocusSeconds = 4.f;

	/** Opacité d'un minerai complet pendant le carrousel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel", meta = (ClampMin = "0", ClampMax = "1"))
	float CompletedOpacity = 0.6f;

	/** Taille d'un minerai complet pendant le carrousel (1 = taille normale). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel", meta = (ClampMin = "0.1", ClampMax = "1"))
	float CompletedScale = 0.82f;

	/** Dessin d'un point de repère du carrousel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel")
	FSlateBrush DotBrush;

	/** Couleur du point du premier cercle visible et des suivants à l'écran. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel")
	FLinearColor ActiveDotColor = FLinearColor(0.82f, 0.62f, 0.18f, 1.f);

	/** Couleur des points des cercles hors écran. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Shop|Carousel")
	FLinearColor InactiveDotColor = FLinearColor(0.12f, 0.07f, 0.25f, 1.f);

	/** Constructeur : forme par défaut des points de repère. */
	USFShopOreScreenWidget(const FObjectInitializer& ObjectInitializer);

	/** Relie l'écran au chaudron qui l'affiche ; appelé par le chaudron (affiche aussitôt l'objectif en cours). */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void SetHopper(ASFShopOreHopper* InHopper);

	/** Avance (positif) ou recule (négatif) le carrousel d'un cercle ; utilisable par une interaction du joueur. */
	UFUNCTION(BlueprintCallable, Category = "Shop")
	void ScrollList(float Delta);

	/** Effet d'affichage : la liste vient de changer, le widget peut se redessiner (aucune logique ici). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Shop")
	void OnEntriesRefreshed(const TArray<FSFShopObjectiveEntry>& Entries);

protected:
	/** Cadre qui reçoit les cercles et coupe ceux qui sortent (CanvasPanel nommé CarouselTrack). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> CarouselTrack;

	/** Rangée des points de repère (HorizontalBox nommée DotsBox). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> DotsBox;

	/** Nom de l'article en cours de déblocage (TextBlock nommé CurrentItemText). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CurrentItemText;

	/** Event : se désabonne du chaudron. */
	virtual void NativeDestruct() override;

	/** Event : fait avancer le carrousel. */
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Event : l'objectif ou sa progression a changé. */
	UFUNCTION()
	void HandleObjectiveChanged();

	/** Recrée les cercles, place le carrousel et prévient le Blueprint. */
	void Refresh();

	/** Vrai s'il y a plus de minerais que de places visibles. */
	bool IsCarousel() const;

	/** Lance un glissement d'un cran (1 vers la gauche, -1 vers la droite). */
	void StartSlide(int32 Direction);

	/** Place chaque cercle selon la position du carrousel. */
	void LayoutCards();

	/** Colore les points de repère selon les cercles visibles. */
	void UpdateDots();

	/** Cartes affichées, dans le même ordre que les exigences. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<USFShopOreEntryWidget>> Cards;

	/** Points de repère affichés. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> Dots;

	/** Exigences affichées, pour repérer ce qui vient d'être livré. */
	TArray<FSFShopObjectiveEntry> ShownEntries;

	/** Position du carrousel, en crans (0 : la première exigence est à gauche). */
	float Scroll = 0.f;

	/** Position au début du glissement en cours. */
	float SlideStart = 0.f;

	/** Sens du glissement en cours. */
	int32 SlideDirection = 1;

	/** Temps écoulé du glissement ; négatif pendant une pause. */
	float SlideTime = -1.f;

	/** Temps restant avant le prochain glissement. */
	float PauseLeft = 0.f;

	/** Chaudron qui affiche cet écran. */
	TWeakObjectPtr<ASFShopOreHopper> Hopper;
};
