#pragma once

#include "CoreMinimal.h"
#include "BaseClasses/BlueprintValidatorBase.h"
#include "CircularDependencyValidator.generated.h"

/**
 * @brief Validates local Blueprint function and macro dependencies for circular calls.
 * @details Reports the first detected cycle; cross-Blueprint recursion is not analyzed.
 */
UCLASS()
class VALIDATORX_API UCircularDependencyValidator : public UBlueprintValidatorBase
{
	GENERATED_BODY()

public:
	UCircularDependencyValidator();

	/**
	 * @brief Detects circular calls among local functions and macros.
	 *
	 * @param InAssetData Metadata supplied by the validation framework.
	 * @param InAsset Loaded asset expected to be a Blueprint.
	 * @param Context Validation context for reporting findings and actions.
	 * @return EDataValidationResult::Invalid if a violation is detected; EDataValidationResult::Valid otherwise.
	 */
	virtual EDataValidationResult ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context) override;

private:
	/**
	 * @brief Builds a directed graph of local function and macro calls and checks it for cycles.
	 * @details Each function or macro is a vertex; a call from A to B creates the edge A -> B.
	 *          The scan is static: it considers call nodes regardless of execution-pin reachability.
	 *          Calls into other Blueprints, native functions and parent implementations do not
	 *          become local edges. Cross-Blueprint recursion is outside the scope of this check.
	 * @param Blueprint Blueprint whose function and macro graphs are inspected.
	 * @param Context Receives the first detected cycle and its navigation action.
	 * @return True when a circular call is detected, false otherwise.
	 */
	bool HasCircularDependency(UBlueprint* Blueprint, FDataValidationContext& Context);
	/**
	 * @brief Detects a cycle using depth-first search (DFS).
	 * @param StartName Current vertex in the call graph.
	 * @param GraphMap Adjacency list of local function and macro calls.
	 * @param Visited All vertices visited during this search.
	 * @param Stack Vertices on the currently active recursion path.
	 * @param OutCyclePath Call chain leading to the repeated vertex, assembled on recursion unwind.
	 * @return True when a vertex is encountered again on the active path.
	 */
	bool DetectCycle(const FName& StartName, TMap<FName, TArray<FName>>& GraphMap, TSet<FName>& Visited, TSet<FName>& Stack, TArray<FName>& OutCyclePath);
	/**
	 * @brief Resolves a local function or macro graph for the validation message's navigation action.
	 * @param Blueprint Blueprint being validated.
	 * @param GraphName Name of a graph in the local call graph.
	 * @return Matching graph, or nullptr if it no longer exists.
	 */
	UEdGraph* FindGraphByName(UBlueprint* Blueprint, const FName& GraphName);
};
