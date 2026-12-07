// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

struct FActorSearchResult;
struct FActorSearchQuery;

namespace ActorSearchService
{
	TArray<FActorSearchResult> Find(UWorld* World, const FActorSearchQuery& Query);
}

