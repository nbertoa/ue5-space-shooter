#include "Components/PickupHandlerComponent.h"

#include "Pickups/Pickup.h"
#include "Utils/DebugHelper.h"

UPickupHandlerComponent::UPickupHandlerComponent()
{
	// No per-frame logic needed — this component acts only at enemy death time.
	PrimaryComponentTick.bCanEverTick = false;
}

void UPickupHandlerComponent::SpawnRandomPickup(const FVector& Location)
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("UPickupHandlerComponent::SpawnRandomPickup — World is null.")))
	{
		return;
	}

	if (PickupClasses.IsEmpty())
	{
		UE_LOG(LogSpaceShooter, Warning,
		       TEXT("UPickupHandlerComponent [%s]: PickupClasses is empty — no pickup spawned."),
		       *GetOwner()->GetName());
		return;
	}

	// Probability roll: only spawn if a random value in [0,1] is <= DropRate.
	const bool bShouldSpawn = DropRate >= FMath::RandRange(0.0f, 1.0f);
	if (!bShouldSpawn)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	World->SpawnActor<APickup>(GetRandomPickupClass(),
	                           Location,
	                           FRotator::ZeroRotator,
	                           Params);
}

const TSubclassOf<class APickup>& UPickupHandlerComponent::GetRandomPickupClass() const
{
	check(!PickupClasses.IsEmpty());

	const int32 RandomIndex = FMath::RandRange(0, PickupClasses.Num() - 1);
	return PickupClasses[RandomIndex];
}
