// SpellForge - tests d'automatisation des machines (sf-06).
// Lancer : Session Frontend > Automation > « Spellforge.Machines ».

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Machines/SFWindStone.h"

// ---------------------------------------------------------------------------------------------------------------------
// Le cône de la Pierre de vent : devant, dans l'angle et dans la portée.
// ---------------------------------------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFWindConeTest, "Spellforge.Machines.Wind.Cone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSFWindConeTest::RunTest(const FString& Parameters)
{
	const FVector Origin = FVector::ZeroVector;
	const FVector Forward = FVector::ForwardVector;
	TestTrue(TEXT("Devant"), ASFWindStone::IsInCone(Origin, Forward, FVector(300, 0, 0), 500.f, 25.f));
	TestTrue(TEXT("Dans l'angle"), ASFWindStone::IsInCone(Origin, Forward, FVector(300, 100, 0), 500.f, 25.f));
	TestFalse(TEXT("Hors angle"), ASFWindStone::IsInCone(Origin, Forward, FVector(300, 200, 0), 500.f, 25.f));
	TestFalse(TEXT("Hors portée"), ASFWindStone::IsInCone(Origin, Forward, FVector(600, 0, 0), 500.f, 25.f));
	TestFalse(TEXT("Derrière"), ASFWindStone::IsInCone(Origin, Forward, FVector(-100, 0, 0), 500.f, 25.f));
	return true;
}

#endif
