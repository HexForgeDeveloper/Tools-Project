#pragma once

#include "CoreMinimal.h"
#include "BlueprintEditor.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "SMyBlueprint.h"

class UValidatorXBase;

/**
 * @brief Utility function library for string and general helper functions.
 *
 * This class contains static helper functions that can be used throughout
 * the validator system. It is marked as `final` to prevent inheritance.
 */
class VALIDATORX_API FUtilsFunctionLibrary final
{
public:
	/**
	 * @brief Inserts spaces before uppercase letters in a string.
	 *
	 * Converts strings like "ValidatorName" to "Validator Name" for improved readability.
	 *
	 * @param Input The input string to process.
	 * @return A new string with spaces inserted before uppercase letters.
	 */
	[[nodiscard]] static FString AddSpacesBeforeUppercase(const FString& Input);

	/** @brief Returns the display name used by dashboard rows and search. */
	[[nodiscard]] static FString GetValidatorDisplayName(const UValidatorXBase* Validator);

	/**
	 * @brief Collects sorted, distinct categories of valid registered validators.
	 * @param Validators Source validators, including any expired weak references.
	 * @return Non-empty categories; the dashboard adds its own All option.
	 */
	[[nodiscard]] static TArray<FString> GetValidatorTypes(const TArray<TWeakObjectPtr<UValidatorXBase>>& Validators);

	/**
	 * @brief Applies the exact category filter and existing case-insensitive text search together.
	 * @param Validator Validator to match; null is rejected.
	 * @param Type Exact category, or empty to show all categories.
	 * @param Search Name or category substring; empty means no text filter.
	 * @return True when both filters match.
	 */
	[[nodiscard]] static bool MatchesValidatorFilter(const UValidatorXBase* Validator, const FString& Type, const FString& Search);
};

/**
 * @brief Legacy inline helpers for opening Blueprint editors and navigating graphs.
 */
class FBlueprintHelper final
{
public:
	/**
	 * @brief Requests opening the Blueprint editor through the asset editor subsystem.
	 * @param Blueprint Blueprint asset to open.
	 * @return Editor subsystem if available, or nullptr.
	 */
	FORCEINLINE static UAssetEditorSubsystem* OpenBlueprintEditor(UBlueprint* Blueprint)
	{
		if (!IsValid(Blueprint) || !GEditor)
		{
			return nullptr;
		}

		UAssetEditorSubsystem* const AssetEditorSubsystem = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
		if (IsValid(AssetEditorSubsystem))
		{
			AssetEditorSubsystem->OpenEditorForAsset(Blueprint);
			return AssetEditorSubsystem;
		}
		return nullptr;
	}

	/**
	 * @brief Opens the specified Blueprint graph in its editor.
	 * @param Blueprint Non-null Blueprint with an available editor subsystem.
	 * @param Graph Graph to open.
	 */
	FORCEINLINE static void OpenGraphEditor(UBlueprint* Blueprint, UEdGraph* Graph)
	{
		if (!Blueprint || !Graph)
		{
			return;
		}
		UAssetEditorSubsystem* const AssetEditorSubsystem = OpenBlueprintEditor(Blueprint);
		IAssetEditorInstance* const EditorInstance = AssetEditorSubsystem->FindEditorForAsset(Blueprint, false);

		if (!EditorInstance)
		{
			return;
		}

		if (FBlueprintEditor* const BlueprintEditor = StaticCast<FBlueprintEditor*>(EditorInstance))
		{
			BlueprintEditor->OpenGraphAndBringToFront(Graph, true);
		}
	}

	/**
	 * @brief Opens a graph and selects its name in the My Blueprint widget.
	 * @param Blueprint Blueprint asset.
	 * @param Graph Graph to open and select.
	 */
	FORCEINLINE static void OpenGraphAndSelectItem(UBlueprint* Blueprint, UEdGraph* Graph)
	{
		if (!Blueprint || !Graph)
		{
			return;
		}

		if (UAssetEditorSubsystem* const AssetEditorSubsystem = OpenBlueprintEditor(Blueprint))
		{
			if (IAssetEditorInstance* const EditorInstance = AssetEditorSubsystem->FindEditorForAsset(Blueprint, false))
			{
				if (FBlueprintEditor* const BlueprintEditor = StaticCast<FBlueprintEditor*>(EditorInstance))
				{
					BlueprintEditor->OpenGraphAndBringToFront(Graph, true);
					if (const TSharedPtr<SMyBlueprint> MyBlueprintWidget = BlueprintEditor->GetMyBlueprintWidget())
					{
						MyBlueprintWidget->SelectItemByName(Graph->GetFName(),
							ESelectInfo::Direct,
							INDEX_NONE,
							false);
					}
				}
			}
		}
	}

	/**
	 * @brief Opens the Blueprint and selects a named item in My Blueprint.
	 * @param Blueprint Blueprint asset.
	 * @param GraphName Item name to select.
	 */
	FORCEINLINE static void OpenBlueprintAndSelectItemByName(UBlueprint* Blueprint, FName GraphName)
	{
		if (!Blueprint)
		{
			return;
		}

		if (UAssetEditorSubsystem* AssetEditorSubsystem = OpenBlueprintEditor(Blueprint))
		{
			if (IAssetEditorInstance* EditorInstance = AssetEditorSubsystem->FindEditorForAsset(Blueprint, false))
			{
				if (FBlueprintEditor* BlueprintEditor = StaticCast<FBlueprintEditor*>(EditorInstance))
				{
					if (TSharedPtr<SMyBlueprint> MyBlueprintWidget = BlueprintEditor->GetMyBlueprintWidget())
					{
						MyBlueprintWidget->SelectItemByName(GraphName,
							ESelectInfo::Direct,
							INDEX_NONE,
							false);
					}
				}
			}
		}
	}

	/**
	 * @brief Opens the Blueprint graph and moves the view to the specified node.
	 * @param Blueprint Blueprint asset.
	 * @param Graph Graph containing the node.
	 * @param Node Node to navigate to.
	 */
	FORCEINLINE static void JumpToNode(UBlueprint* Blueprint, UEdGraph* Graph, UEdGraphNode* Node)
	{
		if (!Blueprint || !Graph)
		{
			return;
		}

		if (UAssetEditorSubsystem* const AssetEditorSubsystem = OpenBlueprintEditor(Blueprint))
		{
			if (IAssetEditorInstance* const EditorInstance = AssetEditorSubsystem->FindEditorForAsset(Blueprint, false))
			{
				if (IBlueprintEditor* const BlueprintEditor = StaticCast<IBlueprintEditor*>(EditorInstance))
				{
					if (const TSharedPtr<SGraphEditor> GraphEditor = BlueprintEditor->OpenGraphAndBringToFront(Graph, true))
					{
						GraphEditor->JumpToNode(Node, false);
					}
				}
			}
		}
	}
};