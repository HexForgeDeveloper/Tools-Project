#include "UI/SComponentPicker.h"

#include "AssetRegistry/AssetData.h"
#include "Components/DecalComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"
#include "Input/Events.h"
#include "Misc/AutomationTest.h"
#include "Widgets/Layout/SBorder.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FComponentPickerLifecycleTest,
	"IntelligentViewport.ComponentPicker.LockResumeAndExit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::HighPriority)

/** @brief Checks pointer and keyboard transitions with a seeded target and no rendered viewport. */
bool FComponentPickerLifecycleTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SComponentPicker> Picker = SNew(SComponentPicker);
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>();
	const FGeometry Geometry;
	const FPointerEvent Click(0, FVector2D::ZeroVector, FVector2D::ZeroVector,
		{EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0.0f, FModifierKeysState());

	Picker->OnMouseButtonDown(Geometry, Click);
	TestFalse(TEXT("Clicking without a component does not pin the card"), Picker->bPinned);

	Picker->SetTarget(Component);
	TestTrue(TEXT("Click is consumed instead of changing scene selection"),
		Picker->OnMouseButtonDown(Geometry, Click).IsEventHandled());
	TestTrue(TEXT("Click locks the displayed component"), Picker->bPinned);
	TestTrue(TEXT("Pinned header starts a drag"), Picker->BeginCardDrag(Geometry, Click).IsEventHandled());
	const FGeometry ViewportGeometry = FGeometry::MakeRoot(FVector2D(640, 480), FSlateLayoutTransform());
	const FPointerEvent Drag(0, FVector2D(32, 24), FVector2D::ZeroVector,
		{EKeys::LeftMouseButton}, EKeys::Invalid, 0.0f, FModifierKeysState());
	Picker->OnMouseMove(ViewportGeometry, Drag);
	TestEqual(TEXT("Dragging moves the card in viewport coordinates"), Picker->CardPosition, FVector2D(32, 24));
	TestTrue(TEXT("Releasing the button ends the drag"), Picker->OnMouseButtonUp(ViewportGeometry, Click).IsEventHandled());
	TestFalse(TEXT("The drag flag is cleared after release"), Picker->bDraggingCard);
	Picker->OnMouseMove(Geometry, FPointerEvent());
	Picker->OnMouseLeave(FPointerEvent());
	TestTrue(TEXT("Moving the mouse away preserves the pinned component"), Picker->Target.Get() == Component);

	TestTrue(TEXT("Resume Picking handles the action"), Picker->ResumePicking().IsEventHandled());
	TestFalse(TEXT("Resume Picking unlocks the card"), Picker->bPinned);
	TestFalse(TEXT("Resume Picking clears the previous component"), Picker->Target.IsValid());
	Picker->SetTarget(Component);
	Picker->OnMouseLeave(FPointerEvent());
	TestFalse(TEXT("Leaving clears an unpinned hover target"), Picker->Target.IsValid());

	Picker->SetTarget(Component);
	Picker->OnMouseButtonDown(Geometry, Click);
	const FKeyEvent Escape(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
	TestTrue(TEXT("Escape is handled"), Picker->OnKeyDown(Geometry, Escape).IsEventHandled());
	TestFalse(TEXT("Escape clears the pinned component"), Picker->Target.IsValid());
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FComponentPickerDragBoundsTest,
	"IntelligentViewport.ComponentPicker.DragStaysInsideViewport",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::HighPriority)

/** @brief Verifies both drag limits with a measured card and a synthetic viewport. */
bool FComponentPickerDragBoundsTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SComponentPicker> Picker = SNew(SComponentPicker);
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>();
	Picker->SetTarget(Component);
	const FPointerEvent Click(0, FVector2D::ZeroVector, FVector2D::ZeroVector,
		{EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0.0f, FModifierKeysState());
	const FGeometry Geometry = FGeometry::MakeRoot(FVector2D(640, 480), FSlateLayoutTransform());
	Picker->OnMouseButtonDown(Geometry, Click);
	Picker->SlatePrepass(1.0f);
	const FVector2D CardSize = Picker->Card->GetDesiredSize();
	if (!TestTrue(TEXT("The pinned card has a measured size"), CardSize.X > 0.0 && CardSize.Y > 0.0))
	{
		return false;
	}
	const FVector2D Travel(320, 240);
	const FGeometry ViewportGeometry = FGeometry::MakeRoot(CardSize + Travel, FSlateLayoutTransform());
	if (!TestTrue(TEXT("The pinned header starts a drag"), Picker->BeginCardDrag(ViewportGeometry, Click).IsEventHandled()))
	{
		return false;
	}

	const FPointerEvent DragPastBottomRight(0, FVector2D(2048, 2048), FVector2D::ZeroVector,
		{EKeys::LeftMouseButton}, EKeys::Invalid, 0.0f, FModifierKeysState());
	Picker->OnMouseMove(ViewportGeometry, DragPastBottomRight);
	TestTrue(TEXT("The entire card stays inside the bottom and right edges"), Picker->CardPosition.Equals(Travel));

	const FPointerEvent DragPastTopLeft(0, FVector2D::ZeroVector, FVector2D(2048, 2048),
		{EKeys::LeftMouseButton}, EKeys::Invalid, 0.0f, FModifierKeysState());
	Picker->OnMouseMove(ViewportGeometry, DragPastTopLeft);
	TestEqual(TEXT("The card stops at the top and left edges"), Picker->CardPosition, FVector2D::ZeroVector);
	TestTrue(TEXT("Dragging preserves the pinned component"), Picker->bPinned && Picker->Target.Get() == Component);
	Picker->OnMouseButtonUp(ViewportGeometry, Click);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FComponentPickerLostTargetTest,
	"IntelligentViewport.ComponentPicker.LostTargetResumesPicking",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::HighPriority)

/** @brief Checks that an invalidated pinned component cancels a drag and permits a new pin. */
bool FComponentPickerLostTargetTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SComponentPicker> Picker = SNew(SComponentPicker);
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>();
	const FGeometry Geometry = FGeometry::MakeRoot(FVector2D(640, 480), FSlateLayoutTransform());
	const FPointerEvent Click(0, FVector2D::ZeroVector, FVector2D::ZeroVector,
		{EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0.0f, FModifierKeysState());
	Picker->SetTarget(Component);
	Picker->OnMouseButtonDown(Geometry, Click);
	if (!TestTrue(TEXT("The original component is pinned and dragging"),
		Picker->BeginCardDrag(Geometry, Click).IsEventHandled()))
	{
		return false;
	}
	Component->MarkAsGarbage();
	TestFalse(TEXT("The weak reference becomes invalid"), Picker->Target.IsValid());

	const FReply Reply = Picker->OnMouseMove(Geometry, FPointerEvent());
	TestTrue(TEXT("Invalidation releases pointer capture"), Reply.ShouldReleaseMouse());
	TestFalse(TEXT("Dragging stops after target loss"), Picker->bDraggingCard);
	TestFalse(TEXT("The picker leaves pinned mode"), Picker->bPinned);

	UStaticMeshComponent* Replacement = NewObject<UStaticMeshComponent>();
	Picker->SetTarget(Replacement);
	TestTrue(TEXT("A new component can be pinned"), Picker->OnMouseButtonDown(Geometry, Click).IsEventHandled());
	TestTrue(TEXT("The new component is pinned"), Picker->bPinned && Picker->Target.Get() == Replacement);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FComponentPickerCaptureLostTest,
	"IntelligentViewport.ComponentPicker.CaptureLossStopsDrag",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter | EAutomationTestFlags::HighPriority)

/** @brief Ensures losing pointer capture stops movement without unpinning the card. */
bool FComponentPickerCaptureLostTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SComponentPicker> Picker = SNew(SComponentPicker);
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>();
	const FGeometry Geometry = FGeometry::MakeRoot(FVector2D(640, 480), FSlateLayoutTransform());
	const FPointerEvent Click(0, FVector2D::ZeroVector, FVector2D::ZeroVector,
		{EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0.0f, FModifierKeysState());
	Picker->SetTarget(Component);
	Picker->OnMouseButtonDown(Geometry, Click);
	if (!TestTrue(TEXT("The pinned header starts a drag"), Picker->BeginCardDrag(Geometry, Click).IsEventHandled()))
	{
		return false;
	}
	const FVector2D PositionBeforeCaptureLoss = Picker->CardPosition;
	Picker->OnMouseCaptureLost(FCaptureLostEvent());
	const FPointerEvent Move(0, FVector2D(32, 24), FVector2D::ZeroVector,
		{EKeys::LeftMouseButton}, EKeys::Invalid, 0.0f, FModifierKeysState());
	Picker->OnMouseMove(Geometry, Move);

	TestFalse(TEXT("The drag flag is cleared"), Picker->bDraggingCard);
	TestEqual(TEXT("The card no longer follows the pointer"), Picker->CardPosition, PositionBeforeCaptureLoss);
	TestTrue(TEXT("Capture loss preserves the pin"), Picker->bPinned && Picker->Target.Get() == Component);
	TestTrue(TEXT("A new drag can start after capture loss"), Picker->BeginCardDrag(Geometry, Click).IsEventHandled());
	Picker->OnMouseButtonUp(Geometry, Click);
	return true;
}


IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FComponentPickerMaterialTest,
	"IntelligentViewport.ComponentPicker.MaterialAssignment",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/** @brief Exercises the production material callback against transient components. */
bool FComponentPickerMaterialTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SComponentPicker> Picker = SNew(SComponentPicker);
	UMaterial* SurfaceMaterial = UMaterial::GetDefaultMaterial(MD_Surface);
	UMaterial* DecalMaterial = UMaterial::GetDefaultMaterial(MD_DeferredDecal);
	if (!TestNotNull(TEXT("Engine surface material"), SurfaceMaterial) ||
		!TestNotNull(TEXT("Engine decal material"), DecalMaterial))
	{
		return false;
	}
	const FAssetData SurfaceAsset(SurfaceMaterial);
	const FAssetData DecalAsset(DecalMaterial);
	const FGeometry Geometry;
	const FPointerEvent Click(0, FVector2D::ZeroVector, FVector2D::ZeroVector,
		{EKeys::LeftMouseButton}, EKeys::LeftMouseButton, 0.0f, FModifierKeysState());

	UStaticMesh* Mesh = NewObject<UStaticMesh>();
	Mesh->GetStaticMaterials().SetNum(2);
	UStaticMeshComponent* MeshComponent = NewObject<UStaticMeshComponent>();
	MeshComponent->SetStaticMesh(Mesh);
	Picker->SetTarget(MeshComponent);
	const UMaterialInterface* FirstSlot = MeshComponent->GetMaterial(0);
	const UMaterialInterface* SecondSlot = MeshComponent->GetMaterial(1);
	Picker->SetSlotMaterial(SurfaceAsset, 1);
	TestTrue(TEXT("An unpinned mesh is not changed"), MeshComponent->GetMaterial(1) == SecondSlot);
	Picker->OnMouseButtonDown(Geometry, Click);
	Picker->SetSlotMaterial(SurfaceAsset, 1);
	TestTrue(TEXT("The chosen mesh slot receives the material"), MeshComponent->GetMaterial(1) == SurfaceMaterial);
	TestTrue(TEXT("The other mesh slot is unchanged"), MeshComponent->GetMaterial(0) == FirstSlot);
	Picker->SetSlotMaterial(SurfaceAsset, 2);
	TestNull(TEXT("An invalid slot does not receive a material"), MeshComponent->GetMaterial(2));

	Picker->ResumePicking();
	UDecalComponent* Decal = NewObject<UDecalComponent>();
	Picker->SetTarget(Decal);
	Picker->OnMouseButtonDown(Geometry, Click);
	const UMaterialInterface* InitialDecal = Decal->GetDecalMaterial();
	Picker->SetSlotMaterial(DecalAsset, 1);
	TestTrue(TEXT("A decal only accepts slot zero"), Decal->GetDecalMaterial() == InitialDecal);
	Picker->SetSlotMaterial(DecalAsset, 0);
	TestTrue(TEXT("The decal accepts a deferred decal material"), Decal->GetDecalMaterial() == DecalMaterial);
	Picker->SetSlotMaterial(SurfaceAsset, 0);
	TestTrue(TEXT("A surface material cannot replace the decal material"), Decal->GetDecalMaterial() == DecalMaterial);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FComponentPickerDecalProjectionTest,
	"IntelligentViewport.ComponentPicker.DecalProjectionEdges",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/** @brief Checks scaled and rotated world corners and edges emitted to the draw path. */
bool FComponentPickerDecalProjectionTest::RunTest(const FString& Parameters)
{
	const FTransform Transform(FRotator(0, 90, 0), FVector(30, 40, 50), FVector(2, 3, 5));
	TArray<TPair<FVector2D, FVector2D>> Edges;
	const auto Emit = [&Edges](const FVector2D& Start, const FVector2D& End)
	{
		Edges.Emplace(Start, End);
	};
	const auto Project = [](const FVector& WorldPoint, FVector2D& Point)
	{
		Point = FVector2D(WorldPoint.X, WorldPoint.Y + 10 * WorldPoint.Z);
		return true;
	};
	SComponentPicker::ForEachDecalProjectionEdge(Transform, Project, Emit);
	TestEqual(TEXT("All twelve box edges are emitted"), Edges.Num(), 12);
	for (int32 Index = 0; Index < Edges.Num(); ++Index)
	{
		const auto& Edge = Edges[Index];
		const double Length = (Edge.Key - Edge.Value).Size();
		TestTrue(TEXT("Each edge joins adjacent corners"),
			FMath::IsNearlyEqual(Length, 4.0) || FMath::IsNearlyEqual(Length, 6.0) || FMath::IsNearlyEqual(Length, 100.0));
		for (int32 Previous = 0; Previous < Index; ++Previous)
		{
			const auto& Other = Edges[Previous];
			TestFalse(TEXT("No duplicate edge in either direction"),
				(Edge.Key.Equals(Other.Key) && Edge.Value.Equals(Other.Value)) ||
				(Edge.Key.Equals(Other.Value) && Edge.Value.Equals(Other.Key)));
		}
	}
	TestTrue(TEXT("A rotated and translated lower edge reaches the expected coordinates"),
		Edges.ContainsByPredicate([](const TPair<FVector2D, FVector2D>& Edge)
		{
			return Edge.Key.Equals(FVector2D(33, 488)) && Edge.Value.Equals(FVector2D(33, 492));
		}));

	Edges.Reset();
	SComponentPicker::ForEachDecalProjectionEdge(Transform,
		[Project](const FVector& WorldPoint, FVector2D& Point)
		{
			return WorldPoint.Z >= 50 && Project(WorldPoint, Point);
		}, Emit);
	TestEqual(TEXT("Only edges with both endpoints projectable remain"), Edges.Num(), 4);
	return true;
}

#endif
