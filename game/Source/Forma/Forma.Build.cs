using System;
using System.Diagnostics;
using System.IO;
using UnrealBuildTool;

public class Forma : ModuleRules
{
	public Forma(ReadOnlyTargetRules Target) : base(Target)
	{
		// The simulation core is compiled from ../core, unchanged. It must not see Unreal macros and must round exactly
		// like every other compiler, or a fixed squat no longer gives the same fingerprint (see Private/CoreTest.cpp).
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;
		FPSemantics = FPSemanticsMode.Precise;
		CppStandard = CppStandardVersion.Cpp20;

		string Root = Path.GetFullPath(Path.Combine(ModuleDirectory, "..", "..", ".."));
		string Generated = Path.Combine(Root, "game", "Intermediate", "FormaData");
		BuildData(Root, Generated);
		PrivateIncludePaths.AddRange(new string[] { Path.Combine(Root, "core", "include"), Path.Combine(Root, "core", "tests"), Generated });

		PrivateDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "GeometryCore", "GeometryFramework", "Slate", "SlateCore", "AudioMixer", "RenderCore", "RHI"
		});
		RuntimeDependencies.Add("$(ProjectDir)/Content/Data/...", StagedFileType.NonUFS);
	}

	void BuildData(string Root, string Generated)
	{
		foreach (string File in Directory.GetFiles(Path.Combine(Root, "data"), "*.json", SearchOption.AllDirectories)) ExternalDependencies.Add(File);
		ExternalDependencies.Add(Path.Combine(Root, "tools", "build_data.py"));
		ProcessStartInfo Info = new ProcessStartInfo("python", $"-X utf8 \"{Path.Combine(Root, "tools", "build_data.py")}\" \"{Generated}\"") { UseShellExecute = false, RedirectStandardError = true, RedirectStandardOutput = true };
		using Process Run = Process.Start(Info);
		string Text = Run.StandardOutput.ReadToEnd() + Run.StandardError.ReadToEnd();
		Run.WaitForExit();
		if (Run.ExitCode != 0) throw new BuildException("tools/build_data.py failed: " + Text);
	}
}
