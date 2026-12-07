#pragma once

#include "Modules/ModuleManager.h"

/** @brief Owns one experimental Level Viewport toolbar button without changing scene state. */
class INTELLIGENTVIEWPORT_API FIntelligentViewportModule : public IModuleInterface
{
public:
	/** @brief Defers toolbar extension until ToolMenus is ready. */
	virtual void StartupModule() override;

	/** @brief Removes callbacks and entries owned by this module instance. */
	virtual void ShutdownModule() override;

	/** @brief Registers the prototype after Transform; repeated calls replace the same entry. */
	void RegisterToolbar();

private:
	/** @brief Shows a short confirmation without modifying the map, selection or viewport. */
	static void ShowPrototypeNotification();
};
