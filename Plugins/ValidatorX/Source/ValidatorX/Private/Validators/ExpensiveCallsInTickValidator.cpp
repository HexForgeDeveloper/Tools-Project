// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Validators/ExpensiveCallsInTickValidator.h"

#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Engine/Blueprint.h"
#include "K2Node_CallFunction.h"
#include "K2Node_Event.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DataValidation.h"
#include "Validation/BlueprintValidatorActionHelpers.h"

namespace
{
	/** @brief Matches enabled engine Tick overrides rather than custom events with the same name. */
	bool IsExpensiveCallsTickEvent(const UK2Node_Event* EventNode)
	{
		if (!EventNode || !EventNode->bOverrideFunction || !EventNode->IsNodeEnabled())
		{
			return false;
		}

		const FName FunctionName = EventNode->GetFunctionName();
		return FunctionName == TEXT("ReceiveTick") || FunctionName == TEXT("ReceiveTickAI");
	}

	/** @brief Checks the resolved native function, not the node's display label. */
	bool IsExpensiveActorQuery(const UK2Node_CallFunction* CallNode)
	{
		if (!CallNode || !CallNode->IsNodeEnabled())
		{
			return false;
		}

		// Only native GameplayStatics calls can match; avoid resolving unrelated or incomplete self references.
		if (CallNode->FunctionReference.GetMemberParentClass() != UGameplayStatics::StaticClass())
		{
			return false;
		}

		const UFunction* Function = CallNode->GetTargetFunction();
		if (!Function || Function->GetOwnerClass() != UGameplayStatics::StaticClass())
		{
			return false;
		}

		const FName Name = Function->GetFName();
		return Name == GET_FUNCTION_NAME_CHECKED(UGameplayStatics, GetAllActorsOfClass)
			|| Name == GET_FUNCTION_NAME_CHECKED(UGameplayStatics, GetAllActorsWithTag)
			|| Name == GET_FUNCTION_NAME_CHECKED(UGameplayStatics, GetAllActorsWithInterface);
	}

	/** @brief Queues unvisited execution successors belonging to the current graph. */
	void QueueTickExecutionSuccessors(const UEdGraphPin* Pin, const UEdGraph* Graph, TSet<UEdGraphNode*>& Visited, TArray<UEdGraphNode*>& Pending)
	{
		if (!Pin || Pin->Direction != EGPD_Output || Pin->PinType.PinCategory != UEdGraphSchema_K2::PC_Exec)
		{
			return;
		}

		for (const UEdGraphPin* LinkedPin : Pin->LinkedTo)
		{
			if (!LinkedPin || LinkedPin->Direction != EGPD_Input || LinkedPin->PinType.PinCategory != UEdGraphSchema_K2::PC_Exec)
			{
				continue;
			}

			UEdGraphNode* NextNode = LinkedPin->GetOwningNode();
			if (NextNode && NextNode->GetGraph() == Graph && !Visited.Contains(NextNode))
			{
				Visited.Add(NextNode);
				Pending.Add(NextNode);
			}
		}
	}
} // namespace

EDataValidationResult UExpensiveCallsInTickValidator::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	bIsError = false;

	if (UBlueprint* Blueprint = Cast<UBlueprint>(InAsset))
	{
		TArray<UEdGraph*> AllGraphs;
		Blueprint->GetAllGraphs(AllGraphs);

		for (UEdGraph* Graph : AllGraphs)
		{
			if (!Graph)
			{
				continue;
			}

			TSet<UEdGraphNode*> Visited;
			TArray<UEdGraphNode*> Pending;

			for (UEdGraphNode* Node : Graph->Nodes)
			{
				const UK2Node_Event* EventNode = Cast<UK2Node_Event>(Node);
				if (IsExpensiveCallsTickEvent(EventNode))
				{
					Visited.Add(Node);
					QueueTickExecutionSuccessors(EventNode->FindPin(UEdGraphSchema_K2::PN_Then), Graph, Visited, Pending);
				}
			}

			while (!Pending.IsEmpty())
			{
				UEdGraphNode* Node = Pending.Pop();
				UK2Node_CallFunction* CallNode = Cast<UK2Node_CallFunction>(Node);
				if (IsExpensiveActorQuery(CallNode))
				{
					const FText MessageText = FText::Format(
						INVTEXT("Potentially expensive call '{0}' reachable from Tick in Blueprint '{1}' graph '{2}'. Consider caching actor references or using event-driven updates."),
						FText::FromName(CallNode->GetFunctionName()),
						FText::FromString(Blueprint->GetName()),
						FText::FromString(Graph->GetName()));

					TSharedRef<FTokenizedMessage> Message = AddViolationMessage(Context, EMessageSeverity::Warning, MessageText);
					ValidatorX::Actions::AddJumpToNodeAction(Message, INVTEXT("Jump to Expensive Call"), Blueprint, Graph, CallNode);
					bIsError = true;
				}

				// Disabled impure nodes can be bypassed by the compiler; keep examining downstream execution.
				for (const UEdGraphPin* Pin : Node->Pins)
				{
					QueueTickExecutionSuccessors(Pin, Graph, Visited, Pending);
				}
			}
		}
	}

	return GetViolationResult();
}
