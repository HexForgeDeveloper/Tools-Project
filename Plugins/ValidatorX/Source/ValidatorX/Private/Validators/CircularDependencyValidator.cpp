// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Validators/CircularDependencyValidator.h"
#include "EdGraph/EdGraph.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CallParentFunction.h"
#include "K2Node_MacroInstance.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Editor/EditorEngine.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "IAssetTools.h"
#include "EdGraphSchema_K2.h"
#include "Misc/DataValidation.h"
#include "BlueprintEditor.h"
#include "Validation/BlueprintValidatorActionHelpers.h"

UEdGraph* UCircularDependencyValidator::FindGraphByName(UBlueprint* Blueprint, const FName& GraphName)
{
	auto FindInArray = [&GraphName](const TArray<UEdGraph*>& Graphs) -> UEdGraph* {
		for (UEdGraph* Graph : Graphs)
		{
			if (Graph && Graph->GetFName() == GraphName)
			{
				return Graph;
			}
		}
		return nullptr;
	};

	if (UEdGraph* Found = FindInArray(Blueprint->FunctionGraphs))
	{
		return Found;
	}

	if (UEdGraph* Found = FindInArray(Blueprint->MacroGraphs))
	{
		return Found;
	}

	return nullptr;
}

UCircularDependencyValidator::UCircularDependencyValidator()
{
}

EDataValidationResult UCircularDependencyValidator::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	bIsError = false;

	if (UBlueprint* const Blueprint = Cast<UBlueprint>(InAsset))
	{
		if (HasCircularDependency(Blueprint, Context))
		{
			bIsError = true;
		}
	}

	return bIsError ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
}

bool UCircularDependencyValidator::HasCircularDependency(UBlueprint* Blueprint, FDataValidationContext& Context)
{
	TMap<FName, TArray<FName>> CallGraph;

	auto CollectGraphCalls = [&](const TArray<UEdGraph*>& Graphs) {
		for (UEdGraph* const Graph : Graphs)
		{
			if (!Graph)
			{
				continue;
			}

			FName ThisGraphName = Graph->GetFName();
			TArray<FName>& Called = CallGraph.FindOrAdd(ThisGraphName);

			for (UEdGraphNode* const Node : Graph->Nodes)
			{
				if (UK2Node_CallFunction* const CallFunction = Cast<UK2Node_CallFunction>(Node))
				{
					// Super calls are not calls to the current Blueprint's implementation.
					if (CallFunction->IsA<UK2Node_CallParentFunction>())
					{
						continue;
					}

					// Self-context references or members owned by this Blueprint may resolve locally.
					// A matching name alone is insufficient: an external function may share that name.
					const FMemberReference& Reference = CallFunction->FunctionReference;
					const UClass* OwnerClass = Reference.GetMemberParentClass();
					const bool bLocalOwner = Reference.IsSelfContext()
						|| (OwnerClass && UBlueprint::GetBlueprintFromClass(OwnerClass) == Blueprint);
					if (!bLocalOwner)
					{
						continue;
					}

					// The target must also exist in FunctionGraphs; inherited/native self calls
					// without a local implementation cannot create an edge.
					const FName FunctionName = Reference.GetMemberName();
					const bool bLocalFunction = Blueprint->FunctionGraphs.ContainsByPredicate(
						[FunctionName](const UEdGraph* FunctionGraph)
						{
							return FunctionGraph && FunctionGraph->GetFName() == FunctionName;
						});

					if (bLocalFunction)
					{
						Called.AddUnique(FunctionName);
					}
				}
				else if (UK2Node_MacroInstance* const Macro = Cast<UK2Node_MacroInstance>(Node))
				{
					// A missing or external macro graph cannot form an edge in this local call graph.
					// Compare graph identity, not its name, to exclude same-named external macros.
					if (UEdGraph* MacroGraph = Macro->GetMacroGraph(); MacroGraph && Blueprint->MacroGraphs.Contains(MacroGraph))
					{
						Called.AddUnique(MacroGraph->GetFName());
					}
				}
			}
		}
	};

	CollectGraphCalls(Blueprint->FunctionGraphs);
	CollectGraphCalls(Blueprint->MacroGraphs);

	// Start a DFS at each local graph so disconnected components are checked as well.
	// Visited and Stack are separate: only a return to the active path proves a cycle.
	for (const auto& Pair : CallGraph)
	{
		const FName& Start = Pair.Key;
		TSet<FName> Visited;
		TSet<FName> Stack;
		TArray<FName> CyclePath;

		if (DetectCycle(Start, CallGraph, Visited, Stack, CyclePath))
		{
			FString CycleStr = FString::JoinBy(CyclePath, TEXT(" - "), [](const FName& Name) { return Name.ToString(); });
			const FText MessageText = FText::FromString(FString::Printf(TEXT("Circular call detected: %s"), *CycleStr));

			TSharedRef<FTokenizedMessage> Message = Context.AddMessage(EMessageSeverity::Error, MessageText);
			if (UEdGraph* TargetGraph = FindGraphByName(Blueprint, CyclePath[0]))
			{
				ValidatorX::Actions::AddJumpToGraphAction(
					Message,
					FText::FromString("Jump to graph"),
					FText::FromString("Opens the first function or macro involved in the circular call"),
					Blueprint,
					TargetGraph);
			}

			return true;
		}
	}

	return false;
}

bool UCircularDependencyValidator::DetectCycle(const FName& StartName, TMap<FName, TArray<FName>>& GraphMap, TSet<FName>& Visited, TSet<FName>& Stack, TArray<FName>& OutCyclePath)
{
	// Revisiting an active ancestor closes a cycle (for example A -> B -> A).
	if (Stack.Contains(StartName))
	{
		OutCyclePath.Add(StartName);
		return true;
	}

	// A previously completed branch is not a cycle merely because another path reaches it.
	if (Visited.Contains(StartName))
	{
		return false;
	}

	Visited.Add(StartName);
	Stack.Add(StartName);

	if (TArray<FName>* CalledList = GraphMap.Find(StartName))
	{
		for (const FName& Next : *CalledList)
		{
			if (DetectCycle(Next, GraphMap, Visited, Stack, OutCyclePath))
			{
				OutCyclePath.Insert(StartName, 0);
				return true;
			}
		}
	}

	// This branch is complete; remove it from the active path but keep it in Visited.
	Stack.Remove(StartName);
	return false;
}
