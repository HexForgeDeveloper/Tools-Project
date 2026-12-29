// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Search/ActorSearchTypes.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Views/SListView.h"


class SLevelViewport;
class SSearchBox;

/** @brief Searches loaded actors in the viewport's world without modifying them. */
class INTELLIGENTVIEWPORT_API SActorSearchPanel : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SActorSearchPanel){}
	SLATE_ARGUMENT(TWeakPtr<SLevelViewport>, Viewport)
	SLATE_END_ARGS()

	/** @brief Creates the search controls and result list. */
	void Construct(const FArguments& InArgs);

	/** @brief Refreshes saved search results when the existing panel is reopened. */
	void RefreshSearch();

	/** @brief Restores Slate throttling if the panel is destroyed during a camera transition. */
	virtual ~SActorSearchPanel() override;

private:
	/** @brief Clears the query and results without changing filters or scene selection. */
	FReply ClearSearch();

	/** @brief Search input retained with the panel between popup openings. */
	TSharedPtr<SSearchBox> SearchBox;
	using FResultItem = TSharedPtr<FActorSearchResult>;

	/** @brief Starts a height-only drag from the bottom grip. */
	FReply BeginResultsResize(const FGeometry& Geometry, const FPointerEvent& Event);

	/** @brief Resizes the list within the available space in the owning viewport. */
	FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** @brief Commits the current height and ends the drag. */
	FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** @brief Ends resizing if Slate takes away pointer capture. */
	void OnMouseCaptureLost(const FCaptureLostEvent& Event) override;

	/** @brief Preserves the original result-list height as the minimum. */
	static constexpr float MinResultsHeight = 240.0f;

	/** @brief Stores the result-list height for this viewport's search panel. */
	float ResultsHeight = MinResultsHeight;
	float ResizeStartResultsHeight = MinResultsHeight;
	FVector2D ResizeStartScreenPosition = FVector2D::ZeroVector;
	bool bResizingResults = false;

	enum class ESelectionOperation : uint8
	{
		Replace,
		Add,
		Remove
	};

	/** @brief Rebuilds results using the current query and viewport world. */
	void RefreshResults();

	/** @brief Refreshes results when the search box supplies a different query. */
	void UpdateSearchText(const FText& Text);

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

	/** @brief Returns asset actions for a single selected actor in the result list. */
	TSharedPtr<SWidget> OpenAssetContextMenu();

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

#if WITH_DEV_AUTOMATION_TESTS
	/** @brief Allows regression tests to verify private focus and throttle cleanup. */
	friend class FActorSearchFocusLifecycleTest;

	/** @brief Allows regression coverage of retained query and clear behavior. */
	friend class FActorSearchStateTest;
	
	/** @brief Allows regression coverage of the height-only mouse interaction. */
	friend class FActorSearchResizeTest;
#endif

	/** @brief Weak handle to the active timer that updates the camera transition. */
	TWeakPtr<FActiveTimerHandle> FocusTimer;

	/** @brief Tracks whether this panel owns a temporary Slate throttling exemption. */
	bool bFocusThrottleDisabled = false;

	/** @brief Tracks the final update requested after the camera animation stops. */
	bool bFocusSettled = false;

	/** @brief Viewport that opened this panel and supplies its search world. */
	TWeakPtr<SLevelViewport> SourceViewport;

	/** @brief Current search text, field and matching mode. */
	FActorSearchQuery Query;

	/** @brief Search field options owned by the panel for the field selector. */
	TArray<TSharedPtr<EActorSearchField>> FieldOptions;

	/** @brief Matching mode options owned by the panel for the mode selector. */
	TArray<TSharedPtr<EActorSearchMatch>> MatchOptions;

	/** @brief Current search results used as the list view's item source. */
	TArray<FResultItem> Results;

	/** @brief Displays matching actors and tracks selected result rows. */
	TSharedPtr<SListView<FResultItem>> ResultList;
};
