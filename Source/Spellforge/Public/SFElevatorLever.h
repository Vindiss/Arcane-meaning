// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "SFBuildBase.h"
#include "SFElevatorLever.generated.h"

UCLASS()
class SPELLFORGE_API ASFElevatorLever : public ASFBuildBase
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaSeconds) override;
	virtual void ToggleOnOff() override;
};
