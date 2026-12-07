// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

class AActor;
class UMaterialInterface;
class UMeshComponent;


enum class EActorSearchField : uint8
{
	All,
	ActorName,
	ActorTag,
	ComponentName,
	Material
};

enum class EActorSearchMatch : uint8
{
	Contains,
	Exact
};

struct FActorSearchQuery
{
	FString Text;
	EActorSearchField Field = EActorSearchField::All;
	EActorSearchMatch Match = EActorSearchMatch::Contains;
};

struct FActorSearchHit
{
	EActorSearchField Field;
	FString Value;
	FString ComponentName;
};

struct FActorSearchResult
{
	TWeakObjectPtr<AActor> Actor;
	TArray<FActorSearchHit> Hits;
};