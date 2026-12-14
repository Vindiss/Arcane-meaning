// SpellForge - tests d'automatisation de la construction (sf-06).
// Lancer : Session Frontend > Automation > « Spellforge.Building ».

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Building/SFBuildComponent.h"
#include "Building/SFBuildMath.h"
#include "Building/SFPlate.h"
#include "Components/StaticMeshComponent.h"
#include "Core/SFGrabbable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

namespace SFBuildingTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

// ---------------------------------------------------------------------------------------------------------------------
// Calculs de grille, de pas de rotation et d'encombrement.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFBuildMathTest, "Spellforge.Building.Math", SFBuildingTests::Flags)

bool FSFBuildMathTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Pas de 5"), SFBuildMath::SnapAngle(12.f, 5.f), 10.f);
	TestEqual(TEXT("Pas de 30"), SFBuildMath::SnapAngle(46.f, 30.f), 60.f);
	TestEqual(TEXT("Retour sous 180"), SFBuildMath::SnapAngle(210.f, 30.f), -150.f);

	TestEqual(TEXT("Une case : centre de la case"), SFBuildMath::SnapToCells(130.f, 50.f, 100.f), 150.f);
	TestEqual(TEXT("Petit objet : centre de la case"), SFBuildMath::SnapToCells(-10.f, 25.f, 100.f), -50.f);
	TestEqual(TEXT("Deux cases : sur une ligne"), SFBuildMath::SnapToCells(130.f, 100.f, 100.f), 100.f);
	TestEqual(TEXT("Trois cases : centre de la case"), SFBuildMath::SnapToCells(130.f, 150.f, 100.f), 150.f);

	const FVector Extent(50.f, 50.f, 5.f);
	TestEqual(TEXT("À plat"), SFBuildMath::SupportExtent(Extent, FQuat::Identity, FVector::UpVector), 5.f, 0.01f);
	TestEqual(TEXT("Debout"), SFBuildMath::SupportExtent(Extent, FRotator(90.f, 0.f, 0.f).Quaternion(), FVector::UpVector), 50.f, 0.01f);

	// Pivot à la base d'un objet de 1 m : au sol il touche le point, contre un mur il est décalé d'une demi-largeur.
	const FVector BaseCenter(0.f, 0.f, 50.f);
	const FVector HalfCube(50.f);
	TestEqual(TEXT("Pivot décentré, au sol"),
		SFBuildMath::PivotAgainstSurface(FVector::ZeroVector, FVector::UpVector, FQuat::Identity, BaseCenter, HalfCube),
		FVector::ZeroVector, 0.01f);
	TestEqual(TEXT("Pivot décentré, contre un mur"),
		SFBuildMath::PivotAgainstSurface(FVector::ZeroVector, -FVector::ForwardVector, FQuat::Identity, BaseCenter, HalfCube),
		FVector(-50.f, 0.f, -50.f), 0.01f);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// La grille reste verrouillée sans amélioration ; une plaque se fige, se saisit et se libère.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFBuildableTest, "Spellforge.Building.Buildable", SFBuildingTests::Flags)

bool FSFBuildableTest::RunTest(const FString& Parameters)
{
	USFBuildComponent* Component = NewObject<USFBuildComponent>();
	Component->CycleBuildMode();
	TestTrue(TEXT("Grille verrouillée : mode libre"), Component->GetBuildMode() == ESFBuildMode::Free);

	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
	World->InitializeActorsForPlay(FURL());
	World->BeginPlay();

	ASFPlate* Plate = World->SpawnActor<ASFPlate>();
	FVector Center, Extent;
	Plate->GetPlacementBox(Center, Extent);
	TestEqual(TEXT("Demi-côté"), Extent.X, 50.0, 0.5);
	TestEqual(TEXT("Demi-épaisseur"), Extent.Z, 5.0, 0.5);

	Plate->Stabilize();
	TestTrue(TEXT("Figée"), Plate->IsStabilized());
	TestTrue(TEXT("Saisissable figée"), ISFGrabbable::Execute_CanBeGrabbed(Plate));

	ISFGrabbable::Execute_OnGrabbed(Plate, nullptr);
	TestFalse(TEXT("Libérée à la prise"), Plate->IsStabilized());
	TestTrue(TEXT("Physique rétablie"), Plate->GetMesh()->IsSimulatingPhysics());
	TestFalse(TEXT("Déjà tenue"), ISFGrabbable::Execute_CanBeGrabbed(Plate));

	ISFGrabbable::Execute_OnGrabReleased(Plate, FVector::ZeroVector);
	TestFalse(TEXT("Lâchée"), Plate->IsHeld());

	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
	return true;
}

#endif
