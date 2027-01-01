#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BPUtilsNodeFunctionLibrary.generated.h"

class UK2Node_Event;
class UK2Node_IfThenElse;
class UK2Node_VariableGet;
class UK2Node_VariableSet;
class UEdGraphNode_Comment;
class UK2Node_CallFunction;
class UK2Node_MacroInstance;
/**
 * @brief Blueprint graph inspection helpers used by ValidatorX rules.
 * @details Connection-based checks are heuristics rather than execution or project-wide reference analysis.
 */
UCLASS()
class VALIDATORX_API UBPUtilsNodeFunctionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * @brief Appends loaded Blueprint-generated subclasses, excluding the parent itself.
	 * @param ParentClass Base class to search; null is rejected.
	 * @param OutDerived Array to append matching classes to.
	 */
	static void GetDerivedBlueprintClasses(const UClass* ParentClass, TArray<UClass*>& OutDerived);

	/**
	 * @brief Appends matching derived Blueprint classes by loading assets from the Asset Registry.
	 * @param ParentClass Base class to search; null is rejected.
	 * @param OutDerived Array to append matching generated classes to.
	 */
	static void GetDerivedRegistryBlueprintClasses(const UClass* ParentClass, TArray<UClass*>& OutDerived);

	/**
	 * @brief Searches loaded classes first and optionally falls back to the Asset Registry.
	 * @param ParentClass Base class to search.
	 * @param OutDerived Matching classes are appended; registry fallback occurs only if this array remains empty.
	 * @param bSearchAssetRegistry Whether to enable registry fallback.
	 */
	static void GetAllDerivedBlueprintClasses(const UClass* ParentClass, TArray<UClass*>& OutDerived, bool bSearchAssetRegistry = true);

	/**
	 * @brief Checks for an unconnected event output without a connected matching event in loaded child Blueprints.
	 * @param EventNode Event to inspect; null and ghost events are excluded.
	 * @return True when the event matches the empty-event heuristic.
	 */
	static bool IsEmptyEvent(const UK2Node_Event* EventNode);
	/**
	 * @brief Checks whether a call has neither a connected execute input nor a connected return value.
	 * @param EventNode Function call node; null is rejected.
	 * @return True if neither inspected pin is connected.
	 */
	static bool IsEmptyFunctions(const UK2Node_CallFunction* EventNode);
	/**
	 * @brief Checks whether a variable getter has no connected output pin.
	 * @param Node Getter to inspect; null is rejected.
	 * @return True if no output is connected.
	 */
	static bool IsUnusedVariableGet(const UK2Node_VariableGet* Node);
	/**
	 * @brief Checks whether both execution pins of a variable setter are missing or disconnected.
	 * @param Node Setter to inspect; null is rejected.
	 * @return True when neither Execute nor Then is connected.
	 */
	static bool IsUnusedVariableSet(const UK2Node_VariableSet* Node);
	/**
	 * @brief Checks whether a macro instance has no connected pins.
	 * @param Node Macro instance to inspect; null is rejected.
	 * @return True if every pin is disconnected.
	 */
	static bool IsUnusedMacroInstance(const UK2Node_MacroInstance* Node);
	/**
	 * @brief Checks a pure function call for connected output pins.
	 * @param Node Call node; null and impure calls are excluded.
	 * @return True for a pure call with no connected output.
	 */
	static bool IsEmptyPureFunction(const UK2Node_CallFunction* Node);
	/**
	 * @brief Dispatches variable Get and Set nodes to their connection checks.
	 * @param Node Candidate graph node.
	 * @return True when a recognized variable node matches its unused heuristic.
	 */
	static bool IsUnusedVariableNode(UEdGraphNode* Node);

	/**
	 * @brief Checks whether a node's top-left position lies within any comment rectangle.
	 * @param Node Node to inspect; null is rejected.
	 * @param CommentNodes Non-null comment nodes to compare against.
	 * @return True when the node origin is inside a comment's bounds.
	 */
	static bool IsNodeInsideComment(UEdGraphNode* Node, const TArray<UEdGraphNode_Comment*>& CommentNodes);
	/**
	 * @brief Checks for at least one connected execution output pin.
	 * @param Node Non-null graph node to inspect.
	 * @return True when a connected Exec output is found.
	 */
	static bool HasExecutionOutputConnections(const UEdGraphNode* Node);

	/**
	 * @brief Identifies the graph category by its membership in the Blueprint.
	 * @param Blueprint Non-null Blueprint owning the graph collections.
	 * @param Graph Graph to classify.
	 * @return Function, Macro, Event Graph, Delegate, Intermediate, or Unknown.
	 */
	static FString GetGraphType(UBlueprint* Blueprint, UEdGraph* Graph);

	/**
	 * @brief Searches the Blueprint and its Blueprint parents for a Set node matching the variable name.
	 * @param Blueprint Starting Blueprint; null is rejected.
	 * @param VarName Variable name to search.
	 * @param OutSourceInfo Optional description of the matching graph or search outcome.
	 * @return True if a matching Set node is found; does not prove that the node executes.
	 */
	static bool IsBoolVariableSetInThisOrParentBPs(UBlueprint* Blueprint, FName VarName, FString* OutSourceInfo = nullptr);
	/**
	 * @brief Checks whether any Then or Else execution output is connected.
	 * @param Branch Non-null conditional branch node.
	 * @return True when no Then or Else output is connected.
	 */
	static bool AreAllBranchExecsDisconnected(const UK2Node_IfThenElse* Branch);
};
