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
	#include "UObject/UObjectHash.h"
	#include "UObject/UnrealType.h"
	#include "Tests\ValidatorXTestHelpers.h"
	#include "Validation/BlueprintValidatorActionHelpers.h"
	#include "ValidatorXManager.h"
	#include "Validators/BranchConditionValidator.h"
	#include "Validators/TwoSidedMaterialValidator.h"

namespace ValidatorX::Tests
{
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

	const FString ConfigPath = FPaths::CreateTempFilename(*FPaths::ProjectSavedDir(), TEXT("ValidatorXSettings-"), TEXT(".ini"));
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

#endif
