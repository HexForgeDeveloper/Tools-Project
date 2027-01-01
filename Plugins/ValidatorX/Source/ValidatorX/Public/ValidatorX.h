// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

/**
 * @brief Public interface of the ValidatorX editor module.
 */
class IValidatorXModule : public IModuleInterface
{
public:
	/**
	 * @brief Opens or focuses the ValidatorX manager tab.
	 */
	virtual void OpenManagerTab() = 0;
};

/**
 * @brief Registers ValidatorX editor integrations and its manager tab.
 */
class FValidatorXModule : public IValidatorXModule
{
public:
	/**
	 * @brief Registers editor integrations and subscribes to engine initialization.
	 */
	virtual void StartupModule() override;
	/**
	 * @brief Removes editor registrations and the engine initialization callback.
	 */
	virtual void ShutdownModule() override;

	static const FName ValidatorXTabName;

protected:
	/**
	 * @brief Discovers all concrete native ValidatorX classes after engine initialization.
	 * @details Registers class default objects for the manager independently of saved preferences.
	 */
	void HandlePostEngineInit();

	/**
	 * @brief Creates the manager tab using the currently registered validators.
	 * @param Args Tab spawner arguments.
	 * @return Newly constructed dock tab.
	 */
	TSharedRef<SDockTab> OnSpawnValidatorXTab(const FSpawnTabArgs& Args);

	/**
	 * @brief Invokes or focuses the registered manager tab.
	 */
	virtual void OpenManagerTab() override;
	/**
	 * @brief Adds the ValidatorX entry to the editor Tools menu when Slate is available.
	 */
	void RegisterMenus();

private:
	FDelegateHandle PostEngineInitHandle;
};
