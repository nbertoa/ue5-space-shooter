#include "GameModes/SpaceShooterGameMode.h"

#include "Enemies/WaveManager.h"
#include "Utils/DebugHelper.h"
#include "Kismet/GameplayStatics.h"

void ASpaceShooterGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (!ensureMsgf(WaveManagerClass,
	                TEXT("ASpaceShooterGameMode: WaveManagerClass is not set in Blueprint defaults.")))
	{
		return;
	}

	// Locate the WaveManager placed in the level by class search.
	// UGameplayStatics::GetActorOfClass() is acceptable here since this runs once on BeginPlay.
	AActor* FoundActor = UGameplayStatics::GetActorOfClass(GetWorld(), WaveManagerClass);
	if (!ensureMsgf(IsValid(FoundActor),
	                TEXT("ASpaceShooterGameMode: No AWaveManager found in the level.")))
	{
		return;
	}

	WaveManager = Cast<AWaveManager>(FoundActor);
	ensureMsgf(IsValid(WaveManager),
	           TEXT("ASpaceShooterGameMode: Found actor is not an AWaveManager."));
}

void ASpaceShooterGameMode::OnEnemySpawn()
{
	++AliveEnemyCount;
}

void ASpaceShooterGameMode::OnEnemyDestruction()
{
	--AliveEnemyCount;

	// AliveEnemyCount must never go negative — indicates a double-destruction bug.
	check(AliveEnemyCount >= 0);

	if (!ensureMsgf(IsValid(WaveManager),
	                TEXT("ASpaceShooterGameMode::OnEnemyDestruction — WaveManager is null.")))
	{
		return;
	}

	WaveManager->OnEnemyDestruction();
}
