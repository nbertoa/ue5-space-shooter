#include "HUD/PlayerHUD.h"

#include "HUD/PlayerOverlay.h"
#include "Utils/DebugHelper.h"

void APlayerHUD::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!ensureMsgf(World, TEXT("APlayerHUD::BeginPlay — World is null.")))
	{
		return;
	}

	APlayerController* Controller = World->GetFirstPlayerController();
	if (!ensureMsgf(IsValid(Controller),
	                TEXT("APlayerHUD::BeginPlay — First player controller not found.")))
	{
		return;
	}

	if (!ensureMsgf(PlayerOverlayClass != nullptr,
	                TEXT("APlayerHUD: PlayerOverlayClass is not set in Blueprint defaults.")))
	{
		return;
	}

	PlayerOverlay = CreateWidget<UPlayerOverlay>(Controller, PlayerOverlayClass);
	if (!ensureMsgf(IsValid(PlayerOverlay),
	                TEXT("APlayerHUD: Failed to create PlayerOverlay widget.")))
	{
		return;
	}

	PlayerOverlay->AddToViewport();

	UE_LOG(LogSpaceShooter, Log, TEXT("APlayerHUD: PlayerOverlay added to viewport."));
}
