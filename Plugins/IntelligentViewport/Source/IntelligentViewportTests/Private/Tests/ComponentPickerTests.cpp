#include "UI/SComponentPicker.h"

#include "Components/StaticMeshComponent.h"
#include "Input/Events.h"
#include "Misc/AutomationTest.h"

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

#endif
