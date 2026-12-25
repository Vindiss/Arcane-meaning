// Changement de niveau avec écran de chargement : préchargement en arrière-plan, puis ouverture.
#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/SubclassOf.h"
#include "UObject/UObjectGlobals.h"
#include "SFLoadingSubsystem.generated.h"

class SWidget;
class USFLoadingWidget;

UCLASS()
class SPELLFORGE_API USFLoadingSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Ouvre un niveau derrière l'écran de chargement (ouverture directe si aucune classe n'est donnée). */
	UFUNCTION(BlueprintCallable, Category = "Chargement", meta = (WorldContext = "Context"))
	static void OpenLevelWithScreen(const UObject* Context, FName Level, TSubclassOf<USFLoadingWidget> WidgetClass, const FText& Title);

	/** Vrai pendant un chargement. */
	UFUNCTION(BlueprintPure, Category = "Chargement")
	bool IsLoading() const { return Step != EStep::Idle; }

	/** Event : arrêt de la partie, l'écran est retiré. */
	virtual void Deinitialize() override;

private:
	/** Étapes d'un chargement. */
	enum class EStep : uint8 { Idle, FadeIn, Preload, Travel, Arrive, FadeOut };

	/** Affiche l'écran et démarre les étapes. */
	void Start(FName Level, TSubclassOf<USFLoadingWidget> WidgetClass, const FText& Title);

	/** Event : avance le chargement à chaque image. */
	bool Tick(float DeltaTime);

	/** Lance la lecture du niveau en arrière-plan. */
	void StartPreload();

	/** Event : le niveau a été lu. */
	void OnPackageLoaded(const FName& PackageName, UPackage* Package, EAsyncLoadingResult::Type Result);

	/** Event : le nouveau niveau est ouvert. */
	void OnMapLoaded(UWorld* World);

	/** Place l'écran au-dessus de tout (à refaire après un changement de niveau). */
	void Attach();

	/** Retire l'écran et revient au repos. */
	void Stop();

	/** Écran affiché. */
	UPROPERTY(Transient)
	TObjectPtr<USFLoadingWidget> Widget;

	/** Niveau préchargé, gardé en mémoire jusqu'à son ouverture. */
	UPROPERTY(Transient)
	TObjectPtr<UPackage> PreloadedPackage;

	/** Monde contenu dans le niveau préchargé. */
	UPROPERTY(Transient)
	TObjectPtr<UWorld> PreloadedWorld;

	/** Contenu Slate de l'écran. */
	TSharedPtr<SWidget> SlateWidget;

	/** Niveau demandé. */
	FName TargetLevel;

	/** Nom complet du niveau, pour suivre la lecture. */
	FName TargetPackage;

	/** Étape en cours. */
	EStep Step = EStep::Idle;

	/** Temps passé dans l'étape. */
	float StepTime = 0.f;

	/** Temps total d'affichage. */
	float TotalTime = 0.f;

	/** Remplissage affiché de l'anneau. */
	float Shown = 0.f;

	/** Images à attendre après l'ouverture. */
	int32 FramesLeft = 0;

	/** Vrai quand la lecture en arrière-plan est finie. */
	bool bPackageReady = false;

	/** Abonnement au tic. */
	FTSTicker::FDelegateHandle TickHandle;

	/** Abonnement à l'ouverture des niveaux. */
	FDelegateHandle MapHandle;
};
