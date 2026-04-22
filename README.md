# ue5-space-shooter

A SHMUP (shoot 'em up) game prototype built in Unreal Engine 5.2 using C++. Originally implemented in Blueprint as part of a Udemy course, then translated to C++ with architectural improvements, bug fixes, and full Doxygen documentation.

📺 [Demo Video](https://www.youtube.com/watch?v=pRFlCrDPhjQ) &nbsp;|&nbsp; 📝 [Blog Post](https://nbertoa.wordpress.com/2023/08/11/unreal-5-2-c-space-shooter/) &nbsp;|&nbsp; 📖 [Learning Source](https://www.udemy.com/course/unreal-engine-4-learn-to-make-a-game-prototype-in-ue4/)

---

## Features

- SHMUP prototype with wave-based enemy spawning and a final boss
- Blueprint-to-C++ translation of the original course project
- Three fire modes: primary, powered-up spread, homing rockets
- Three pickup types: powered-up shot, rocket ammo, health recovery
- Pickup homing: pickups fly toward the player after lock-on
- Enemy AI: vertical oscillation with randomized speed, wall bounce, and ramming
- Passive health regeneration component
- Scene Outliner-integrated health bar via UMG BindWidget
- Camera shake on hit and explosion, implemented as BlueprintImplementableEvents
- Custom `LogSpaceShooter` log category throughout — no `LogTemp`

---

## Architecture

```
ASpaceShooterGameMode
│  OnEnemySpawn() / OnEnemyDestruction()
└── AWaveManager
      Wave state machine: spawn → wait → next wave → boss

ABaseShip  (APawn)
├── APlayerPawn       — Enhanced Input, VInterpTo movement, HUD integration
└── ABaseEnemy        — Randomized oscillation, ramming, wave-aware death

ABaseProjectile  (AActor)
└── ARocketProjectile — Homing via HomingBox overlap + per-tick velocity lerp

APickup  (AActor)     — Two-box homing: large detection + small contact trigger

Components:
  UHealthComponent           — Health, damage, passive regen (tick-based)
  UProjectileHandlerComponent — Three fire modes, timer-gated cooldown
  UPickupHandlerComponent    — Probability-gated drop, random class selection
```

**Class hierarchy:**

```
APawn
└── ABaseShip
      ├── APlayerPawn
      └── ABaseEnemy

AActor
├── ABaseProjectile
│     └── ARocketProjectile
└── APickup
```

---

## Key Design Decisions

**Component-based ship architecture** — `ABaseShip` is an abstract base that provides collision, mesh, health, and projectile handling. Neither `APlayerPawn` nor `ABaseEnemy` re-implement these — they extend only what's different. This means the three fire modes, health regen, camera shake routing, and death effects are written once and shared.

**Tag-based projectile ownership** — `ABaseProjectile::IsOwnedByPlayer()` casts `GetOwner()` to `APlayerPawn`. The `ProjectileHandlerComponent` always calls `Projectile->SetOwner(GetOwner())` after spawning. This makes collision routing in `OnBoxCollisionBeginOverlap()` a single branch: player projectile → damage enemy, enemy projectile → damage player.

**Two-box pickup homing** — `APickup` uses a large `HomingBox` (2000 units) to detect the player at range and a small `ItemBox` for actual contact. The `ItemBox` callback verifies `HomingPlayer == OtherActor` before applying the effect. This prevents pickups from being accidentally collected by enemies or other pawns, and ensures only the homed player gets the buff.

**Blueprint-implemented spawn animations** — `ABaseShip::PlaySpawnAnimation()` is a virtual C++ function that subclasses override to compute start/end positions, then delegate to a `BlueprintImplementableEvent` (`ExecuteMeshAnimation`, `ExecuteSpawnAnimation`). This keeps the animation timeline and curve assets in Blueprint while the positional logic stays in C++.

**Timer-gated fire cooldown** — `UProjectileHandlerComponent` uses a single `FTimerHandle` shared across all fire modes. After firing, `bCanFire` is set to false and a timer re-enables it after the mode-specific rate. This is frame-rate-independent and automatically handles the case where the player switches fire modes during a cooldown.

---

## Bug Fixes vs. Original Course Code

| Location | Bug | Fix |
|---|---|---|
| `HealthComponent.cpp` | `const int32 HealthOffset = RecoveryRate * DeltaTime` — integer truncation made passive regen always 0 for any rate < 1/DeltaTime | Changed to `const float HealthOffset` |
| `ProjectileHandlerComponent.h` | Member `CanFire` used as a non-prefixed bool (violates UE naming convention) | Renamed to `bCanFire` throughout |
| All files | `LogTemp` used everywhere | Replaced with custom `LogSpaceShooter` category |
| All files | Raw pointers for UPROPERTY members | Upgraded to `TObjectPtr<T>` |
| All files | `check()` used for recoverable pointer validation | Replaced with `ensureMsgf()` where appropriate |

---

## Engine Version

Unreal Engine **5.2**

---

## Repository Structure

```
SpaceShooter.uproject
Config/
Source/SpaceShooter/
  SpaceShooter.Build.cs
  SpaceShooter.h / .cpp               (module boilerplate)
  SpaceShooterGameModeBase.h / .cpp   (base game mode)
  Components/
    HealthComponent.h / .cpp
    PickupHandlerComponent.h / .cpp
    ProjectileHandlerComponent.h / .cpp
  Enemies/
    BaseEnemy.h / .cpp
    WaveManager.h / .cpp
  GameModes/
    SpaceShooterGameMode.h / .cpp
  HUD/
    HealthBar.h / .cpp
    PlayerHUD.h / .cpp
    PlayerOverlay.h / .cpp
  Pickups/
    Pickup.h / .cpp
  Player/
    BaseShip.h / .cpp
    PlayerPawn.h / .cpp
  Projectiles/
    BaseProjectile.h / .cpp
    RocketProjectile.h / .cpp
  Utils/
    DebugHelper.h / .cpp
```
