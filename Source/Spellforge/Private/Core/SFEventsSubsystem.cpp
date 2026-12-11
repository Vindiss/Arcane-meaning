// SpellForge - contrat partagé (sf-01-core) : bus d'événements de jeu.

#include "Core/SFEventsSubsystem.h"

void USFEventsSubsystem::BroadcastOreMined(const FSFOreInstance& Ore, AActor* Deposit)
{
	OnOreMined.Broadcast(Ore, Deposit);
}

void USFEventsSubsystem::BroadcastOreSold(const FSFOreInstance& Ore, int64 Value)
{
	OnOreSold.Broadcast(Ore, Value);
}

void USFEventsSubsystem::BroadcastElevatorStateChanged(ESFElevatorState NewState)
{
	LastElevatorState = NewState;
	OnElevatorStateChanged.Broadcast(NewState);
}
