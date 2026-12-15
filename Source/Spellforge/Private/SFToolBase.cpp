#include "SFToolBase.h"
#include "TimerManager.h"
#include "Kismet/KismetSystemLibrary.h"

/** Event : au début du jeu, l'outil devient équipable et prêt. */
void ASFToolBase::BeginPlay()
{
	Super::BeginPlay();
	bEquippable = true;
	bOnCooldown = false;
	bOnCooldown2 = false;
}

/** Event : action principale, respecte le temps de recharge. */
void ASFToolBase::UseToolPrimary()
{
	if (!bOnCooldown)
	{
		PrimaryUse();
		bOnCooldown = true;
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, this, &ASFToolBase::CooldownWait, Cooldown, false);
	}
}

/** Event : action secondaire, respecte le temps de recharge. */
void ASFToolBase::UseToolSecondary()
{
	if (!bOnCooldown2)
	{
		SecondaryUse();
		bOnCooldown2 = true;
		FTimerHandle Handle;
		GetWorldTimerManager().SetTimer(Handle, this, &ASFToolBase::CooldownWait2, Cooldown2, false);
	}
}

/** Effet de l'action principale (à surcharger par chaque outil). */
void ASFToolBase::PrimaryUse()
{
	UKismetSystemLibrary::PrintString(this, TEXT("I'm a tool"));
}

/** Effet de l'action secondaire (à surcharger par chaque outil). */
void ASFToolBase::SecondaryUse()
{
	UKismetSystemLibrary::PrintString(this, TEXT("I'm a tool"));
}

/** Event : fin de la recharge principale. */
void ASFToolBase::CooldownWait()
{
	bOnCooldown = false;
}

/** Event : fin de la recharge secondaire. */
void ASFToolBase::CooldownWait2()
{
	bOnCooldown2 = false;
}
