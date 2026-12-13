#include "Components/IntelligentComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Blueprint.h"
#include "GameFramework/Actor.h"

namespace IntelligentComponent
{
	UBlueprint* GetBlueprint(const UPrimitiveComponent* Component)
	{
		const AActor* Actor = Component ? Component->GetOwner() : nullptr;
		return Actor ? Cast<UBlueprint>(Actor->GetClass()->ClassGeneratedBy) : nullptr;
	}

	UStaticMesh* GetStaticMesh(const UPrimitiveComponent* Component)
	{
		const UStaticMeshComponent* MeshComponent = Cast<UStaticMeshComponent>(Component);
		return MeshComponent ? MeshComponent->GetStaticMesh() : nullptr;
	}
}
