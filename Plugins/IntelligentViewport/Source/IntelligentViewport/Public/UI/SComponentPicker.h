#pragma once

#include "Widgets/SCompoundWidget.h"

class SBorder;
class SBox;
class SLevelViewport;
class UPrimitiveComponent;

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
	/** @brief Allows the test module to seed a component without a rendered hit proxy. */
	friend class FComponentPickerLifecycleTest;

	/** @brief Lets the overlay handle Escape while the picker is active. */
	bool SupportsKeyboardFocus() const override { return true; }

	/** @brief Updates the hovered component and anchors the card next to the cursor. */
	FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** @brief Locks the displayed component before the viewport changes scene selection. */
	FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;

	/** @brief Clears hover feedback when the pointer leaves the viewport. */
	void OnMouseLeave(const FPointerEvent& Event) override;

	/** @brief Exits the inspector on Escape. */
	FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	/** @brief Transfers the native editor hover highlight to the current component. */
	void SetTarget(UPrimitiveComponent* Component);

	/** @brief Unpins the card and resumes hover picking in the current viewport. */
	FReply ResumePicking();

	/** @brief Builds the material rows for the newly pinned component. */
	void RebuildMaterialDetails();

	/** @brief Resolves a component from the viewport's rendered hit proxy. */
	void UpdateTarget(const FGeometry& Geometry, const FPointerEvent& Event);

	/** @brief Describes the current actor, component and optional mesh. */
	FText GetTargetText() const;

	TWeakPtr<SLevelViewport> Viewport;
	TWeakObjectPtr<UPrimitiveComponent> Target;
	TSharedPtr<SBorder> Card;
	TSharedPtr<SBox> MaterialDetails;
	FVector2D CardPosition = FVector2D::ZeroVector;
	bool bPinned = false;
};
