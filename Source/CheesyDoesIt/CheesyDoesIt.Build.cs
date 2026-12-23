using System.Linq;
using UnrealBuildTool;

public class CheesyDoesIt : ModuleRules
{
	public CheesyDoesIt(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput" });
		PrivateDependencyModuleNames.AddRange(new string[] { "ApplicationCore", "Slate", "SlateCore", "Json" });
		// RCCore, RCGame y RCUI se incluyen desde la carpeta del módulo
		PublicIncludePaths.Add(ModuleDirectory);
		// Pruebas automáticas: en Shipping quedan fuera salvo en el paquete de pruebas (empaquetar.ps1 -Pruebas)
		bool bTests = Target.Configuration != UnrealTargetConfiguration.Shipping || Target.ProjectDefinitions.Contains("RC_PAQUETE_PRUEBAS=1");
		PublicDefinitions.Add("RC_PRUEBAS=" + (bTests ? 1 : 0));
	}
}
