#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameSession.h"
#include "Lab_GameSession.generated.h"

/**
 * ALab_GameSession
 *
 * AGameSession is the extension point Epic built for login approval — ApproveLogin
 * already enforces MaxPlayers from DefaultGame.ini, so this overrides it rather than
 * AGameModeBase::PreLogin directly (which would bypass that existing check).
 *
 * Adds one thing on top: password-protected lobbies. The password never travels in
 * session settings — only ULab_GameInstance::LobbyPassword on the host knows it, and
 * the joining client sends theirs as a ?Password= URL option on the resolved connect
 * string (see ULab_GameInstance::HandleJoinSessionComplete).
 *
 * Set via ALab_GameMode's constructor: GameSessionClass = ALab_GameSession::StaticClass();
 */
UCLASS()
class LABRYNTH_PROJECT_API ALab_GameSession : public AGameSession
{
	GENERATED_BODY()

public:
	virtual FString ApproveLogin(const FString& Options) override;
};
