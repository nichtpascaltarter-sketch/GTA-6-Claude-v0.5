// Walks over the actors of a world.
#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

enum class EActorIteratorFlags : uint32 { AllActors = 0, SkipPendingKill = 1, OnlySelectedActors = 2, OnlyActiveLevels = 4 };
ENUM_CLASS_FLAGS(EActorIteratorFlags);

template<typename ActorType> class TActorIterator
{
	static_assert(sizeof(ActorType) > 0, "the class is only declared here: include its header");
	static_assert(std::is_base_of_v<AActor, ActorType>, "TActorIterator walks over actors only");

public:
	explicit TActorIterator(const UWorld* World, TSubclassOf<ActorType> Class = ActorType::StaticClass(),
		EActorIteratorFlags Flags = EActorIteratorFlags::OnlyActiveLevels);
	ActorType* operator*() const;
	ActorType* operator->() const;
	void operator++();
	explicit operator bool() const;
	bool operator!() const;
};

class FActorIterator : public TActorIterator<AActor>
{
public:
	explicit FActorIterator(const UWorld* World);
};

template<typename ActorType> class TActorRange
{
public:
	explicit TActorRange(const UWorld* World, TSubclassOf<ActorType> Class = ActorType::StaticClass(),
		EActorIteratorFlags Flags = EActorIteratorFlags::OnlyActiveLevels);
	struct FEnd {};
	struct FIterator : TActorIterator<ActorType>
	{
		bool operator!=(FEnd) const;
	};
	FIterator begin() const;
	FEnd end() const;
};
typedef TActorRange<AActor> FActorRange;
