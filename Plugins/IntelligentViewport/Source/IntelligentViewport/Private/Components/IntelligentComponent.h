#pragma once

class UBlueprint;
class UPrimitiveComponent;
class UStaticMesh;

/** @brief Resolves source assets for components inspected in the Level Viewport. */
namespace IntelligentComponent
{
	/** @brief Returns the owning actor class's generating Blueprint, or nullptr for a null component or native class. */
	UBlueprint* GetBlueprint(const UPrimitiveComponent* Component);

	/** @brief Returns the assigned Static Mesh, or nullptr for a null component, another component type or an unassigned mesh. */
	UStaticMesh* GetStaticMesh(const UPrimitiveComponent* Component);
}
