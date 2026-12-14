#include "SFDepositDebris.h"
#include "SFComponentUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

/** Active le Tick. */
ASFDepositDebris::ASFDepositDebris()
{
	PrimaryActorTick.bCanEverTick = true;
}

/** Débris physique : mesh, impulsion et durée avant enfoncement. */
void ASFDepositDebris::Setup(UStaticMesh* NewMesh, const FVector& Impulse, float LifeSpanSeconds)
{
	LifeTime = LifeSpanSeconds;
	if (UStaticMeshComponent* Mesh = SFFindComponent<UStaticMeshComponent>(this, TEXT("Mesh")))
	{
		Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Mesh->SetStaticMesh(NewMesh);
		Mesh->AddImpulse(Impulse, NAME_None, true);
	}
	if (LifeSpanSeconds > 0.f)
	{
		SetLifeSpan(LifeSpanSeconds + 4.f);
	}
}

/** Fragment fixe au sol, sans physique. */
void ASFDepositDebris::SetupStatic(UStaticMesh* NewMesh, float Life)
{
	if (UStaticMeshComponent* Mesh = SFFindComponent<UStaticMeshComponent>(this, TEXT("Mesh")))
	{
		Mesh->SetStaticMesh(NewMesh);
		Mesh->SetSimulatePhysics(false);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	LifeTime = Life;
	SetLifeSpan(Life + 4.f);
	SetActorRotation(FRotator(FMath::FRandRange(-15.f, 15.f), FMath::FRandRange(0.f, 360.f),
		FMath::FRandRange(-15.f, 15.f)));
}

/** Event : le débris s'enfonce dans le sol en fin de vie. */
void ASFDepositDebris::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Age < LifeTime)
	{
		return;
	}
	if (!bSinking)
	{
		bSinking = true;
		if (UStaticMeshComponent* Mesh = SFFindComponent<UStaticMeshComponent>(this, TEXT("Mesh")))
		{
			Mesh->SetSimulatePhysics(false);
			Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
	AddActorWorldOffset(FVector(0.f, 0.f, DeltaSeconds * -25.f));
}
