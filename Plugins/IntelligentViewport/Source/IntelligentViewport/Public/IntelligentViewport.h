#pragma once

#include "Modules/ModuleManager.h"
#include "Templates/SharedPointer.h"

class SComponentPicker;
class SLevelViewport;

/** @brief Owns the Level Viewport toolbar extensions and active component picker. */
class INTELLIGENTVIEWPORT_API FIntelligentViewportModule : public IModuleInterface
{
public:
	/** @brief Defers toolbar extension until ToolMenus is ready. */
	virtual void StartupModule() override;

	/** @brief Removes callbacks and entries owned by this module instance. */
	virtual void ShutdownModule() override;

	/** @brief Registers the viewport tools after Transform. */
	void RegisterToolbar();

private:
	/** @brief Enables the picker in the requested viewport or exits its active session. */
	void ToggleComponentPicker(TWeakPtr<SLevelViewport> WeakViewport);

	/** @brief Keeps the overlay available for shutdown and toolbar toggling. */
	TSharedPtr<SComponentPicker> ComponentPicker;
};
