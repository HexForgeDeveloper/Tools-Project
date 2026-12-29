#include "UI/SComponentPicker.h"

#include "Components/IntelligentComponent.h"

#include "AssetRegistry/AssetData.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "PropertyCustomizationHelpers.h"
#include "ScopedTransaction.h"
#include "ThumbnailRendering/ThumbnailManager.h"

#include "Components/DecalComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Editor/ActorPositioning.h"
#include "Components/StaticMeshComponent.h"
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "Engine/DecalActor.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Actor.h"
#include "LevelEditorViewport.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Layout/Clipping.h"
#include "Rendering/DrawElements.h"
#include "SceneView.h"
#include "UObject/UObjectIterator.h"
#include "SLevelViewport.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Styling/StyleColors.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "UnrealClient.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "IntelligentViewportComponentPicker"

/** @brief Returns the effective material of a mesh slot or the decal's projection material. */
static UMaterialInterface* GetPickerMaterial(const USceneComponent* Component, int32 Index)
{
	if (const UDecalComponent* Decal = Cast<UDecalComponent>(Component))
	{
		return Decal->GetDecalMaterial();
	}
	const UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Component);
	return Mesh ? Mesh->GetMaterial(Index) : nullptr;
}

/** @brief Rejects non-decal materials when assigning to a decal component. */
static bool IsDecalMaterial(const UMaterialInterface* Material)
{
	return Material && Material->GetMaterial() && Material->GetMaterial()->MaterialDomain == MD_DeferredDecal;
}

void SComponentPicker::Construct(const FArguments& InArgs)
{
	static const FSlateRoundedBoxBrush HeaderBrush(FStyleColors::Header, 4.0f);

	Viewport = InArgs._Viewport;
	FEditorDelegates::PostUndoRedo.AddSP(this, &SComponentPicker::RefreshPinnedMaterials);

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
				return FSlateRenderTransform(FVector2f(ClampCardPosition(GetCachedGeometry(), CardPosition)));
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
					SNew(SBorder)
					.BorderImage(&HeaderBrush)
					.Padding(FMargin(9, 7))
					.Cursor_Lambda([this] { return bPinned ? EMouseCursor::CardinalCross : EMouseCursor::Default; })
					.ToolTipText_Lambda([this] 
						{ 
							return bPinned ? LOCTEXT("DragCardHint", "Drag to move the pinned card") : FText::GetEmpty(); 
						})
					.OnMouseButtonDown(this, &SComponentPicker::BeginCardDrag)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(0, 0, 0, 5)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot()
							.FillWidth(1)
							[
								SNew(STextBlock)
								.Text(LOCTEXT("PickerTitle", "Component Picker"))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
							]
							+ SHorizontalBox::Slot()
							.AutoWidth()
							.Padding(10, 0, 0, 0)
							[
								SNew(STextBlock)
								.Text(LOCTEXT("PinnedStatus", "PINNED"))
								.Font(FCoreStyle::GetDefaultFontStyle("Bold", 8))
								.ColorAndOpacity(FStyleColors::AccentBlue)
								.Visibility_Lambda([this] { return bPinned ? EVisibility::Visible : EVisibility::Collapsed; })
							]
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SNew(STextBlock)
							.Text(this, &SComponentPicker::GetTargetText)
							.ColorAndOpacity(FStyleColors::Foreground)
						]
					]
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Margin(FMargin(1, 5))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
					.Text(LOCTEXT("PickerHint", "Click to pin · Esc to exit"))
					.Visibility_Lambda([this] { return bPinned ? EVisibility::Collapsed : EVisibility::Visible; })
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0, 3, 0, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("EditBlueprint", "Edit Blueprint"))
					.Visibility_Lambda([this]
					{
						const UBlueprint* Blueprint = IntelligentComponent::GetBlueprint(Cast<UPrimitiveComponent>(Target.Get()));
						return Blueprint && Blueprint->IsAsset() ? EVisibility::Visible : EVisibility::Collapsed;
					})
					.OnClicked_Lambda([this]
					{
						UBlueprint* Blueprint = IntelligentComponent::GetBlueprint(Cast<UPrimitiveComponent>(Target.Get()));
						if (Blueprint && GEditor)
						{
							GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Blueprint);
						}

						return FReply::Handled();
					})
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0, 3, 0, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("BrowseBlueprint", "Browse to Blueprint"))
					.Visibility_Lambda([this]
					{
						const UBlueprint* Blueprint = IntelligentComponent::GetBlueprint(Cast<UPrimitiveComponent>(Target.Get()));
						return Blueprint && Blueprint->IsAsset() ? EVisibility::Visible : EVisibility::Collapsed;
					})
					.OnClicked_Lambda([this]
					{
						UBlueprint* Blueprint = IntelligentComponent::GetBlueprint(Cast<UPrimitiveComponent>(Target.Get()));
						if (Blueprint && GEditor)
						{
							GEditor->SyncBrowserToObjects(TArray<UObject*>{Blueprint});
							return ResumePicking();
						}
						return FReply::Handled();
					})
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0, 3, 0, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("BrowseMesh", "Browse to Mesh"))
					.Visibility_Lambda([this]
					{
						const UStaticMesh* Mesh = IntelligentComponent::GetStaticMesh(Cast<UPrimitiveComponent>(Target.Get()));
						return Mesh && Mesh->IsAsset() ? EVisibility::Visible : EVisibility::Collapsed;
					})
					.OnClicked_Lambda([this]
					{
						if (UStaticMesh* Mesh = IntelligentComponent::GetStaticMesh(Cast<UPrimitiveComponent>(Target.Get())); Mesh && GEditor)
						{
							GEditor->SyncBrowserToObjects(TArray<UObject*>{Mesh});
							return ResumePicking();
						}
						return FReply::Handled();
					})
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0, 6, 0, 0)
				[
					SAssignNew(MaterialDetails, SBox)
					.MaxDesiredHeight(220)
					.WidthOverride(352)
					.Visibility_Lambda([this] { return bPinned ? EVisibility::Visible : EVisibility::Collapsed; })
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0, 6, 0, 0)
				[
					SNew(SHorizontalBox)
					.Visibility_Lambda([this] { return bPinned ? EVisibility::Visible : EVisibility::Collapsed; })
					+ SHorizontalBox::Slot()
					.FillWidth(1)
					.HAlign(HAlign_Left)
					[
						SNew(SButton)
						.Text(LOCTEXT("ResumePicking", "Resume Picking"))
						.OnClicked(this, &SComponentPicker::ResumePicking)
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("ExitPickerHint", "Esc to exit"))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
					]
				]
			]
		]
	];
	// clang-format on
}

int32 SComponentPicker::OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
	const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	if (const UDecalComponent* Decal = Cast<UDecalComponent>(Target.Get()))
	{
		PaintDecalProjection(*Decal, AllottedGeometry, OutDrawElements, LayerId, FStyleColors::AccentBlue.GetColor(InWidgetStyle)); ++LayerId;
	}

	return SCompoundWidget::OnPaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId, InWidgetStyle, bParentEnabled);
}

void SComponentPicker::PaintDecalProjection(const UDecalComponent& Decal, const FGeometry& Geometry,
	FSlateWindowElementList& DrawElements, int32 LayerId, const FLinearColor& Color) const
{
	const TSharedPtr<SLevelViewport> Owner = Viewport.Pin();
	FViewport* SceneViewport = Owner ? Owner->GetActiveViewport() : nullptr;
	if (!SceneViewport || !Decal.SceneProxy || !Decal.IsVisible() || (GEditor && GEditor->PlayWorld))
	{
		return;
	}

	FLevelEditorViewportClient& Client = Owner->GetLevelViewportClient();
	const UWorld* World = Client.GetWorld();
	const FIntPoint ViewportPixels = SceneViewport->GetSizeXY();
	if (!World || !Client.EngineShowFlags.Decals || ViewportPixels.X <= 0 || ViewportPixels.Y <= 0)
	{
		return;
	}

	FSceneViewFamilyContext ViewFamily(FSceneViewFamily::ConstructionValues(SceneViewport, World->Scene, Client.EngineShowFlags).SetRealtimeUpdate(Client.IsRealtime()));
	const FSceneView* View = Client.CalcSceneView(&ViewFamily);
	if (!View)
	{
		return;
	}

	const FVector2D LocalPerPixel = Geometry.GetLocalSize() / FVector2D(ViewportPixels);
	const FPaintGeometry PaintGeometry = Geometry.ToPaintGeometry();
	DrawElements.PushClip(FSlateClippingZone(Geometry));
	ForEachDecalProjectionEdge(Decal.GetTransformIncludingDecalSize(),
		[View, LocalPerPixel](const FVector& WorldPoint, FVector2D& LocalPoint)
		{
			if (!View->WorldToPixel(WorldPoint, LocalPoint))
			{
				return false;
			}
			LocalPoint *= LocalPerPixel;
			return true;
		},
		[&](const FVector2D& Start, const FVector2D& End)
		{
			FSlateDrawElement::MakeLines(DrawElements, LayerId, PaintGeometry,
				TArray<FVector2f>{FVector2f(Start), FVector2f(End)}, ESlateDrawEffect::None, Color, true, 1.25f);
		});
	DrawElements.PopClip();
}

void SComponentPicker::ForEachDecalProjectionEdge(const FTransform& Transform,
	TFunctionRef<bool(const FVector&, FVector2D&)> Project,
	TFunctionRef<void(const FVector2D&, const FVector2D&)> Emit)
{
	FVector2D Corners[8];
	bool bProjectable[8];
	for (int32 Index = 0; Index < 8; ++Index)
	{
		const FVector Corner((Index & 1) ? 1.0 : -1.0, (Index & 2) ? 1.0 : -1.0, (Index & 4) ? 1.0 : -1.0);
		bProjectable[Index] = Project(Transform.TransformPosition(Corner), Corners[Index]);
	}

	for (int32 Index = 0; Index < 8; ++Index)
	{
		for (int32 AxisBit = 1; AxisBit <= 4; AxisBit <<= 1)
		{
			const int32 Other = Index ^ AxisBit;
			if (Index < Other && bProjectable[Index] && bProjectable[Other])
			{
				Emit(Corners[Index], Corners[Other]);
			}
		}
	}
}

void SComponentPicker::Deactivate()
{
	FEditorDelegates::PostUndoRedo.RemoveAll(this);
	const TSharedPtr<SLevelViewport> Owner = Viewport.Pin();
	ResumePicking();
	Viewport.Reset();
	if (Owner)
	{
		Owner->RemoveOverlayWidget(AsShared());
	}
}

FReply SComponentPicker::ResumePicking()
{
	const bool bReleaseCapture = bDraggingCard;
	bDraggingCard = false;
	bPinned = false;
	MaterialDetails->SetContent(SNullWidget::NullWidget);
	SetTarget(nullptr);
	return bReleaseCapture ? FReply::Handled().ReleaseMouseCapture() : FReply::Handled();
}

bool SComponentPicker::IsActiveIn(const TSharedPtr<SLevelViewport>& InViewport) const
{
	return InViewport.IsValid() && Viewport.Pin() == InViewport;
}

FVector2D SComponentPicker::ClampCardPosition(const FGeometry& Geometry, FVector2D Position) const
{
	const FVector2D Space = Geometry.GetLocalSize() - (Card ? Card->GetDesiredSize() : FVector2D::ZeroVector);
	return FVector2D(FMath::Clamp(Position.X, 0.0, FMath::Max(0.0, Space.X)),
		FMath::Clamp(Position.Y, 0.0, FMath::Max(0.0, Space.Y)));
}

FReply SComponentPicker::BeginCardDrag(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!bPinned || !Target.IsValid() || Event.GetEffectingButton() != EKeys::LeftMouseButton)
	{
		return FReply::Unhandled();
	}

	CardPosition = ClampCardPosition(GetCachedGeometry(), CardPosition);
	bDraggingCard = true;
	return FReply::Handled().CaptureMouse(AsShared()).SetUserFocus(AsShared());
}

FReply SComponentPicker::OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (bPinned && !Target.IsValid())
	{
		return ResumePicking();
	}
	if (bDraggingCard)
	{
		const FVector2D Delta = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()) -
			Geometry.AbsoluteToLocal(Event.GetLastScreenSpacePosition());
		CardPosition = ClampCardPosition(Geometry, CardPosition + Delta);
		return FReply::Handled();
	}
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
		RebuildMaterialDetails();
	}
	return FReply::Handled().SetUserFocus(AsShared());
}

FReply SComponentPicker::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (bDraggingCard && Event.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDraggingCard = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return SCompoundWidget::OnMouseButtonUp(Geometry, Event);
}

void SComponentPicker::OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent)
{
	bDraggingCard = false;
	SCompoundWidget::OnMouseCaptureLost(CaptureLostEvent);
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
		const bool bReleaseCapture = bDraggingCard;
		Deactivate();
		return bReleaseCapture ? FReply::Handled().ReleaseMouseCapture() : FReply::Handled();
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
	const FIntPoint PixelPoint(FMath::FloorToInt(Pixel.X), FMath::FloorToInt(Pixel.Y));
	HHitProxy* Proxy = SceneViewport->GetHitProxy(PixelPoint.X, PixelPoint.Y);
	const HActor* ActorProxy = Proxy && Proxy->IsA(HActor::StaticGetType()) ? static_cast<HActor*>(Proxy) : nullptr;
	USceneComponent* Component = nullptr;
	if (ActorProxy)
	{
		if (const ADecalActor* DecalActor = Cast<ADecalActor>(ActorProxy->Actor.Get()))
		{
			Component = DecalActor->GetDecal();
		}
		else
		{
			Component = FindProjectedDecal(*Owner, *SceneViewport, *ActorProxy, PixelPoint);
			if (!Component)
			{
				Component = const_cast<UPrimitiveComponent*>(ActorProxy->PrimComponent.Get());
			}
		}
	}
	if (Component == Target.Get())
	{
		return;
	}
	SetTarget(Component);

	CardPosition = Cursor + FVector2D(16, 20);
}

UDecalComponent* SComponentPicker::FindProjectedDecal(SLevelViewport& Owner, FViewport& SceneViewport,
	const HActor& Surface, FIntPoint Pixel)
{
	FLevelEditorViewportClient& Client = Owner.GetLevelViewportClient();
	UWorld* World = Client.GetWorld();
	const UPrimitiveComponent* Receiver = Surface.PrimComponent.Get();
	if (!World || !Client.EngineShowFlags.Decals || !Receiver || !Receiver->bReceivesDecals)
	{
		return nullptr;
	}

	const double Now = FPlatformTime::Seconds();
	if (Now >= NextDecalRefresh)
	{
		CachedDecals.Reset();
		for (TObjectIterator<UDecalComponent> It; It; ++It)
		{
			if (It->GetWorld() == World)
			{
				CachedDecals.Add(*It);
			}
		}
		NextDecalRefresh = Now + 1.0;
	}
	if (CachedDecals.IsEmpty())
	{
		return nullptr;
	}

	FSceneViewFamilyContext ViewFamily(FSceneViewFamily::ConstructionValues(&SceneViewport, World->Scene, Client.EngineShowFlags)
		.SetRealtimeUpdate(Client.IsRealtime()));
	const FSceneView* View = Client.CalcSceneView(&ViewFamily);
	if (!View)
	{
		return nullptr;
	}

	const FViewportCursorLocation Ray(View, &Client, Pixel.X, Pixel.Y);
	const FActorPositionTraceResult Hit = FActorPositioning::TraceWorldForPosition(Ray, *View);
	if (Hit.State != FActorPositionTraceResult::HitSuccess || Hit.HitActor.Get() != Surface.Actor.Get())
	{
		return nullptr;
	}

	UDecalComponent* Best = nullptr;
	double BestDistance = 0.0;
	for (const TWeakObjectPtr<UDecalComponent>& Entry : CachedDecals)
	{
		UDecalComponent* Decal = Entry.Get();
		const AActor* DecalOwner = Decal ? Decal->GetOwner() : nullptr;
		if (!DecalOwner || !Decal->SceneProxy || !Decal->IsVisible() || DecalOwner->IsHiddenEd())
		{
			continue;
		}

		const FTransform Transform = Decal->GetTransformIncludingDecalSize();
		const FVector LocalHit = Transform.InverseTransformPosition(Hit.Location).GetAbs();
		if (Transform.GetScale3D().GetAbsMin() <= UE_SMALL_NUMBER || LocalHit.GetMax() > 1.0)
		{
			continue;
		}

		const double Distance = FVector::DistSquared(Hit.Location, Transform.GetLocation());
		if (!Best || Decal->SortOrder > Best->SortOrder ||
			(Decal->SortOrder == Best->SortOrder && Distance < BestDistance))
		{
			Best = Decal;
			BestDistance = Distance;
		}
	}
	return Best;
}

void SComponentPicker::SetTarget(USceneComponent* Component)
{
	if (Target.Get() == Component)
	{
		return;
	}
	if (UPrimitiveComponent* Previous = Cast<UPrimitiveComponent>(Target.Get()))
	{
		Previous->PushHoveredToProxy(false);
	}
	Target = Component;
	ForceVolatile(Component && Component->IsA<UDecalComponent>());
	if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Component))
	{
		Primitive->PushHoveredToProxy(true);
	}
	if (const TSharedPtr<SLevelViewport> Owner = Viewport.Pin())
	{
		if (FViewport* SceneViewport = Owner->GetActiveViewport())
		{
			SceneViewport->InvalidateDisplay();
		}
	}
}

void SComponentPicker::RefreshPinnedMaterials()
{
	if (bPinned)
	{
		if (Target.IsValid())
		{
			RebuildMaterialDetails();
		}
		else
		{
			ResumePicking();
		}
	}
}

void SComponentPicker::SetSlotMaterial(const FAssetData& Asset, int32 SlotIndex)
{
	UStaticMeshComponent* Mesh = Cast<UStaticMeshComponent>(Target.Get());
	UDecalComponent* Decal = Cast<UDecalComponent>(Target.Get());
	if (!bPinned || !(Mesh ? SlotIndex >= 0 && SlotIndex < Mesh->GetNumMaterials() : Decal && SlotIndex == 0))
	{
		return;
	}

	UMaterialInterface* Material = Cast<UMaterialInterface>(Asset.GetAsset());
	if (!Material || (Decal && !IsDecalMaterial(Material)) || GetPickerMaterial(Target.Get(), SlotIndex) == Material)
	{
		return;
	}

	const FScopedTransaction Transaction(LOCTEXT("AssignMaterial", "Assign Component Material"));
	Target->Modify();
	if (Decal)
	{
		Decal->SetDecalMaterial(Material);
	}
	else
	{
		Mesh->SetMaterial(SlotIndex, Material);
	}
}

void SComponentPicker::RebuildMaterialDetails()
{
	const UDecalComponent* Decal = Cast<UDecalComponent>(Target.Get());
	const UStaticMeshComponent* MeshComponent = Cast<UStaticMeshComponent>(Target.Get());
	const int32 MaterialCount = Decal ? 1 : (MeshComponent ? MeshComponent->GetNumMaterials() : 0);
	if (MaterialCount == 0)
	{
		MaterialDetails->SetContent(SNullWidget::NullWidget);
		return;
	}

	const TSharedRef<SScrollBox> Rows = SNew(SScrollBox);


	const TSharedPtr<FAssetThumbnailPool> Pool = UThumbnailManager::Get().GetSharedThumbnailPool();
	const TWeakObjectPtr<USceneComponent> WeakComponent = Target;
	const TArray<FName> SlotNames = MeshComponent ? MeshComponent->GetMaterialSlotNames() : TArray<FName>();
	for (int32 Index = 0; Index < MaterialCount; ++Index)
	{
		const FText Slot = Decal ? LOCTEXT("DecalMaterial", "Decal Material") :
			(SlotNames.IsValidIndex(Index) && !SlotNames[Index].IsNone()
				? FText::FromName(SlotNames[Index]) : FText::AsNumber(Index));
		// clang-format off
		Rows->AddSlot()
		.Padding(0, 3)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(STextBlock)
				.Text(Slot)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UMaterialInterface::StaticClass())
				.AllowClear(false)
				.AllowCreate(false)
				.ThumbnailPool(Pool)
				.ThumbnailSizeOverride(FIntPoint(64, 64))
				.ObjectPath_Lambda([WeakComponent, Index]
				{
					const UMaterialInterface* Material = GetPickerMaterial(WeakComponent.Get(), Index);
					return Material && Material->IsAsset() ? Material->GetPathName() : FString();
				})
				.OnObjectChanged(this, &SComponentPicker::SetSlotMaterial, Index)
				.CustomButtonSlot()
				[
					PropertyCustomizationHelpers::MakeEditButton(FSimpleDelegate::CreateLambda([WeakComponent, Index]
					{
						UMaterialInterface* Material = GetPickerMaterial(WeakComponent.Get(), Index);
						if (Material && Material->IsAsset() && GEditor)
						{
							GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Material);
						}
					}), LOCTEXT("EditMaterial", "Edit material"), TAttribute<bool>::CreateLambda([WeakComponent, Index]
					{
						UMaterialInterface* Material = GetPickerMaterial(WeakComponent.Get(), Index);
						UAssetEditorSubsystem* Editor = GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr;
						return Material && Material->IsAsset() && Editor &&
							Editor->CanOpenEditorForAsset(Material, EAssetTypeActivationOpenedMethod::Edit, nullptr);
					}))
				]
			]
		];
		// clang-format on
	}
	// clang-format off
	MaterialDetails->SetContent(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 0, 0, 5)
		[
			SNew(SSeparator)
		]
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0, 0, 0, 2)
		[
			SNew(STextBlock)
			.Text(FText::Format(LOCTEXT("MaterialCount", "Materials ({0})"),
				FText::AsNumber(MaterialCount)))
			.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
		]
		+ SVerticalBox::Slot()
		.FillHeight(1)
		[
			Rows
		]);
	// clang-format on
}

FText SComponentPicker::GetTargetText() const
{
	const USceneComponent* Component = Target.Get();
	const AActor* Actor = Component ? Component->GetOwner() : nullptr;
	if (!Actor)
	{
		return FText::GetEmpty();
	}

	const FText ActorLabel = FText::FromString(Actor->GetActorLabel());
	const FText ComponentLabel = FText::Format(LOCTEXT("ComponentWithType", "{0} · {1}"),
		FText::FromString(Component->GetName()), Component->GetClass()->GetDisplayNameText());
	if (const UDecalComponent* Decal = Cast<UDecalComponent>(Component))
	{
		const FVector Size = Decal->DecalSize;
		return FText::Format(LOCTEXT("DecalTarget", "{0}\n↳ {1}\nSort Order: {2}\nProjection Size: {3} × {4} × {5}"),
			ActorLabel, ComponentLabel, FText::AsNumber(Decal->SortOrder),
			FText::AsNumber(Size.X), FText::AsNumber(Size.Y), FText::AsNumber(Size.Z));
	}
	if (const UStaticMesh* Mesh = IntelligentComponent::GetStaticMesh(Cast<UPrimitiveComponent>(Component)))
	{
		return FText::Format(LOCTEXT("TargetWithMesh", "{0}\n↳ {1}\n{2}"), ActorLabel, ComponentLabel,
			FText::FromString(Mesh->GetName()));
	}
	return FText::Format(LOCTEXT("TargetWithoutMesh", "{0}\n↳ {1}"), ActorLabel, ComponentLabel);
}

#undef LOCTEXT_NAMESPACE
