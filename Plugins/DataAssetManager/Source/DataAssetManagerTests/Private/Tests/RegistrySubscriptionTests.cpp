// Copyright (c) 2026 DimAlek. All Rights Reserved.
#include "Tests/DataAssetManagerTestHelpers.h"
#include "Services/DataAssetRegistrySubscription.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRegistrySubscriptionLifetimeTest, "DataAssetManager.Integration.RegistrySubscription.ReleaseStopsCallbacks", DataAssetManagerFlags::Flags)

/** @brief Uses real registry events to verify callbacks stop when the subscription owner is released. */
bool FRegistrySubscriptionLifetimeTest::RunTest(const FString& Parameters)
{
	using namespace DataAssetManagerTests;
	FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().WaitForCompletion();
	int32 Added = 0;
	TUniquePtr<FDataAssetRegistrySubscription> Subscription = MakeUnique<FDataAssetRegistrySubscription>(
		[&Added](const FAssetData&) { ++Added; },
		[](const FAssetData&) {},
		[](const FAssetData&, const FString&) {});
	{
		FScopedTestDataAsset First(MakeUniqueAssetName(TEXT("Subscribed")));
		TestNotNull(TEXT("First fixture created"), First.GetAsset());
		TestTrue(TEXT("Live subscription receives registry events"), Added > 0);
	}
	Subscription.Reset();
	const int32 Before = Added;
	{
		FScopedTestDataAsset Second(MakeUniqueAssetName(TEXT("Unsubscribed")));
		TestNotNull(TEXT("Second fixture created"), Second.GetAsset());
	}
	TestEqual(TEXT("Released subscription receives no further events"), Added, Before);
	return true;
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FRegistryInitialScanTest, "DataAssetManager.Integration.RegistrySubscription.InitialScan", DataAssetManagerFlags::Flags)

/** @brief Enumerates ready, deferred completion and pending destruction scenarios. */
void FRegistryInitialScanTest::GetTests(TArray<FString>& Names, TArray<FString>& Commands) const
{
	Names.Add(TEXT("AlreadyReady"));
	Commands.Add(TEXT("AlreadyReady"));
	Names.Add(TEXT("DeferredCompletion"));
	Commands.Add(TEXT("DeferredCompletion"));
	Names.Add(TEXT("ReleaseBeforeCompletion"));
	Commands.Add(TEXT("ReleaseBeforeCompletion"));
}

/** @brief Verifies real binding ownership and one-shot refresh without broadcasting synthetic global events. */
bool FRegistryInitialScanTest::RunTest(const FString& Parameters)
{
	using namespace DataAssetManagerTests;
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	Registry.WaitForCompletion();

	int32 RefreshCount = 0;
	int32 AddedCount = 0;
	bool bAttachedDuringRefresh = false;
	FDataAssetRegistrySubscription* ObservedSubscription = nullptr;
	const auto OnAdded = [&AddedCount](const FAssetData&) { ++AddedCount; };
	const auto OnRefresh = [&]()
	{
		++RefreshCount;
		bAttachedDuringRefresh = ObservedSubscription
			&& ObservedSubscription->AddedHandle.IsValid()
			&& ObservedSubscription->RemovedHandle.IsValid()
			&& ObservedSubscription->RenamedHandle.IsValid();
	};

	TUniquePtr<FDataAssetRegistrySubscription> Subscription;
	if (Parameters == TEXT("AlreadyReady"))
	{
		Subscription = MakeUnique<FDataAssetRegistrySubscription>(OnAdded, nullptr, nullptr, OnRefresh);
	}
	else
	{
		// Only the scan-state decision is controlled; bindings and completion use production code.
		Subscription.Reset(new FDataAssetRegistrySubscription(true, OnAdded, nullptr, nullptr, OnRefresh));
	}
	ObservedSubscription = Subscription.Get();
	TestEqual(TEXT("Construction never invokes refresh synchronously"), RefreshCount, 0);

	if (Parameters == TEXT("AlreadyReady"))
	{
		TestTrue(TEXT("Ready registry attaches immediately"), Subscription->AddedHandle.IsValid());
		TestFalse(TEXT("Ready registry has no pending completion"), Subscription->LoadedHandle.IsValid());
		Subscription->HandleInitialScanCompleted();
		TestEqual(TEXT("No deferred refresh is scheduled for a ready registry"), RefreshCount, 0);
		return true;
	}

	TestTrue(TEXT("Pending scan registers its completion binding"), Registry.OnFilesLoaded().IsBoundToObject(Subscription.Get()));
	TestFalse(TEXT("Asset events wait for completion"), Subscription->AddedHandle.IsValid());
	if (Parameters == TEXT("ReleaseBeforeCompletion"))
	{
		const void* SubscriptionAddress = Subscription.Get();
		Subscription.Reset();
		ObservedSubscription = nullptr;
		TestFalse(TEXT("Destruction removes the pending binding"), Registry.OnFilesLoaded().IsBoundToObject(SubscriptionAddress));
		TestEqual(TEXT("Destruction does not invoke refresh"), RefreshCount, 0);
		return true;
	}

	Subscription->HandleInitialScanCompleted();
	TestEqual(TEXT("Completion requests exactly one refresh"), RefreshCount, 1);
	TestTrue(TEXT("Asset events attach before refresh"), bAttachedDuringRefresh);
	TestFalse(TEXT("Completion clears its pending handle"), Subscription->LoadedHandle.IsValid());
	TestFalse(TEXT("Completion removes its one-shot binding"), Registry.OnFilesLoaded().IsBoundToObject(Subscription.Get()));
	Subscription->HandleInitialScanCompleted();
	TestEqual(TEXT("Repeated completion cannot repeat refresh"), RefreshCount, 1);
	{
		FScopedTestDataAsset Fixture(MakeUniqueAssetName(TEXT("AfterInitialScan")));
		TestNotNull(TEXT("Fixture exists"), Fixture.GetAsset());
		TestTrue(TEXT("Completed subscription receives real asset events"), AddedCount > 0);
	}
	return true;
}
