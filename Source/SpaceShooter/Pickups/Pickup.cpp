#include "Pickups/Pickup.h"

#include "Player/PlayerPawn.h"
#include "Utils/DebugHelper.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "GameFramework/RotatingMovementComponent.h"
#include "Kismet/GameplayStatics.h"

APickup::APickup()
{
	PrimaryActorTick.bCanEverTick = true;

	// HomingBox: large sphere of detection. QueryOnly — no physics simulation needed.
	HomingBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HomingBox"));
	SetRootComponent(HomingBox);
	HomingBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HomingBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Overlap);
	HomingBox->SetBoxExtent(FVector(2000.0f, 2000.0f, 2000.0f));

	// ItemBox: small contact trigger. Responds to WorldStatic to block into boundaries.
	ItemBox = CreateDefaultSubobject<UBoxComponent>(TEXT("ItemBox"));
	ItemBox->SetupAttachment(GetRootComponent());
	ItemBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	ItemBox->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Overlap);
	ItemBox->SetCollisionResponseToChannel(ECollisionChannel::ECC_WorldStatic,
	                                       ECollisionResponse::ECR_Block);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(ItemBox);
	Mesh->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	ProjectileMovement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovement"));
	ProjectileMovement->ProjectileGravityScale = 0.0f;

	RotatingMovement = CreateDefaultSubobject<URotatingMovementComponent>(TEXT("RotatingMovement"));
}

void APickup::BeginPlay()
{
	Super::BeginPlay();

	HomingBox->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnHomingBoxCollisionBeginOverlap);
	ItemBox->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnItemBoxCollisionBeginOverlap);
}

void APickup::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (IsHoming())
	{
		UpdateHomingVelocity();
	}
	else
	{
		SetDefaultVelocity();
	}
}

// ─── Homing ───────────────────────────────────────────────────────────────────

#pragma region Homing

void APickup::OnHomingBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                               AActor* OtherActor,
                                               UPrimitiveComponent* OtherComp,
                                               int32 OtherBodyIndex,
                                               bool bFromSweep,
                                               const FHitResult& SweepResult)
{
	// Lock on only once — ignore subsequent overlaps after target is acquired.
	if (IsHoming())
	{
		return;
	}

	APlayerPawn* PlayerPawn = Cast<APlayerPawn>(OtherActor);
	if (IsValid(PlayerPawn))
	{
		HomingPlayer = PlayerPawn;
	}
}

#pragma endregion Homing

// ─── Item Box ─────────────────────────────────────────────────────────────────

#pragma region ItemBox

void APickup::OnItemBoxCollisionBeginOverlap(UPrimitiveComponent* OverlappedComponent,
                                             AActor* OtherActor,
                                             UPrimitiveComponent* OtherComp,
                                             int32 OtherBodyIndex,
                                             bool bFromSweep,
                                             const FHitResult& SweepResult)
{
	// Only collect if the player has been homed and is the actual contact actor.
	if (!IsValid(HomingPlayer) || HomingPlayer != OtherActor)
	{
		return;
	}

	switch (PickupType)
	{
	case EPickupType::EPT_PoweredUp:
		HomingPlayer->EnablePoweredUpFire();
		break;
	case EPickupType::EPT_Rocket:
		HomingPlayer->EnableRocketFire();
		break;
	case EPickupType::EPT_Health:
		HomingPlayer->RecoverHealth(50.0f);
		break;
	}

	PlayPickupSound();
	Destroy();
}

#pragma endregion ItemBox

// ─── Velocity ─────────────────────────────────────────────────────────────────

#pragma region Velocity

void APickup::SetDefaultVelocity()
{
	// Scroll along Y only — X and Z stay zero to keep the pickup in the play field plane.
	ProjectileMovement->Velocity = FVector(0.0f, DefaultSpeed, 0.0f);
}

void APickup::UpdateHomingVelocity()
{
	check(IsHoming());

	if (!IsValid(HomingPlayer))
	{
		HomingPlayer = nullptr;
		return;
	}

	const FVector ToPlayer = HomingPlayer->GetActorLocation() - GetActorLocation();
	const FVector TargetVelocity = ToPlayer.GetSafeNormal() * HomingSpeed;

	// Lerp factor 0.1 produces a smooth curve rather than an instant snap.
	ProjectileMovement->Velocity = FMath::Lerp(ProjectileMovement->Velocity, TargetVelocity, 0.1f);
}

#pragma endregion Velocity

// ─── Sound ────────────────────────────────────────────────────────────────────

#pragma region Sound

void APickup::PlayPickupSound()
{
	if (!ensureMsgf(IsValid(PickupSound),
	                TEXT("APickup [%s]: PickupSound is not set."), *GetName()))
	{
		return;
	}

	UGameplayStatics::PlaySound2D(GetWorld(), PickupSound);
}

#pragma endregion Sound
