// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Search/ActorSearchTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"


class SLevelViewport;

/** @brief Searches loaded actors in the viewport's world without modifying them. */
class INTELLIGENTVIEWPORT_API SActorSearchPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SActorSearchPanel)
	{
	}
	SLATE_ARGUMENT(TWeakPtr<SLevelViewport>, Viewport)
	SLATE_END_ARGS()

	/** @brief Creates the search controls and result list. */
	void Construct(const FArguments& InArgs);

	/** @brief Restores Slate throttling if the panel is destroyed during a camera transition. */
	virtual ~SActorSearchPanel() override;

private:
	using FResultItem = TSharedPtr<FActorSearchResult>;

	enum class ESelectionOperation : uint8
	{
		Replace,
		Add,
		Remove
	};

	/** @brief Rebuilds results using the current query and viewport world. */
	void RefreshResults();

	/** @brief Builds an actor row containing all matching evidence. */
	TSharedRef<ITableRow> GenerateRow(FResultItem Item, const TSharedRef<STableViewBase>& OwnerTable);

	/** @brief Formats the fields that matched for one actor. */
	FText GetEvidenceText(const FActorSearchResult& Result) const;

	/** @brief Returns a localized search field label. */
	static FText GetFieldLabel(EActorSearchField Field);

	/** @brief Rejects selection changes during PIE or without live results. */
	bool CanApplySelection() const;

	/** @brief Applies one undoable operation to all live search results. */
	FReply ApplySelection(ESelectionOperation Operation);
	
	/** @brief Selects the actor and runs standard camera alignment in the source viewport. */
	void FocusActor(FResultItem Item);

	/** @brief Keeps camera transitions ticking while the search popup is open. */
	EActiveTimerReturnType UpdateFocusTransition(double CurrentTime, float DeltaTime);

	/** @brief Releases only this panel's temporary Slate throttling exemption. */
	void ReleaseFocusThrottle();

	/** @brief Allows actions only when selected rows contain Live actors. */
	bool CanApplySelectedRows() const;

	/** @brief Replaces actor selection with every search result */
	FReply SelectAllResults();

	/** @brief Applies a selection operation to the supplied rows */
	FReply ApplySelectionToItems(ESelectionOperation Operation, const TArray<FResultItem>& Items);

	friend class FActorSearchFocusLifecycleTest;
	TWeakPtr<FActiveTimerHandle> FocusTimer;
	bool bFocusThrottleDisabled = false;
	bool bFocusSettled = false;


	TWeakPtr<SLevelViewport> SourceViewport;
	FActorSearchQuery Query;

	TArray<TSharedPtr<EActorSearchField>> FieldOptions;
	TArray<TSharedPtr<EActorSearchMatch>> MatchOptions;

	TArray<FResultItem> Results;
	TSharedPtr<SListView<FResultItem>> ResultList;
};
