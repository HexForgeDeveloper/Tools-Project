// Copyright (c) 2026 DimAlek. All Rights Reserved.

#pragma once

#include "Tests/DataAssetManagerTestTypes.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "DirectoryWatcherModule.h"
#include "IDirectoryWatcher.h"
#include "Modules/ModuleManager.h"
#include "ObjectTools.h"
#include "UObject/SavePackage.h"

namespace DataAssetManagerTests
{
	/** @brief Delivers pending disk events before a test changes the corresponding editor registry identity. */
	inline void FlushTestFileEvents()
	{
		if (IDirectoryWatcher* Watcher = FModuleManager::LoadModuleChecked<FDirectoryWatcherModule>("DirectoryWatcher").Get())
		{
			Watcher->Tick(0.0f);
		}
		FAssetRegistryModule::TickAssetRegistry(-1.0f);
	}

	/** @brief Unique process-owned scope; cleanup must never target shared project folders. */
	inline const FString TestSessionPath = TEXT("/Game/DataAssetManagerAutomation_") + FGuid::NewGuid().ToString(EGuidFormats::Digits);
	inline const FString TestRootPath = TestSessionPath / TEXT("Assets");
	inline const FString TestMoveRootPath = TestSessionPath / TEXT("Moved");
	inline const FString TestSiblingRootPath = TestRootPath + TEXT("Sibling");

	inline FString MakeUniqueAssetName(const TCHAR* Prefix)
	{
		return FString::Printf(TEXT("%s_%s"), Prefix, *FGuid::NewGuid().ToString(EGuidFormats::Digits));
	}

	inline FAssetData GetAssetDataForObject(const UObject* Asset)
	{
		if (!IsValid(Asset))
		{
			return FAssetData();
		}

		return FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().GetAssetByObjectPath(FSoftObjectPath(Asset));
	}

	inline bool SaveAssetPackage(UObject* Asset, FString& OutPackageFileName)
	{
		if (!Asset)
		{
			return false;
		}

		UPackage* const Package = Asset->GetOutermost();
		OutPackageFileName = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = EObjectFlags::RF_Public | EObjectFlags::RF_Standalone;
		SaveArgs.Error = GError;
		SaveArgs.SaveFlags = SAVE_NoError;
		SaveArgs.bWarnOfLongFilename = false;

		return UPackage::SavePackage(Package, Asset, *OutPackageFileName, SaveArgs);
	}

	inline void ScanTestPaths()
	{
		FlushTestFileEvents();
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry")
			.Get()
			.ScanPathsSynchronous({ TestRootPath, TestMoveRootPath, TestSiblingRootPath }, true);
	}

	/** @brief Removes only process-owned fixture objects, replacing references left by reference-copy tests. */
	inline void DeleteFixtureAssets(const TArray<FAssetData>& Assets)
	{
		TArray<UObject*> Objects;
		for (const FAssetData& Data : Assets)
		{
			if (Data.PackageName.ToString().StartsWith(TestSessionPath + TEXT("/")))
			{
				if (UObject* Object = Data.GetAsset())
				{
					Objects.Add(Object);
				}
			}
		}
		if (!Objects.IsEmpty())
		{
			ObjectTools::ForceDeleteObjects(Objects, false);
		}
	}

	/** @brief Deletes only one of the exact directories owned by this test process. */
	inline void DeleteAssetsInPath(const FString& PackagePath)
	{
		if (PackagePath != TestRootPath && PackagePath != TestMoveRootPath && PackagePath != TestSiblingRootPath)
		{
			return;
		}
		FlushTestFileEvents();
		TArray<FAssetData> AssetsToDelete;
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry")
			.Get()
			.GetAssetsByPath(FName(*PackagePath), AssetsToDelete, true, false);

		if (AssetsToDelete.Num() > 0)
		{
			DeleteFixtureAssets(AssetsToDelete);
		}

		FString DiskPath = FPaths::ProjectContentDir() / PackagePath.RightChop(FString(TEXT("/Game")).Len());
		IFileManager::Get().DeleteDirectory(*DiskPath, false, true);
	}

	inline void DeleteTestRootAssets()
	{
		DeleteAssetsInPath(TestRootPath);
		DeleteAssetsInPath(TestMoveRootPath);
		DeleteAssetsInPath(TestSiblingRootPath);
		ScanTestPaths();
	}

	class FScopedTestDataAsset final
	{
	public:
		explicit FScopedTestDataAsset(
			const FString& AssetName,
			const FString& PackagePath = TestRootPath,
			TSubclassOf<UDataAsset> AssetClass = UTestDataAsset::StaticClass())
		{
			Asset = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools")
						.Get()
						.CreateAsset(AssetName, PackagePath, AssetClass.Get(), nullptr);
			RefreshAssetData();
		}

		~FScopedTestDataAsset()
		{
			FlushTestFileEvents();
			// Tests may already have deleted the fixture; never load it again through stale metadata.
			const FAssetData CurrentAssetData = AssetData.IsValid()
				? FModuleManager::LoadModuleChecked<FAssetRegistryModule>("AssetRegistry").Get().GetAssetByObjectPath(AssetData.GetSoftObjectPath())
				: FAssetData();
			if (CurrentAssetData.IsValid())
			{
				DeleteFixtureAssets({ CurrentAssetData });
			}

			if (!PackageFileName.IsEmpty())
			{
				IFileManager::Get().Delete(*PackageFileName);
			}

			ScanTestPaths();
		}

		UObject* GetAsset() const
		{
			return Asset;
		}

		template <typename TAsset>
		TAsset* GetAssetAs() const
		{
			return Cast<TAsset>(Asset);
		}

		const FAssetData& GetAssetData() const
		{
			return AssetData;
		}

		FAssetData RefreshAssetData()
		{
			FlushTestFileEvents();
			AssetData = GetAssetDataForObject(Asset);
			return AssetData;
		}

		TSharedPtr<FAssetData> MakeSharedAssetData()
		{
			RefreshAssetData();
			return MakeShared<FAssetData>(AssetData);
		}

		bool Save()
		{
			const bool bSaved = SaveAssetPackage(Asset, PackageFileName);
			RefreshAssetData();
			return bSaved;
		}

	private:
		UObject* Asset = nullptr;
		FAssetData AssetData;
		FString PackageFileName;
	};
} // namespace DataAssetManagerTests
