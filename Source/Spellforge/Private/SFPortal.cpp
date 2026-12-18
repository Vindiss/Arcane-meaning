#include "SFPortal.h"
#include "Kismet/GameplayStatics.h"
#include "SFComponentUtils.h"
#include "Components/LightComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

/** Le portail se met à jour après la caméra pour que l'image vue à travers colle à l'écran. */
ASFPortal::ASFPortal()
{
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
}

/** Event : attribue le numéro, initialise les effets et branche la zone d'ondes. */
void ASFPortal::BeginPlay()
{
	Super::BeginPlay();
	AssignPortalID();
	AssignPortalColor();
	ApplyPortalColor();
	if (UShapeComponent* Trigger = SFFindComponent<UShapeComponent>(this, TEXT("RippleTrigger")))
	{
		Trigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &ASFPortal::OnRippleBeginOverlap);
		Trigger->OnComponentEndOverlap.AddUniqueDynamic(this, &ASFPortal::OnRippleEndOverlap);
	}
	UpdatePortalEffects();
	UpdateIDMarks();
	UpdateDial();
}

/** Event : un portail retiré du monde raccroche. */
void ASFPortal::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HangUp();
	Super::EndPlay(EndPlayReason);
}

/** Event : met à jour les effets quand l'état change. */
void ASFPortal::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// Un des deux éteint ou rangé dans le sac : la connexion tombe.
	if (LinkedPortal && (!bIsActive || !LinkedPortal->bIsActive || IsHidden() || LinkedPortal->IsHidden()))
	{
		HangUp();
	}
	const USceneComponent* Light = SFFindComponent<USceneComponent>(this, TEXT("PortalLight"));
	UpdateSurfaceOpacity();
	UpdateIDMarks();
	UpdateDial();
	if (Light && bIsActive != Light->IsVisible())
	{
		UpdatePortalEffects();
	}
}

/** Garde les marques si elles sont valides et libres, sinon en tire d'autres parmi les 256. */
void ASFPortal::AssignPortalID()
{
	TSet<int32> Taken;
	for (TActorIterator<ASFPortal> It(GetWorld()); It; ++It)
	{
		if (*It != this)
		{
			Taken.Add(It->PortalID);
		}
	}
	// Toutes les suites de 4 marques (chiffres 1 à 4) encore libres.
	TArray<int32> Free;
	for (int32 Index = 0; Index < 256; ++Index)
	{
		const int32 Code = (1 + Index / 64) * 1000 + (1 + Index / 16 % 4) * 100 + (1 + Index / 4 % 4) * 10 + 1 + Index % 4;
		if (!Taken.Contains(Code))
		{
			Free.Add(Code);
		}
	}
	if (!Free.Contains(PortalID) && Free.Num() > 0)
	{
		PortalID = Free[FMath::RandRange(0, Free.Num() - 1)];
	}
}

/** Compose un numéro : relie les deux portails si l'autre est allumé et libre. */
ESFDialResult ASFPortal::Dial(int32 Number)
{
	if (!bIsActive)
	{
		return ESFDialResult::CallerOff;
	}
	if (Number == PortalID)
	{
		return ESFDialResult::OwnNumber;
	}
	if (LinkedPortal)
	{
		return ESFDialResult::Busy;
	}
	ASFPortal* Target = nullptr;
	for (TActorIterator<ASFPortal> It(GetWorld()); It; ++It)
	{
		if (*It != this && It->PortalID == Number && !It->IsHidden())
		{
			Target = *It;
			break;
		}
	}
	if (!Target)
	{
		return ESFDialResult::UnknownNumber;
	}
	if (!Target->bIsActive)
	{
		return ESFDialResult::TargetOff;
	}
	if (Target->LinkedPortal)
	{
		return ESFDialResult::Busy;
	}
	PortalRole = ESFPortalRole::Input;
	LinkedPortal = Target;
	Target->PortalRole = ESFPortalRole::Output;
	Target->LinkedPortal = this;
	Target->bHasBeenDialed = true;
	UpdatePortalEffects();
	Target->UpdatePortalEffects();
	for (const ASFPortal* Portal : { this, Target })
	{
		UGameplayStatics::PlaySoundAtLocation(this, ConnectSound, Portal->GetActorLocation() + FVector(0.f, 0.f, 125.f),
			FRotator::ZeroRotator, 0.8f, 1.f, 0.f, SoundAttenuation);
	}
	GetWorldTimerManager().SetTimer(ConnectionTimer, this, &ASFPortal::HangUp, ConnectionDuration, false);
	return ESFDialResult::Connected;
}

/** Coupe la connexion en cours (des deux côtés). */
void ASFPortal::HangUp()
{
	ASFPortal* Other = LinkedPortal;
	if (!Other)
	{
		return;
	}
	for (ASFPortal* Portal : { this, Other })
	{
		Portal->GetWorldTimerManager().ClearTimer(Portal->ConnectionTimer);
		Portal->LinkedPortal = nullptr;
		Portal->PortalRole = ESFPortalRole::Input;
		Portal->UpdatePortalEffects();
	}
}

/** Event : pendant une connexion, la touche d'activation raccroche au lieu d'éteindre. */
void ASFPortal::ToggleOnOff()
{
	if (LinkedPortal)
	{
		HangUp();
		return;
	}
	Super::ToggleOnOff();
	if (bIsActive)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PowerOnSound, GetActorLocation(), FRotator::ZeroRotator, 0.8f, 1.f,
			0.f, SoundAttenuation);
	}
}

/** Portail où l'on ressort, ou nullptr hors connexion. */
ASFPortal* ASFPortal::GetDestination() const
{
	return LinkedPortal.Get();
}

/** Vrai si ce portail est allumé et relié à un portail allumé. */
bool ASFPortal::IsPortalOpen() const
{
	const ASFPortal* Destination = GetDestination();
	return bIsActive && Destination && Destination->bIsActive;
}

/** Affiche les marques dans les 4 rainures du pied. */
void ASFPortal::UpdateIDMarks()
{
	const float Glow = !bIsActive ? 0.35f : (LinkedPortal ? 9.f : 2.5f);
	if (AppliedID == PortalID && AppliedMarkGlow == Glow)
	{
		return;
	}
	int32 Divisor = 1000;
	for (int32 Index = 0; Index < 4; ++Index, Divisor /= 10)
	{
		const FString Name = FString::Printf(TEXT("IDMark%d"), Index);
		UStaticMeshComponent* Mark = SFFindComponent<UStaticMeshComponent>(this, *Name);
		if (UMaterialInstanceDynamic* Material = Mark ? Mark->CreateDynamicMaterialInstance(0) : nullptr)
		{
			Material->SetScalarParameterValue(TEXT("Digit"), (PortalID / Divisor) % 10);
			Material->SetScalarParameterValue(TEXT("Glow"), Glow);
		}
	}
	AppliedID = PortalID;
	AppliedMarkGlow = Glow;
}

/** Portails appelés au moins une fois, sauf celui-ci. */
TArray<ASFPortal*> ASFPortal::GetKnownPortals() const
{
	TArray<ASFPortal*> Portals;
	for (TActorIterator<ASFPortal> It(GetWorld()); It; ++It)
	{
		if (*It != this && It->bHasBeenDialed)
		{
			Portals.Add(*It);
		}
	}
	Portals.Sort([](const ASFPortal& A, const ASFPortal& B) { return A.PortalID < B.PortalID; });
	return Portals;
}

/** Parmi quelques teintes au hasard, garde la plus éloignée de celles déjà prises. */
void ASFPortal::AssignPortalColor()
{
	float BestHue = 0.f;
	float BestGap = -1.f;
	for (int32 Try = 0; Try < 24; ++Try)
	{
		const float Hue = FMath::FRandRange(0.f, 360.f);
		float Gap = 360.f;
		for (TActorIterator<ASFPortal> It(GetWorld()); It; ++It)
		{
			if (*It != this && It->PortalColor.A > 0.f)
			{
				Gap = FMath::Min(Gap, FMath::Abs(FMath::FindDeltaAngleDegrees(It->PortalColor.LinearRGBToHSV().R, Hue)));
			}
		}
		if (Gap > BestGap)
		{
			BestGap = Gap;
			BestHue = Hue;
		}
	}
	PortalColor = FLinearColor(BestHue, 0.93f, 1.f).HSVToLinearRGB();
}

/** Les matériaux dynamiques créés ici sont ceux que les autres effets réutilisent. */
void ASFPortal::ApplyPortalColor()
{
	const auto Tint = [](UPrimitiveComponent* Component, int32 Slot, const TCHAR* Parameter, const FLinearColor& Color)
	{
		if (UMaterialInstanceDynamic* Material = Component ? Component->CreateDynamicMaterialInstance(Slot) : nullptr)
		{
			Material->SetVectorParameterValue(Parameter, Color);
		}
	};
	UPrimitiveComponent* Surface = SFFindComponent<UPrimitiveComponent>(this, TEXT("PortalSurface"));
	Tint(Surface, 0, TEXT("EdgeColor"), PortalColor);
	Tint(Surface, 0, TEXT("DeepColor"), PortalColor * 0.12f);
	Tint(Surface, 0, TEXT("HotColor"), FMath::Lerp(PortalColor, FLinearColor::White, 0.45f));
	if (ULightComponent* Light = SFFindComponent<ULightComponent>(this, TEXT("PortalLight")))
	{
		Light->SetLightColor(PortalColor);
	}
	if (UStaticMeshComponent* Stand = SFFindComponent<UStaticMeshComponent>(this, TEXT("StaticMesh")))
	{
		Tint(Stand, Stand->GetMaterialIndex(TEXT("MI_Portal_Crystal")), TEXT("Color"), PortalColor);
	}
	for (int32 Index = 0; Index < 4; ++Index)
	{
		for (const TCHAR* Prefix : { TEXT("IDMark"), TEXT("DialMark") })
		{
			const FString Name = FString::Printf(TEXT("%s%d"), Prefix, Index);
			Tint(SFFindComponent<UStaticMeshComponent>(this, *Name), 0, TEXT("Color"), PortalColor);
		}
	}
}

/** Tourne les 4 pierres vers ce numéro. */
void ASFPortal::SetDialCode(int32 Code)
{
	DialCode = Code;
	UGameplayStatics::PlaySoundAtLocation(this, DialSound, GetActorLocation() + FVector(0.f, 0.f, 100.f),
		FRotator::ZeroRotator, 0.8f, 1.f, 0.f, SoundAttenuation);
	DialFailTime = -10.f;
	for (int32 Index = 0; Index < 4; ++Index)
	{
		DialPressTime[Index] = GetWorld()->GetTimeSeconds();
	}
	UpdateDial();
}

/** Retrouve la partie du cadran d'après le nom du composant. */
int32 ASFPortal::GetDialPart(const UPrimitiveComponent* Part)
{
	if (!Part)
	{
		return -1;
	}
	const FString Name = Part->GetName();
	if (Name.StartsWith(TEXT("CallGem")))
	{
		return 4;
	}
	for (int32 Index = 0; Index < 4; ++Index)
	{
		if (Name.StartsWith(FString::Printf(TEXT("DialStone%d"), Index)))
		{
			return Index;
		}
	}
	return -1;
}

/** Tourne une pierre, ou appelle / raccroche avec le cristal. */
bool ASFPortal::UseDialPart(const UPrimitiveComponent* Part)
{
	const int32 Index = GetDialPart(Part);
	if (Index < 0 || Part->GetOwner() != this)
	{
		return false;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	DialPressTime[Index] = Now;
	if (Index < 4)
	{
		const int32 Divisor = FMath::RoundToInt(FMath::Pow(10.f, 3.f - Index));
		const int32 Digit = (DialCode / Divisor) % 10;
		DialCode += (Digit % 4 + 1 - Digit) * Divisor;
		UGameplayStatics::PlaySoundAtLocation(this, DialSound, Part->GetComponentLocation(), FRotator::ZeroRotator, 0.8f,
			1.f, 0.f, SoundAttenuation);
		DialFailTime = -10.f;
	}
	else if (LinkedPortal)
	{
		HangUp();
	}
	else if (Dial(DialCode) != ESFDialResult::Connected)
	{
		DialFailTime = Now;
	}
	UpdateDial();
	return true;
}

/** Pierres : enfoncement et huitième de tour à l'appui. Cristal : bleu prêt, vert relié, rouge raté. */
void ASFPortal::UpdateDial()
{
	const float Now = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const FString Name = Index < 4 ? FString::Printf(TEXT("DialStone%d"), Index) : FString(TEXT("CallGem"));
		UStaticMeshComponent* Part = SFFindComponent<UStaticMeshComponent>(this, *Name);
		if (!Part)
		{
			continue;
		}
		// Position de repos : celle réglée dans le Blueprint.
		const UStaticMeshComponent* Rest = Cast<UStaticMeshComponent>(Part->GetArchetype());
		const float Alpha = FMath::Clamp((Now - DialPressTime[Index]) / 0.25f, 0.f, 1.f);
		if (Rest)
		{
			Part->SetRelativeLocation(Rest->GetRelativeLocation() - FVector(0.f, 1.8f * FMath::Sin(UE_PI * Alpha), 0.f));
		}
		if (Index == 4)
		{
			const bool bFailed = Now - DialFailTime < 1.2f;
			if (UMaterialInstanceDynamic* Material = Part->CreateDynamicMaterialInstance(0))
			{
				Material->SetVectorParameterValue(TEXT("Color"), bFailed ? FLinearColor(1.f, 0.04f, 0.02f)
					: (LinkedPortal ? FLinearColor(0.1f, 1.f, 0.25f) : FLinearColor(0.1f, 0.6f, 1.f)));
				Material->SetScalarParameterValue(TEXT("Glow"), bFailed ? 8.f : (LinkedPortal ? 6.f : (bIsActive ? 1.5f : 0.15f)));
			}
			continue;
		}
		Part->SetRelativeRotation(FRotator(Alpha < 1.f ? 45.f * Alpha : 0.f, 0.f, 0.f));
		const int32 Divisor = FMath::RoundToInt(FMath::Pow(10.f, 3.f - Index));
		UStaticMeshComponent* Mark = SFFindComponent<UStaticMeshComponent>(this, *FString::Printf(TEXT("DialMark%d"), Index));
		if (UMaterialInstanceDynamic* Material = Mark ? Mark->CreateDynamicMaterialInstance(0) : nullptr)
		{
			Material->SetScalarParameterValue(TEXT("Digit"), (DialCode / Divisor) % 10);
			Material->SetScalarParameterValue(TEXT("Glow"), bIsActive ? 2.5f : 0.6f);
		}
		if (Mark)
		{
			const UStaticMeshComponent* MarkRest = Cast<UStaticMeshComponent>(Mark->GetArchetype());
			if (MarkRest)
			{
				Mark->SetRelativeLocation(MarkRest->GetRelativeLocation() - FVector(0.f, 1.8f * FMath::Sin(UE_PI * Alpha), 0.f));
			}
		}
	}
}

/** Normale de la face avant du portail (le côté d'où l'on entre). */
FVector ASFPortal::GetPortalNormal() const
{
	return GetActorRightVector();
}

/** Rotation qui envoie une orientation de ce portail vers la sortie (demi-tour autour de Z). */
FQuat ASFPortal::GetRotationToDestination() const
{
	const ASFPortal* Destination = GetDestination();
	if (!Destination)
	{
		return FQuat::Identity;
	}
	const FQuat Flip(FVector::UpVector, UE_PI);
	return Destination->GetActorQuat() * Flip * GetActorQuat().Inverse();
}

/** Transforme une position et une rotation du monde en son équivalent de l'autre côté. */
FTransform ASFPortal::ConvertTransformToDestination(const FTransform& WorldTransform) const
{
	const ASFPortal* Destination = GetDestination();
	if (!Destination)
	{
		return WorldTransform;
	}
	const FTransform Source(GetActorQuat(), GetActorLocation());
	const FTransform Target(Destination->GetActorQuat(), Destination->GetActorLocation());
	const FTransform Flip(FQuat(FVector::UpVector, UE_PI));
	return WorldTransform.GetRelativeTransform(Source) * Flip * Target;
}

/** Ajoute une onde sur la surface à cet endroit du monde. */
void ASFPortal::AddRippleAtLocation(const FVector& WorldLocation)
{
	UPrimitiveComponent* Surface = SFFindComponent<UPrimitiveComponent>(this, TEXT("PortalSurface"));
	if (!bIsActive || !Surface)
	{
		return;
	}
	UMaterialInstanceDynamic* Material = Surface->CreateDynamicMaterialInstance(0);
	if (!Material)
	{
		return;
	}
	const FVector Local = Surface->GetComponentTransform().InverseTransformPosition(WorldLocation);
	const FName Parameter(*FString::Printf(TEXT("Ripple%d"), RippleIndex));
	Material->SetVectorParameterValue(Parameter, FLinearColor(
		FMath::Clamp(Local.X / 50.f, -0.75f, 0.75f),
		FMath::Clamp(Local.Y / 50.f, -0.82f, 0.82f),
		GetWorld()->GetTimeSeconds(), 1.f));
	RippleIndex = (RippleIndex + 1) % 4;
}

/** Affiche ou cache la surface et la lumière du portail. */
void ASFPortal::UpdatePortalEffects()
{
	if (USceneComponent* Surface = SFFindComponent<USceneComponent>(this, TEXT("PortalSurface")))
	{
		Surface->SetVisibility(bIsActive);
	}
	if (USceneComponent* Light = SFFindComponent<USceneComponent>(this, TEXT("PortalLight")))
	{
		Light->SetVisibility(bIsActive);
	}
}

/** Ajoute une onde à l'endroit du composant qui traverse. */
void ASFPortal::AddRipple(const USceneComponent* Comp)
{
	if (Comp)
	{
		AddRippleAtLocation(Comp->GetComponentLocation());
	}
}

/** Event : quelque chose entre dans le portail. */
void ASFPortal::OnRippleBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	AddRipple(OtherComp);
}

/** Event : quelque chose sort du portail. */
void ASFPortal::OnRippleEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	AddRipple(OtherComp);
}

/** Règle l'opacité du tourbillon : transparent quand le portail laisse voir l'autre côté. */
void ASFPortal::UpdateSurfaceOpacity()
{
	const float Wanted = IsPortalOpen() ? SeeThroughOpacity : 0.95f;
	if (FMath::IsNearlyEqual(Wanted, AppliedOpacity))
	{
		return;
	}
	UPrimitiveComponent* Surface = SFFindComponent<UPrimitiveComponent>(this, TEXT("PortalSurface"));
	if (UMaterialInstanceDynamic* Material = Surface ? Surface->CreateDynamicMaterialInstance(0) : nullptr)
	{
		Material->SetScalarParameterValue(TEXT("InsideOpacity"), Wanted);
		AppliedOpacity = Wanted;
	}
}
