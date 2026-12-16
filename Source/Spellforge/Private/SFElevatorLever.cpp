// Fill out your copyright notice in the Description page of Project Settings.


#include "SFElevatorLever.h"
#include "Kismet/KismetSystemLibrary.h"

void ASFElevatorLever::Tick(float DeltaSeconds)
{
}

void ASFElevatorLever::ToggleOnOff()
{
	UKismetSystemLibrary::PrintString(this, TEXT("Call Elevator!"));
}
