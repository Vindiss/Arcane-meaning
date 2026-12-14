// Construction de base (ancienne logique de BP_BuildBase).
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SFItemBase.h"
#include "Engine/HitResult.h"
#include "SFBuildBase.generated.h"

class AActor;
class UPrimitiveComponent;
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

	/** Vrai quand la construction touche un sol constructible. */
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
	/** Event : branche la détection de contact avec le sol. */
	virtual void BeginPlay() override;

private:
	/** Event : la zone « Box » entre en contact avec un sol. */
	UFUNCTION()
	void OnGroundBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Event : la zone « Box » quitte un sol. */
	UFUNCTION()
	void OnGroundEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);
};
