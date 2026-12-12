#include "UI/SComponentPicker.h"

#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "SLevelViewport.h"
#include "Styling/AppStyle.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "IntelligentViewportComponentPicker"

/** @brief Returns the actor's editable source Blueprint, if the class was generated from one. */
static UBlueprint* GetPickerBlueprint(const UPrimitiveComponent* Component)
{
	const AActor* Actor = Component ? Component->GetOwner() : nullptr;
	return Actor ? Cast<UBlueprint>(Actor->GetClass()->ClassGeneratedBy) : nullptr;
}

/** @brief Returns the Static Mesh used by the inspected component. */
static UStaticMesh* GetPickerMesh(const UPrimitiveComponent* Component)
{
	const UStaticMeshComponent* MeshComponent = Cast<UStaticMeshComponent>(Component);
	return MeshComponent ? MeshComponent->GetStaticMesh() : nullptr;
}

void SComponentPicker::Construct(const FArguments& InArgs)
{
	Viewport = InArgs._Viewport;

	// clang-format off
	ChildSlot
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		[
			SAssignNew(Card, SBorder)
			.RenderTransform_Lambda([this]() -> TOptional<FSlateRenderTransform>
			{
				return FSlateRenderTransform(FVector2f(CardPosition));
			})
			.BorderImage(FAppStyle::GetBrush("ToolPanel.GroupBorder"))
			.Padding(8)
			.Visibility_Lambda([this]
			{
				return Target.IsValid() ? EVisibility::Visible : EVisibility::Collapsed;
			})
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(this, &SComponentPicker::GetTargetText)
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(LOCTEXT("PickerHint", "Click in viewport to lock · Esc to exit"))
					.Visibility_Lambda([this] { return bPinned ? EVisibility::Collapsed : EVisibility::Visible; })
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SButton)
					.Text(LOCTEXT("EditBlueprint", "Edit Blueprint"))
					.Visibility_Lambda([this]
					{
						const UBlueprint* Blueprint = GetPickerBlueprint(Target.Get());
						return Blueprint && Blueprint->IsAsset() ? EVisibility::Visible : EVisibility::Collapsed;
					})
					.OnClicked_Lambda([this]
					{
						if (UBlueprint* Blueprint = GetPickerBlueprint(Target.Get()); Blueprint && GEditor)
						{
							GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Blueprint);
						}

						return FReply::Handled();
					})
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SButton)
					.Text(LOCTEXT("BrowseBlueprint", "Browse to Blueprint"))
					.Visibility_Lambda([this]
					{
						const UBlueprint* Blueprint = GetPickerBlueprint(Target.Get());
						return Blueprint && Blueprint->IsAsset() ? EVisibility::Visible : EVisibility::Collapsed;
					})
					.OnClicked_Lambda([this]
					{
						if (UBlueprint* Blueprint = GetPickerBlueprint(Target.Get()); Blueprint && GEditor)
						{
							GEditor->SyncBrowserToObjects(TArray<UObject*>{Blueprint});
							return ResumePicking();
						}
						return FReply::Handled();
					})
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SButton)
					.Text(LOCTEXT("BrowseMesh", "Browse to Mesh"))
					.Visibility_Lambda([this]
					{
						const UStaticMesh* Mesh = GetPickerMesh(Target.Get());
						return Mesh && Mesh->IsAsset() ? EVisibility::Visible : EVisibility::Collapsed;
					})
					.OnClicked_Lambda([this]
					{
						if (UStaticMesh* Mesh = GetPickerMesh(Target.Get()); Mesh && GEditor)
						{
							GEditor->SyncBrowserToObjects(TArray<UObject*>{Mesh});
							return ResumePicking();
						}
						return FReply::Handled();
					})
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SButton)
					.Text(LOCTEXT("ResumePicking", "Resume Picking"))
					.Visibility_Lambda([this] { return bPinned ? EVisibility::Visible : EVisibility::Collapsed; })
					.OnClicked(this, &SComponentPicker::ResumePicking)
				]
			]
		]
	];
	// clang-format on
}

void SComponentPicker::Deactivate()
{
	const TSharedPtr<SLevelViewport> Owner = Viewport.Pin();
	SetTarget(nullptr);
	Viewport.Reset();
	if (Owner)
	{
		Owner->RemoveOverlayWidget(AsShared());
	}
}

FReply SComponentPicker::ResumePicking()
{
	bPinned = false;
	SetTarget(nullptr);
	return FReply::Handled();
}

bool SComponentPicker::IsActiveIn(const TSharedPtr<SLevelViewport>& InViewport) const
{
	return InViewport.IsValid() && Viewport.Pin() == InViewport;
}

FReply SComponentPicker::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!bPinned && !Card->IsHovered())
	{
		UpdateTarget(Geometry, Event);
	}
	return FReply::Handled();
}

FReply SComponentPicker::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}
	if (!bPinned && !Card->IsHovered())
	{
		if (!Target.IsValid())
		{
			UpdateTarget(Geometry, Event);
		}
		bPinned = Target.IsValid();
	}
	return FReply::Handled().SetUserFocus(AsShared());
}

void SComponentPicker::OnMouseLeave(const FPointerEvent& Event)
{
	SCompoundWidget::OnMouseLeave(Event);
	if (!bPinned && !Card->IsHovered())
	{
		SetTarget(nullptr);
	}
}

FReply SComponentPicker::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape)
	{
		Deactivate();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(Geometry, Event);
}

void SComponentPicker::UpdateTarget(const FGeometry& Geometry, const FPointerEvent& Event)
{
	const TSharedPtr<SLevelViewport> Owner = Viewport.Pin();
	FViewport* SceneViewport = Owner ? Owner->GetActiveViewport() : nullptr;
	const FVector2D Size = Geometry.GetLocalSize();
	if (!SceneViewport || !GEditor || GEditor->PlayWorld || Size.X <= 0 || Size.Y <= 0)
	{
		SetTarget(nullptr);
		return;
	}

	const FVector2D Cursor = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
	const FVector2D Pixel = Cursor * FVector2D(SceneViewport->GetSizeXY()) / Size;
	HHitProxy* Proxy = SceneViewport->GetHitProxy(FMath::FloorToInt(Pixel.X), FMath::FloorToInt(Pixel.Y));
	UPrimitiveComponent* Component = Proxy && Proxy->IsA(HActor::StaticGetType())
		? const_cast<UPrimitiveComponent*>(static_cast<HActor*>(Proxy)->PrimComponent.Get()) : nullptr;
	if (Component == Target.Get())
	{
		return;
	}
	SetTarget(Component);

	CardPosition.X = FMath::Clamp(Cursor.X + 16, 0.0, FMath::Max(0.0, Size.X - 260));
	CardPosition.Y = FMath::Clamp(Cursor.Y + 20, 0.0, FMath::Max(0.0, Size.Y - 160));
}

void SComponentPicker::SetTarget(UPrimitiveComponent* Component)
{
	if (Target.Get() == Component)
	{
		return;
	}
	if (UPrimitiveComponent* Previous = Target.Get())
	{
		Previous->PushHoveredToProxy(false);
	}
	Target = Component;
	if (Component)
	{
		Component->PushHoveredToProxy(true);
	}
	if (const TSharedPtr<SLevelViewport> Owner = Viewport.Pin())
	{
		if (FViewport* SceneViewport = Owner->GetActiveViewport())
		{
			SceneViewport->InvalidateDisplay();
		}
	}
}

FText SComponentPicker::GetTargetText() const
{
	const UPrimitiveComponent* Component = Target.Get();
	const AActor* Actor = Component ? Component->GetOwner() : nullptr;
	if (!Actor)
	{
		return FText::GetEmpty();
	}

	const FText ActorLabel = FText::FromString(Actor->GetActorLabel());
	const FText ComponentLabel = FText::FromString(Component->GetName());
	if (const UStaticMesh* Mesh = GetPickerMesh(Component))
	{
		return FText::Format(LOCTEXT("TargetWithMesh", "{0}\n↳ {1}\n{2}"), ActorLabel, ComponentLabel,
			FText::FromString(Mesh->GetName()));
	}
	return FText::Format(LOCTEXT("TargetWithoutMesh", "{0}\n↳ {1}"), ActorLabel, ComponentLabel);
}

#undef LOCTEXT_NAMESPACE
