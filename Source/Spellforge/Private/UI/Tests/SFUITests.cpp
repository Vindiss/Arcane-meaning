// SpellForge - tests d'automatisation de l'interface et du feedback (sf-08).

#include "Misc/AutomationTest.h"
#include "UI/SFFeedbackSettings.h"
#include "UI/SFFeedbackSubsystem.h"
#include "UI/SFGameUserSettings.h"
#include "UI/SFOptionsSettings.h"
#include "UI/SFUIText.h"

#if WITH_DEV_AUTOMATION_TESTS

/** Valeurs par défaut et bornes des réglages (FOV 90). */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFUISettingsTest, "Spellforge.UI.Settings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/**
 * Exécute le test.
 * @param Parameters  Inutilisé.
 * @return true si toutes les vérifications passent.
 */
bool FSFUISettingsTest::RunTest(const FString& Parameters)
{
	USFGameUserSettings* Settings = NewObject<USFGameUserSettings>();
	const USFOptionsSettings* Options = GetDefault<USFOptionsSettings>();
	Settings->SetToDefaults();
	TestEqual(TEXT("FOV par défaut"), Settings->GetFieldOfView(), Options->DefaultFieldOfView);
	TestEqual(TEXT("Langue par défaut"), Settings->GetLanguage(), Options->DefaultLanguage);
	TestFalse(TEXT("Effets non réduits"), Settings->AreEffectsReduced());

	Settings->SetFieldOfView(500.f);
	TestEqual(TEXT("FOV borné"), Settings->GetFieldOfView(), Options->MaxFieldOfView);
	Settings->SetMouseSensitivity(0.f);
	TestEqual(TEXT("Sensibilité bornée"), Settings->GetMouseSensitivity(), Options->MinMouseSensitivity);
	Settings->SetSfxVolume(2.f);
	TestEqual(TEXT("Volume borné"), Settings->GetSfxVolume(), 1.f);
	Settings->SetLanguage(TEXT("xx"));
	TestEqual(TEXT("Langue inconnue ignorée"), Settings->GetLanguage(), Options->DefaultLanguage);
	return true;
}

/** Cumul d'une vente, brûlure désactivable, textes et sons par défaut. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSFUIFeedbackTest, "Spellforge.UI.Feedback",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/**
 * Exécute le test.
 * @param Parameters  Inutilisé.
 * @return true si toutes les vérifications passent.
 */
bool FSFUIFeedbackTest::RunTest(const FString& Parameters)
{
	FSFSaleBatch Batch;
	TestTrue(TEXT("Première unité : nouveau lot"), Batch.Add(10, 1.0, 0.1));
	TestFalse(TEXT("Même vente : même lot"), Batch.Add(15, 1.0, 0.1));
	TestEqual(TEXT("Gain cumulé"), Batch.Total, static_cast<int64>(25));
	TestTrue(TEXT("Vente suivante : nouveau lot"), Batch.Add(5, 20.0, 0.1));
	TestEqual(TEXT("Cumul remis à zéro"), Batch.Total, static_cast<int64>(5));

	TestEqual(TEXT("Brûlure affichée"),
		USFFeedbackSubsystem::GetVisibleBurnLevel(ESFBurnLevel::Standing, false), ESFBurnLevel::Standing);
	TestEqual(TEXT("Brûlure désactivée"),
		USFFeedbackSubsystem::GetVisibleBurnLevel(ESFBurnLevel::Standing, true), ESFBurnLevel::None);

	TestTrue(TEXT("Montant affiché"), SFUIText::FormatMoney(250).ToString().Contains(TEXT("250")));

	const USFFeedbackSettings* Feedback = GetDefault<USFFeedbackSettings>();
	for (const ESFFeedbackCue Cue : { ESFFeedbackCue::Extraction, ESFFeedbackCue::Grab, ESFFeedbackCue::Placement,
		ESFFeedbackCue::Sale, ESFFeedbackCue::Elevator })
	{
		TestNotNull(TEXT("Son par défaut présent"), Feedback->GetSound(Cue).LoadSynchronous());
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
