#pragma once

#include "Widgets/SCompoundWidget.h"

class SBorder;
class SBox;
class SLevelViewport;
class UDecalComponent;
class USceneComponent;
class FViewport;
struct HActor;
struct FAssetData;

/** @brief Inspects rendered components in one Level Viewport without selecting them on hover. */
class INTELLIGENTVIEWPORT_API SComponentPicker final : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SComponentPicker) {}
		SLATE_ARGUMENT(TWeakPtr<SLevelViewport>, Viewport)
	SLATE_END_ARGS()

	/** @brief Builds the hover card and actions for a pinned component. */
	void Construct(const FArguments& InArgs);

	/** @brief Clears the current target and removes the overlay from its viewport. */
	void Deactivate();

	/** @brief Returns whether this overlay belongs to the given viewport. */
	bool IsActiveIn(const TSharedPtr<SLevelViewport>& InViewport) const;

private:
	/** @brief Draws the decal wireframe beneath the card in the owning viewport. */
	int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

	/** @brief Projects the oriented decal volume onto the viewport overlay. */
	void PaintDecalProjection(const UDecalComponent& Decal, const FGeometry& Geometry, FSlateWindowElementList& DrawElements, int32 LayerId, const FLinearColor& Color) const;
	
	/** @brief Emits each projected box edge once, omitting unprojectable endpoints. */
	static void ForEachDecalProjectionEdge(const FTransform& Transform, TFunctionRef<bool(const FVector&, FVector2D&)> Project, TFunctionRef<void(const FVector2D&, const FVector2D&)> Emit);

#if WITH_DEV_AUTOMATION_TESTS
	/** @brief Allows the test module to seed a component without a rendered hit proxy. */
	friend class FComponentPickerLifecycleTest;
	friend class FComponentPickerDragBoundsTest;
	friend class FComponentPickerLostTargetTest;
	friend class FComponentPickerCaptureLostTest;
	friend class FComponentPickerMaterialTest;
	friend class FComponentPickerDecalProjectionTest;
#endif

	/** @brief Lets the overlay handle Escape while the picker is active. */
	bool SupportsKeyboardFocus() const override { return true; }

	/** @brief Updates the hovered component and anchors the card next to the cursor. */
	FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** @brief Locks the displayed component before the viewport changes scene selection. */
	FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** @brief Starts a left-button drag from the pinned header. */
	FReply BeginCardDrag(const FGeometry& Geometry, const FPointerEvent& Event);

	/** @brief Ends the drag and releases the pointer. */
	FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** @brief Cancels the drag when Slate takes away pointer capture. */
	void OnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;

	/** @brief Keeps the card inside the viewport in local Slate units. */
	FVector2D ClampCardPosition(const FGeometry& Geometry, FVector2D Position) const;

	/** @brief Clears hover feedback when the pointer leaves the viewport. */
	void OnMouseLeave(const FPointerEvent& Event) override;

	/** @brief Exits the inspector on Escape. */
	FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	/** @brief Transfers the native editor hover highlight to the current component. */
	void SetTarget(USceneComponent* Component);

	/** @brief Unpins the card and resumes hover picking in the current viewport. */
	FReply ResumePicking();

	/** @brief Builds the material rows for the newly pinned component. */
	void RebuildMaterialDetails();

	/** @brief Refreshes the pinned slot display after an editor undo or redo. */
	void RefreshPinnedMaterials();

	/** @brief Applies a material chosen in the asset field to one component slot. */
	void SetSlotMaterial(const FAssetData& Asset, int32 SlotIndex);

	/** @brief Resolves a component from the viewport's rendered hit proxy. */
	void UpdateTarget(const FGeometry& Geometry, const FPointerEvent& Event);

	/** @brief Finds the highest-priority decal whose projection volume covers a traced receiver. */
	UDecalComponent* FindProjectedDecal(SLevelViewport& Owner, FViewport& SceneViewport, const HActor& Surface,
		FIntPoint Pixel);

	/** @brief Describes the current actor, component and optional mesh. */
	FText GetTargetText() const;

	/** @brief Weak reference to the level viewport that owns this overlay. */
	TWeakPtr<SLevelViewport> Viewport;

	/** @brief Currently hovered or pinned component, without extending its lifetime. */
	TWeakObjectPtr<USceneComponent> Target;

	/** @brief Weak references to decal candidates for the current viewport world. */
	TArray<TWeakObjectPtr<UDecalComponent>> CachedDecals;

	/** @brief Earliest platform time, in seconds, for rebuilding the decal cache. */
	double NextDecalRefresh = 0.0;

	/** @brief Border widget whose desired size bounds the card's position. */
	TSharedPtr<SBorder> Card;

	/** @brief Container for the material rows shown while the card is pinned. */
	TSharedPtr<SBox> MaterialDetails;

	/** @brief Card offset in local Slate units relative to the overlay. */
	FVector2D CardPosition = FVector2D::ZeroVector;

	/** @brief Whether the current target is locked instead of following hover. */
	bool bPinned = false;

	/** @brief Whether a drag started on the pinned card header is active. */
	bool bDraggingCard = false;
};
