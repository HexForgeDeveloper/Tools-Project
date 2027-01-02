// Copyright 2025 DimAlek. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

	#include "BaseClasses\BlueprintValidatorBase.h"
	#include "BaseClasses/MaterialValidatorBase.h"
	#include "Editor.h"
	#include "EditorValidatorSubsystem.h"
	#include "HAL/FileManager.h"
	#include "Logging/TokenizedMessage.h"
	#include "Misc/ConfigCacheIni.h"
	#include "Misc/Paths.h"
	#include "Settings/ValidatorXDeveloperSettings.h"
	#include "Settings/ValidatorXProjectSettings.h"
	#include "Materials/MaterialExpressionTextureSample.h"
	#include "Validators/LongFunctionValidator.h"
	#include "Validators/TextureSampleCountMaterialValidator.h"
	#include "UObject/UObjectHash.h"
	#include "UObject/UnrealType.h"
	#include "Tests\ValidatorXTestHelpers.h"
	#include "Validation/BlueprintValidatorActionHelpers.h"
	#include "ValidatorXManager.h"
	#include "Validators/BranchConditionValidator.h"
	#include "Validators/AnimBranchConditionValidator.h"
	#include "Library/UtilsFunctionLibrary.h"
	#include "Validators/TwoSidedMaterialValidator.h"

namespace ValidatorX::Tests
{
	/** @brief Registers an isolated config file before saving on all supported engine versions. */
	FString CreatePersistenceTestConfig(const TCHAR* Prefix)
	{
		const FString ConfigPath = FConfigCacheIni::NormalizeConfigIniPath(FPaths::CreateTempFilename(*FPaths::ProjectSavedDir(), Prefix, TEXT(".ini")));
		const FConfigFile TempConfig;
		// UE 5.5 does not automatically add a new config cache entry when SaveConfig is called.
		GConfig->SetFile(ConfigPath, &TempConfig);
		return ConfigPath;
	}

	class FScopedValidatorStateRestore
	{
	public:
		void Capture(UValidatorXBase* Validator)
		{
			if (!Validator)
			{
				return;
			}

			UClass* ValidatorClass = Validator->GetClass();
			if (!OriginalStates.Contains(ValidatorClass))
			{
				OriginalStates.Add(ValidatorClass, GetDefault<UValidatorXDeveloperSettings>()->IsValidatorEnabled(ValidatorClass));
			}
		}

		~FScopedValidatorStateRestore()
		{
			UValidatorXDeveloperSettings* Settings = GetMutableDefault<UValidatorXDeveloperSettings>();
			for (const TPair<UClass*, bool>& Pair : OriginalStates)
			{
				Settings->SetValidatorEnabled(Pair.Key, Pair.Value);
			}
			Settings->SaveConfig();
		}

	private:
		TMap<UClass*, bool> OriginalStates;
	};
} // namespace ValidatorX::Tests

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXBaseCanValidateAssetTest,
	"ValidatorX.Base.CanValidateAssetAndType",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXBaseCanValidateAssetTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UBranchConditionValidator* BlueprintValidator = NewValidator<UBranchConditionValidator>();
	UTwoSidedMaterialValidator* MaterialValidator = NewValidator<UTwoSidedMaterialValidator>();
	UBlueprint* Blueprint = NewTransientBlueprint();
	UMaterial* Material = NewTransientMaterial();
	FDataValidationContext Context;
	UValidatorXProjectSettings* Settings = GetMutableDefault<UValidatorXProjectSettings>();
	const TGuardValue<decltype(Settings->IgnoredFolders)> RestoreFolders(Settings->IgnoredFolders, {});
	const TGuardValue<decltype(Settings->IgnoredAssets)> RestoreAssets(Settings->IgnoredAssets, {});

	TestEqual(TEXT("Blueprint validators report their type"), BlueprintValidator->GetTypeValidator(), FString(TEXT("Blueprint")));
	TestEqual(TEXT("Material validators report their type"), MaterialValidator->GetTypeValidator(), FString(TEXT("Material")));
	TestTrue(TEXT("Blueprint validator accepts UBlueprint"), BlueprintValidator->CanValidateAsset_Implementation(MakeAssetData(Blueprint), Blueprint, Context));
	TestFalse(TEXT("Blueprint validator rejects non-blueprint asset"), BlueprintValidator->CanValidateAsset_Implementation(MakeAssetData(Material), Material, Context));
	TestTrue(TEXT("Material validator accepts UMaterial"), MaterialValidator->CanValidateAsset_Implementation(MakeAssetData(Material), Material, Context));
	TestFalse(TEXT("Material validator rejects non-material asset"), MaterialValidator->CanValidateAsset_Implementation(MakeAssetData(Blueprint), Blueprint, Context));
	TestFalse(TEXT("Material validator rejects null asset"), MaterialValidator->CanValidateAsset_Implementation(FAssetData(), nullptr, Context));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXBaseToggleTest,
	"ValidatorX.Base.ToggleValidationEnabled",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXBaseToggleTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UBranchConditionValidator* Validator = NewValidator<UBranchConditionValidator>();
	UBranchConditionValidator* OtherInstance = NewValidator<UBranchConditionValidator>();
	FScopedValidatorStateRestore Restore;
	Restore.Capture(Validator);

	UEditorValidatorSubsystem* Subsystem = GEditor ? GEditor->GetEditorSubsystem<UEditorValidatorSubsystem>() : nullptr;
	if (!TestNotNull(TEXT("Editor validator subsystem exists"), Subsystem))
	{
		return false;
	}

	auto IsRegisteredAsEnabled = [Subsystem, Validator]()
	{
		bool bFound = false;
		Subsystem->ForEachEnabledValidator([&](UEditorValidatorBase* Registered)
		{
			bFound = Registered->GetClass() == Validator->GetClass();
			return !bFound;
		});
		return bFound;
	};

	Validator->SetValidationEnabled(true);
	TestTrue(TEXT("Validator starts enabled after explicit enable"), Validator->IsEnabled());
	TestTrue(TEXT("State is shared between class instances"), OtherInstance->IsEnabled());
	TestTrue(TEXT("Engine runs the enabled class"), IsRegisteredAsEnabled());

	Validator->SetValidationEnabled(false);
	TestFalse(TEXT("SetValidationEnabled(false) disables validator"), Validator->IsEnabled());
	TestFalse(TEXT("Engine skips the disabled class"), IsRegisteredAsEnabled());

	Validator->ToggleValidationEnabled();
	TestTrue(TEXT("ToggleValidationEnabled re-enables disabled validator"), Validator->IsEnabled());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXManagerTest,
	"ValidatorX.Manager.RegisterAndSetAll",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXManagerTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	FValidatorXManager& Manager = FValidatorXManager::Get();
	FScopedValidatorStateRestore Restore;
	TArray<UClass*> ValidatorClasses;
	GetDerivedClasses(UValidatorXBase::StaticClass(), ValidatorClasses);
	int32 ExpectedCount = 0;
	for (UClass* ValidatorClass : ValidatorClasses)
	{
		if (ValidatorClass->HasAnyClassFlags(CLASS_Native) &&
			!ValidatorClass->HasAnyClassFlags(CLASS_Abstract | CLASS_Deprecated | CLASS_NewerVersionExists))
		{
			++ExpectedCount;
			UValidatorXBase* CDO = ValidatorClass->GetDefaultObject<UValidatorXBase>();
			Restore.Capture(CDO);
			TestTrue(TEXT("Every concrete native validator is registered"), Manager.GetValidators().Contains(CDO));
		}
	}

	const int32 InitialCount = Manager.GetValidators().Num();
	TestEqual(TEXT("Manager contains one entry per concrete class"), InitialCount, ExpectedCount);
	Manager.RegisterValidator(nullptr);
	TestEqual(TEXT("RegisterValidator ignores null"), Manager.GetValidators().Num(), InitialCount);

	UBranchConditionValidator* Validator = NewValidator<UBranchConditionValidator>(TEXT("ValidatorX_ManagerTestValidator"));
	Manager.RegisterValidator(Validator);
	TestEqual(TEXT("RegisterValidator does not duplicate an existing class"), Manager.GetValidators().Num(), InitialCount);

	Manager.SetAllValidatorsEnabled(false);
	for (const TWeakObjectPtr<UValidatorXBase>& Registered : Manager.GetValidators())
	{
		TestFalse(TEXT("All registered validators disabled"), Registered->IsEnabled());
	}
	TestEqual(TEXT("Disabled validators remain visible"), Manager.GetValidators().Num(), InitialCount);

	Manager.SetAllValidatorsEnabled(true);
	TestTrue(TEXT("SetAllValidatorsEnabled(true) enables registered validator"), Validator->IsEnabled());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXSettingsPersistenceTest,
	"ValidatorX.Settings.Persistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXSettingsPersistenceTest::RunTest(const FString& Parameters)
{
	UValidatorXDeveloperSettings* Settings = NewObject<UValidatorXDeveloperSettings>();
	Settings->SetValidatorEnabled(UBranchConditionValidator::StaticClass(), false);
	Settings->SetValidatorEnabled(UTwoSidedMaterialValidator::StaticClass(), false);

	TestFalse(TEXT("Removed class is disabled"), Settings->IsValidatorEnabled(UBranchConditionValidator::StaticClass()));
	TestFalse(TEXT("Null class is rejected"), Settings->SetValidatorEnabled(nullptr, true));
	TestFalse(TEXT("Abstract class is rejected"), Settings->SetValidatorEnabled(UValidatorXBase::StaticClass(), true));
	TestTrue(TEXT("Enable adds a class"), Settings->SetValidatorEnabled(UBranchConditionValidator::StaticClass(), true));
	TestFalse(TEXT("Repeated enable is unchanged"), Settings->SetValidatorEnabled(UBranchConditionValidator::StaticClass(), true));
	TestFalse(TEXT("Other class is independent"), Settings->IsValidatorEnabled(UTwoSidedMaterialValidator::StaticClass()));
	TestEqual(TEXT("Settings use per-project user config"), Settings->GetClass()->ClassConfigName, FName(TEXT("EditorPerProjectUserSettings")));

	const FString ConfigPath = ValidatorX::Tests::CreatePersistenceTestConfig(TEXT("ValidatorXSettings-"));
	Settings->SaveConfig(CPF_Config, *ConfigPath, GConfig, false);
	GConfig->UnloadFile(ConfigPath);
	TestTrue(TEXT("Preferences were written to disk"), IFileManager::Get().FileExists(*ConfigPath));

	UValidatorXDeveloperSettings* Reloaded = NewObject<UValidatorXDeveloperSettings>();
	Reloaded->SetValidatorEnabled(UBranchConditionValidator::StaticClass(), false);
	Reloaded->SetValidatorEnabled(UTwoSidedMaterialValidator::StaticClass(), true);
	GConfig->LoadFile(ConfigPath);
	Reloaded->LoadConfig(nullptr, *ConfigPath);
	TestTrue(TEXT("Saved enabled class survives reload"), Reloaded->IsValidatorEnabled(UBranchConditionValidator::StaticClass()));
	TestFalse(TEXT("Saved disabled class survives reload"), Reloaded->IsValidatorEnabled(UTwoSidedMaterialValidator::StaticClass()));

	GConfig->UnloadFile(ConfigPath);
	IFileManager::Get().Delete(*ConfigPath);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXConfigurationLockTest,
	"ValidatorX.Base.ConfigurationLock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXConfigurationLockTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;
	UBranchConditionValidator* Validator = NewValidator<UBranchConditionValidator>();
	FScopedValidatorStateRestore Restore;
	Restore.Capture(Validator);

	FBoolProperty* ConfigDisabled = FindFProperty<FBoolProperty>(UEditorValidatorBase::StaticClass(), TEXT("bIsConfigDisabled"));
	if (!TestNotNull(TEXT("Engine config lock property exists"), ConfigDisabled))
	{
		return false;
	}

	UValidatorXBase* CDO = Validator->GetClass()->GetDefaultObject<UValidatorXBase>();
	const bool bOriginal = ConfigDisabled->GetPropertyValue_InContainer(CDO);
	ConfigDisabled->SetPropertyValue_InContainer(CDO, true);
	UValidatorXDeveloperSettings* Settings = GetMutableDefault<UValidatorXDeveloperSettings>();
	Settings->SetValidatorEnabled(Validator->GetClass(), true);

	TestFalse(TEXT("Config lock takes precedence over user preference"), Validator->IsEnabled());
	AddExpectedMessage(TEXT("Validator is disabled by config!"), ELogVerbosity::Warning);
	Validator->SetValidationEnabled(false);
	TestTrue(TEXT("Blocked toggle does not change preference"), Settings->IsValidatorEnabled(Validator->GetClass()));

	ConfigDisabled->SetPropertyValue_InContainer(CDO, bOriginal);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXProjectLimitsTest,
	"ValidatorX.ProjectSettings.Limits",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXProjectLimitsTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;
	UValidatorXProjectSettings* Settings = GetMutableDefault<UValidatorXProjectSettings>();
	const TGuardValue<int32> RestoreNodes(Settings->MaxBlueprintGraphNodes, 2);
	const TGuardValue<int32> RestoreSamples(Settings->MaxMaterialTextureSamples, 2);
	const TGuardValue<decltype(Settings->SeverityOverrides)> RestoreSeverity(Settings->SeverityOverrides, {});

	ULongFunctionValidator* BlueprintValidator = NewValidator<ULongFunctionValidator>();
	UBlueprint* Blueprint = NewTransientBlueprint();
	UEdGraph* Graph = AddGraph(Blueprint, Blueprint->FunctionGraphs, TEXT("ConfiguredLimit"));
	AddNode<UEdGraphNode>(Graph);
	AddNode<UEdGraphNode>(Graph);
	FDataValidationContext BlueprintContext;
	TestEqual(TEXT("Blueprint at configured limit passes"), BlueprintValidator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, BlueprintContext), EDataValidationResult::Valid);
	AddNode<UEdGraphNode>(Graph);
	FDataValidationContext BlueprintViolationContext;
	TestEqual(TEXT("Blueprint above configured limit fails"), BlueprintValidator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, BlueprintViolationContext), EDataValidationResult::Invalid);

	UTextureSampleCountMaterialValidator* MaterialValidator = NewValidator<UTextureSampleCountMaterialValidator>();
	UMaterial* Material = NewTransientMaterial();
	for (int32 Index = 0; Index < 3; ++Index)
	{
		UMaterialExpressionTextureSample* Sample = NewObject<UMaterialExpressionTextureSample>(Material);
		Sample->Material = Material;
		Material->GetExpressionCollection().AddExpression(Sample);
	}
	FDataValidationContext MaterialViolationContext;
	TestEqual(TEXT("Material above configured limit fails"), MaterialValidator->ValidateLoadedAsset_Implementation(MakeAssetData(Material), Material, MaterialViolationContext), EDataValidationResult::Invalid);
	Settings->MaxMaterialTextureSamples = 3;
	FDataValidationContext MaterialContext;
	TestEqual(TEXT("Material at updated limit passes"), MaterialValidator->ValidateLoadedAsset_Implementation(MakeAssetData(Material), Material, MaterialContext), EDataValidationResult::Valid);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXProjectExclusionsTest,
	"ValidatorX.ProjectSettings.Exclusions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXProjectExclusionsTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;
	UValidatorXProjectSettings* Settings = GetMutableDefault<UValidatorXProjectSettings>();
	const TGuardValue<decltype(Settings->IgnoredFolders)> RestoreFolders(Settings->IgnoredFolders, {});
	const TGuardValue<decltype(Settings->IgnoredAssets)> RestoreAssets(Settings->IgnoredAssets, {});
	FDirectoryPath& Folder = Settings->IgnoredFolders.AddDefaulted_GetRef();
	Folder.Path = TEXT("/Game/ThirdParty/");
	Settings->IgnoredFolders.AddDefaulted();

	auto MakeMetadata = [](const TCHAR* FolderPath, const TCHAR* Name, const UClass* AssetClass)
	{
		return FAssetData(FName(*(FString(FolderPath) / Name)), FName(FolderPath), FName(Name), AssetClass->GetClassPathName());
	};
	const FAssetData InFolder = MakeMetadata(TEXT("/Game/ThirdParty"), TEXT("BP_Test"), UBlueprint::StaticClass());
	const FAssetData InChild = MakeMetadata(TEXT("/Game/ThirdParty/Sub"), TEXT("BP_Test"), UBlueprint::StaticClass());
	const FAssetData SimilarFolder = MakeMetadata(TEXT("/Game/ThirdPartyTools"), TEXT("BP_Test"), UBlueprint::StaticClass());
	const FAssetData ExactAsset = MakeMetadata(TEXT("/Game/Art"), TEXT("M_Ignore"), UMaterial::StaticClass());
	const FAssetData OtherAsset = MakeMetadata(TEXT("/Game/Art"), TEXT("M_Other"), UMaterial::StaticClass());
	const FAssetData SameNameElsewhere = MakeMetadata(TEXT("/Game/Other"), TEXT("M_Ignore"), UMaterial::StaticClass());
	Settings->IgnoredAssets.Add(TSoftObjectPtr<UObject>(ExactAsset.GetSoftObjectPath()));

	TestTrue(TEXT("Folder itself is excluded"), Settings->IsAssetExcluded(InFolder));
	TestTrue(TEXT("Descendant folder is excluded"), Settings->IsAssetExcluded(InChild));
	TestFalse(TEXT("Similar sibling folder remains eligible"), Settings->IsAssetExcluded(SimilarFolder));
	TestTrue(TEXT("Exact asset path excluded"), Settings->IsAssetExcluded(ExactAsset));
	TestFalse(TEXT("Different asset remains eligible"), Settings->IsAssetExcluded(OtherAsset));
	TestFalse(TEXT("Same asset name elsewhere remains eligible"), Settings->IsAssetExcluded(SameNameElsewhere));
	TestFalse(TEXT("Invalid metadata is not excluded"), Settings->IsAssetExcluded(FAssetData()));

	UBranchConditionValidator* BlueprintValidator = NewValidator<UBranchConditionValidator>();
	UBlueprint* Blueprint = NewTransientBlueprint();
	UTwoSidedMaterialValidator* MaterialValidator = NewValidator<UTwoSidedMaterialValidator>();
	UMaterial* Material = NewTransientMaterial();
	Material->TwoSided = true;
	FDataValidationContext Context;
	TestFalse(TEXT("Blueprint base applies project folder exclusions"), BlueprintValidator->CanValidateAsset_Implementation(InChild, Blueprint, Context));
	TestTrue(TEXT("Blueprint base accepts sibling folders"), BlueprintValidator->CanValidateAsset_Implementation(SimilarFolder, Blueprint, Context));
	TestFalse(TEXT("Material base applies exact asset exclusions"), MaterialValidator->CanValidateAsset_Implementation(ExactAsset, Material, Context));
	TestTrue(TEXT("Material base accepts other assets"), MaterialValidator->CanValidateAsset_Implementation(OtherAsset, Material, Context));
	TestEqual(TEXT("Engine validation skips the excluded material"), MaterialValidator->ValidateLoadedAsset(ExactAsset, Material, Context), EDataValidationResult::NotValidated);
	TestEqual(TEXT("Excluded asset emits no diagnostics"), Context.GetIssues().Num(), 0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXProjectSeverityTest,
	"ValidatorX.ProjectSettings.Severity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXProjectSeverityTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;
	UValidatorXProjectSettings* Settings = GetMutableDefault<UValidatorXProjectSettings>();
	const TGuardValue<decltype(Settings->SeverityOverrides)> RestoreSeverity(Settings->SeverityOverrides, {});
	const TGuardValue<decltype(Settings->IgnoredFolders)> RestoreFolders(Settings->IgnoredFolders, {});
	const TGuardValue<decltype(Settings->IgnoredAssets)> RestoreAssets(Settings->IgnoredAssets, {});

	UTwoSidedMaterialValidator* Validator = NewValidator<UTwoSidedMaterialValidator>();
	UMaterial* Material = NewTransientMaterial();
	Material->TwoSided = true;
	const TSoftClassPtr<UValidatorXBase> Rule(Validator->GetClass());
	const FAssetData AssetData = MakeAssetData(Material);

	FDataValidationContext DefaultContext;
	TestEqual(TEXT("Default preserves blocking result"), Validator->ValidateLoadedAsset(AssetData, Material, DefaultContext), EDataValidationResult::Invalid);
	TestEqual(TEXT("Default preserves historical warning"), DefaultContext.GetNumWarnings(), 1u);
	TestEqual(TEXT("Default warning is not an error message"), DefaultContext.GetNumErrors(), 0u);

	Settings->SeverityOverrides.Add(Rule, EValidatorXSeverity::Warning);
	FDataValidationContext WarningContext;
	TestEqual(TEXT("Warning keeps asset valid"), Validator->ValidateLoadedAsset(AssetData, Material, WarningContext), EDataValidationResult::Valid);
	TestEqual(TEXT("Warning still reports a diagnostic"), WarningContext.GetNumWarnings(), 1u);
	TestEqual(TEXT("Warning emits no errors"), WarningContext.GetNumErrors(), 0u);

	Settings->SeverityOverrides.Add(Rule, EValidatorXSeverity::Error);
	FDataValidationContext ErrorContext;
	TestEqual(TEXT("Error invalidates asset"), Validator->ValidateLoadedAsset(AssetData, Material, ErrorContext), EDataValidationResult::Invalid);
	TestEqual(TEXT("Error emits an error diagnostic"), ErrorContext.GetNumErrors(), 1u);
	TestEqual(TEXT("Error emits no warnings"), ErrorContext.GetNumWarnings(), 0u);
	TestEqual(TEXT("Override does not affect other rules"), Settings->GetValidatorSeverity(UBranchConditionValidator::StaticClass()), EValidatorXSeverity::Default);

	Material->TwoSided = false;
	FDataValidationContext CleanContext;
	TestEqual(TEXT("Error mode does not reject a clean asset"), Validator->ValidateLoadedAsset(AssetData, Material, CleanContext), EDataValidationResult::Valid);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXProjectSettingsPersistenceTest,
	"ValidatorX.ProjectSettings.Persistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXProjectSettingsPersistenceTest::RunTest(const FString& Parameters)
{
	UValidatorXProjectSettings* Settings = NewObject<UValidatorXProjectSettings>();
	Settings->MaxBlueprintGraphNodes = 25;
	Settings->MaxMaterialTextureSamples = 3;
	Settings->IgnoredFolders.Reset();
	Settings->IgnoredFolders.AddDefaulted_GetRef().Path = TEXT("/Game/ThirdParty");
	Settings->IgnoredAssets = { TSoftObjectPtr<UObject>(FSoftObjectPath(TEXT("/Game/Art/M_Ignore.M_Ignore"))) };
	Settings->SeverityOverrides.Reset();
	const TSoftClassPtr<UValidatorXBase> Rule(UTwoSidedMaterialValidator::StaticClass());
	Settings->SeverityOverrides.Add(Rule, EValidatorXSeverity::Warning);
	TestEqual(TEXT("Project policy uses Game config"), Settings->GetClass()->ClassConfigName, FName(TEXT("Game")));
	TestTrue(TEXT("Project policy uses default config"), Settings->GetClass()->HasAnyClassFlags(CLASS_DefaultConfig));

	const FString ConfigPath = ValidatorX::Tests::CreatePersistenceTestConfig(TEXT("ValidatorXProjectSettings-"));
	Settings->SaveConfig(CPF_Config, *ConfigPath, GConfig, false);
	GConfig->UnloadFile(ConfigPath);
	TestTrue(TEXT("Project settings were written"), IFileManager::Get().FileExists(*ConfigPath));

	UValidatorXProjectSettings* Reloaded = NewObject<UValidatorXProjectSettings>();
	Reloaded->MaxBlueprintGraphNodes = 200;
	Reloaded->MaxMaterialTextureSamples = 16;
	Reloaded->IgnoredFolders.Reset();
	Reloaded->IgnoredAssets.Reset();
	Reloaded->SeverityOverrides.Reset();
	GConfig->LoadFile(ConfigPath);
	Reloaded->LoadConfig(nullptr, *ConfigPath);
	TestEqual(TEXT("Blueprint limit survives reload"), Reloaded->MaxBlueprintGraphNodes, 25);
	TestEqual(TEXT("Material limit survives reload"), Reloaded->MaxMaterialTextureSamples, 3);
	TestTrue(TEXT("Folder exclusion survives reload"), Reloaded->IgnoredFolders.Num() == 1 && Reloaded->IgnoredFolders[0].Path == TEXT("/Game/ThirdParty"));
	TestTrue(TEXT("Asset exclusion survives reload"), Reloaded->IgnoredAssets == Settings->IgnoredAssets);
	TestEqual(TEXT("Severity override survives reload"), Reloaded->GetValidatorSeverity(UTwoSidedMaterialValidator::StaticClass()), EValidatorXSeverity::Warning);
	GConfig->UnloadFile(ConfigPath);
	IFileManager::Get().Delete(*ConfigPath);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXActionHelpersTest,
	"ValidatorX.Actions.AddActionTokens",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXActionHelpersTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	TSharedRef<FTokenizedMessage> Message = FTokenizedMessage::Create(EMessageSeverity::Warning, INVTEXT("Test message"));
	const int32 InitialTokenCount = Message->GetMessageTokens().Num();

	ValidatorX::Actions::AddAction(Message, INVTEXT("Action"), FSimpleDelegate::CreateLambda([] {}));
	TestEqual(TEXT("AddAction appends one token"), Message->GetMessageTokens().Num(), InitialTokenCount + 1);

	ValidatorX::Actions::AddOpenAssetAction(Message, INVTEXT("Open"), nullptr);
	TestEqual(TEXT("AddOpenAssetAction appends one token"), Message->GetMessageTokens().Num(), InitialTokenCount + 2);

	UBlueprint* Blueprint = NewTransientBlueprint(TEXT("ValidatorX_ActionHelperBlueprint"));
	UEdGraph* Graph = AddGraph(Blueprint, Blueprint->UbergraphPages, TEXT("ActionHelperGraph"));
	UEdGraphNode* Node = AddNode<UEdGraphNode>(Graph);

	ValidatorX::Actions::AddJumpToGraphAction(Message, INVTEXT("JumpGraph"), Blueprint, Graph);
	ValidatorX::Actions::AddJumpToBlueprintItemAction(Message, INVTEXT("JumpItem"), Blueprint, FName(TEXT("Item")));
	ValidatorX::Actions::AddJumpToGraphItemAction(Message, INVTEXT("JumpGraphItem"), Blueprint, Graph, FName(TEXT("Item")));
	ValidatorX::Actions::AddJumpToNodeAction(Message, INVTEXT("JumpNode"), Blueprint, Graph, Node);

	TestEqual(TEXT("Jump helper methods append action tokens"), Message->GetMessageTokens().Num(), InitialTokenCount + 6);
	TestNull(TEXT("OpenAsset returns null for null assets"), ValidatorX::Actions::OpenAsset(nullptr));
	TestNull(TEXT("FindBlueprintEditor returns null for null blueprints"), ValidatorX::Actions::FindBlueprintEditor(nullptr));
	TestNull(TEXT("OpenBlueprintEditor returns null for null blueprints"), ValidatorX::Actions::OpenBlueprintEditor(nullptr));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXDashboardTypeFilterTest,
	"ValidatorX.Manager.DashboardTypeFilter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXDashboardTypeFilterTest::RunTest(const FString& Parameters)
{
	UValidatorXBase* Blueprint = GetMutableDefault<UBranchConditionValidator>();
	UValidatorXBase* Animation = GetMutableDefault<UAnimBranchConditionValidator>();
	UValidatorXBase* Material = GetMutableDefault<UTwoSidedMaterialValidator>();

	const TArray<TWeakObjectPtr<UValidatorXBase>> Validators = { Material, Blueprint, Animation, Blueprint, nullptr };
	const TArray<FString> Types = FUtilsFunctionLibrary::GetValidatorTypes(Validators);
	TestEqual(TEXT("Only distinct valid categories are collected"), Types.Num(), 3);
	if (Types.Num() == 3)
	{
		TestEqual(TEXT("Categories are sorted"), Types[0], FString(TEXT("Animation Blueprint")));
		TestEqual(TEXT("Blueprint category appears once"), Types[1], FString(TEXT("Blueprint")));
		TestEqual(TEXT("Material category appears"), Types[2], FString(TEXT("Material")));
	}
	const TArray<TWeakObjectPtr<UValidatorXBase>> Empty;
	TestTrue(TEXT("No invented categories for empty registry"), FUtilsFunctionLibrary::GetValidatorTypes(Empty).IsEmpty());

	TestTrue(TEXT("All shows ordinary Blueprint"), FUtilsFunctionLibrary::MatchesValidatorFilter(Blueprint, TEXT(""), TEXT("")));
	TestTrue(TEXT("All shows Animation Blueprint"), FUtilsFunctionLibrary::MatchesValidatorFilter(Animation, TEXT(""), TEXT("")));
	TestFalse(TEXT("Invalid references are hidden even in All"), FUtilsFunctionLibrary::MatchesValidatorFilter(nullptr, TEXT(""), TEXT("")));
	TestTrue(TEXT("Blueprint selector matches exact category"), FUtilsFunctionLibrary::MatchesValidatorFilter(Blueprint, TEXT("Blueprint"), TEXT("")));
	TestFalse(TEXT("Blueprint selector does not match Animation Blueprint"), FUtilsFunctionLibrary::MatchesValidatorFilter(Animation, TEXT("Blueprint"), TEXT("")));
	TestTrue(TEXT("Animation selector and name search combine"), FUtilsFunctionLibrary::MatchesValidatorFilter(Animation, TEXT("Animation Blueprint"), TEXT("branch condition")));
	TestFalse(TEXT("Name match cannot bypass category filter"), FUtilsFunctionLibrary::MatchesValidatorFilter(Blueprint, TEXT("Animation Blueprint"), TEXT("branch")));
	TestFalse(TEXT("Category match cannot bypass name search"), FUtilsFunctionLibrary::MatchesValidatorFilter(Animation, TEXT("Animation Blueprint"), TEXT("texture")));
	TestTrue(TEXT("Text search still matches type case-insensitively"), FUtilsFunctionLibrary::MatchesValidatorFilter(Material, TEXT(""), TEXT("mAtErIaL")));
	TestTrue(TEXT("All restores name results after changing category"), FUtilsFunctionLibrary::MatchesValidatorFilter(Animation, TEXT(""), TEXT("branch condition")));
	TestEqual(TEXT("Search display name matches dashboard label"), FUtilsFunctionLibrary::GetValidatorDisplayName(Animation), FString(TEXT("Anim Branch Condition Validator")));
	return true;
}

#endif
