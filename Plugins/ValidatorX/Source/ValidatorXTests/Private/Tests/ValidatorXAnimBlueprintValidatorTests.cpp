// Copyright 2025 DimAlek. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

	#include "Animation/AnimBlueprint.h"
	#include "Animation/AnimInstance.h"
	#include "AnimationStateMachineGraph.h"
	#include "AnimGraphNode_StateMachine.h"
	#include "AnimStateAliasNode.h"
	#include "AnimStateConduitNode.h"
	#include "AnimStateEntryNode.h"
	#include "AnimStateNode.h"
	#include "AnimStateTransitionNode.h"
	#include "Tests/ValidatorXTestHelpers.h"
	#include "UObject/UnrealType.h"
	#include "Validators/UnreachableAnimStateValidator.h"

namespace ValidatorX::Tests
{
	/** @brief Creates a typed editor node with real pins without compiling or saving a test asset. */
	template <typename TNode>
	static TNode* AddAnimStateMachineNode(UEdGraph* Graph)
	{
		TNode* Node = NewObject<TNode>(Graph);
		Graph->AddNode(Node, false, false);
		Node->CreateNewGuid();
		Node->AllocateDefaultPins();
		return Node;
	}

	/** @brief Represents one isolated Animation Blueprint and nested State Machine under test. */
	struct FAnimMachineFixture
	{
		UAnimBlueprint* Blueprint = nullptr;
		UAnimationStateMachineGraph* Graph = nullptr;
		UAnimGraphNode_StateMachine* Owner = nullptr;
		UAnimStateEntryNode* Entry = nullptr;

		FAnimMachineFixture()
		{
			Blueprint = NewObject<UAnimBlueprint>(GetTransientPackage(), MakeUniqueObjectName(GetTransientPackage(), UAnimBlueprint::StaticClass(), TEXT("ValidatorX_TestAnimationBlueprint")));
			Blueprint->ParentClass = UAnimInstance::StaticClass();

			UEdGraph* AnimGraph = AddGraph(Blueprint, Blueprint->FunctionGraphs, TEXT("AnimGraph"));
			Owner = NewObject<UAnimGraphNode_StateMachine>(AnimGraph);
			AnimGraph->AddNode(Owner, false, false);
			Graph = NewObject<UAnimationStateMachineGraph>(Owner, TEXT("StateMachine"));
			Owner->EditorStateMachineGraph = Graph;
			Graph->OwnerAnimGraphNode = Owner;
			AnimGraph->SubGraphs.Add(Graph);

			Entry = AddAnimStateMachineNode<UAnimStateEntryNode>(Graph);
			Graph->EntryNode = Entry;
		}

		/** @brief Adds a named actual state node with an isolated bound graph. */
		UAnimStateNode* State(const TCHAR* Name)
		{
			UAnimStateNode* Node = AddAnimStateMachineNode<UAnimStateNode>(Graph);
			Node->BoundGraph = NewObject<UEdGraph>(Node, FName(Name));
			return Node;
		}

		/** @brief Adds a directed transition using the engine node's real transition connectors. */
		UAnimStateTransitionNode* Connect(UAnimStateNodeBase* From, UAnimStateNodeBase* To)
		{
			UAnimStateTransitionNode* Transition = AddAnimStateMachineNode<UAnimStateTransitionNode>(Graph);
			LinkPins(From->GetOutputPin(), Transition->GetInputPin());
			LinkPins(Transition->GetOutputPin(), To->GetInputPin());
			return Transition;
		}

		/** @brief Links Entry to the initial state or conduit. */
		void StartAt(UAnimStateNodeBase* State)
		{
			LinkPins(Entry->GetOutputPin(), State->GetInputPin());
		}
	};
} // namespace ValidatorX::Tests

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXUnreachableAnimStateTest,
	"ValidatorX.Validators.AnimationBlueprint.UnreachableStates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXUnreachableAnimStateTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UValidatorXProjectSettings* Settings = GetMutableDefault<UValidatorXProjectSettings>();
	const TGuardValue<decltype(Settings->SeverityOverrides)> RestoreSeverity(Settings->SeverityOverrides, {});
	const TGuardValue<decltype(Settings->IgnoredFolders)> RestoreFolders(Settings->IgnoredFolders, {});
	const TGuardValue<decltype(Settings->IgnoredAssets)> RestoreAssets(Settings->IgnoredAssets, {});
	UUnreachableAnimStateValidator* Validator = NewValidator<UUnreachableAnimStateValidator>();

	FAnimMachineFixture Direct;
	UAnimStateNode* Idle = Direct.State(TEXT("Idle"));
	UAnimStateNode* Walk = Direct.State(TEXT("Walk"));
	UAnimStateNode* Run = Direct.State(TEXT("Run"));
	Direct.StartAt(Idle);
	Direct.Connect(Idle, Walk);
	Direct.Connect(Walk, Run)->bAutomaticRuleBasedOnSequencePlayerInState = true;
	Direct.Connect(Run, Idle);

	FDataValidationContext CleanContext;
	TestEqual(TEXT("Animation Blueprint category"), Validator->GetTypeValidator(), FString(TEXT("Animation Blueprint")));
	TestTrue(TEXT("Accepts Animation Blueprint"), Validator->CanValidateAsset_Implementation(MakeAssetData(Direct.Blueprint), Direct.Blueprint, CleanContext));
	UBlueprint* OrdinaryBlueprint = NewTransientBlueprint();
	TestFalse(TEXT("Rejects ordinary Blueprint"), Validator->CanValidateAsset_Implementation(MakeAssetData(OrdinaryBlueprint), OrdinaryBlueprint, CleanContext));
	TestEqual(TEXT("All states reachable, including automatic transition and cycle"), Validate(Validator, Direct.Blueprint), EDataValidationResult::Valid);

	UAnimStateNode* IsolatedA = Direct.State(TEXT("IsolatedA"));
	UAnimStateNode* IsolatedB = Direct.State(TEXT("IsolatedB"));
	Direct.Connect(IsolatedA, IsolatedB);
	Direct.Connect(IsolatedB, IsolatedA);
	Direct.Connect(IsolatedB, Walk);

	FDataValidationContext DisconnectedContext;
	TestEqual(TEXT("Disconnected cycle is invalid"), Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Direct.Blueprint), Direct.Blueprint, DisconnectedContext), EDataValidationResult::Invalid);
	TestEqual(TEXT("Each unreachable state reported once"), DisconnectedContext.GetIssues().Num(), 2);
	TestEqual(TEXT("Default severity is warning"), DisconnectedContext.GetNumWarnings(), 2u);
	for (const auto& Issue : DisconnectedContext.GetIssues())
	{
		bool bHasJumpAction = false;
		if (Issue.TokenizedMessage)
		{
			for (const TSharedRef<IMessageToken>& Token : Issue.TokenizedMessage->GetMessageTokens())
			{
				bHasJumpAction |= Token->GetType() == EMessageToken::Action && Token->ToText().ToString() == TEXT("Jump to Unreachable State");
			}
		}
		TestTrue(TEXT("Finding includes state navigation action"), bHasJumpAction);
	}

	Settings->SeverityOverrides.Add(TSoftClassPtr<UValidatorXBase>(Validator->GetClass()), EValidatorXSeverity::Warning);
	FDataValidationContext WarningContext;
	TestEqual(TEXT("Warning policy is non-blocking"), Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Direct.Blueprint), Direct.Blueprint, WarningContext), EDataValidationResult::Valid);
	TestEqual(TEXT("Warning policy preserves findings"), WarningContext.GetNumWarnings(), 2u);
	Settings->SeverityOverrides.Add(TSoftClassPtr<UValidatorXBase>(Validator->GetClass()), EValidatorXSeverity::Error);
	FDataValidationContext ErrorContext;
	TestEqual(TEXT("Error policy is blocking"), Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Direct.Blueprint), Direct.Blueprint, ErrorContext), EDataValidationResult::Invalid);
	TestEqual(TEXT("Error policy reports errors"), ErrorContext.GetNumErrors(), 2u);
	Settings->SeverityOverrides.Reset();

	const FAssetData Excluded(FName(TEXT("/Game/Excluded/ABP_Test")), FName(TEXT("/Game/Excluded")), FName(TEXT("ABP_Test")), UAnimBlueprint::StaticClass()->GetClassPathName());
	Settings->IgnoredFolders.AddDefaulted_GetRef().Path = TEXT("/Game/Excluded");
	TestFalse(TEXT("Animation base applies project folder exclusions"), Validator->CanValidateAsset_Implementation(Excluded, Direct.Blueprint, CleanContext));
	Settings->IgnoredFolders.Reset();

	FAnimMachineFixture Aliases;
	UAnimStateNode* Start = Aliases.State(TEXT("Start"));
	UAnimStateNode* Target = Aliases.State(TEXT("Target"));
	UAnimStateNode* GlobalTarget = Aliases.State(TEXT("GlobalTarget"));
	UAnimStateAliasNode* SourceAlias = AddAnimStateMachineNode<UAnimStateAliasNode>(Aliases.Graph);
	UAnimStateAliasNode* TargetAlias = AddAnimStateMachineNode<UAnimStateAliasNode>(Aliases.Graph);
	UAnimStateAliasNode* GlobalAlias = AddAnimStateMachineNode<UAnimStateAliasNode>(Aliases.Graph);
	SourceAlias->GetAliasedStates().Add(Start);
	TargetAlias->GetAliasedStates().Add(Target);
	GlobalAlias->bGlobalAlias = true;
	Aliases.StartAt(Start);
	Aliases.Connect(SourceAlias, TargetAlias);
	Aliases.Connect(GlobalAlias, GlobalTarget);

	TestEqual(TEXT("Selected source, single target and global aliases expand to real states"), Validate(Validator, Aliases.Blueprint), EDataValidationResult::Valid);
	SourceAlias->GetAliasedStates().Reset();
	SourceAlias->GetAliasedStates().Add(Target);
	FDataValidationContext AliasContext;
	TestEqual(TEXT("Alias source without reachable members does not make target reachable"), Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Aliases.Blueprint), Aliases.Blueprint, AliasContext), EDataValidationResult::Invalid);
	TestEqual(TEXT("Only target state unreachable"), AliasContext.GetIssues().Num(), 1);
	TargetAlias->GetAliasedStates().Add(GlobalTarget);
	TestEqual(TEXT("Ambiguous alias target is left to compiler"), Validate(Validator, Aliases.Blueprint), EDataValidationResult::Valid);

	FAnimMachineFixture Conduits;
	UAnimStateConduitNode* Conduit = AddAnimStateMachineNode<UAnimStateConduitNode>(Conduits.Graph);
	UAnimStateNode* AfterConduit = Conduits.State(TEXT("AfterConduit"));
	Conduits.StartAt(Conduit);
	Conduits.Owner->Node.bAllowConduitEntryStates = true;
	Conduits.Connect(Conduit, AfterConduit);
	TestEqual(TEXT("Allowed conduit entry traversed"), Validate(Validator, Conduits.Blueprint), EDataValidationResult::Valid);
	Conduits.State(TEXT("Disconnected"));
	TestEqual(TEXT("Disconnected state reported with conduit entry"), Validate(Validator, Conduits.Blueprint), EDataValidationResult::Invalid);
	Conduits.Owner->Node.bAllowConduitEntryStates = false;
	TestEqual(TEXT("Invalid conduit entry left to compiler"), Validate(Validator, Conduits.Blueprint), EDataValidationResult::Valid);

	FAnimMachineFixture Disabled;
	UAnimStateNode* First = Disabled.State(TEXT("First"));
	UAnimStateNode* Second = Disabled.State(TEXT("Second"));
	Disabled.StartAt(First);
	UAnimStateTransitionNode* Transition = Disabled.Connect(First, Second);
	if (const FBoolProperty* DisabledProperty = FindFProperty<FBoolProperty>(UAnimStateTransitionNode::StaticClass(), TEXT("bDisabled")))
	{
		DisabledProperty->SetPropertyValue_InContainer(Transition, true);
		TestEqual(TEXT("Disabled transition does not create reachability"), Validate(Validator, Disabled.Blueprint), EDataValidationResult::Invalid);
		DisabledProperty->SetPropertyValue_InContainer(Transition, false);
	}
	TestEqual(TEXT("Enabled transition creates reachability"), Validate(Validator, Disabled.Blueprint), EDataValidationResult::Valid);
	Transition->Bidirectional = true;
	Disabled.State(TEXT("Other"));
	TestEqual(TEXT("Unsupported bidirectional machine left to compiler"), Validate(Validator, Disabled.Blueprint), EDataValidationResult::Valid);

	FAnimMachineFixture Incomplete;
	Incomplete.State(TEXT("NoEntry"));
	TestEqual(TEXT("Missing Entry link does not duplicate compiler diagnosis"), Validate(Validator, Incomplete.Blueprint), EDataValidationResult::Valid);
	Incomplete.StartAt(Incomplete.State(TEXT("Initial")));
	AddAnimStateMachineNode<UAnimStateTransitionNode>(Incomplete.Graph);
	TestEqual(TEXT("Incomplete transition leaves machine to compiler"), Validate(Validator, Incomplete.Blueprint), EDataValidationResult::Valid);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
