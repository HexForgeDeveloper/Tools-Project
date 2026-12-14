// Copyright (c) 2026 DimAlek. All Rights Reserved.
#pragma once
#include "CoreMinimal.h"
#include "AssetRegistry/AssetData.h"

/**
 * @brief Owns Asset Registry event bindings and removes them before releasing their callbacks.
 * @note Construct and destroy on the editor thread; this class does not marshal registry callbacks between threads.
 * @note Captured callback owners must outlive this subscription or use weak captures.
 *       Do not destroy the subscription from inside one of its callbacks.
 */
class DATAASSETMANAGER_API FDataAssetRegistrySubscription final
{
public:
	/**
	 * @brief Subscribes immediately when ready, or after the initial registry scan.
	 * @param OnAdded Callback for subsequently added assets.
	 * @param OnRemoved Callback for subsequently removed assets.
	 * @param OnRenamed Callback for subsequently renamed assets.
	 * @param OnInitialScanCompleted Requests a full refresh after a pending initial scan completes.
	 * @note The completion callback is not invoked synchronously when the registry is already ready.
	 *       Callers must obtain their initial asset list separately.
	 */
	FDataAssetRegistrySubscription(TFunction<void(const FAssetData&)> OnAdded, TFunction<void(const FAssetData&)> OnRemoved, TFunction<void(const FAssetData&, const FString&)> OnRenamed, TFunction<void()> OnInitialScanCompleted = {});

	/**
	 * @brief Removes asset event bindings and the pending scan-completion binding when the registry module is available.
	 * @note Does not load the module during shutdown. Callback storage is released after bindings are removed.
	 */
	~FDataAssetRegistrySubscription();

	/** @brief Prevents copying ownership of registry bindings that capture this subscription's address. */
	FDataAssetRegistrySubscription(const FDataAssetRegistrySubscription&) = delete;

	/** @brief Prevents replacing a subscription by copying another object's callback bindings. */
	FDataAssetRegistrySubscription& operator=(const FDataAssetRegistrySubscription&) = delete;

private:
	/** @brief Allows regression coverage of the pending-scan branch without broadcasting global events. */
	friend class FRegistryInitialScanTest;

	/** @brief Initializes real registry bindings using an explicit initial-scan state. */
	FDataAssetRegistrySubscription(bool bInitialScanPending, TFunction<void(const FAssetData&)> OnAdded, TFunction<void(const FAssetData&)> OnRemoved, TFunction<void(const FAssetData&, const FString&)> OnRenamed, TFunction<void()> OnInitialScanCompleted);

	/**
	 * @brief Installs add, remove and rename bindings once the registry is ready.
	 * @note Repeated calls leave existing bindings unchanged to avoid duplicate notifications.
	 */
	void Attach();

	/** @brief Attaches asset events before requesting one full refresh after the initial scan. */
	void HandleInitialScanCompleted();

	/** @brief Callback invoked by the asset-added binding. */
	TFunction<void(const FAssetData&)> Added;

	/** @brief Callback invoked by the asset-removed binding. */
	TFunction<void(const FAssetData&)> Removed;

	/** @brief Callback invoked with renamed asset metadata and its previous object path. */
	TFunction<void(const FAssetData&, const FString&)> Renamed;

	/** @brief Optional refresh callback used only when construction occurs during an initial scan. */
	TFunction<void()> InitialScanCompleted;

	/** @brief Handles used to detach asset notifications and the initial scan-completion callback. */
	FDelegateHandle AddedHandle, RemovedHandle, RenamedHandle, LoadedHandle;
};
