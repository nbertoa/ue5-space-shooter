#include "Components/ProjectileHandlerComponent.h"

#include "Projectiles/BaseProjectile.h"
#include "Utils/DebugHelper.h"
#include "TimerManager.h"

UProjectileHandlerComponent::UProjectileHandlerComponent()
{
	// No per-frame logic — firing is event-driven (input or AI timer).
	PrimaryComponentTick.bCanEverTick = false;
}

void UProjectileHandlerComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UProjectileHandlerComponent::EnableFire()
{
	// EnableFire() is always called from a timer, so bCanFire must be false at this point.
	check(!bCanFire);
	bCanFire = true;
}

// ─── Primary Fire ─────────────────────────────────────────────────────────────

#pragma region PrimaryFire

void UProjectileHandlerComponent::PrimaryFire(const TArray<FTransform>& SpawnPointTransforms)
{
	if (!bCanFire)
	{
		return;
	}

	for (const FTransform& SpawnPointTransform : SpawnPointTransforms)
	{
		SpawnPrimaryFire(SpawnPointTransform);
	}

	bCanFire = false;

	GetWorld()->GetTimerManager().SetTimer(CanFireTimer,
	                                       this,
	                                       &ThisClass::EnableFire,
	                                       PrimaryFireRate,
	                                       /*bLoop=*/false);
}

void UProjectileHandlerComponent::PrimaryFire(const FTransform& SpawnPointTransform)
{
	if (!bCanFire)
	{
		return;
	}

	SpawnPrimaryFire(SpawnPointTransform);

	bCanFire = false;

	GetWorld()->GetTimerManager().SetTimer(CanFireTimer,
	                                       this,
	                                       &ThisClass::EnableFire,
	                                       PrimaryFireRate,
	                                       /*bLoop=*/false);
}

void UProjectileHandlerComponent::SpawnPrimaryFire(const FTransform& SpawnPointTransform)
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("UProjectileHandlerComponent::SpawnPrimaryFire — World is null.")))
	{
		return;
	}

	if (!ensureMsgf(PrimaryProjectileClass,
	                TEXT("UProjectileHandlerComponent [%s]: PrimaryProjectileClass is not set."),
	                *GetOwner()->GetName()))
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ABaseProjectile* Projectile = World->SpawnActor<ABaseProjectile>(
		PrimaryProjectileClass,
		GetPrimaryFireLocation(SpawnPointTransform),
		GetPrimaryFireRotation(SpawnPointTransform),
		Params);

	if (IsValid(Projectile))
	{
		// Owner is used by ABaseProjectile::IsOwnedByPlayer() to route collision damage correctly.
		Projectile->SetOwner(GetOwner());
	}
}

FVector UProjectileHandlerComponent::GetPrimaryFireLocation(const FTransform& SpawnPointTransform) const
{
	// Add a small random Z offset so repeated shots don't overlap perfectly.
	const float OffsetFactor = 140.0f;
	FVector Location = SpawnPointTransform.GetTranslation();
	Location.Z += FMath::FRandRange(-OffsetFactor, OffsetFactor);
	return Location;
}

FRotator UProjectileHandlerComponent::GetPrimaryFireRotation(const FTransform& SpawnPointTransform) const
{
	// Add a small random roll deviation for visual spread.
	const float OffsetFactor = 5.0f;
	FRotator Rotation = SpawnPointTransform.GetRotation().Rotator();
	Rotation.Roll += FMath::FRandRange(-OffsetFactor, OffsetFactor);
	return Rotation;
}

#pragma endregion PrimaryFire

// ─── Powered Up Fire ──────────────────────────────────────────────────────────

#pragma region PoweredUpFire

void UProjectileHandlerComponent::PoweredUpFire(const FTransform& SpawnPointTransform)
{
	if (!bCanFire)
	{
		return;
	}

	SpawnPoweredUpFire(SpawnPointTransform);

	bCanFire = false;

	GetWorld()->GetTimerManager().SetTimer(CanFireTimer,
	                                       this,
	                                       &ThisClass::EnableFire,
	                                       PoweredUpFireRate,
	                                       /*bLoop=*/false);
}

void UProjectileHandlerComponent::SpawnPoweredUpFire(const FTransform& SpawnPointTransform)
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("UProjectileHandlerComponent::SpawnPoweredUpFire — World is null.")))
	{
		return;
	}

	if (!ensureMsgf(PoweredUpProjectileClass,
	                TEXT("UProjectileHandlerComponent [%s]: PoweredUpProjectileClass is not set."),
	                *GetOwner()->GetName()))
	{
		return;
	}

	// Distribute PoweredUpProjectilesCount projectiles symmetrically around the spawn point.
	// Offset starts at -(Count/2) and increments by 1 per projectile.
	int32 Offset = static_cast<int32>(PoweredUpProjectilesCount * -0.5f);

	for (int32 i = 0; i < PoweredUpProjectilesCount; ++i)
	{
		FVector Location = SpawnPointTransform.GetLocation();
		Location.Z += 5.0f * Offset;

		// Roll is used because the projectile mesh is oriented along the Y axis —
		// rolling the spawn rotation fans the shots vertically.
		FRotator Rotation(0.0f, 0.0f, 5.0f * Offset);

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ABaseProjectile* Projectile = World->SpawnActor<ABaseProjectile>(
			PoweredUpProjectileClass, Location, Rotation, Params);

		if (IsValid(Projectile))
		{
			Projectile->SetOwner(GetOwner());
		}

		++Offset;
	}
}

#pragma endregion PoweredUpFire

// ─── Rocket Fire ──────────────────────────────────────────────────────────────

#pragma region RocketFire

void UProjectileHandlerComponent::RocketFire(const FTransform& SpawnPointTransform)
{
	if (!bCanFire)
	{
		return;
	}

	SpawnRocketFire(SpawnPointTransform);

	bCanFire = false;

	GetWorld()->GetTimerManager().SetTimer(CanFireTimer,
	                                       this,
	                                       &ThisClass::EnableFire,
	                                       RocketFireRate,
	                                       /*bLoop=*/false);
}

void UProjectileHandlerComponent::SpawnRocketFire(const FTransform& SpawnPointTransform)
{
	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("UProjectileHandlerComponent::SpawnRocketFire — World is null.")))
	{
		return;
	}

	if (!ensureMsgf(RocketProjectileClass,
	                TEXT("UProjectileHandlerComponent [%s]: RocketProjectileClass is not set."),
	                *GetOwner()->GetName()))
	{
		return;
	}

	// Spawn two rockets at fixed offsets: Offset -2 and +2 relative to the spawn point.
	// This creates a tight two-rocket spread visually.
	int32 Offset = -2;

	for (int32 i = 0; i < 2; ++i)
	{
		FVector Location = SpawnPointTransform.GetLocation();
		Location.Z += 5.0f * Offset;

		FRotator Rotation(0.0f, 0.0f, 5.0f * Offset);

		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		ABaseProjectile* Projectile = World->SpawnActor<ABaseProjectile>(
			RocketProjectileClass, Location, Rotation, Params);

		if (IsValid(Projectile))
		{
			Projectile->SetOwner(GetOwner());
		}

		Offset += 4;
	}
}

#pragma endregion RocketFire
