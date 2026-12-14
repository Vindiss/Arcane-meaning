// SpellForge - écran de choix de la sauvegarde.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/SFSaveSubsystem.h"
#include "SFSaveSlotsWidget.generated.h"

class UButton;
class UTextBlock;

/** Signale un choix fait sur une ligne, avec le numéro de l'emplacement. */
DECLARE_DELEGATE_OneParam(FSFOnSaveSlotEntrySignature, int32);

/** Diffusé quand l'écran de choix se ferme sans lancer de partie. Écouté par le menu principal. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSFOnSaveSlotsClosedSignature);

/** Une ligne de l'écran : un emplacement et son bouton « Effacer ». Construite en C++. */
UCLASS()
class SPELLFORGE_API USFSaveSlotEntry : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Construit la ligne.
	 * @return Résultat de l'initialisation du widget.
	 */
	virtual bool Initialize() override;

	/**
	 * Affiche le résumé d'un emplacement.
	 * @param Info  Résumé lu par USFSaveSubsystem::GetSlotInfo.
	 */
	void SetSlotInfo(const FSFSaveSlotInfo& Info);

	/** La ligne a été choisie. */
	FSFOnSaveSlotEntrySignature OnChosen;

	/** L'effacement a été confirmé. */
	FSFOnSaveSlotEntrySignature OnDeleteConfirmed;

protected:
	/** Branche les boutons. */
	virtual void NativeConstruct() override;

private:
	/** Crée le numéro, le bouton principal et le bouton « Effacer ». */
	void BuildLayout();

	/** Déclenché par le bouton principal : choisit l'emplacement. */
	UFUNCTION()
	void HandleMainClicked();

	/** Déclenché par « Effacer » : demande une confirmation, puis efface au second clic. */
	UFUNCTION()
	void HandleDeleteClicked();

	/** Déclenché quand la souris quitte « Effacer » : annule la demande de confirmation. */
	UFUNCTION()
	void HandleDeleteUnhovered();

	UPROPERTY(Transient)
	TObjectPtr<UButton> MainButton;

	UPROPERTY(Transient)
	TObjectPtr<UButton> DeleteButton;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MoneyText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TimeText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DeleteText;

	/** Emplacement affiché. */
	int32 SlotIndex = INDEX_NONE;

	/** Vrai entre le premier et le second clic sur « Effacer ». */
	bool bConfirmDelete = false;
};

/**
 * Écran de choix de la sauvegarde : une ligne par emplacement. Une ligne occupée reprend la partie, une ligne libre
 * en commence une nouvelle. La mise en page est construite en C++ ; aucun asset n'est nécessaire.
 */
UCLASS()
class SPELLFORGE_API USFSaveSlotsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Constructeur : choisit le niveau de jeu par défaut.
	 * @param ObjectInitializer  Initialiseur UObject.
	 */
	USFSaveSlotsWidget(const FObjectInitializer& ObjectInitializer);

	/**
	 * Construit le fond, le titre, les lignes et le bouton « Retour ».
	 * @return Résultat de l'initialisation du widget.
	 */
	virtual bool Initialize() override;

	/** Ferme l'écran sans lancer de partie et diffuse OnClosed. */
	UFUNCTION(BlueprintCallable, Category = "SpellForge|Save")
	void Close();

	/** Diffusé à la fermeture (voir FSFOnSaveSlotsClosedSignature). */
	UPROPERTY(BlueprintAssignable, Category = "SpellForge|Save")
	FSFOnSaveSlotsClosedSignature OnClosed;

	/** Niveau ouvert quand une partie est choisie. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SpellForge|Save")
	TSoftObjectPtr<UWorld> GameLevel;

protected:
	/** Branche les boutons et remplit les lignes. */
	virtual void NativeConstruct() override;

private:
	/** Crée la mise en page. */
	void BuildLayout();

	/** Relit tous les emplacements. */
	void Refresh();

	/** @return Sauvegarde de la GameInstance (nullptr hors jeu). */
	USFSaveSubsystem* GetSave() const;

	/**
	 * Déclenché par une ligne : ouvre l'emplacement et lance le niveau de jeu.
	 * @param SlotIndex  Emplacement choisi.
	 */
	void HandleSlotChosen(int32 SlotIndex);

	/**
	 * Déclenché par une ligne : efface la sauvegarde confirmée.
	 * @param SlotIndex  Emplacement à effacer.
	 */
	void HandleSlotDeleteConfirmed(int32 SlotIndex);

	/** Déclenché par le bouton « Retour ». */
	UFUNCTION()
	void HandleBackClicked();

	UPROPERTY(Transient)
	TArray<TObjectPtr<USFSaveSlotEntry>> Entries;

	UPROPERTY(Transient)
	TObjectPtr<UButton> BackButton;
};
