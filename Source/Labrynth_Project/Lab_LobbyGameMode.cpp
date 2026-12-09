#include "Lab_LobbyGameMode.h"
#include "Lab_PlayerController.h"
#include "Lab_PlayerState.h"
#include "Lab_GameState.h"
#include "Lab_GameInstance.h"

ALab_LobbyGameMode::ALab_LobbyGameMode()
{
	DefaultPawnClass = nullptr;
	GameStateClass = ALab_GameState::StaticClass();
}

void ALab_LobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (ALab_PlayerController* PC = Cast<ALab_PlayerController>(NewPlayer))
	{
		PC->EnableUIInputMode();
	}

	++ConnectedPlayerCount;
	AllPlayers.Add(NewPlayer);

	if (ALab_GameState* GS = GetGameState<ALab_GameState>())
	{
		GS->SetConnectedPlayerCount(ConnectedPlayerCount);
		// Enables the existing Enter-to-ready input immediately — OnReadyPressed
		// only fires the server RPC while GamePhase == WaitingToStart.
		GS->SetGamePhase(EGamePhase::WaitingToStart);
	}
}

void ALab_LobbyGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);

	--ConnectedPlayerCount;
	AllPlayers.Remove(Cast<APlayerController>(Exiting));

	// A player who already readied up and then disconnects must not leave the ready
	// count permanently ahead of the (now smaller) connected count.
	if (const ALab_PlayerState* PS = Exiting ? Exiting->GetPlayerState<ALab_PlayerState>() : nullptr)
	{
		if (PS->bIsReady && ReadyPlayerCount > 0)
		{
			--ReadyPlayerCount;
		}
	}

	if (ALab_GameState* GS = GetGameState<ALab_GameState>())
	{
		GS->SetConnectedPlayerCount(ConnectedPlayerCount);
		GS->SetReadyPlayerCount(ReadyPlayerCount);
	}
}

void ALab_LobbyGameMode::NotifyPlayerReady()
{
	++ReadyPlayerCount;

	if (ALab_GameState* GS = GetGameState<ALab_GameState>())
	{
		GS->SetReadyPlayerCount(ReadyPlayerCount);
	}

	if (ReadyPlayerCount >= ConnectedPlayerCount && ConnectedPlayerCount >= 2)
	{
		ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>();
		if (!GI || GI->PendingTravelMap.IsEmpty())
		{
			UE_LOG(LogGameMode, Error,
			       TEXT("ALab_LobbyGameMode: Everyone's ready but PendingTravelMap is empty — "
			            "was this session actually started via HostGame?"));
			return;
		}

		GI->ExpectedPlayerCount = ConnectedPlayerCount;

		const FString URL = GI->PendingTravelMap + TEXT("?listen");
		GetWorld()->ServerTravel(URL, /*bAbsolute=*/true);
	}
}
