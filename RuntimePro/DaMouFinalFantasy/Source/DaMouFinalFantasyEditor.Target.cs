// Copyright DaMouFinalFantasy. All Rights Reserved.

using UnrealBuildTool;
using System.Collections.Generic;

public class DaMouFinalFantasyEditorTarget : TargetRules
{
	public DaMouFinalFantasyEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V6;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_7;
		ExtraModuleNames.Add("DaMouCore");
		ExtraModuleNames.Add("DaMouCombat");
		ExtraModuleNames.Add("DaMouFinalFantasy");
		// 测试模块只进 Editor target；Game target 不挂，Shipping 包里没有测试代码。
		ExtraModuleNames.Add("DaMouFinalFantasyTests");
	}
}
