#include "SFPickaxe.h"
#include "SFCaveProps.h"
#include "SFCharacter.h"
#include "SFVeinVolume.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "Sound/SoundBase.h"
#include "NiagaraSystem.h"

/** Event : prépare les rotations du coup. */
void ASFPickaxe::BeginPlay()
{
	Super::BeginPlay();
	RotationOffset = FRotator::ZeroRotator;
	LocationOffset = FVector::ZeroVector;
	StartRotation = RotationOffset;
	EndRotation = (FRotator(-60.f, 0.f, -10.f).Quaternion() * StartRotation.Quaternion()).Rotator();
}

/** Lance le coup de pioche. */
void ASFPickaxe::PrimaryUse()
{
	Super::PrimaryUse();
	Swing.PlayFromStart();
}

/** Event : fait avancer l'animation du coup de pioche. */
void ASFPickaxe::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Swing.Direction == 0)
	{
		return;
	}
	const float Previous = Swing.Time;
	Swing.Advance(DeltaSeconds, MineLength);
	UpdateSwing();
	if (Previous < ImpactTime && Swing.Time >= ImpactTime)
	{
		Impact();
	}
}

/** Déplace le mesh selon la courbe ; arrête l'animation si l'outil n'est plus en main. */
void ASFPickaxe::UpdateSwing()
{
	UStaticMeshComponent* Mesh = GetItemMeshComponent();
	if (!Mesh || !Mesh->GetAttachParent())
	{
		Swing.Stop();
		return;
	}
	const float Alpha = MineCurve.GetRichCurveConst()->Eval(Swing.Time);
	const FVector Location = FMath::Lerp(LocationOffset, LocationOffset + FVector(120.f, -80.f, -60.f), Alpha);
	const FRotator Delta = (EndRotation - StartRotation);
	Mesh->SetRelativeLocationAndRotation(Location, StartRotation + Delta * Alpha);
}

/** Event : impact du coup, inflige les dégâts et joue les effets. */
void ASFPickaxe::Impact()
{
	const UStaticMeshComponent* Mesh = GetItemMeshComponent();
	ASFCharacter* Player = Cast<ASFCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!Mesh || !Mesh->GetAttachParent() || !Player)
	{
		return;
	}
	const FHitResult Hit = Player->LookHit;
	AActor* Target = Hit.GetActor();
	if (!IsValid(Target))
	{
		return;
	}
	// Un champignon casse au premier coup, sans éclats de roche.
	if (SFIsMushroomProp(Target))
	{
		UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, Hit.ImpactPoint, 0.6f, 1.6f);
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, RockDust, Hit.ImpactPoint);
		Target->Destroy();
		return;
	}
	if (ASFVeinVolume* Vein = Cast<ASFVeinVolume>(Target))
	{
		// La roche creusable a besoin du point touché ; la puissance de l'outil fixe la taille du trou.
		Vein->MineAt(Hit, Power);
	}
	else
	{
		UGameplayStatics::ApplyDamage(Target, Power, nullptr, Player, nullptr);
	}
	if (!IsValid(Target))
	{
		return;
	}
	const FVector Point = Hit.ImpactPoint + Hit.ImpactNormal * 18.f;
	UGameplayStatics::PlaySoundAtLocation(this, ImpactSound, Hit.ImpactPoint);
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, RockChips, Point, FRotationMatrix::MakeFromZ(Hit.ImpactNormal).Rotator());
	UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, RockDust, Point);
}
