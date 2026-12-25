// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/SActorSearchPanel.h"

#include "Search/ActorSearchService.h"
#include "Application/ThrottleManager.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "Editor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Blueprint.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "GameFramework/Actor.h"
#include "LevelEditorViewport.h"
#include "ScopedTransaction.h"
#include "Selection.h"
#include "SLevelViewport.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SWindow.h"
#include "Widgets/Text/STextBlock.h"
#include "Styling/SlateIconFinder.h"

#define LOCTEXT_NAMESPACE "IntelligentViewportSearch"

namespace IntelligentViewport
{
	/** @brief Groups asset actions by Blueprint or by the components that use each Static Mesh. */
	static TSharedPtr<SWidget> BuildActorAssetMenu(const AActor& Actor)
	{
		TArray<UObject*> Assets;
		TMap<UStaticMesh*, TArray<FString>> MeshComponentNames;
		UBlueprint* Blueprint = Cast<UBlueprint>(Actor.GetClass()->ClassGeneratedBy); 
		if (Blueprint && Blueprint->IsAsset())
		{
			Assets.Add(Blueprint);
		}

		TInlineComponentArray<UStaticMeshComponent*> Components;
		Actor.GetComponents(Components);
		for (const UStaticMeshComponent* Component : Components)
		{
			UStaticMesh* Mesh = Component->GetStaticMesh();
			if (Mesh && Mesh->IsAsset())
			{
				Assets.AddUnique(Mesh);
				MeshComponentNames.FindOrAdd(Mesh).AddUnique(Component->GetName());
			}
		}

		if (Assets.IsEmpty() || !GEditor)
		{
			return nullptr;
		}

		FMenuBuilder Menu(true, nullptr);
		UAssetEditorSubsystem* AssetEditor = GEditor->GetEditorSubsystem<UAssetEditorSubsystem>();
		
		for (UObject* Asset : Assets)
		{
			if (UStaticMesh* Mesh = Cast<UStaticMesh>(Asset))
			{
				const FText ComponentNames = FText::FromString(FString::Join(MeshComponentNames.FindChecked(Mesh), TEXT(", ")));
				Menu.BeginSection(NAME_None, FText::Format(LOCTEXT("ActorMeshSection", "Static Mesh ({0})"), ComponentNames));
			}
			else
			{
				Menu.BeginSection("ActorBlueprint", LOCTEXT("ActorBlueprintSection", "Blueprint"));
			}

			const FSlateIcon AssetIcon = FSlateIconFinder::FindIconForClass(Asset->GetClass());
			const TWeakObjectPtr<UObject> WeakAsset(Asset);
			const FText Name = FText::FromString(Asset->GetName());
			Menu.AddMenuEntry(FText::Format(LOCTEXT("BrowseActorAsset", "Browse to {0}"), Name), FText::GetEmpty(),
				FSlateIcon(FAppStyle::GetAppStyleSetName(), "SystemWideCommands.FindInContentBrowser"),
				FUIAction(FExecuteAction::CreateLambda([WeakAsset]()
					{
						if (UObject* Target = WeakAsset.Get(); Target && GEditor)
						{
							GEditor->SyncBrowserToObjects(TArray<UObject*>{Target});
						} 
					}
				)));

			if (AssetEditor && AssetEditor->CanOpenEditorForAsset(Asset, EAssetTypeActivationOpenedMethod::Edit, nullptr))
			{
				Menu.AddMenuEntry(FText::Format(LOCTEXT("EditActorAsset", "Edit {0}"), Name), FText::GetEmpty(),
					AssetIcon,
					FUIAction(FExecuteAction::CreateLambda([WeakAsset, WeakEditor = TWeakObjectPtr<UAssetEditorSubsystem>(AssetEditor)]()
						{
							if (UAssetEditorSubsystem* Editor = WeakEditor.Get(); Editor && WeakAsset.IsValid())
							{
								Editor->OpenEditorForAsset(WeakAsset.Get());
							} 
						}
					)));
			}
			Menu.EndSection();
		}

		return Menu.MakeWidget();
	}
}


void SActorSearchPanel::Construct(const FArguments& InArgs)
{
	SourceViewport = InArgs._Viewport;
	const TArray<EActorSearchField> Fields = 
	{
		EActorSearchField::All,
		EActorSearchField::ActorName,
		EActorSearchField::ActorTag,
		EActorSearchField::ComponentName,
		EActorSearchField::Material
	};

	for (const EActorSearchField Field : Fields)
	{
		FieldOptions.Add(MakeShared<EActorSearchField>(Field));
	}

	MatchOptions.Add(MakeShared<EActorSearchMatch>(EActorSearchMatch::Contains));
	MatchOptions.Add(MakeShared<EActorSearchMatch>(EActorSearchMatch::Exact));

	// clang-format off
	ChildSlot
	[
		SNew(SBox)
		.WidthOverride(480.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(8.0f)
			[
				SNew(SVerticalBox)

				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SHorizontalBox)

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(0.0f, 0.0f, 8.0f, 0.0f)
					[
						SNew(SBox)
						.WidthOverride(145.0f)
						[
							SNew(SComboBox<TSharedPtr<EActorSearchField>>)
							.OptionsSource(&FieldOptions)
							.InitiallySelectedItem(FieldOptions[0])
							.ToolTipText(LOCTEXT("FieldTooltip", "Choose which actor data to search."))
							.OnGenerateWidget_Lambda([](TSharedPtr<EActorSearchField> Item)
								{
									return SNew(STextBlock)
										.Text(GetFieldLabel(*Item));
								})
							.OnSelectionChanged_Lambda([this](TSharedPtr<EActorSearchField> Item, ESelectInfo::Type)
								{
									if (Item.IsValid())
									{
										Query.Field = *Item;
										RefreshResults();
									}
								})
							[
								SNew(STextBlock)
								.Text_Lambda([this]()
								{
									return GetFieldLabel(Query.Field);
								})
							]
						]
					]

					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					[
						SAssignNew(SearchBox, SSearchBox)
						.HintText(LOCTEXT("SearchHint", "Search actors..."))
						.ToolTipText(LOCTEXT("SearchTooltip", "Search loaded actors. Matching ignores letter case."))
						.DelayChangeNotificationsWhileTyping(true)
						.DelayChangeNotificationsWhileTypingSeconds(0.25f)
						.OnTextChanged(this, &SActorSearchPanel::UpdateSearchText)
						.OnTextCommitted_Lambda([this](const FText& Text, ETextCommit::Type)
							{
								UpdateSearchText(Text);
							})
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 8.0f)
				[
					SNew(SHorizontalBox)

					+ SHorizontalBox::Slot()
					.FillWidth(1.0f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("Scope", "Scope: Loaded world"))
						.ToolTipText(LOCTEXT("ScopeTooltip", "Searches actors currently loaded in this viewport's world."))
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(0.0f, 0.0f, 6.0f, 0.0f)
					[
						SNew(SButton)
						.Text(LOCTEXT("ClearSearch", "Clear Search"))
						.ToolTipText(LOCTEXT("ClearSearchTooltip", "Clear the search text and results without changing filters or scene selection."))
						.OnClicked(this, &SActorSearchPanel::ClearSearch)
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SBox)
						.WidthOverride(120.0f)
						[
							SNew(SComboBox<TSharedPtr<EActorSearchMatch>>)
							.OptionsSource(&MatchOptions)
							.InitiallySelectedItem(MatchOptions[0])
							.ToolTipText(LOCTEXT( "MatchTooltip", "Choose substring or exact matching."))
							.OnGenerateWidget_Lambda([](TSharedPtr<EActorSearchMatch> Item)
								{
									return SNew(STextBlock)
										.Text(*Item == EActorSearchMatch::Contains
											? LOCTEXT("Contains", "Contains")
											: LOCTEXT("Exact", "Exact"));
								})
							.OnSelectionChanged_Lambda([this]( TSharedPtr<EActorSearchMatch> Item, ESelectInfo::Type)
								{
									if (Item.IsValid())
									{
										Query.Match = *Item;
										RefreshResults();
									}
								})
							[
								SNew(STextBlock)
								.Text_Lambda([this]()
								{
									return Query.Match == EActorSearchMatch::Contains
										? LOCTEXT("Contains", "Contains")
										: LOCTEXT("Exact", "Exact");
								})
							]
						]
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 0.0f, 0.0f, 6.0f)
				[
					SNew(STextBlock)
					.Text_Lambda([this]()
					{
						if (Query.Text.TrimStartAndEnd().IsEmpty())
						{
							return LOCTEXT("EnterQuery", "Enter text to search.");
						}

						return FText::Format(LOCTEXT("ResultCount", "{0} matching actors"), FText::AsNumber(Results.Num()));
					})
				]

				+ SVerticalBox::Slot()
				.FillHeight(1.0f)
				[
					SNew(SBox)
					.HeightOverride_Lambda([this] { return FOptionalSize(ResultsHeight); })
					[
						SAssignNew(ResultList, SListView<FResultItem>)
						.ListItemsSource(&Results)
						.SelectionMode(ESelectionMode::Multi)
						.OnGenerateRow(this, &SActorSearchPanel::GenerateRow)
						.OnMouseButtonDoubleClick(this, &SActorSearchPanel::FocusActor)
						.OnContextMenuOpening(this, &SActorSearchPanel::OpenAssetContextMenu)
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Right)
				.Padding(0.0f, 8.0f, 0.0f, 0.0f)
				[
					SNew(SHorizontalBox)

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(0.0f, 0.0f, 6.0f, 0.0f)
					[
						SNew(SButton)
						.Text(LOCTEXT("SelectAllResults", "Select All Results"))
						.ToolTipText(LOCTEXT("SelectAllResultsTooltip", "Replace scene selection with all matching actors."))
						.IsEnabled(this, &SActorSearchPanel::CanApplySelection)
						.OnClicked(this, &SActorSearchPanel::SelectAllResults)
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SButton)
						.Text(LOCTEXT("Select", "Select"))
						.ToolTipText(LOCTEXT( "SelectTooltip", "Replace actor selection with all search results."))
						.IsEnabled(this, &SActorSearchPanel::CanApplySelectedRows)
						.OnClicked(this, &SActorSearchPanel::ApplySelection, ESelectionOperation::Replace)
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					.Padding(6.0f, 0.0f)
					[
						SNew(SButton)
						.Text(LOCTEXT("Add", "Add"))
						.ToolTipText(LOCTEXT("AddTooltip", "Add the selected result rows to scene selection."))						.IsEnabled(this, &SActorSearchPanel::CanApplySelectedRows)
						.OnClicked(this, &SActorSearchPanel::ApplySelection, ESelectionOperation::Add)
					]

					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SButton)
						.Text(LOCTEXT("Remove", "Remove"))
						.ToolTipText(LOCTEXT("RemoveTooltip", "Remove the selected result rows from scene selection. Does not delete actors."))						.IsEnabled(this, &SActorSearchPanel::CanApplySelectedRows)
						.OnClicked(this, &SActorSearchPanel::ApplySelection, ESelectionOperation::Remove)
					]
				]

				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 4.0f, 0.0f, 0.0f)
				[
					SNew(SBorder)
					.BorderImage(FAppStyle::GetBrush("NoBorder"))
					.Padding(0.0f)
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					.Cursor(EMouseCursor::ResizeUpDown)
					.ToolTipText(LOCTEXT("ResizeResults", "Drag to resize the search results."))
					.OnMouseButtonDown(this, &SActorSearchPanel::BeginResultsResize)
					[
						SNew(SBox)
						.WidthOverride(28.0f)
						.HeightOverride(7.0f)
						.VAlign(VAlign_Center)
						[
							SNew(SSeparator)
						]
					]
				]
			]
		]
	];
	// clang-format on
}

FReply SActorSearchPanel::BeginResultsResize(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !SourceViewport.IsValid())
	{
		return FReply::Unhandled();
	}

	ResizeStartScreenPosition = Event.GetScreenSpacePosition();
	ResizeStartResultsHeight = ResultsHeight;
	bResizingResults = true;
	return FReply::Handled().CaptureMouse(AsShared());
}

FReply SActorSearchPanel::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!bResizingResults)
	{
		return SCompoundWidget::OnMouseMove(Geometry, Event);
	}

	const TSharedPtr<SLevelViewport> Viewport = SourceViewport.Pin();
	if (!Viewport)
	{
		bResizingResults = false;
		return FReply::Handled().ReleaseMouseCapture();
	}

	const FGeometry& ViewportGeometry = Viewport->GetTickSpaceGeometry();
	const FVector2D ViewportSize = ViewportGeometry.GetLocalSize();
	if (ViewportSize.Y > 0.0)
	{
		const FVector2D ViewportBottom = ViewportGeometry.LocalToAbsolute(FVector2D(0.0, ViewportSize.Y));
		const double ArrangedListHeight = ResultList->GetTickSpaceGeometry().GetLocalSize().Y;
		const double FixedPanelHeight = FMath::Max(0.0, Geometry.GetLocalSize().Y - ArrangedListHeight);
		constexpr double BottomInset = 8.0;
		double AvailablePanelHeight = Geometry.AbsoluteToLocal(ViewportBottom).Y - BottomInset;

		FSlateApplication& Slate = FSlateApplication::Get();
		const TSharedPtr<SWindow> PopupWindow = Slate.FindWidgetWindow(AsShared());
		if (PopupWindow && PopupWindow != Slate.FindWidgetWindow(Viewport.ToSharedRef()))
		{
			// Slate's menu stack caps standalone popup windows at 80% of the monitor work area.
			const FSlateRect WorkArea = Slate.GetWorkArea(PopupWindow->GetClientRectInScreen());
			constexpr double MenuScreenHeightFraction = 0.8;
			const double PopupLimit = Geometry.AbsoluteToLocal(Geometry.LocalToAbsolute(FVector2D::ZeroVector) + FVector2D(0.0, WorkArea.GetSize().Y * MenuScreenHeightFraction)).Y - BottomInset;
			AvailablePanelHeight = FMath::Min(AvailablePanelHeight, PopupLimit);
		}

		const double MaxResultsHeight = FMath::Max(static_cast<double>(MinResultsHeight), AvailablePanelHeight - FixedPanelHeight);
		const double DeltaY = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()).Y - Geometry.AbsoluteToLocal(ResizeStartScreenPosition).Y;
		ResultsHeight = static_cast<float>(FMath::Clamp(ResizeStartResultsHeight + DeltaY, static_cast<double>(MinResultsHeight), MaxResultsHeight));
	}

	return FReply::Handled();
}

FReply SActorSearchPanel::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (bResizingResults && Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bResizingResults = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return SCompoundWidget::OnMouseButtonUp(Geometry, Event);
}

void SActorSearchPanel::OnMouseCaptureLost(const FCaptureLostEvent& Event)
{
	bResizingResults = false;
	SCompoundWidget::OnMouseCaptureLost(Event);
}

FText SActorSearchPanel::GetFieldLabel(const EActorSearchField Field)
{
	switch (Field)
	{
		case EActorSearchField::All:
		{
			return LOCTEXT("AllFields", "All fields");
		}

		case EActorSearchField::ActorName:
		{
			return LOCTEXT("ActorName", "Actor name");
		}

		case EActorSearchField::ActorTag:
		{
			return LOCTEXT("ActorTag", "Actor tag");
		}

		case EActorSearchField::ComponentName:
		{
			return LOCTEXT("ComponentName", "Component name");
		}

		case EActorSearchField::Material:
		{
			return LOCTEXT("Material", "Material");
		}

		default:
		{
			return FText::GetEmpty();
		}
	}
}

void SActorSearchPanel::RefreshSearch()
{
	// Read the input directly: its delayed notification may not have fired before closing.
	if (SearchBox.IsValid())
	{
		Query.Text = SearchBox->GetText().ToString();
	}
	RefreshResults();
}

FReply SActorSearchPanel::ClearSearch()
{
	if (SearchBox.IsValid())
	{
		SearchBox->SetText(FText::GetEmpty());
	}
	Query.Text.Reset();
	RefreshResults();
	return FReply::Handled();
}

void SActorSearchPanel::UpdateSearchText(const FText& Text)
{
	FString NewText = Text.ToString();
	if (!Query.Text.Equals(NewText, ESearchCase::CaseSensitive))
	{
		Query.Text = MoveTemp(NewText);
		RefreshResults();
	}
}

void SActorSearchPanel::RefreshResults()
{
	if (ResultList.IsValid())
	{
		ResultList->ClearSelection();
	}

	Results.Reset();
	const TSharedPtr<SLevelViewport> Viewport = SourceViewport.Pin();
	if (Viewport.IsValid())
	{
		UWorld* World = Viewport->GetLevelViewportClient().GetWorld();
		for (FActorSearchResult& Result : ActorSearchService::Find(World, Query))
		{
			Results.Add(MakeShared<FActorSearchResult>(MoveTemp(Result)));
		}
	}

	if (ResultList.IsValid())
	{
		ResultList->RequestListRefresh();
	}
}

FText SActorSearchPanel::GetEvidenceText(const FActorSearchResult& Result) const
{
	TArray<FString> Lines;

	for (const FActorSearchHit& Hit : Result.Hits)
	{
		FText Line = FText::Format(LOCTEXT("Evidence", "{0}: {1}"), GetFieldLabel(Hit.Field), FText::FromString(Hit.Value));
		if (Hit.Field == EActorSearchField::Material && !Hit.ComponentName.IsEmpty())
		{
			Line = FText::Format(LOCTEXT("MaterialEvidence", "{0} — {1}"), Line, FText::FromString(Hit.ComponentName));
		}

		Lines.Add(Line.ToString());
	}

	return FText::FromString(FString::Join(Lines, TEXT("\n")));
}

TSharedRef<ITableRow> SActorSearchPanel::GenerateRow(FResultItem Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	// clang-format off
	return SNew(STableRow<FResultItem>, OwnerTable)
	.Padding(6.0f)
	[
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(STextBlock)
			.Text_Lambda([Item]()
			{
				const AActor* Actor = Item->Actor.Get();

				return Actor ? FText::FromString(Actor->GetActorLabel()) : LOCTEXT("Unavailable", "Actor unavailable");
			})
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(STextBlock)
			.Text(GetEvidenceText(*Item))
			.ColorAndOpacity(FSlateColor::UseSubduedForeground())
			.AutoWrapText(true)
		]
	];
	// clang-format on
}

bool SActorSearchPanel::CanApplySelection() const
{
	const TSharedPtr<SLevelViewport> Viewport = SourceViewport.Pin();
	if (!GEditor || GEditor->PlayWorld || !Viewport.IsValid())
	{
		return false;
	}

	UWorld* World = Viewport->GetLevelViewportClient().GetWorld();
	if (!IsValid(World) || World->WorldType != EWorldType::Editor)
	{
		return false;
	}

	const bool bHasResultInWorld = Results.ContainsByPredicate([World](const FResultItem& Item)
	{
		const AActor* Actor = Item->Actor.Get();
		return Actor && Actor->GetWorld() == World;
	});

	return bHasResultInWorld;
}

FReply SActorSearchPanel::ApplySelection(const ESelectionOperation Operation)
{
	if (!ResultList.IsValid())
	{
		return FReply::Handled();
	}

	// Copy the selection because editor notifications may refresh UI state.
	const TArray<FResultItem> SelectedRows = ResultList->GetSelectedItems();

	return ApplySelectionToItems(Operation, SelectedRows);
}

SActorSearchPanel::~SActorSearchPanel()
{
	if (const TSharedPtr<FActiveTimerHandle> Timer = FocusTimer.Pin())
	{
		UnRegisterActiveTimer(Timer.ToSharedRef());
	}

	ReleaseFocusThrottle();
}

void SActorSearchPanel::ReleaseFocusThrottle()
{
	if (bFocusThrottleDisabled)
	{
		FSlateThrottleManager::Get().DisableThrottle(false);
		bFocusThrottleDisabled = false;
	}
}

bool SActorSearchPanel::CanApplySelectedRows() const
{
	if (!CanApplySelection() || !ResultList.IsValid())
	{
		return false;
	}

	const TSharedPtr<SLevelViewport> Viewport = SourceViewport.Pin();
	if (!Viewport.IsValid())
	{
		return false;
	}
	
	const UWorld* World = Viewport->GetLevelViewportClient().GetWorld();
	const bool bHasSelectedItemsInWorld = ResultList->GetSelectedItems().ContainsByPredicate([World](const FResultItem& Item)
	{
		const AActor* Actor = Item.IsValid() ? Item->Actor.Get() : nullptr;
		return IsValid(Actor) && Actor->GetWorld() == World;
	});

	return bHasSelectedItemsInWorld;
}

FReply SActorSearchPanel::SelectAllResults()
{
	const TArray<FResultItem> AllResults = Results;

	return ApplySelectionToItems(ESelectionOperation::Replace, AllResults);
}

FReply SActorSearchPanel::ApplySelectionToItems(ESelectionOperation Operation, const TArray<FResultItem>& Items)
{
	if (!CanApplySelection())
	{
		return FReply::Handled();
	}

	const TSharedPtr<SLevelViewport> Viewport = SourceViewport.Pin();
	if (!Viewport.IsValid())
	{
		return FReply::Handled();
	}

	const UWorld* World = Viewport->GetLevelViewportClient().GetWorld();
	USelection* Selection = GEditor->GetSelectedActors();

	if (!Selection)
	{
		return FReply::Handled();
	}

	// Validate before clearing the existing scene selection.
	TArray<TWeakObjectPtr<AActor>> Actors;
	for (const FResultItem& Item : Items)
	{
		AActor* Actor = Item.IsValid() ? Item->Actor.Get() : nullptr;
		const bool bShouldIncludeActor = IsValid(Actor) && Actor->GetWorld() == World && (Operation != ESelectionOperation::Replace || GEditor->CanSelectActor(Actor, true));
		if (bShouldIncludeActor)
		{
			Actors.AddUnique(TWeakObjectPtr<AActor>(Actor));
		}
	}

	if (Actors.IsEmpty())
	{
		return FReply::Handled();
	}

	const FScopedTransaction Transaction( LOCTEXT("SelectionTransaction", "Select Actor Search Results"));

	Selection->Modify();
	Selection->BeginBatchSelectOperation();

	if (Operation == ESelectionOperation::Replace)
	{
		GEditor->SelectNone(false, true);
	}

	const bool bSelect = Operation != ESelectionOperation::Remove;
	for (const TWeakObjectPtr<AActor>& WeakActor : Actors)
	{
		if (AActor* Actor = WeakActor.Get())
		{
			GEditor->SelectActor(Actor, bSelect, false);
		}
	}

	Selection->EndBatchSelectOperation(false);
	GEditor->NoteSelectionChange();

	return FReply::Handled();
}

EActiveTimerReturnType SActorSearchPanel::UpdateFocusTransition(double CurrentTime, float DeltaTime)
{
	const TSharedPtr<SLevelViewport> Viewport = SourceViewport.Pin();
	if (Viewport.IsValid() && GEditor && !GEditor->PlayWorld)
	{
		FLevelEditorViewportClient& Client = Viewport->GetLevelViewportClient();
		const bool bAnimating = Client.GetViewTransform().IsPlaying();
		if (bAnimating || !bFocusSettled)
		{
			// Allow the final engine tick after the Slate animation reaches its end.
			bFocusSettled = !bAnimating;
			Client.bNeedsRedraw = true;
			Client.Invalidate();
			return EActiveTimerReturnType::Continue;
		}
	}

	ReleaseFocusThrottle();
	FocusTimer.Reset();
	return EActiveTimerReturnType::Stop;
}

TSharedPtr<SWidget> SActorSearchPanel::OpenAssetContextMenu()
{
	const TArray<FResultItem> Selection = ResultList->GetSelectedItems();
	if (Selection.Num() == 1 && Selection[0])
	{
		if (const AActor* Actor = Selection[0]->Actor.Get())
		{
			return IntelligentViewport::BuildActorAssetMenu(*Actor);
		}
	}
	return nullptr;
}

void SActorSearchPanel::FocusActor(FResultItem Item)
{
	const TSharedPtr<SLevelViewport> Viewport = SourceViewport.Pin();
	AActor* Actor = Item.IsValid() ? Item->Actor.Get() : nullptr;
	if (!Viewport.IsValid() || !GEditor || GEditor->PlayWorld || !IsValid(Actor))
	{
		return;
	}

	FLevelEditorViewportClient& Client = Viewport->GetLevelViewportClient();
	if (Actor->GetWorld() != Client.GetWorld() || Client.IsAnyActorLocked() || !GEditor->CanSelectActor(Actor, true))
	{
		return;
	}

	// An open Slate menu otherwise suspends the ticks needed by smooth camera alignment.
	if (!bFocusThrottleDisabled)
	{
		FSlateThrottleManager::Get().DisableThrottle(true);
		bFocusThrottleDisabled = true;
	}

	bFocusSettled = false;
	if (!FocusTimer.IsValid())
	{
		FocusTimer = RegisterActiveTimer(0.0f, FWidgetActiveTimerDelegate::CreateSP(this, &SActorSearchPanel::UpdateFocusTransition));
	}

	Client.SetCurrentViewport();

	GEditor->SelectNone(false, true);
	GEditor->SelectActor(Actor, true, false);
	GEditor->MoveViewportCamerasToActor(*Actor, true);
	GEditor->NoteSelectionChange();

	Client.bNeedsRedraw = true;
	Client.Invalidate();

	Viewport->Invalidate();
}

#undef LOCTEXT_NAMESPACE
