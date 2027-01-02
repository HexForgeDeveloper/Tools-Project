// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Validators/UnreachableAnimStateValidator.h"

#include "Animation/AnimBlueprint.h"
#include "Animation/AnimNode_StateMachine.h"
#include "AnimationStateMachineGraph.h"
#include "AnimGraphNode_StateMachineBase.h"
#include "AnimStateAliasNode.h"
#include "AnimStateConduitNode.h"
#include "AnimStateEntryNode.h"
#include "AnimStateNode.h"
#include "AnimStateTransitionNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Misc/DataValidation.h"
#include "UObject/UnrealType.h"
#include "Validation/BlueprintValidatorActionHelpers.h"

namespace
{
	/** @brief Resolves exactly one local linked endpoint without invoking checked engine pin accessors. */
	UAnimStateNodeBase* GetLinkedState(const UEdGraphPin* Pin, const UAnimationStateMachineGraph* Graph)
	{
		if (!Pin || Pin->LinkedTo.Num() != 1 || !Pin->LinkedTo[0])
		{
			return nullptr;
		}

		UEdGraphPin* LinkedPin = Pin->LinkedTo[0];
		UAnimStateNodeBase* State = Cast<UAnimStateNodeBase>(LinkedPin->GetOwningNode());
		return State && State->GetGraph() == Graph && Graph->Nodes.Contains(State)
			&& LinkedPin->Direction != Pin->Direction && LinkedPin->LinkedTo.Contains(Pin) ? State : nullptr;
	}

	/** @brief UE versions prior to disabled transitions do not expose this optional editor property. */
	bool IsTransitionDisabled(const UAnimStateTransitionNode* Transition)
	{
		const FBoolProperty* DisabledProperty = FindFProperty<FBoolProperty>(UAnimStateTransitionNode::StaticClass(), TEXT("bDisabled"));
		return DisabledProperty && DisabledProperty->GetPropertyValue_InContainer(Transition);
	}

	/** @brief Builds the conservative structural graph; incomplete or ambiguous machines are left to the compiler. */
	bool FindReachableStates(UAnimationStateMachineGraph* Graph, TSet<UAnimStateNodeBase*>& Reachable)
	{
		TSet<UAnimStateNodeBase*> States;
		UAnimStateEntryNode* Entry = nullptr;
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			if (UAnimStateEntryNode* EntryNode = Cast<UAnimStateEntryNode>(Node))
			{
				if (Entry)
				{
					return false;
				}
				Entry = EntryNode;
			}
			else if (UAnimStateNodeBase* State = Cast<UAnimStateNodeBase>(Node))
			{
				if (State->IsA<UAnimStateNode>() || State->IsA<UAnimStateConduitNode>())
				{
					States.Add(State);
				}
			}
		}

		if (!Entry || Entry != Graph->EntryNode || Entry->GetGraph() != Graph)
		{
			return false;
		}

		UAnimStateNodeBase* StartState = GetLinkedState(Entry->FindPin(TEXT("Entry"), EGPD_Output), Graph);
		if (!States.Contains(StartState))
		{
			return false;
		}

		if (StartState->IsA<UAnimStateConduitNode>()
			&& (!Graph->OwnerAnimGraphNode || !Graph->OwnerAnimGraphNode->GetNode().bAllowConduitEntryStates))
		{
			return false;
		}

		TMultiMap<UAnimStateNodeBase*, UAnimStateNodeBase*> Edges;
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			const UAnimStateTransitionNode* Transition = Cast<UAnimStateTransitionNode>(Node);
			if (!Transition || IsTransitionDisabled(Transition))
			{
				continue;
			}

			// The engine reports bidirectional transitions as unsupported; do not infer reachability from them.
			if (Transition->Bidirectional)
			{
				return false;
			}

			UAnimStateNodeBase* PreviousState = GetLinkedState(Transition->FindPin(TEXT("In"), EGPD_Input), Graph);
			UAnimStateNodeBase* NextState = GetLinkedState(Transition->FindPin(TEXT("Out"), EGPD_Output), Graph);
			if (const UAnimStateAliasNode* TargetAlias = Cast<UAnimStateAliasNode>(NextState))
			{
				// The compiler accepts an incoming transition only for a single explicitly aliased animation state.
				const TSet<TWeakObjectPtr<UAnimStateNodeBase>>& AliasedStates = TargetAlias->GetAliasedStates();
				if (TargetAlias->bGlobalAlias || AliasedStates.Num() != 1)
				{
					return false;
				}
				NextState = AliasedStates.CreateConstIterator()->Get();
				if (!NextState || !NextState->IsA<UAnimStateNode>())
				{
					return false;
				}
			}

			if (!PreviousState || !States.Contains(NextState))
			{
				return false;
			}

			if (const UAnimStateAliasNode* SourceAlias = Cast<UAnimStateAliasNode>(PreviousState))
			{
				for (UAnimStateNodeBase* State : States)
				{
					if (SourceAlias->bGlobalAlias || SourceAlias->GetAliasedStates().Contains(State))
					{
						Edges.Add(State, NextState);
					}
				}
			}
			else if (States.Contains(PreviousState))
			{
				Edges.Add(PreviousState, NextState);
			}
			else
			{
				return false;
			}
		}

		TArray<UAnimStateNodeBase*> Pending = { StartState };
		Reachable.Add(StartState);

		while (!Pending.IsEmpty())
		{
			UAnimStateNodeBase* State = Pending.Pop();
			for (auto It = Edges.CreateConstKeyIterator(State); It; ++It)
			{
				UAnimStateNodeBase* NextState = It.Value();
				if (!Reachable.Contains(NextState))
				{
					Reachable.Add(NextState);
					Pending.Add(NextState);
				}
			}
		}

		return true;
	}
} // namespace

EDataValidationResult UUnreachableAnimStateValidator::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	bIsError = false;

	if (UAnimBlueprint* Blueprint = Cast<UAnimBlueprint>(InAsset))
	{
		TArray<UEdGraph*> AllGraphs;
		Blueprint->GetAllGraphs(AllGraphs);
		TSet<UAnimationStateMachineGraph*> CheckedMachines;

		for (UEdGraph* Graph : AllGraphs)
		{
			UAnimationStateMachineGraph* Machine = Cast<UAnimationStateMachineGraph>(Graph);
			if (!Machine || CheckedMachines.Contains(Machine))
			{
				continue;
			}
			CheckedMachines.Add(Machine);

			TSet<UAnimStateNodeBase*> Reachable;
			if (!FindReachableStates(Machine, Reachable))
			{
				continue;
			}

			TSet<UAnimStateNode*> Reported;
			for (UEdGraphNode* Node : Machine->Nodes)
			{
				UAnimStateNode* State = Cast<UAnimStateNode>(Node);
				if (!State || Reachable.Contains(State) || Reported.Contains(State))
				{
					continue;
				}
				Reported.Add(State);

				const FText MessageText = FText::Format(
					INVTEXT("Animation state '{0}' has no structural path from Entry in Animation Blueprint '{1}', state machine '{2}'."),
					FText::FromString(State->GetStateName()),
					FText::FromString(Blueprint->GetName()),
					FText::FromString(Machine->GetName()));

				TSharedRef<FTokenizedMessage> Message = AddViolationMessage(Context, EMessageSeverity::Warning, MessageText);
				ValidatorX::Actions::AddJumpToNodeAction(Message, INVTEXT("Jump to Unreachable State"), Blueprint, Machine, State);
				bIsError = true;
			}
		}
	}

	return GetViolationResult();
}
