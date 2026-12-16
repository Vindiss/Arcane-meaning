// Construction de base (ancienne logique de BP_BuildBase).
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SFItemBase.h"
#include "SFBuildBase.generated.h"

class UBoxComponent;
class USoundBase;

UCLASS()
class SPELLFORGE_API ASFBuildBase : public ASFItemBase
{
	GENERATED_BODY()

public:
	/** Vrai quand la construction est allumée. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	bool bIsActive = false;

	/** Étiquettes d'état (ex. Object.Freeze). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Build")
	FGameplayTagContainer ObjectState;

	/** Vrai quand la zone GroundCheck touche un static mesh qui n'est pas un objet. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Build")
	bool bIsTouchingGround = false;

	/** Son joué quand on fige ou défige. */
	UPROPERTY(EditAnywhere, Category = "Build")
	TObjectPtr<USoundBase> FreezeSound;

	/** Event : couleur du contour selon le contact avec le sol. */
	virtual void Tick(float DeltaSeconds) override;

	/** Event : fige ou défige la construction si elle touche le sol. */
	virtual void ToggleFreeze() override;

	/** Event : allume ou éteint la construction. */
	virtual void ToggleOnOff() override;

	/** Active ou coupe la physique selon l'état figé. */
	UFUNCTION(BlueprintCallable, Category = "Build")
	void UnFreeze();

protected:
	/** Event : retrouve la zone de détection du sol. */
	virtual void BeginPlay() override;

private:
	/** Vrai si la zone touche un static mesh qui n'appartient pas à un objet. */
	bool DetectGround() const;

	/** Zone de détection du sol, posée dans le Blueprint. */
	UPROPERTY(Transient)
	TObjectPtr<UBoxComponent> GroundCheck;
};
