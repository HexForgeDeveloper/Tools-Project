#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class UValidatorXBase;

/**
 * @brief Displays registered validators, a search filter, and bulk enable controls.
 */
class VALIDATORX_API SValidatorWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SValidatorWidget) {}
	SLATE_ARGUMENT(TArray<TWeakObjectPtr<UValidatorXBase>>, Validators)
	SLATE_END_ARGS()

	/**
	 * @brief Constructs the manager widget from its Slate arguments.
	 * @param InArgs Initial list of registered validators.
	 */
	void Construct(const FArguments& InArgs);

private:
	TArray<TWeakObjectPtr<UValidatorXBase>> AllValidators;
	TArray<TWeakObjectPtr<UValidatorXBase>> FilteredValidators;

	TSharedPtr<SListView<TWeakObjectPtr<UValidatorXBase>>> ListViewWidget;

	FSlateFontInfo FontInfo;
	FText SearchText;

	/**
	 * @brief Rebuilds the visible list using the name/type search filter.
	 */
	void RefreshFilteredValidators();
	/**
	 * @brief Refreshes the list from the manager and invalidates the list view.
	 */
	void RefreshList();
	/**
	 * @brief Updates the search filter and refreshes the list.
	 * @param NewSearchText Current search text.
	 */
	void OnSearchTextChanged(const FText& NewSearchText);
	/**
	 * @brief Requests enabling every registered validator, independent of the search filter.
	 * @return Handled Slate reply.
	 */
	FReply EnableAllValidators();
	/**
	 * @brief Requests disabling every registered validator, independent of the search filter.
	 * @return Handled Slate reply.
	 */
	FReply DisableAllValidators();
	/**
	 * @brief Formats enabled, total and visible validator counts.
	 */
	FText GetSummaryText() const;

	/**
	 * @brief Generates a row and binds list refresh to its toggle event.
	 * @param InItem Weak reference to the validator.
	 * @param OwnerTable List view that owns the row.
	 * @return Constructed table row.
	 */
	TSharedRef<ITableRow> OnGenerateRowForList(TWeakObjectPtr<UValidatorXBase> InItem, const TSharedRef<STableViewBase>& OwnerTable);
};
