// Fill out your copyright notice in the Description page of Project Settings.

#include "Search/ActorSearchService.h"

#include "Search/ActorSearchTypes.h"

#include "Components/ActorComponent.h"
#include "Components/MeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

namespace
{
	/** @brief Compares a candidate against a normalized search query. */
	bool MatchesText(const FString& Candidate, const FString& SearchText, const EActorSearchMatch Match)
	{
		switch (Match)
		{
			case EActorSearchMatch::Contains:
			{
				return Candidate.Contains(SearchText, ESearchCase::IgnoreCase);
			}

			case EActorSearchMatch::Exact:
			{
				return Candidate.Equals(SearchText, ESearchCase::IgnoreCase);
			}
			default:
				return false;
		}
	}

	/** @brief Tests whether the query enables a particular search field. */
	bool SearchesField(const FActorSearchQuery& Query, const EActorSearchField Field)
	{
		return Query.Field == EActorSearchField::All || Query.Field == Field;
	}

	/** @brief Adds evidence when a candidate matches the query. */
	void AddHit(
		FActorSearchResult& Result,
		const FActorSearchQuery& Query,
		const FString& SearchText,
		const EActorSearchField Field,
		const FString& Value,
		const FString& ComponentName = FString())
	{
		if (!MatchesText(Value, SearchText, Query.Match))
		{
			return;
		}

		// Multiple material slots can produce the same evidence.
		const bool bDuplicate = Result.Hits.ContainsByPredicate(
			[&](const FActorSearchHit& Hit)
			{
				return Hit.Field == Field
					&& Hit.Value == Value
					&& Hit.ComponentName == ComponentName;
			});

		if (bDuplicate)
		{
			return;
		}

		FActorSearchHit& Hit = Result.Hits.AddDefaulted_GetRef();
		Hit.Field = Field;
		Hit.Value = Value;
		Hit.ComponentName = ComponentName;
	}
} // namespace

TArray<FActorSearchResult> ActorSearchService::Find(UWorld* World, const FActorSearchQuery& Query)
{
	TArray<FActorSearchResult> Results;

	// Actor and component access must remain on the game thread.
	if (!ensureMsgf( IsInGameThread(), TEXT("ActorSearch::Find must run on the game thread.")))
	{
		return Results;
	}

	const FString SearchText = Query.Text.TrimStartAndEnd();

	if (!IsValid(World) || World->WorldType != EWorldType::Editor || SearchText.IsEmpty())
	{
		return Results;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;

		if (!IsValid(Actor) || Actor->IsTemplate())
		{
			continue;
		}

		FActorSearchResult Result;
		Result.Actor = Actor;

		if (SearchesField(Query, EActorSearchField::ActorName))
		{
			AddHit(
				Result,
				Query,
				SearchText,
				EActorSearchField::ActorName,
				Actor->GetActorLabel());
		}

		if (SearchesField(Query, EActorSearchField::ActorTag))
		{
			for (const FName& Tag : Actor->Tags)
			{
				AddHit(
					Result,
					Query,
					SearchText,
					EActorSearchField::ActorTag,
					Tag.ToString());
			}
		}

		const bool bSearchComponentNames = SearchesField(Query, EActorSearchField::ComponentName);

		const bool bSearchMaterials = SearchesField(Query, EActorSearchField::Material);

		if (bSearchComponentNames || bSearchMaterials)
		{
			TInlineComponentArray<UActorComponent*> Components;
			Actor->GetComponents(Components);

			for (UActorComponent* Component : Components)
			{
				if (!IsValid(Component))
				{
					continue;
				}

				const FString ComponentName = Component->GetName();

				if (bSearchComponentNames)
				{
					AddHit(
						Result,
						Query,
						SearchText,
						EActorSearchField::ComponentName,
						ComponentName,
						ComponentName);
				}

				if (!bSearchMaterials)
				{
					continue;
				}

				const UMeshComponent* MeshComponent =
					Cast<UMeshComponent>(Component);

				if (!MeshComponent)
				{
					continue;
				}

				for (int32 Slot = 0;
					Slot < MeshComponent->GetNumMaterials();
					++Slot)
				{
					const UMaterialInterface* Material =
						MeshComponent->GetMaterial(Slot);

					if (!IsValid(Material))
					{
						continue;
					}

					AddHit(
						Result,
						Query,
						SearchText,
						EActorSearchField::Material,
						Material->GetName(),
						ComponentName);
				}
			}
		}

		if (!Result.Hits.IsEmpty())
		{
			Results.Add(MoveTemp(Result));
		}
	}

	return Results;
}