// Outil équipable avec temps de recharge (ancienne logique de BP_ToolBase).
#pragma once

#include "CoreMinimal.h"
#include "SFItemBase.h"
#include "SFToolBase.generated.h"

UCLASS()
class SPELLFORGE_API ASFToolBase : public ASFItemBase
{
	GENERATED_BODY()

public:
	/** Puissance de l'outil (dégâts). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
	float Power = 0.f;

	/** Temps de recharge de l'action principale. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
	float Cooldown = 0.f;

	/** Temps de recharge de l'action secondaire. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tool")
	float Cooldown2 = 0.f;

	/** Vrai tant que l'action principale se recharge. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Tool")
	bool bOnCooldown = false;

	/** Vrai tant que l'action secondaire se recharge. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "Tool")
	bool bOnCooldown2 = false;

	/** Event : action principale, respecte le temps de recharge. */
	virtual void UseToolPrimary() override;

	/** Event : action secondaire, respecte le temps de recharge. */
	virtual void UseToolSecondary() override;

protected:
	/** Event : au début du jeu, l'outil devient équipable et prêt. */
	virtual void BeginPlay() override;

	/** Effet de l'action principale (à surcharger par chaque outil). */
	virtual void PrimaryUse();

	/** Effet de l'action secondaire (à surcharger par chaque outil). */
	virtual void SecondaryUse();

private:
	/** Event : fin de la recharge principale. */
	void CooldownWait();

	/** Event : fin de la recharge secondaire. */
	void CooldownWait2();
};
