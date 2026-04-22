#include "Player/PlayerPawn.h"

#include "Components/HealthComponent.h"
#include "Components/ProjectileHandlerComponent.h"
#include "GameModes/SpaceShooterGameMode.h"
#include "HUD/HealthBar.h"
#include "HUD/PlayerHUD.h"
#include "HUD/PlayerOverlay.h"
#include "Utils/DebugHelper.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Particles/ParticleSystemComponent.h"

APlayerPawn::APlayerPawn()
{
	PrimaryActorTick.bCanEverTick = true;

	ThrusterParticleSystem = CreateDefaultSubobject<UParticleSystemComponent>(TEXT("Thruster"));
	ThrusterParticleSystem->SetupAttachment(GetRootComponent());
}

void APlayerPawn::BeginPlay()
{
	Super::BeginPlay();

	InitInputMappingContext();
	PlaySpawnAnimation();
	InitPlayerOverlay();
}

void APlayerPawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!ensureMsgf(IsValid(HealthComponent),
	                TEXT("APlayerPawn [%s]: HealthComponent is null in Tick."), *GetName()))
	{
		return;
	}

	// Skip movement and HUD updates while the player is dead (prevents post-death ticking).
	if (!HealthComponent->IsAlive())
	{
		return;
	}

	if (CanMove())
	{
		UpdateActorLocation(DeltaTime);
		UpdateMeshRotation(DeltaTime);
	}

	UpdatePlayerOverlay();
}

void APlayerPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!ensureMsgf(EnhancedInputComponent,
	                TEXT("APlayerPawn [%s]: PlayerInputComponent is not UEnhancedInputComponent."), *GetName()))
	{
		return;
	}

	check(MoveAction);
	EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered,
	                                   this, &ThisClass::HandleMoveAction);

	check(PrimaryFireAction);
	EnhancedInputComponent->BindAction(PrimaryFireAction, ETriggerEvent::Triggered,
	                                   this, &ThisClass::HandlePrimaryFireAction);

	check(RocketFireAction);
	EnhancedInputComponent->BindAction(RocketFireAction, ETriggerEvent::Started,
	                                   this, &ThisClass::HandleRocketFireAction);
}

float APlayerPawn::TakeDamage(float DamageAmount,
                               const FDamageEvent& DamageEvent,
                               AController* EventInstigator,
                               AActor* DamageCauser)
{
	// Delegate to ABaseShip::TakeDamage which routes to HealthComponent and calls Die() if needed.
	Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	return DamageAmount;
}

void APlayerPawn::EnablePoweredUpFire()
{
	bEnablePoweredUpFire = true;
}

void APlayerPawn::EnableRocketFire()
{
	bEnableRocketFire = true;
}

void APlayerPawn::RecoverHealth(const float Amount)
{
	if (!ensureMsgf(IsValid(HealthComponent),
	                TEXT("APlayerPawn [%s]: HealthComponent is null in RecoverHealth."), *GetName()))
	{
		return;
	}

	HealthComponent->Recover(Amount);
}

// ─── Movement ─────────────────────────────────────────────────────────────────

#pragma region Movement

void APlayerPawn::PlaySpawnAnimation()
{
	const FVector ActorStartLocation = GetActorLocation();

	// Sweep the ship inward by 1000 units along Y (into the play field).
	const FVector ActorTargetLocation = ActorStartLocation + FVector(0.0f, 1000.0f, 0.0f);

	const FRotator MeshStartRotator = Mesh->GetRelativeRotation();

	// Spin the mesh 720 degrees on pitch during the sweep-in.
	FRotator MeshTargetRotator = MeshStartRotator;
	MeshTargetRotator.Pitch += 720.0f;

	ExecuteMeshAnimation(ActorStartLocation, ActorTargetLocation, MeshStartRotator, MeshTargetRotator);
}

void APlayerPawn::EnableMovement()
{
	Super::EnableMovement();

	// Initialize interpolation targets to the current location so the ship doesn't
	// snap to the origin on the first movement frame.
	TargetActorVerticalLocation   = GetActorLocation();
	TargetActorHorizontalLocation = GetActorLocation();
	TargetMeshPitch = 0.0f;
}

void APlayerPawn::HandleMoveAction(const FInputActionValue& InputActionValue)
{
	if (!CanMove())
	{
		return;
	}

	const FVector2D MovementVector = InputActionValue.Get<FVector2D>();

	// Vertical (Z) and horizontal (Y) targets are set independently so that diagonal
	// inputs produce correct diagonal movement after VInterpTo in UpdateActorLocation().
	TargetActorVerticalLocation   = GetActorLocation();
	TargetActorVerticalLocation.Z += VerticalSpeed * MovementVector.Y;

	TargetActorHorizontalLocation   = GetActorLocation();
	TargetActorHorizontalLocation.Y += HorizontalSpeed * MovementVector.X;

	// Store the intended vertical speed as pitch — the mesh will tilt proportionally.
	TargetMeshPitch = VerticalSpeed * MovementVector.Y;
}

void APlayerPawn::UpdateActorLocation(const float DeltaTime)
{
	// Vertical pass: move toward the target Z position.
	const FVector VerticalLocation = FMath::VInterpTo(GetActorLocation(),
	                                                   TargetActorVerticalLocation,
	                                                   DeltaTime,
	                                                   4.0f);
	// Sweep=true ensures the ship is stopped by WorldStatic boundaries.
	SetActorLocation(VerticalLocation, /*bSweep=*/true);

	// Horizontal pass: move toward the target Y position after the vertical move.
	const FVector HorizontalLocation = FMath::VInterpTo(GetActorLocation(),
	                                                     TargetActorHorizontalLocation,
	                                                     DeltaTime,
	                                                     4.0f);
	SetActorLocation(HorizontalLocation, /*bSweep=*/true);
}

void APlayerPawn::UpdateMeshRotation(const float DeltaTime)
{
	FRotator TargetMeshRotation = Mesh->GetRelativeRotation();
	TargetMeshRotation.Pitch = TargetMeshPitch;

	const FRotator NewRotation = FMath::RInterpTo(Mesh->GetRelativeRotation(),
	                                               TargetMeshRotation,
	                                               DeltaTime,
	                                               4.0f);
	Mesh->SetRelativeRotation(NewRotation);

	// Reset pitch target each frame — it is refreshed by HandleMoveAction when input is active.
	TargetMeshPitch = 0.0f;
}

#pragma endregion Movement

// ─── Attack ───────────────────────────────────────────────────────────────────

#pragma region Attack

void APlayerPawn::HandlePrimaryFireAction(const FInputActionValue& InputActionValue)
{
	if (!ensureMsgf(IsValid(ProjectileHandler),
	                TEXT("APlayerPawn [%s]: ProjectileHandler is null."), *GetName()))
	{
		return;
	}

	if (!ensureMsgf(IsValid(ProjectileSpawnPoint),
	                TEXT("APlayerPawn [%s]: ProjectileSpawnPoint is null."), *GetName()))
	{
		return;
	}

	if (bEnablePoweredUpFire)
	{
		ProjectileHandler->PoweredUpFire(ProjectileSpawnPoint->GetComponentTransform());
	}
	else
	{
		ProjectileHandler->PrimaryFire(ProjectileSpawnPoint->GetComponentTransform());
	}
}

void APlayerPawn::HandleRocketFireAction(const FInputActionValue& InputActionValue)
{
	if (!ensureMsgf(IsValid(ProjectileHandler),
	                TEXT("APlayerPawn [%s]: ProjectileHandler is null."), *GetName()))
	{
		return;
	}

	if (!bEnableRocketFire)
	{
		return;
	}

	// bEnableRocketFire is consumed on use — one pickup = one salvo.
	bEnableRocketFire = false;
	ProjectileHandler->RocketFire(ProjectileSpawnPoint->GetComponentTransform());
}

#pragma endregion Attack

// ─── Input ────────────────────────────────────────────────────────────────────

#pragma region Input

void APlayerPawn::InitInputMappingContext()
{
	if (!ensureMsgf(IsValid(DefaultInputMappingContext),
	                TEXT("APlayerPawn [%s]: DefaultInputMappingContext is not set."), *GetName()))
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (!ensureMsgf(IsValid(PlayerController),
	                TEXT("APlayerPawn [%s]: Controller is not a APlayerController."), *GetName()))
	{
		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!ensureMsgf(LocalPlayer,
	                TEXT("APlayerPawn [%s]: LocalPlayer is null."), *GetName()))
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!ensureMsgf(Subsystem,
	                TEXT("APlayerPawn [%s]: UEnhancedInputLocalPlayerSubsystem not found."), *GetName()))
	{
		return;
	}

	Subsystem->ClearAllMappings();
	Subsystem->AddMappingContext(DefaultInputMappingContext, /*Priority=*/0);
}

#pragma endregion Input

// ─── HUD ──────────────────────────────────────────────────────────────────────

#pragma region HUD

void APlayerPawn::InitPlayerOverlay()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!ensureMsgf(IsValid(PlayerController),
	                TEXT("APlayerPawn [%s]: Controller is not a APlayerController."), *GetName()))
	{
		return;
	}

	APlayerHUD* PlayerHUD = Cast<APlayerHUD>(PlayerController->GetHUD());
	if (!ensureMsgf(IsValid(PlayerHUD),
	                TEXT("APlayerPawn [%s]: HUD is not a APlayerHUD."), *GetName()))
	{
		return;
	}

	PlayerOverlay = PlayerHUD->GetPlayerOverlay();
	ensureMsgf(IsValid(PlayerOverlay),
	           TEXT("APlayerPawn [%s]: PlayerOverlay is null after resolving PlayerHUD."), *GetName());
}

void APlayerPawn::UpdatePlayerOverlay()
{
	if (!IsValid(PlayerOverlay) || !IsValid(HealthComponent))
	{
		return;
	}

	PlayerOverlay->GetHealthBar().SetHealthPercent(HealthComponent->GetHealthPercent());
}

#pragma endregion HUD

// ─── Death ────────────────────────────────────────────────────────────────────

#pragma region Death

void APlayerPawn::Die()
{
	// ABaseShip::Die() plays death sound and spawns death particles.
	// Player death needs no game mode notification or pickup spawn.
	Destroy();
}

#pragma endregion Death
