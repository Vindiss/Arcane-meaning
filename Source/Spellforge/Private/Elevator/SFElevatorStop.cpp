// SpellForge - ascenseur (sf-04) : point d'arrêt.

#include "Elevator/SFElevatorStop.h"
#include "Components/ArrowComponent.h"
#include "Core/SFProgressionSubsystem.h"

ASFElevatorStop::ASFElevatorStop()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Arrow = CreateDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	Arrow->SetupAttachment(RootComponent);
	Arrow->bIsEditorOnly = true;
}

bool ASFElevatorStop::IsUnlocked(const USFProgressionSubsystem* Progression) const
{
	if (bIsSurface || !UnlockTag.IsValid())
	{
		return true;
	}
	return Progression && Progression->GetUpgradeLevel(UnlockTag) >= 1;
}
