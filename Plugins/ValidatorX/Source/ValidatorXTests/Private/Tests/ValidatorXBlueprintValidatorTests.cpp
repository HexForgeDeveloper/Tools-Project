// Copyright 2025 DimAlek. All Rights Reserved.

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

	#include "Animation/AnimBlueprint.h"
	#include "Animation/AnimInstance.h"
	#include "EdGraphNode_Comment.h"
	#include "GameFramework/Actor.h"
	#include "K2Node_CallDelegate.h"
	#include "K2Node_CallFunction.h"
	#include "K2Node_DynamicCast.h"
	#include "K2Node_Event.h"
	#include "K2Node_ExecutionSequence.h"
	#include "K2Node_FunctionEntry.h"
	#include "K2Node_FunctionResult.h"
	#include "K2Node_IfThenElse.h"
	#include "K2Node_MacroInstance.h"
	#include "K2Node_Tunnel.h"
	#include "K2Node_VariableGet.h"
	#include "K2Node_VariableSet.h"
	#include "Kismet/GameplayStatics.h"
	#include "Kismet/KismetSystemLibrary.h"
	#include "Tests\ValidatorXTestHelpers.h"
	#include "Validators/AnimBranchConditionValidator.h"
	#include "Validators/AnimDebugCallValidator.h"
	#include "Validators/AnimEmptyBranchValidator.h"
	#include "Validators/AnimUnhandledCastFailureValidator.h"
	#include "Validators/BranchConditionValidator.h"
	#include "Validators/CircularDependencyValidator.h"
	#include "Validators/DeadBranchValidator.h"
	#include "Validators/DebugCallValidator.h"
	#include "Validators/DefaultAssignmentValidator.h"
	#include "Validators/EmptyBranchValidator.h"
	#include "Validators/EmptyFunctionValidator.h"
	#include "Validators/EmptyMacroValidator.h"
	#include "Validators/ExpensiveCallsInTickValidator.h"
	#include "Validators/GlobalVariableNeverUsedValidator.h"
	#include "Validators/LocalGlobalNameConflictValidator.h"
	#include "Validators/LocalVariableNeverUsedValidator.h"
	#include "Validators/LongFunctionValidator.h"
	#include "Validators/TickUsageValidator.h"
	#include "Validators/UnboundEventDispatcherValidator.h"
	#include "Validators/UnhandledCastFailureValidator.h"
	#include "Validators/UnusedFunctionValidator.h"
	#include "Validators/UnusedMacroValidator.h"
	#include "Validators/UnusedNodeValidator.h"
	#include "Validators/UnusedAnimNodeValidator.h"
	#include "Settings/ValidatorXDeveloperSettings.h"

namespace ValidatorX::Tests
{
	static UK2Node_CallFunction* AddNamedCallFunctionNode(UEdGraph* Graph, const FName& FunctionName)
	{
		UK2Node_CallFunction* Node = NewObject<UK2Node_CallFunction>(Graph);
		Node->FunctionReference.SetSelfMember(FunctionName);
		Graph->AddNode(Node, false, false);
		Node->CreateNewGuid();
		return Node;
	}

	static UK2Node_MacroInstance* AddMacroInstanceNode(UEdGraph* Graph, UEdGraph* MacroGraph)
	{
		UK2Node_MacroInstance* Node = NewObject<UK2Node_MacroInstance>(Graph);
		Node->SetMacroGraph(MacroGraph);
		Graph->AddNode(Node, false, false);
		Node->CreateNewGuid();
		return Node;
	}

	static UK2Node_CallFunction* AddExternalCallFunctionNode(UEdGraph* Graph, UFunction* Function)
	{
		UK2Node_CallFunction* Node = NewObject<UK2Node_CallFunction>(Graph);
		if (Function)
		{
			Node->FunctionReference.SetExternalMember(Function->GetFName(), Function->GetOwnerClass());
		}
		Graph->AddNode(Node, false, false);
		Node->CreateNewGuid();
		Node->PostPlacedNewNode();
		Node->AllocateDefaultPins();
		return Node;
	}

	static UK2Node_DynamicCast* AddDynamicCastNode(UEdGraph* Graph)
	{
		UK2Node_DynamicCast* Node = NewObject<UK2Node_DynamicCast>(Graph);
		Node->TargetType = UObject::StaticClass();
		Graph->AddNode(Node, false, false);
		Node->CreateNewGuid();
		Node->PostPlacedNewNode();
		Node->AllocateDefaultPins();
		return Node;
	}

	static UK2Node_FunctionEntry* AddFunctionEntryWithLocal(UEdGraph* Graph, const FName& LocalVariableName)
	{
		UK2Node_FunctionEntry* Entry = AddNode<UK2Node_FunctionEntry>(Graph);
		Entry->LocalVariables.Add(MakeVariable(LocalVariableName));
		return Entry;
	}
} // namespace ValidatorX::Tests

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXBlueprintValidatorsSmokeTest,
	"ValidatorX.Validators.Blueprint.EmptyBlueprintSmoke",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXBlueprintValidatorsSmokeTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UBlueprint* Blueprint = NewTransientBlueprint(TEXT("ValidatorX_EmptySmokeBlueprint"));
	UMaterial* NonBlueprint = NewTransientMaterial(TEXT("ValidatorX_BlueprintSmokeNonBlueprint"));

	TestEqual(TEXT("BranchCondition empty blueprint is valid"), Validate(NewValidator<UBranchConditionValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("CircularDependency empty blueprint is valid"), Validate(NewValidator<UCircularDependencyValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("DeadBranch empty blueprint is valid"), Validate(NewValidator<UDeadBranchValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("DebugCall empty blueprint is valid"), Validate(NewValidator<UDebugCallValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("DefaultAssignment empty blueprint is valid"), Validate(NewValidator<UDefaultAssignmentValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("EmptyBranch empty blueprint is valid"), Validate(NewValidator<UEmptyBranchValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("EmptyFunction empty blueprint is valid"), Validate(NewValidator<UEmptyFunctionValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("EmptyMacro empty blueprint is valid"), Validate(NewValidator<UEmptyMacroValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("GlobalVariableNeverUsed empty blueprint is valid"), Validate(NewValidator<UGlobalVariableNeverUsedValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("LocalGlobalNameConflict empty blueprint is valid"), Validate(NewValidator<ULocalGlobalNameConflictValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("LocalVariableNeverUsed empty blueprint is valid"), Validate(NewValidator<ULocalVariableNeverUsedValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("LongFunction empty blueprint is valid"), Validate(NewValidator<ULongFunctionValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("TickUsage empty blueprint is valid"), Validate(NewValidator<UTickUsageValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("UnboundEventDispatcher empty blueprint is valid"), Validate(NewValidator<UUnboundEventDispatcherValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("UnhandledCastFailure empty blueprint is valid"), Validate(NewValidator<UUnhandledCastFailureValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("UnusedFunction empty blueprint is valid"), Validate(NewValidator<UUnusedFunctionValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("UnusedMacro empty blueprint is valid"), Validate(NewValidator<UUnusedMacroValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("UnusedNode empty blueprint is valid"), Validate(NewValidator<UUnusedNodeValidator>(), Blueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("Blueprint validators treat non-blueprint assets as valid during loaded validation"), Validate(NewValidator<UBranchConditionValidator>(), NonBlueprint), EDataValidationResult::Valid);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXBranchValidatorsTest,
	"ValidatorX.Validators.Blueprint.BranchValidators",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXBranchValidatorsTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UBlueprint* Blueprint = NewTransientBlueprint(TEXT("ValidatorX_BranchBlueprint"));
	UEdGraph* Graph = AddGraph(Blueprint, Blueprint->UbergraphPages, TEXT("EventGraph"));
	AddNode<UEdGraphNode>(Graph);
	AddNode<UK2Node_IfThenElse>(Graph);

	TestEqual(TEXT("Branch with unlinked condition is invalid"), Validate(NewValidator<UBranchConditionValidator>(), Blueprint), EDataValidationResult::Invalid);
	TestEqual(TEXT("Branch with unlinked Then and Else is invalid"), Validate(NewValidator<UEmptyBranchValidator>(), Blueprint), EDataValidationResult::Invalid);
	TestEqual(TEXT("Branch with no execution logic is dead"), Validate(NewValidator<UDeadBranchValidator>(), Blueprint), EDataValidationResult::Invalid);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXFunctionAndMacroValidatorsTest,
	"ValidatorX.Validators.Blueprint.FunctionsAndMacros",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXFunctionAndMacroValidatorsTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UBlueprint* Blueprint = NewTransientBlueprint(TEXT("ValidatorX_FunctionMacroBlueprint"));
	UEdGraph* EmptyFunction = AddGraph(Blueprint, Blueprint->FunctionGraphs, TEXT("EmptyFunction"));
	AddNode<UK2Node_FunctionEntry>(EmptyFunction);
	AddNode<UK2Node_FunctionResult>(EmptyFunction);

	UEdGraph* EmptyMacro = AddGraph(Blueprint, Blueprint->MacroGraphs, TEXT("EmptyMacro"));
	AddNode<UK2Node_Tunnel>(EmptyMacro);

	TestEqual(TEXT("Function with only entry/result is invalid"), Validate(NewValidator<UEmptyFunctionValidator>(), Blueprint), EDataValidationResult::Invalid);
	TestEqual(TEXT("Macro with only tunnel nodes is invalid"), Validate(NewValidator<UEmptyMacroValidator>(), Blueprint), EDataValidationResult::Invalid);
	TestEqual(TEXT("Unused function graph is invalid"), Validate(NewValidator<UUnusedFunctionValidator>(), Blueprint), EDataValidationResult::Invalid);
	TestEqual(TEXT("Unused macro graph is invalid"), Validate(NewValidator<UUnusedMacroValidator>(), Blueprint), EDataValidationResult::Invalid);

	UBlueprint* UsedBlueprint = NewTransientBlueprint(TEXT("ValidatorX_UsedFunctionMacroBlueprint"));
	UEdGraph* FunctionGraph = AddGraph(UsedBlueprint, UsedBlueprint->FunctionGraphs, TEXT("UsedFunction"));
	AddNode<UK2Node_FunctionEntry>(FunctionGraph);
	AddNode<UEdGraphNode>(FunctionGraph);

	UEdGraph* MacroGraph = AddGraph(UsedBlueprint, UsedBlueprint->MacroGraphs, TEXT("UsedMacro"));
	AddNode<UEdGraphNode>(MacroGraph);

	UEdGraph* EventGraph = AddGraph(UsedBlueprint, UsedBlueprint->UbergraphPages, TEXT("EventGraph"));
	AddNamedCallFunctionNode(EventGraph, FunctionGraph->GetFName());
	AddMacroInstanceNode(EventGraph, MacroGraph);

	TestEqual(TEXT("Called function graph is valid for unused-function validator"), Validate(NewValidator<UUnusedFunctionValidator>(), UsedBlueprint), EDataValidationResult::Valid);
	TestEqual(TEXT("Referenced macro graph is valid for unused-macro validator"), Validate(NewValidator<UUnusedMacroValidator>(), UsedBlueprint), EDataValidationResult::Valid);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXLongFunctionValidatorTest,
	"ValidatorX.Validators.Blueprint.LongFunction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXLongFunctionValidatorTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UBlueprint* ValidBlueprint = NewTransientBlueprint(TEXT("ValidatorX_LongFunctionValidBlueprint"));
	UEdGraph* ValidGraph = AddGraph(ValidBlueprint, ValidBlueprint->FunctionGraphs, TEXT("ShortFunction"));
	for (int32 Index = 0; Index < 200; ++Index)
	{
		AddNode<UEdGraphNode>(ValidGraph);
	}
	TestEqual(TEXT("Graph at node limit is valid"), Validate(NewValidator<ULongFunctionValidator>(), ValidBlueprint), EDataValidationResult::Valid);

	UBlueprint* InvalidBlueprint = NewTransientBlueprint(TEXT("ValidatorX_LongFunctionInvalidBlueprint"));
	UEdGraph* InvalidGraph = AddGraph(InvalidBlueprint, InvalidBlueprint->FunctionGraphs, TEXT("LongFunction"));
	for (int32 Index = 0; Index < 201; ++Index)
	{
		AddNode<UEdGraphNode>(InvalidGraph);
	}
	TestEqual(TEXT("Graph above node limit is invalid"), Validate(NewValidator<ULongFunctionValidator>(), InvalidBlueprint), EDataValidationResult::Invalid);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXVariableValidatorsTest,
	"ValidatorX.Validators.Blueprint.VariableValidators",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXVariableValidatorsTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	const FName VarName(TEXT("Flag"));

	UBlueprint* UnusedGlobalBlueprint = NewTransientBlueprint(TEXT("ValidatorX_UnusedGlobalBlueprint"));
	UnusedGlobalBlueprint->NewVariables.Add(MakeVariable(VarName));
	TestEqual(TEXT("Unused global variable is invalid"), Validate(NewValidator<UGlobalVariableNeverUsedValidator>(), UnusedGlobalBlueprint), EDataValidationResult::Invalid);

	UBlueprint* UsedGlobalBlueprint = NewTransientBlueprint(TEXT("ValidatorX_UsedGlobalBlueprint"));
	UsedGlobalBlueprint->NewVariables.Add(MakeVariable(VarName));
	UEdGraph* UsedGraph = AddGraph(UsedGlobalBlueprint, UsedGlobalBlueprint->UbergraphPages, TEXT("EventGraph"));
	UK2Node_VariableGet* VarGet = AddNode<UK2Node_VariableGet>(UsedGraph);
	VarGet->VariableReference.SetSelfMember(VarName);
	TestEqual(TEXT("Referenced global variable is valid"), Validate(NewValidator<UGlobalVariableNeverUsedValidator>(), UsedGlobalBlueprint), EDataValidationResult::Valid);

	UBlueprint* LocalBlueprint = NewTransientBlueprint(TEXT("ValidatorX_LocalBlueprint"));
	UEdGraph* LocalFunction = AddGraph(LocalBlueprint, LocalBlueprint->FunctionGraphs, TEXT("LocalFunction"));
	AddFunctionEntryWithLocal(LocalFunction, VarName);
	TestEqual(TEXT("Unused local variable is invalid"), Validate(NewValidator<ULocalVariableNeverUsedValidator>(), LocalBlueprint), EDataValidationResult::Invalid);

	UK2Node_VariableSet* LocalSet = AddNode<UK2Node_VariableSet>(LocalFunction);
	LocalSet->VariableReference.SetSelfMember(VarName);
	TestEqual(TEXT("Referenced local variable is valid"), Validate(NewValidator<ULocalVariableNeverUsedValidator>(), LocalBlueprint), EDataValidationResult::Valid);

	UBlueprint* ConflictBlueprint = NewTransientBlueprint(TEXT("ValidatorX_LocalGlobalConflictBlueprint"));
	ConflictBlueprint->NewVariables.Add(MakeVariable(VarName));
	UEdGraph* ConflictFunction = AddGraph(ConflictBlueprint, ConflictBlueprint->FunctionGraphs, TEXT("ConflictFunction"));
	AddFunctionEntryWithLocal(ConflictFunction, VarName);
	TestEqual(TEXT("Local/global name conflict is invalid"), Validate(NewValidator<ULocalGlobalNameConflictValidator>(), ConflictBlueprint), EDataValidationResult::Invalid);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXEventAndCallValidatorsTest,
	"ValidatorX.Validators.Blueprint.EventAndCallValidators",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXEventAndCallValidatorsTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UBlueprint* Blueprint = NewTransientBlueprint(TEXT("ValidatorX_EventCallBlueprint"));
	UEdGraph* Graph = AddGraph(Blueprint, Blueprint->UbergraphPages, TEXT("EventGraph"));

	UK2Node_CallFunction* DebugCall = AddNamedCallFunctionNode(Graph, TEXT("PrintString"));
	TestEqual(TEXT("PrintString call is invalid"), Validate(NewValidator<UDebugCallValidator>(), Blueprint), EDataValidationResult::Invalid);

	UK2Node_Event* TickEvent = AddNode<UK2Node_Event>(Graph);
	TickEvent->CustomFunctionName = TEXT("ReceiveTick");
	UEdGraphPin* ThenPin = TickEvent->FindPin(UEdGraphSchema_K2::PN_Then);
	if (!ThenPin)
	{
		ThenPin = AddPin(TickEvent, EGPD_Output, UEdGraphSchema_K2::PN_Then, UEdGraphSchema_K2::PC_Exec);
	}
	UEdGraphNode* TickTarget = AddNode<UEdGraphNode>(Graph);
	UEdGraphPin* TickTargetExec = AddPin(TickTarget, EGPD_Input, UEdGraphSchema_K2::PN_Execute, UEdGraphSchema_K2::PC_Exec);
	LinkPins(ThenPin, TickTargetExec);
	TestEqual(TEXT("Connected Event Tick is invalid"), Validate(NewValidator<UTickUsageValidator>(), Blueprint), EDataValidationResult::Invalid);

	UK2Node_DynamicCast* DynamicCast = AddDynamicCastNode(Graph);
	if (UEdGraphPin* SuccessPin = DynamicCast->GetValidCastPin())
	{
		UEdGraphNode* CastTarget = AddNode<UEdGraphNode>(Graph);
		UEdGraphPin* CastTargetExec = AddPin(CastTarget, EGPD_Input, UEdGraphSchema_K2::PN_Execute, UEdGraphSchema_K2::PC_Exec);
		LinkPins(SuccessPin, CastTargetExec);
	}
	TestEqual(TEXT("Dynamic cast with success path and no failure path is invalid"), Validate(NewValidator<UUnhandledCastFailureValidator>(), Blueprint), EDataValidationResult::Invalid);

	TestNotNull(TEXT("Debug call node was created"), DebugCall);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXExpensiveCallsInTickValidatorTest,
	"ValidatorX.Validators.Blueprint.ExpensiveCallsInTick",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXExpensiveCallsInTickValidatorTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;
	UValidatorXProjectSettings* Settings = GetMutableDefault<UValidatorXProjectSettings>();
	const TGuardValue<decltype(Settings->SeverityOverrides)> RestoreSeverity(Settings->SeverityOverrides, {});
	UExpensiveCallsInTickValidator* Validator = NewValidator<UExpensiveCallsInTickValidator>();
	UBlueprint* Blueprint = NewTransientBlueprint(TEXT("ValidatorX_ExpensiveTickBlueprint"));
	Blueprint->ParentClass = AActor::StaticClass();
	UEdGraph* Graph = AddGraph(Blueprint, Blueprint->UbergraphPages, TEXT("EventGraph"));

	auto AddEvent = [Graph](const FName Name, bool bOverride = true)
	{
		UK2Node_Event* Event = NewObject<UK2Node_Event>(Graph);
		Event->EventReference.SetExternalMember(Name, AActor::StaticClass());
		Event->CustomFunctionName = Name;
		Event->bOverrideFunction = bOverride;
		Graph->AddNode(Event, false, false);
		Event->CreateNewGuid();
		AddPin(Event, EGPD_Output, UEdGraphSchema_K2::PN_Then, UEdGraphSchema_K2::PC_Exec);
		return Event;
	};

	auto AddQuery = [Graph](const FName Name)
	{
		return AddExternalCallFunctionNode(Graph, UGameplayStatics::StaticClass()->FindFunctionByName(Name));
	};

	UK2Node_Event* Tick = AddEvent(TEXT("ReceiveTick"));
	UK2Node_Event* BeginPlay = AddEvent(TEXT("ReceiveBeginPlay"));
	UK2Node_Event* CustomTick = AddEvent(TEXT("ReceiveTick"), false);
	UK2Node_CallFunction* ClassQuery = AddQuery(GET_FUNCTION_NAME_CHECKED(UGameplayStatics, GetAllActorsOfClass));
	UK2Node_CallFunction* TagQuery = AddQuery(GET_FUNCTION_NAME_CHECKED(UGameplayStatics, GetAllActorsWithTag));
	UK2Node_CallFunction* InterfaceQuery = AddQuery(GET_FUNCTION_NAME_CHECKED(UGameplayStatics, GetAllActorsWithInterface));
	UK2Node_CallFunction* OtherQuery = AddQuery(GET_FUNCTION_NAME_CHECKED(UGameplayStatics, GetAllActorsOfClass));
	UK2Node_CallFunction* CustomEventQuery = AddQuery(GET_FUNCTION_NAME_CHECKED(UGameplayStatics, GetAllActorsWithTag));
	UK2Node_CallFunction* SafeCall = AddExternalCallFunctionNode(Graph, UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("PrintString")));
	UK2Node_CallFunction* Unresolved = AddNamedCallFunctionNode(Graph, TEXT("GetAllActorsOfClass"));
	UEdGraphPin* UnresolvedExec = AddPin(Unresolved, EGPD_Input, UEdGraphSchema_K2::PN_Execute, UEdGraphSchema_K2::PC_Exec);

	LinkPins(BeginPlay->FindPin(UEdGraphSchema_K2::PN_Then), OtherQuery->FindPin(UEdGraphSchema_K2::PN_Execute));
	LinkPins(CustomTick->FindPin(UEdGraphSchema_K2::PN_Then), CustomEventQuery->FindPin(UEdGraphSchema_K2::PN_Execute));
	LinkPins(Tick->FindPin(UEdGraphSchema_K2::PN_Then), SafeCall->FindPin(UEdGraphSchema_K2::PN_Execute));
	LinkPins(SafeCall->FindPin(UEdGraphSchema_K2::PN_Then), UnresolvedExec);
	FDataValidationContext CleanContext;
	TestEqual(TEXT("Safe Tick, unresolved same-name call, disconnected queries and other events are valid"),
		Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, CleanContext), EDataValidationResult::Valid);
	TestEqual(TEXT("No false positive diagnostics"), CleanContext.GetIssues().Num(), 0);

	LinkPins(Tick->FindPin(UEdGraphSchema_K2::PN_Then), ClassQuery->FindPin(UEdGraphSchema_K2::PN_Execute));
	FDataValidationContext DirectContext;
	TestEqual(TEXT("Actor query reachable from Tick is invalid"),
		Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, DirectContext), EDataValidationResult::Invalid);
	TestEqual(TEXT("One directly reachable actor query"), DirectContext.GetIssues().Num(), 1);
	TestEqual(TEXT("Default diagnostic is a warning"), DirectContext.GetNumWarnings(), 1u);
	if (DirectContext.GetIssues().Num() == 1)
	{
		const TSharedPtr<FTokenizedMessage>& Message = DirectContext.GetIssues()[0].TokenizedMessage;
		bool bHasJumpAction = false;
		if (Message)
		{
			for (const TSharedRef<IMessageToken>& Token : Message->GetMessageTokens())
			{
				bHasJumpAction |= Token->GetType() == EMessageToken::Action && Token->ToText().ToString() == TEXT("Jump to Expensive Call");
			}
		}
		TestTrue(TEXT("Finding includes a navigation action"), bHasJumpAction);
	}

	UK2Node_IfThenElse* Branch = AddNode<UK2Node_IfThenElse>(Graph);
	LinkPins(ClassQuery->FindPin(UEdGraphSchema_K2::PN_Then), Branch->FindPin(UEdGraphSchema_K2::PN_Execute));
	LinkPins(Branch->FindPin(UEdGraphSchema_K2::PN_Then), TagQuery->FindPin(UEdGraphSchema_K2::PN_Execute));
	LinkPins(Branch->FindPin(UEdGraphSchema_K2::PN_Else), InterfaceQuery->FindPin(UEdGraphSchema_K2::PN_Execute));
	LinkPins(TagQuery->FindPin(UEdGraphSchema_K2::PN_Then), InterfaceQuery->FindPin(UEdGraphSchema_K2::PN_Execute));
	LinkPins(InterfaceQuery->FindPin(UEdGraphSchema_K2::PN_Then), Branch->FindPin(UEdGraphSchema_K2::PN_Execute));
	FDataValidationContext BranchContext;
	TestEqual(TEXT("Branch and cyclic graph are invalid"),
		Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, BranchContext), EDataValidationResult::Invalid);
	TestEqual(TEXT("Each of three actor queries reported once despite merge and cycle"), BranchContext.GetIssues().Num(), 3);

	ClassQuery->SetEnabledState(ENodeEnabledState::Disabled);
	FDataValidationContext DisabledContext;
	TestEqual(TEXT("Disabled query is skipped while downstream queries are still reachable"),
		Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, DisabledContext), EDataValidationResult::Invalid);
	TestEqual(TEXT("Disabled query contributes no finding"), DisabledContext.GetIssues().Num(), 2);
	ClassQuery->SetEnabledState(ENodeEnabledState::Enabled);

	Settings->SeverityOverrides.Add(TSoftClassPtr<UValidatorXBase>(Validator->GetClass()), EValidatorXSeverity::Warning);
	FDataValidationContext WarningContext;
	TestEqual(TEXT("Warning policy is non-blocking"),
		Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, WarningContext), EDataValidationResult::Valid);
	TestEqual(TEXT("Warning policy still reports all queries"), WarningContext.GetNumWarnings(), 3u);
	Settings->SeverityOverrides.Add(TSoftClassPtr<UValidatorXBase>(Validator->GetClass()), EValidatorXSeverity::Error);
	FDataValidationContext ErrorContext;
	TestEqual(TEXT("Error policy is blocking"),
		Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, ErrorContext), EDataValidationResult::Invalid);
	TestEqual(TEXT("Error policy changes severity"), ErrorContext.GetNumErrors(), 3u);

	UClass* AITaskClass = LoadObject<UClass>(nullptr, TEXT("/Script/AIModule.BTTask_BlueprintBase"));
	if (TestNotNull(TEXT("AI task Blueprint class exists"), AITaskClass))
	{
		UBlueprint* AIBlueprint = NewTransientBlueprint(TEXT("ValidatorX_AIExpensiveTickBlueprint"));
		AIBlueprint->ParentClass = AITaskClass;
		UEdGraph* AIGraph = AddGraph(AIBlueprint, AIBlueprint->UbergraphPages, TEXT("EventGraph"));
		UK2Node_Event* AITick = NewObject<UK2Node_Event>(AIGraph);
		AITick->EventReference.SetExternalMember(TEXT("ReceiveTickAI"), AITaskClass);
		AITick->bOverrideFunction = true;
		AIGraph->AddNode(AITick, false, false);
		AITick->CreateNewGuid();
		UEdGraphPin* AIThen = AddPin(AITick, EGPD_Output, UEdGraphSchema_K2::PN_Then, UEdGraphSchema_K2::PC_Exec);
		UK2Node_CallFunction* AIQuery = AddExternalCallFunctionNode(AIGraph,
			UGameplayStatics::StaticClass()->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UGameplayStatics, GetAllActorsOfClass)));
		LinkPins(AIThen, AIQuery->FindPin(UEdGraphSchema_K2::PN_Execute));
		FDataValidationContext AIContext;
		TestEqual(TEXT("AI Tick also reports reachable actor queries"),
			Validator->ValidateLoadedAsset_Implementation(MakeAssetData(AIBlueprint), AIBlueprint, AIContext), EDataValidationResult::Invalid);
		TestEqual(TEXT("AI Tick emits one finding"), AIContext.GetIssues().Num(), 1);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXCircularDependencyValidatorTest,
	"ValidatorX.Validators.Blueprint.CircularDependency",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXCircularDependencyValidatorTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UBlueprint* Blueprint = NewTransientBlueprint(TEXT("ValidatorX_CircularDependencyBlueprint"));
	UEdGraph* FunctionA = AddGraph(Blueprint, Blueprint->FunctionGraphs, TEXT("FunctionA"));
	UEdGraph* FunctionB = AddGraph(Blueprint, Blueprint->FunctionGraphs, TEXT("FunctionB"));

	AddNamedCallFunctionNode(FunctionA, FunctionB->GetFName());
	AddNamedCallFunctionNode(FunctionB, FunctionA->GetFName());

	TestEqual(TEXT("Mutual function calls are invalid"), Validate(NewValidator<UCircularDependencyValidator>(), Blueprint), EDataValidationResult::Invalid);

	UBlueprint* Acyclic = NewTransientBlueprint(TEXT("ValidatorX_AcyclicBlueprint"));
	UEdGraph* AcyclicA = AddGraph(Acyclic, Acyclic->FunctionGraphs, TEXT("FunctionA"));
	UEdGraph* AcyclicB = AddGraph(Acyclic, Acyclic->FunctionGraphs, TEXT("FunctionB"));
	AddNamedCallFunctionNode(AcyclicA, AcyclicB->GetFName());
	TestEqual(TEXT("Acyclic function chain is valid"), Validate(NewValidator<UCircularDependencyValidator>(), Acyclic), EDataValidationResult::Valid);

	UBlueprint* External = NewTransientBlueprint(TEXT("ValidatorX_ExternalFunctionBlueprint"));
	UEdGraph* Caller = AddGraph(External, External->FunctionGraphs, TEXT("FunctionA"));
	UEdGraph* LocalPrint = AddGraph(External, External->FunctionGraphs, TEXT("PrintString"));
	AddNamedCallFunctionNode(LocalPrint, Caller->GetFName());
	UFunction* PrintFunction = UKismetSystemLibrary::StaticClass()->FindFunctionByName(GET_FUNCTION_NAME_CHECKED(UKismetSystemLibrary, PrintString));
	if (TestNotNull(TEXT("Engine PrintString function exists"), PrintFunction))
	{
		AddExternalCallFunctionNode(Caller, PrintFunction);
		TestEqual(TEXT("External function with a local graph name is valid"), Validate(NewValidator<UCircularDependencyValidator>(), External), EDataValidationResult::Valid);
	}

	UBlueprint* MacroBlueprint = NewTransientBlueprint(TEXT("ValidatorX_MacroDependencyBlueprint"));
	UEdGraph* MacroCaller = AddGraph(MacroBlueprint, MacroBlueprint->FunctionGraphs, TEXT("FunctionA"));
	UEdGraph* LocalMacro = AddGraph(MacroBlueprint, MacroBlueprint->MacroGraphs, TEXT("SharedMacro"));
	AddNamedCallFunctionNode(LocalMacro, MacroCaller->GetFName());

	UBlueprint* OtherBlueprint = NewTransientBlueprint(TEXT("ValidatorX_OtherMacroBlueprint"));
	UEdGraph* ExternalMacro = AddGraph(OtherBlueprint, OtherBlueprint->MacroGraphs, TEXT("SharedMacro"));
	AddMacroInstanceNode(MacroCaller, ExternalMacro);
	MacroCaller->AddNode(NewObject<UK2Node_MacroInstance>(MacroCaller), false, false);
	TestEqual(TEXT("External and unresolved macros are valid"), Validate(NewValidator<UCircularDependencyValidator>(), MacroBlueprint), EDataValidationResult::Valid);

	AddMacroInstanceNode(MacroCaller, LocalMacro);
	TestEqual(TEXT("Cycle involving a local macro is invalid"), Validate(NewValidator<UCircularDependencyValidator>(), MacroBlueprint), EDataValidationResult::Invalid);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXDispatcherAndUnusedNodeValidatorsTest,
	"ValidatorX.Validators.Blueprint.DispatcherAndUnusedNode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXDispatcherAndUnusedNodeValidatorsTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;

	UBlueprint* DispatcherBlueprint = NewTransientBlueprint(TEXT("ValidatorX_DispatcherBlueprint"));
	DispatcherBlueprint->NewVariables.Add(MakeVariable(TEXT("OnChanged"), UEdGraphSchema_K2::PC_MCDelegate));
	TestEqual(TEXT("Unbound event dispatcher is invalid"), Validate(NewValidator<UUnboundEventDispatcherValidator>(), DispatcherBlueprint), EDataValidationResult::Invalid);

	UBlueprint* UnusedNodeBlueprint = NewTransientBlueprint(TEXT("ValidatorX_UnusedNodeBlueprint"));
	UEdGraph* Graph = AddGraph(UnusedNodeBlueprint, UnusedNodeBlueprint->UbergraphPages, TEXT("EventGraph"));
	AddExternalCallFunctionNode(Graph, UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("PrintString")));
	TestEqual(TEXT("Unlinked call function node is invalid as unused node"), Validate(NewValidator<UUnusedNodeValidator>(), UnusedNodeBlueprint), EDataValidationResult::Invalid);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXUnusedSequencePinsTest,
	"ValidatorX.Validators.Blueprint.UnusedSequencePins",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXUnusedSequencePinsTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;
	UUnusedNodeValidator* BlueprintValidator = NewValidator<UUnusedNodeValidator>();
	UUnusedAnimNodeValidator* AnimValidator = NewValidator<UUnusedAnimNodeValidator>();
	UValidatorXProjectSettings* Settings = GetMutableDefault<UValidatorXProjectSettings>();
	const TGuardValue<decltype(Settings->SeverityOverrides)> RestoreSeverity(Settings->SeverityOverrides, {});
	const TGuardValue<decltype(Settings->IgnoredFolders)> RestoreFolders(Settings->IgnoredFolders, {});
	const TGuardValue<decltype(Settings->IgnoredAssets)> RestoreAssets(Settings->IgnoredAssets, {});

	UAnimBlueprint* AnimBlueprint = NewObject<UAnimBlueprint>(GetTransientPackage());
	AnimBlueprint->ParentClass = UAnimInstance::StaticClass();

	UBlueprint* OrdinaryBlueprint = NewTransientBlueprint();
	FDataValidationContext FilterContext;
	TestEqual(TEXT("Ordinary category"), BlueprintValidator->GetTypeValidator(), FString(TEXT("Blueprint")));
	TestEqual(TEXT("Animation category"), AnimValidator->GetTypeValidator(), FString(TEXT("Animation Blueprint")));
	TestFalse(TEXT("Ordinary rule rejects AnimBlueprint"), BlueprintValidator->CanValidateAsset_Implementation(MakeAssetData(AnimBlueprint), AnimBlueprint, FilterContext));
	TestFalse(TEXT("Animation rule rejects ordinary Blueprint"), AnimValidator->CanValidateAsset_Implementation(MakeAssetData(OrdinaryBlueprint), OrdinaryBlueprint, FilterContext));

	UValidatorXDeveloperSettings* Preferences = GetMutableDefault<UValidatorXDeveloperSettings>();
	const bool bOriginalBlueprint = Preferences->IsValidatorEnabled(BlueprintValidator->GetClass());
	const bool bOriginalAnim = Preferences->IsValidatorEnabled(AnimValidator->GetClass());
	Preferences->SetValidatorEnabled(BlueprintValidator->GetClass(), true);
	Preferences->SetValidatorEnabled(AnimValidator->GetClass(), false);
	TestTrue(TEXT("Ordinary rule enabled"), BlueprintValidator->IsEnabled());
	TestFalse(TEXT("Animation rule independently disabled"), AnimValidator->IsEnabled());
	Preferences->SetValidatorEnabled(BlueprintValidator->GetClass(), false);
	Preferences->SetValidatorEnabled(AnimValidator->GetClass(), true);
	TestFalse(TEXT("Ordinary rule independently disabled"), BlueprintValidator->IsEnabled());
	TestTrue(TEXT("Animation rule enabled"), AnimValidator->IsEnabled());
	Preferences->SetValidatorEnabled(BlueprintValidator->GetClass(), bOriginalBlueprint);
	Preferences->SetValidatorEnabled(AnimValidator->GetClass(), bOriginalAnim);

	for (UBlueprint* Blueprint : { OrdinaryBlueprint, static_cast<UBlueprint*>(AnimBlueprint) })
	{
		UUnusedNodeValidator* Validator = Blueprint == AnimBlueprint ? static_cast<UUnusedNodeValidator*>(AnimValidator) : BlueprintValidator;
		UEdGraph* Graph = AddGraph(Blueprint, Blueprint->UbergraphPages, TEXT("EventGraph"));
		Graph->Schema = UEdGraphSchema_K2::StaticClass();
		UK2Node_ExecutionSequence* Sequence = AddNode<UK2Node_ExecutionSequence>(Graph);
		Sequence->NodePosX = 500;
		Sequence->NodePosY = 500;

		UEdGraphNode* Source = AddNode<UEdGraphNode>(Graph);
		UEdGraphPin* SourceExec = AddPin(Source, EGPD_Output, UEdGraphSchema_K2::PN_Then, UEdGraphSchema_K2::PC_Exec);
		UEdGraphPin* SequenceInput = Sequence->FindPin(UEdGraphSchema_K2::PN_Execute);
		UEdGraphPin* FirstOutput = Sequence->GetThenPinGivenIndex(0);
		UEdGraphPin* SecondOutput = Sequence->GetThenPinGivenIndex(1);
		if (!TestNotNull(TEXT("Sequence input"), SequenceInput) || !TestNotNull(TEXT("First Sequence output"), FirstOutput)
			|| !TestNotNull(TEXT("Second Sequence output"), SecondOutput))
		{
			return false;
		}

		UEdGraphNode* Target = AddNode<UEdGraphNode>(Graph);
		UEdGraphPin* TargetExec = AddPin(Target, EGPD_Input, UEdGraphSchema_K2::PN_Execute, UEdGraphSchema_K2::PC_Exec);
		LinkPins(SourceExec, SequenceInput);
		LinkPins(SecondOutput, TargetExec);
		FDataValidationContext Context;
		TestTrue(TEXT("Shared validator accepts asset"), Validator->CanValidateAsset_Implementation(MakeAssetData(Blueprint), Blueprint, Context));
		TestEqual(TEXT("One disconnected Sequence output is reported"),
			Validator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, Context), EDataValidationResult::Invalid);
		TestEqual(TEXT("One warning per Sequence"), Context.GetIssues().Num(), 1);
		TestEqual(TEXT("Default warning severity"), Context.GetNumWarnings(), 1u);
		if (!Context.GetIssues().IsEmpty())
		{
			const TSharedPtr<FTokenizedMessage>& Message = Context.GetIssues()[0].TokenizedMessage;
			TestTrue(TEXT("Warning names the disconnected pin"), Message.IsValid() && Message->ToText().ToString().Contains(FirstOutput->PinName.ToString()));
			bool bHasJumpAction = false;
			if (Message)
			{
				for (const TSharedRef<IMessageToken>& Token : Message->GetMessageTokens())
				{
					bHasJumpAction |= Token->GetType() == EMessageToken::Action && Token->ToText().ToString() == TEXT("Jump to Sequence");
				}
			}
			TestTrue(TEXT("Sequence finding offers navigation"), bHasJumpAction);
		}

		UEdGraphNode_Comment* Comment = AddNode<UEdGraphNode_Comment>(Graph);
		Comment->NodePosX = 450;
		Comment->NodePosY = 450;
		Comment->NodeWidth = 350;
		Comment->NodeHeight = 350;
		TestEqual(TEXT("Sequence inside comment is exempt"), Validate(Validator, Blueprint), EDataValidationResult::Valid);

		Sequence->NodePosX = 900;
		UEdGraphNode* OtherTarget = AddNode<UEdGraphNode>(Graph);
		LinkPins(FirstOutput, AddPin(OtherTarget, EGPD_Input, UEdGraphSchema_K2::PN_Execute, UEdGraphSchema_K2::PC_Exec));
		AddPin(Sequence, EGPD_Output, TEXT("HiddenExec"), UEdGraphSchema_K2::PC_Exec)->bHidden = true;
		AddPin(Sequence, EGPD_Output, TEXT("OrphanedExec"), UEdGraphSchema_K2::PC_Exec)->bOrphanedPin = true;
		AddPin(Sequence, EGPD_Input, TEXT("DefaultValue"), UEdGraphSchema_K2::PC_Boolean);
		TestEqual(TEXT("Connected Sequence ignores hidden, orphaned and data pins"), Validate(Validator, Blueprint), EDataValidationResult::Valid);

		if (Blueprint == AnimBlueprint)
		{
			Settings->SeverityOverrides.Add(AnimValidator->GetClass(), EValidatorXSeverity::Error);
			Settings->SeverityOverrides.Add(BlueprintValidator->GetClass(), EValidatorXSeverity::Warning);
			FirstOutput->BreakAllPinLinks();
			FDataValidationContext SeverityContext;
			TestEqual(TEXT("Animation rule severity is independent"),
				AnimValidator->ValidateLoadedAsset_Implementation(MakeAssetData(Blueprint), Blueprint, SeverityContext), EDataValidationResult::Invalid);
			TestEqual(TEXT("Animation rule reports error"), SeverityContext.GetNumErrors(), 1u);
			LinkPins(FirstOutput, OtherTarget->FindPin(UEdGraphSchema_K2::PN_Execute));
			Settings->SeverityOverrides.Reset();
		}
		SequenceInput->BreakAllPinLinks();
		TestEqual(TEXT("Disconnected Sequence input is reported"), Validate(Validator, Blueprint), EDataValidationResult::Invalid);
		LinkPins(SourceExec, SequenceInput);

		UK2Node_CallFunction* Print = AddExternalCallFunctionNode(Graph, UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("PrintString")));
		Print->NodePosX = 900;
		Print->NodePosY = 500;
		TestEqual(TEXT("Disconnected Print String is reported in shared validator"), Validate(Validator, Blueprint), EDataValidationResult::Invalid);
		Print->NodePosX = 500;
		TestEqual(TEXT("Commented Print String is exempt"), Validate(Validator, Blueprint), EDataValidationResult::Valid);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FValidatorXSharedAnimGraphRulesTest,
	"ValidatorX.Validators.AnimationBlueprint.SharedGraphRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FValidatorXSharedAnimGraphRulesTest::RunTest(const FString& Parameters)
{
	using namespace ValidatorX::Tests;
	UValidatorXProjectSettings* Settings = GetMutableDefault<UValidatorXProjectSettings>();
	const TGuardValue<decltype(Settings->SeverityOverrides)> RestoreSeverity(Settings->SeverityOverrides, {});
	const TGuardValue<decltype(Settings->IgnoredFolders)> RestoreFolders(Settings->IgnoredFolders, {});
	const TGuardValue<decltype(Settings->IgnoredAssets)> RestoreAssets(Settings->IgnoredAssets, {});

	UBlueprint* Ordinary = NewTransientBlueprint();
	UAnimBlueprint* Animation = NewObject<UAnimBlueprint>(GetTransientPackage());
	Animation->ParentClass = UAnimInstance::StaticClass();

	UAnimBranchConditionValidator* BranchCondition = NewValidator<UAnimBranchConditionValidator>();
	UAnimEmptyBranchValidator* EmptyBranch = NewValidator<UAnimEmptyBranchValidator>();
	UAnimDebugCallValidator* DebugCall = NewValidator<UAnimDebugCallValidator>();
	UAnimUnhandledCastFailureValidator* CastFailure = NewValidator<UAnimUnhandledCastFailureValidator>();

	const TPair<UValidatorXBase*, UValidatorXBase*> Pairs[] = {
		{ NewValidator<UBranchConditionValidator>(), BranchCondition },
		{ NewValidator<UEmptyBranchValidator>(), EmptyBranch },
		{ NewValidator<UDebugCallValidator>(), DebugCall },
		{ NewValidator<UUnhandledCastFailureValidator>(), CastFailure }
	};

	UValidatorXDeveloperSettings* Preferences = GetMutableDefault<UValidatorXDeveloperSettings>();
	for (const auto& Pair : Pairs)
	{
		UValidatorXBase* Base = Pair.Key;
		UValidatorXBase* Anim = Pair.Value;
		const FString Label = Anim->GetClass()->GetName();
		FDataValidationContext FilterContext;
		TestEqual(Label + TEXT(": ordinary category"), Base->GetTypeValidator(), FString(TEXT("Blueprint")));
		TestEqual(Label + TEXT(": animation category"), Anim->GetTypeValidator(), FString(TEXT("Animation Blueprint")));
		TestTrue(Label + TEXT(": ordinary rule accepts Blueprint"), Base->CanValidateAsset_Implementation(MakeAssetData(Ordinary), Ordinary, FilterContext));
		TestFalse(Label + TEXT(": ordinary rule rejects AnimBlueprint"), Base->CanValidateAsset_Implementation(MakeAssetData(Animation), Animation, FilterContext));
		TestTrue(Label + TEXT(": animation rule accepts AnimBlueprint"), Anim->CanValidateAsset_Implementation(MakeAssetData(Animation), Animation, FilterContext));
		TestFalse(Label + TEXT(": animation rule rejects Blueprint"), Anim->CanValidateAsset_Implementation(MakeAssetData(Ordinary), Ordinary, FilterContext));
		TestFalse(Label + TEXT(": null rejected"), Anim->CanValidateAsset_Implementation(FAssetData(), nullptr, FilterContext));
		const FAssetData Excluded(FName(TEXT("/Game/Excluded/ABP_Test")), FName(TEXT("/Game/Excluded")), FName(TEXT("ABP_Test")), UAnimBlueprint::StaticClass()->GetClassPathName());
		Settings->IgnoredFolders.AddDefaulted_GetRef().Path = TEXT("/Game/Excluded");
		TestFalse(Label + TEXT(": project exclusion honored"), Anim->CanValidateAsset_Implementation(Excluded, Animation, FilterContext));
		Settings->IgnoredFolders.Reset();

		const bool bBaseEnabled = Preferences->IsValidatorEnabled(Base->GetClass());
		const bool bAnimEnabled = Preferences->IsValidatorEnabled(Anim->GetClass());
		Preferences->SetValidatorEnabled(Base->GetClass(), true);
		Preferences->SetValidatorEnabled(Anim->GetClass(), false);
		TestTrue(Label + TEXT(": ordinary rule enabled"), Base->IsEnabled());
		TestFalse(Label + TEXT(": animation rule independently disabled"), Anim->IsEnabled());
		Preferences->SetValidatorEnabled(Base->GetClass(), false);
		Preferences->SetValidatorEnabled(Anim->GetClass(), true);
		TestFalse(Label + TEXT(": ordinary rule independently disabled"), Base->IsEnabled());
		TestTrue(Label + TEXT(": animation rule enabled"), Anim->IsEnabled());
		Preferences->SetValidatorEnabled(Base->GetClass(), bBaseEnabled);
		Preferences->SetValidatorEnabled(Anim->GetClass(), bAnimEnabled);
		TestEqual(Label + TEXT(": empty Animation Blueprint valid"), Anim->ValidateLoadedAsset(MakeAssetData(Animation), Animation, FilterContext), EDataValidationResult::Valid);
	}

	UEdGraph* EventGraph = AddGraph(Animation, Animation->UbergraphPages, TEXT("EventGraph"));
	EventGraph->Schema = UEdGraphSchema_K2::StaticClass();
	UEdGraph* FunctionGraph = AddGraph(Animation, Animation->FunctionGraphs, TEXT("UpdateAnim"));
	FunctionGraph->Schema = UEdGraphSchema_K2::StaticClass();

	UK2Node_IfThenElse* Branch = AddNode<UK2Node_IfThenElse>(EventGraph);
	UK2Node_CallFunction* Print = AddExternalCallFunctionNode(FunctionGraph, UKismetSystemLibrary::StaticClass()->FindFunctionByName(TEXT("PrintString")));
	UK2Node_DynamicCast* DynamicCast = AddDynamicCastNode(EventGraph);
	UEdGraphPin* Success = DynamicCast->GetValidCastPin();
	UEdGraphPin* Failure = DynamicCast->GetInvalidCastPin();
	if (!TestNotNull(TEXT("Cast success pin"), Success) || !TestNotNull(TEXT("Cast failure pin"), Failure))
	{
		return false;
	}
	LinkPins(Success, AddPin(AddNode<UEdGraphNode>(EventGraph), EGPD_Input, UEdGraphSchema_K2::PN_Execute, UEdGraphSchema_K2::PC_Exec));

	const TCHAR* JumpLabels[] = { TEXT("Jump to Branch"), TEXT("Jump to Branch"), TEXT("Jump to Debug Call"), TEXT("Jump to Dynamic Cast") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Pairs); ++Index)
	{
		const auto& Pair = Pairs[Index];
		const FString Label = Pair.Value->GetClass()->GetName();
		FDataValidationContext Context;
		TestEqual(Label + TEXT(": matching node detected"),
			Pair.Value->ValidateLoadedAsset(MakeAssetData(Animation), Animation, Context), EDataValidationResult::Invalid);
		TestEqual(Label + TEXT(": exactly one finding"), Context.GetIssues().Num(), 1);
		TestEqual(Label + TEXT(": default warning"), Context.GetNumWarnings(), 1u);
		bool bHasJumpAction = false;
		for (const auto& Issue : Context.GetIssues())
		{
			if (Issue.TokenizedMessage)
			{
				for (const TSharedRef<IMessageToken>& Token : Issue.TokenizedMessage->GetMessageTokens())
				{
					bHasJumpAction |= Token->GetType() == EMessageToken::Action && Token->ToText().ToString() == JumpLabels[Index];
				}
			}
		}
		TestTrue(Label + TEXT(": jump action included"), bHasJumpAction);

		Settings->SeverityOverrides.Add(Pair.Key->GetClass(), EValidatorXSeverity::Error);
		Settings->SeverityOverrides.Add(Pair.Value->GetClass(), EValidatorXSeverity::Warning);
		FDataValidationContext WarningContext;
		TestEqual(Label + TEXT(": animation warning is non-blocking"),
			Pair.Value->ValidateLoadedAsset(MakeAssetData(Animation), Animation, WarningContext), EDataValidationResult::Valid);
		TestEqual(Label + TEXT(": animation warning count"), WarningContext.GetNumWarnings(), 1u);
		Settings->SeverityOverrides.Add(Pair.Value->GetClass(), EValidatorXSeverity::Error);
		FDataValidationContext ErrorContext;
		TestEqual(Label + TEXT(": animation error is blocking"),
			Pair.Value->ValidateLoadedAsset(MakeAssetData(Animation), Animation, ErrorContext), EDataValidationResult::Invalid);
		TestEqual(Label + TEXT(": animation error count"), ErrorContext.GetNumErrors(), 1u);
		Settings->SeverityOverrides.Reset();
	}

	UEdGraphNode* ConditionSource = AddNode<UEdGraphNode>(EventGraph);
	LinkPins(AddPin(ConditionSource, EGPD_Output, TEXT("Condition"), UEdGraphSchema_K2::PC_Boolean), Branch->GetConditionPin());
	TestEqual(TEXT("Connected branch condition is valid"), Validate(BranchCondition, Animation), EDataValidationResult::Valid);
	LinkPins(Branch->GetThenPin(), AddPin(AddNode<UEdGraphNode>(EventGraph), EGPD_Input, UEdGraphSchema_K2::PN_Execute, UEdGraphSchema_K2::PC_Exec));
	TestEqual(TEXT("One connected branch output is enough"), Validate(EmptyBranch, Animation), EDataValidationResult::Valid);
	FunctionGraph->RemoveNode(Print);
	AddNamedCallFunctionNode(FunctionGraph, TEXT("NotADebugFunction"));
	TestEqual(TEXT("Ordinary function is not a debug call"), Validate(DebugCall, Animation), EDataValidationResult::Valid);
	LinkPins(Failure, AddPin(AddNode<UEdGraphNode>(EventGraph), EGPD_Input, UEdGraphSchema_K2::PN_Execute, UEdGraphSchema_K2::PC_Exec));
	TestEqual(TEXT("Handled cast is valid"), Validate(CastFailure, Animation), EDataValidationResult::Valid);
	return true;
}

#endif
