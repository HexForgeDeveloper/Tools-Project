// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Tests/DataAssetManagerTestTypes.h"
#include "Types/FolderTreeTypes.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/ScopeExit.h"
#include "UI/SFolderTreeWidget.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFolderTreeParentLifetimeTest,
	"DataAssetManager.Unit.FolderTree.ParentDoesNotRetainNodes",
	DataAssetManagerFlags::Flags)

/** @brief Verifies parent links preserve navigation without creating ownership cycles. */
bool FFolderTreeParentLifetimeTest::RunTest(const FString& Parameters)
{
	TSharedPtr<FAssetTreeFolderNode> Root = MakeShared<FAssetTreeFolderNode>();
	TSharedPtr<FAssetTreeFolderNode> Child = MakeShared<FAssetTreeFolderNode>();

	Root->FolderPath = TEXT("/Game");
	Child->FolderPath = TEXT("/Game/Data");
	Root->SubItems.Add(Child);
	Child->Parent = Root;

	const TWeakPtr<FAssetTreeFolderNode> WeakRoot = Root;
	const TWeakPtr<FAssetTreeFolderNode> WeakChild = Child;

	TestTrue(TEXT("Child can resolve its live parent"), Child->Parent.Pin() == Root);

	Root.Reset();

	TestFalse(TEXT("Retained child does not keep its parent alive"), WeakRoot.IsValid());
	TestFalse(TEXT("Parent link expires after parent destruction"), Child->Parent.IsValid());
	TestTrue(TEXT("Explicitly retained child remains alive"), WeakChild.IsValid());

	// Also break the link when diagnosing an older implementation with strong parent ownership.
	Child->Parent.Reset();
	Child.Reset();

	TestFalse(TEXT("Child is released after its last owner"), WeakChild.IsValid());
	TestFalse(TEXT("Root remains released"), WeakRoot.IsValid());

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFolderTreeHierarchyTest,
	"DataAssetManager.Unit.FolderTree.DirectChildrenOnly",
	DataAssetManagerFlags::Flags)

/** @brief Verifies the actual folder builder places each nested path under its immediate parent exactly once. */
bool FFolderTreeHierarchyTest::RunTest(const FString& Parameters)
{
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registry.WaitForCompletion();

	const FString RootPath = TEXT("/Game/FolderTreeTest_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const TArray<FString> Paths = {
		RootPath,
		RootPath / TEXT("A"),
		RootPath / TEXT("A/B"),
		RootPath / TEXT("A/B/C")
	};

	ON_SCOPE_EXIT
	{
		for (int32 Index = Paths.Num() - 1; Index >= 0; --Index)
		{
			Registry.RemovePath(Paths[Index]);
		}
	};

	for (const FString& Path : Paths)
	{
		if (!TestTrue(TEXT("Fixture path is registered"), Registry.AddPath(Path)))
		{
			return false;
		}
	}

	TSharedRef<SFolderTreeWidget> Widget = SNew(SFolderTreeWidget);
	TSharedPtr<FAssetTreeFolderNode> Root = MakeShared<FAssetTreeFolderNode>();
	Root->FolderPath = RootPath;

	Widget->PopulatePluginSubFolders(Root);

	TSharedPtr<FAssetTreeFolderNode> Current = Root;
	for (int32 Index = 1; Index < Paths.Num(); ++Index)
	{
		if (!TestEqual(TEXT("Each level contains exactly one direct child"), Current->SubItems.Num(), 1))
		{
			return false;
		}

		const TSharedPtr<FAssetTreeFolderNode> Child = Current->SubItems[0];
		if (!TestTrue(TEXT("Child exists"), Child.IsValid()))
		{
			return false;
		}

		TestEqual(TEXT("Child has the expected full path"), Child->FolderPath, Paths[Index]);
		TestTrue(TEXT("Child points to its immediate parent"), Child->Parent.Pin() == Current);
		Current = Child;
	}

	TestTrue(TEXT("Leaf has no children"), Current->SubItems.IsEmpty());
	return true;
}

#endif