// Fill out your copyright notice in the Description page of Project Settings.

using UnrealBuildTool;

public class Spellforge : ModuleRules
{
	public Spellforge(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// Les en-têtes publics peuvent exposer des types de ces modules (contrats partagés entre agents).
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayTags",
			"PhysicsCore",
			"UMG",
			"Niagara",
			"DeveloperSettings"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		// Racines d'include : permet d'écrire #include "Core/SFCoreTypes.h" depuis n'importe quel dossier du module.
		PublicIncludePaths.Add(ModuleDirectory + "/Public");
	}
}
