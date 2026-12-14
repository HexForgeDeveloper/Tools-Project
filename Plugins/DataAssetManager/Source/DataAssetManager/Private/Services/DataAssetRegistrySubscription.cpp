// Copyright (c) 2026 DimAlek. All Rights Reserved.
#include "Services/DataAssetRegistrySubscription.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Modules/ModuleManager.h"

FDataAssetRegistrySubscription::FDataAssetRegistrySubscription(TFunction<void(const FAssetData&)> OnAdded, TFunction<void(const FAssetData&)> OnRemoved, TFunction<void(const FAssetData&, const FString&)> OnRenamed, TFunction<void()> OnInitialScanCompleted)
	: FDataAssetRegistrySubscription(FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().IsLoadingAssets(), MoveTemp(OnAdded), MoveTemp(OnRemoved), MoveTemp(OnRenamed), MoveTemp(OnInitialScanCompleted))
{
}

FDataAssetRegistrySubscription::FDataAssetRegistrySubscription(bool bInitialScanPending, TFunction<void(const FAssetData&)> OnAdded, TFunction<void(const FAssetData&)> OnRemoved, TFunction<void(const FAssetData&, const FString&)> OnRenamed, TFunction<void()> OnInitialScanCompleted)
	: Added(MoveTemp(OnAdded)), Removed(MoveTemp(OnRemoved)), Renamed(MoveTemp(OnRenamed)), InitialScanCompleted(MoveTemp(OnInitialScanCompleted))
{
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	if (bInitialScanPending)
	{
		LoadedHandle = Registry.OnFilesLoaded().AddRaw(this, &FDataAssetRegistrySubscription::HandleInitialScanCompleted);
	}
	else
	{
		Attach();
	}
}

void FDataAssetRegistrySubscription::Attach()
{
	if (AddedHandle.IsValid())
	{
		return;
	}
	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();
	AddedHandle = Registry.OnAssetAdded().AddLambda([this](const FAssetData& Asset) { if (Added) { Added(Asset); } });
	RemovedHandle = Registry.OnAssetRemoved().AddLambda([this](const FAssetData& Asset) { if (Removed) { Removed(Asset); } });
	RenamedHandle = Registry.OnAssetRenamed().AddLambda([this](const FAssetData& Asset, const FString& OldPath) { if (Renamed) { Renamed(Asset, OldPath); } });
}

void FDataAssetRegistrySubscription::HandleInitialScanCompleted()
{
	if (!LoadedHandle.IsValid())
	{
		return;
	}

	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get();

	// Remove the one-shot binding before notifying the owner.
	Registry.OnFilesLoaded().Remove(LoadedHandle);
	LoadedHandle.Reset();

	Attach();

	if (InitialScanCompleted)
	{
		InitialScanCompleted();
	}
}

FDataAssetRegistrySubscription::~FDataAssetRegistrySubscription()
{
	if (FAssetRegistryModule* Module = FModuleManager::GetModulePtr<FAssetRegistryModule>("AssetRegistry"))
	{
		IAssetRegistry& Registry = Module->Get();
		Registry.OnAssetAdded().Remove(AddedHandle);
		Registry.OnAssetRemoved().Remove(RemovedHandle);
		Registry.OnAssetRenamed().Remove(RenamedHandle);
		Registry.OnFilesLoaded().Remove(LoadedHandle);
	}
}
