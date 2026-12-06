#include "Modules/ModuleManager.h"

/** @brief Registers the isolated editor automation module for the prototype. */
class FIntelligentViewportTestsModule : public IModuleInterface
{
};

IMPLEMENT_MODULE(FIntelligentViewportTestsModule, IntelligentViewportTests)
