#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Lab_LobbyGameMode.generated.h"

/**
 * ALab_LobbyGameMode
 *
 * Used only in the Lobby map. Prevents pawn spawning (it's a menu/waiting-room level,
 * not gameplay) and tracks ready-up: once every connected player has pressed Enter to
 * ready (see ALab_PlayerController::OnReadyPressed), it travels everyone together into
 * whichever maze map was chosen at HostGame time (ULab_GameInstance::PendingTravelMap).
 *
 * Set this as the GameMode Override in the Lobby map's World Settings.
 */
UCLASS()
class LABRYNTH_PROJECT_API ALab_LobbyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ALab_LobbyGameMode();

	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	// Called by the PlayerController's Server RPC when a player presses Enter to ready up.
	// Once every connected player is ready (minimum 2), travels into the maze map.
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Lobby")
	void NotifyPlayerReady();

private:
	TArray<APlayerController*> AllPlayers;

	int32 ConnectedPlayerCount = 0;
	int32 ReadyPlayerCount = 0;
};
