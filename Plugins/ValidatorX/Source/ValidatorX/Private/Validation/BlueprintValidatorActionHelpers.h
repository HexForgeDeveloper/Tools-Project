#pragma once

#include "CoreMinimal.h"

class FTokenizedMessage;
class FBlueprintEditor;
class SGraphEditor;
class UBlueprint;
class UEdGraph;
class UEdGraphNode;
class UAssetEditorSubsystem;
class UObject;

/**
 * @brief Shared validation-message actions and editor navigation helpers.
 */
namespace ValidatorX::Actions
{
	/**
	 * @brief Requests opening an asset in its editor.
	 * @param Asset Asset to open; null is rejected.
	 * @return Asset editor subsystem if available, or nullptr.
	 */
	VALIDATORX_API UAssetEditorSubsystem* OpenAsset(UObject* Asset);
	/**
	 * @brief Finds an existing Blueprint editor instance.
	 * @param Blueprint Blueprint asset.
	 * @param bFocusIfOpen Whether to focus the existing editor.
	 * @return Existing Blueprint editor, or nullptr.
	 */
	VALIDATORX_API FBlueprintEditor* FindBlueprintEditor(UBlueprint* Blueprint, bool bFocusIfOpen = false);
	/**
	 * @brief Requests opening the Blueprint and finds its editor.
	 * @param Blueprint Blueprint asset.
	 * @param bFocusIfOpen Whether to focus the existing editor.
	 * @return Blueprint editor if available, or nullptr.
	 */
	VALIDATORX_API FBlueprintEditor* OpenBlueprintEditor(UBlueprint* Blueprint, bool bFocusIfOpen = false);

	/**
	 * @brief Appends a clickable message action without a tooltip.
	 * @param Message Validation message receiving the action token.
	 * @param ActionText Visible action label.
	 * @param Action Delegate invoked when the token is activated.
	 */
	VALIDATORX_API void AddAction(const TSharedRef<FTokenizedMessage>& Message, const FText& ActionText, FSimpleDelegate Action);
	/**
	 * @brief Appends a clickable message action with a tooltip.
	 * @param Message Validation message receiving the action token.
	 * @param ActionText Visible action label.
	 * @param ToolTipText Tooltip shown for the action.
	 * @param Action Delegate invoked when the token is activated.
	 */
	VALIDATORX_API void AddAction(const TSharedRef<FTokenizedMessage>& Message, const FText& ActionText, const FText& ToolTipText, FSimpleDelegate Action);
	/**
	 * @brief Adds an action that requests opening the asset when clicked.
	 * @param Message Validation message receiving the action token.
	 * @param ActionText Visible action label.
	 * @param Asset Target asset; must remain valid while the action is used.
	 */
	VALIDATORX_API void AddOpenAssetAction(const TSharedRef<FTokenizedMessage>& Message, const FText& ActionText, UObject* Asset);
	/**
	 * @brief Adds an action that opens a Blueprint graph.
	 * @param Message Validation message receiving the action token.
	 * @param ActionText Visible action label.
	 * @param Blueprint Blueprint asset.
	 * @param Graph Target graph.
	 */
	VALIDATORX_API void AddJumpToGraphAction(const TSharedRef<FTokenizedMessage>& Message, const FText& ActionText, UBlueprint* Blueprint, UEdGraph* Graph);
	/**
	 * @brief Adds an action that opens a Blueprint graph with a custom tooltip.
	 * @param Message Validation message receiving the action token.
	 * @param ActionText Visible action label.
	 * @param ToolTipText Tooltip shown for the action.
	 * @param Blueprint Blueprint asset.
	 * @param Graph Target graph.
	 */
	VALIDATORX_API void AddJumpToGraphAction(const TSharedRef<FTokenizedMessage>& Message, const FText& ActionText, const FText& ToolTipText, UBlueprint* Blueprint, UEdGraph* Graph);
	/**
	 * @brief Adds an action that selects an item in My Blueprint.
	 * @param Message Validation message receiving the action token.
	 * @param ActionText Visible action label.
	 * @param Blueprint Blueprint asset.
	 * @param ItemName Name of the item to select.
	 */
	VALIDATORX_API void AddJumpToBlueprintItemAction(const TSharedRef<FTokenizedMessage>& Message, const FText& ActionText, UBlueprint* Blueprint, FName ItemName);
	/**
	 * @brief Adds an action that opens a graph and selects a named Blueprint item.
	 * @param Message Validation message receiving the action token.
	 * @param ActionText Visible action label.
	 * @param Blueprint Blueprint asset.
	 * @param Graph Graph to open.
	 * @param ItemName Name of the item to select.
	 */
	VALIDATORX_API void AddJumpToGraphItemAction(const TSharedRef<FTokenizedMessage>& Message, const FText& ActionText, UBlueprint* Blueprint, UEdGraph* Graph, FName ItemName);
	/**
	 * @brief Adds an action that opens the graph and focuses the specified node.
	 * @param Message Validation message receiving the action token.
	 * @param ActionText Visible action label.
	 * @param Blueprint Blueprint asset.
	 * @param Graph Graph containing the node.
	 * @param Node Target node.
	 */
	VALIDATORX_API void AddJumpToNodeAction(const TSharedRef<FTokenizedMessage>& Message, const FText& ActionText, UBlueprint* Blueprint, UEdGraph* Graph, UEdGraphNode* Node);
	/**
	 * @brief Adds a node-navigation action with an optional post-jump callback.
	 * @param Message Validation message receiving the action token.
	 * @param ActionText Visible action label.
	 * @param Blueprint Blueprint asset.
	 * @param Graph Graph containing the node.
	 * @param Node Target node.
	 * @param PostJumpAction Callback invoked after a successful jump with the graph editor.
	 */
	VALIDATORX_API void AddJumpToNodeAction(const TSharedRef<FTokenizedMessage>& Message, const FText& ActionText, UBlueprint* Blueprint, UEdGraph* Graph, UEdGraphNode* Node, TFunction<void(SGraphEditor&)> PostJumpAction);
} // namespace ValidatorX::Actions
