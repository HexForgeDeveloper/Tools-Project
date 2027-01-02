// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Validators/UnusedNodeValidator.h"
#include "Engine/Blueprint.h"
#include "Animation/AnimBlueprint.h"

#include "K2Node.h"
#include "K2Node_CallFunction.h"
#include "K2Node_Variable.h"
#include "K2Node_Event.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_MacroInstance.h"
#include "EdGraphNode_Comment.h"

#include "Misc/DataValidation.h"

#include "BlueprintEditorModule.h"
#include "GraphEditor.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Library/BPUtilsNodeFunctionLibrary.h"
#include "Validation/BlueprintValidatorActionHelpers.h"

UUnusedNodeValidator::UUnusedNodeValidator()
{
}

bool UUnusedNodeValidator::CanValidateAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& InContext) const
{
	return InAsset && !InAsset->IsA<UAnimBlueprint>() && Super::CanValidateAsset_Implementation(InAssetData, InAsset, InContext);
}

EDataValidationResult UUnusedNodeValidator::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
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

			TArray<UEdGraphNode_Comment*> CommentNodes;
			for (UEdGraphNode* Node : Graph->Nodes)
			{
				if (UEdGraphNode_Comment* Comment = Cast<UEdGraphNode_Comment>(Node))
				{
					CommentNodes.Add(Comment);
				}
			}

			for (UEdGraphNode* Node : Graph->Nodes)
			{
				if (!Node || Node->IsA<UEdGraphNode_Comment>())
				{
					continue;
				}

				if (UBPUtilsNodeFunctionLibrary::IsNodeInsideComment(Node, CommentNodes))
				{
					continue;
				}

				if (Node->IsA<UK2Node_ExecutionSequence>())
				{
					TArray<FString> DisconnectedPins;
					for (const UEdGraphPin* Pin : Node->Pins)
					{
						if (Pin && !Pin->bHidden && !Pin->bOrphanedPin && Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Exec && Pin->LinkedTo.IsEmpty())
						{
							DisconnectedPins.Add(Pin->PinName.ToString());
						}
					}

					if (!DisconnectedPins.IsEmpty())
					{
						const FText MessageText = FText::Format(
							INVTEXT("Sequence node in Graph '{0}' has unconnected execution pins: {1}."),
							FText::FromString(Graph->GetName()),
							FText::FromString(FString::Join(DisconnectedPins, TEXT(", "))));
						TSharedRef<FTokenizedMessage> Message = AddViolationMessage(Context, EMessageSeverity::Warning, MessageText);
						ValidatorX::Actions::AddJumpToNodeAction(Message, INVTEXT("Jump to Sequence"), Blueprint, Graph, Node);
						bIsError = true;
					}
					continue;
				}

				bool bIsNodeUnused = false;

				if (UK2Node_Event* Event = Cast<UK2Node_Event>(Node))
				{
					bIsNodeUnused = UBPUtilsNodeFunctionLibrary::IsEmptyEvent(Event);
				}
				else if (UK2Node_CallFunction* Function = Cast<UK2Node_CallFunction>(Node))
				{
					bIsNodeUnused = Function->IsNodePure()
						? UBPUtilsNodeFunctionLibrary::IsEmptyPureFunction(Function)
						: UBPUtilsNodeFunctionLibrary::IsEmptyFunctions(Function);
				}
				else if (UK2Node_MacroInstance* Macro = Cast<UK2Node_MacroInstance>(Node))
				{
					bIsNodeUnused = UBPUtilsNodeFunctionLibrary::IsUnusedMacroInstance(Macro);
				}
				else
				{
					bIsNodeUnused = UBPUtilsNodeFunctionLibrary::IsUnusedVariableNode(Node);
				}

				if (bIsNodeUnused)
				{
					const FText MessageText = FText::Format(
						INVTEXT("Node '{0}' in Graph '{1}' appears to be unused."),
						FText::FromString(Node->GetNodeTitle(ENodeTitleType::FullTitle).ToString()),
						FText::FromString(Graph->GetName()));

					TSharedRef<FTokenizedMessage> Message = AddViolationMessage(Context, EMessageSeverity::Warning, MessageText);

					ValidatorX::Actions::AddJumpToNodeAction(
						Message,
						FText::FromString("Jump to graph"),
						Blueprint,
						Graph,
						Node,
						[Node](SGraphEditor& GraphEditor) {
							const bool bHasChain = UBPUtilsNodeFunctionLibrary::HasExecutionOutputConnections(Node);
							const FString Comment = bHasChain ? TEXT("Unused node chain") : TEXT("Unused node");

							Node->NodeComment = Comment;
							Node->bCommentBubbleVisible = true;

							// TODO search Engine Implemetable functions create Comment Node !!!
							// FVector2D Position(Node->NodePosX - 50, Node->NodePosY - 50);
							// FVector2D Size(Node->NodeWidth + 500, Node->NodeHeight + 500);
							// AddCommentNode(Graph, Position, Size, TEXT("Unused node detected"));
							// this idea create comment block for node width/height size

							FNotificationInfo Info(FText::FromString(Comment));
							Info.ExpireDuration = 3.0f;
							Info.bUseThrobber = false;
							Info.bUseSuccessFailIcons = false;
							Info.bFireAndForget = true;
							GraphEditor.AddNotification(Info, true);
						});
					bIsError = true;
				}
			}
		}
	}

	return GetViolationResult();
}
