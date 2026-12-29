#pragma once

#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/Guid.h"
#include "Misc/PackageName.h"

/**
 * @brief Owns an isolated package directory for one persistent texture test.
 */
class FTexturePackerTestDirectory
{
public:
	/**
	 * @brief Reserves a unique path without creating files or directories.
	 */
	explicit FTexturePackerTestDirectory(FAutomationTestBase& InTest)
		: Test(InTest)
		, PackagePath(FString(RootPackagePath) / FGuid::NewGuid().ToString(EGuidFormats::Digits))
	{
	}

	/**
	 * @brief Removes the owned directory only if empty and reports any remaining output.
	 */
	~FTexturePackerTestDirectory()
	{
		IFileManager& Files = IFileManager::Get();
		const FString Directory = FPackageName::LongPackageNameToFilename(PackagePath);
		if (Files.DirectoryExists(*Directory))
		{
			Test.TestTrue(TEXT("Test output directory is empty and removable"), Files.DeleteDirectory(*Directory));
		}
		const FString RootDirectory = FPackageName::LongPackageNameToFilename(RootPackagePath);
		Files.DeleteDirectory(*RootDirectory);
	}

	/**
	 * @brief Returns the /Game path owned by this test case.
	 */
	const FString& GetPackagePath() const { return PackagePath; }

private:
	static constexpr const TCHAR* RootPackagePath = TEXT("/Game/__TextureChannelPackerTests");
	FAutomationTestBase& Test;
	FString PackagePath;
};
