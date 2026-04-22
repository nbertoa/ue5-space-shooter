#include "Components/HealthComponent.h"

#include "Utils/DebugHelper.h"

UHealthComponent::UHealthComponent()
{
	// Tick is required for passive health regeneration.
	PrimaryComponentTick.bCanEverTick = true;
}

void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();

	CurrentHealth = MaxHealth;

	// RecoveryRate must never be negative — negative values would drain health passively.
	check(RecoveryRate >= 0.0f);
}

void UHealthComponent::TickComponent(float DeltaTime,
                                     ELevelTick TickType,
                                     FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	RecoverHealth(DeltaTime);
}

void UHealthComponent::ReceiveDamage(const float Amount)
{
	check(IsAlive());

	CurrentHealth = FMath::Clamp(CurrentHealth - Amount, 0.0f, MaxHealth);

	UE_LOG(LogSpaceShooter, Log,
	       TEXT("UHealthComponent [%s]: Received %.1f damage — Health: %.1f / %.1f"),
	       *GetOwner()->GetName(), Amount, CurrentHealth, MaxHealth);
}

float UHealthComponent::GetHealthPercent() const
{
	// Guard against division by zero if MaxHealth is misconfigured.
	if (FMath::IsNearlyZero(MaxHealth))
	{
		return 0.0f;
	}

	return CurrentHealth / MaxHealth;
}

void UHealthComponent::Recover(const float Amount)
{
	CurrentHealth = FMath::Clamp(CurrentHealth + Amount, 0.0f, MaxHealth);

	UE_LOG(LogSpaceShooter, Log,
	       TEXT("UHealthComponent [%s]: Recovered %.1f — Health: %.1f / %.1f"),
	       *GetOwner()->GetName(), Amount, CurrentHealth, MaxHealth);
}

bool UHealthComponent::IsAlive() const
{
	return !FMath::IsNearlyZero(CurrentHealth);
}

bool UHealthComponent::CanRecoverHealth() const
{
	check(RecoveryRate >= 0.0f);
	return !FMath::IsNearlyZero(RecoveryRate);
}

void UHealthComponent::RecoverHealth(const float DeltaTime)
{
	if (!CanRecoverHealth())
	{
		return;
	}

	// BUG FIX: The original code assigned `RecoveryRate * DeltaTime` to an int32,
	// which truncates the fractional result to 0 for any rate < 1.0 / DeltaTime.
	// For example, RecoveryRate=0.5 at 60fps gives 0.5 * 0.016 = 0.008 → truncated to 0.
	// The passive regen effectively never worked. Fixed by using float.
	const float HealthOffset = RecoveryRate * DeltaTime;
	CurrentHealth = FMath::Clamp(CurrentHealth + HealthOffset, 0.0f, MaxHealth);
}
