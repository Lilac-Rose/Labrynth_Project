#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Lab_GameInstance.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHostResult, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFindSessionsResult, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnJoinSessionResult, bool, bWasSuccessful);

USTRUCT(BlueprintType)
struct FKnownHost
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FString Name;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	FString IP;
};

// One entry in the lobby browser list, built from an FOnlineSessionSearchResult.
// Kept as a plain Blueprint-friendly struct so WBP_Menu doesn't need to touch OSS types directly.
USTRUCT(BlueprintType)
struct FLobbySearchResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	FString HostName;

	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	int32 CurrentPlayers = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	int32 MaxPlayers = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	bool bHasPassword = false;
};

/**
 * ULab_GameInstance
 *
 * Persists across level loads (unlike GameMode/GameState which reset per level).
 * Handles Online Subsystem session creation so WBP_Menu doesn't need to wire
 * the low-level Create Session / Destroy Session nodes manually.
 *
 * Blueprint usage (in WBP_Menu or Lobby Level Blueprint):
 *   Get Game Instance > Cast to BP_Lab_GameInstance
 *   Call HostGame or JoinGameByIP
 *   Bind to OnHostSessionResult to react to success/failure
 *
 * Set BP_Lab_GameInstance as the Game Instance class in:
 *   Project Settings > Maps & Modes > Game Instance Class
 */
UCLASS()
class LABRYNTH_PROJECT_API ULab_GameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	ULab_GameInstance();

	virtual void Init() override;
	virtual void Shutdown() override;

	// ── Host ─────────────────────────────────────────────────────────────────

	// Creates an Online Subsystem session then server-travels to TravelMapPath with ?listen.
	// TravelMapPath example: "/Game/MultiplayerStuff/MazeLevel"
	// MaxPlayers should match MaxPlayers in DefaultGame.ini (currently 3).
	// Password is optional; leave empty for a public lobby. The real password is never
	// put in session settings — only a non-secret "has a password" flag is advertised.
	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void HostGame(const FString& TravelMapPath, int32 MaxPlayers = 3, const FString& Password = TEXT(""));

	// Fired when the session is created (bWasSuccessful = true) or fails (false).
	// Bind to this in WBP_Menu to show an error message on failure.
	UPROPERTY(BlueprintAssignable, Category = "Multiplayer")
	FOnHostResult OnHostSessionResult;

	// The password set by HostGame, kept here so it survives ServerTravel the same
	// way LocalUsername does. Read by ULab_GameSession::ApproveLogin to validate joiners.
	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	FString LobbyPassword;

	// The maze map chosen at HostGame time. HostGame itself travels to the Lobby map
	// (not this one) so players can wait and ready up; ALab_LobbyGameMode reads this
	// to know where to travel everyone once the lobby is ready.
	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	FString PendingTravelMap;

	// Set by ALab_LobbyGameMode right before the Lobby->maze travel, to however many
	// players were connected at that moment. ALab_GameMode compares against this to
	// know when every player who readied up has actually arrived via seamless travel.
	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	int32 ExpectedPlayerCount = 0;

	// ── Join ─────────────────────────────────────────────────────────────────

	// Searches for open lobbies. Results land in LobbySearchResults; OnFindSessionsResult
	// fires when the search completes (bWasSuccessful = false on error, not "zero results").
	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void FindSessions();

	UPROPERTY(BlueprintAssignable, Category = "Multiplayer")
	FOnFindSessionsResult OnFindSessionsResult;

	// Populated after FindSessions completes. Read this in WBP_Menu to build the lobby list.
	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	TArray<FLobbySearchResult> LobbySearchResults;

	// Joins the lobby at Index (matching LobbySearchResults/the last FindSessions call).
	// EnteredPassword is ignored by the server if that lobby wasn't hosted with one.
	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void JoinSessionAtIndex(int32 Index, const FString& EnteredPassword = TEXT(""));

	// Fired when JoinSessionAtIndex (or an accepted Steam invite) resolves.
	// bWasSuccessful = false covers a full lobby, a bad password, or a network failure.
	UPROPERTY(BlueprintAssignable, Category = "Multiplayer")
	FOnJoinSessionResult OnJoinSessionResult;

	// Opens Steam's friend-invite overlay for the current session. Call after HostGame succeeds.
	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void ShowInviteUI();

	// ── Utilities ────────────────────────────────────────────────────────────

	// Returns the machine's local IPv4 address as a string (e.g. "192.168.1.42").
	// Returns "Unavailable" if the socket subsystem cannot determine it.
	// Show this in WBP_Menu after the host clicks HOST GAME so teammates know what to type.
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Multiplayer")
	FString GetLocalIPAddress() const;

	// Destroys the current session (call on return to main menu / game over).
	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void DestroyCurrentSession();

	// ── Random map pool ──────────────────────────────────────────────────────────

	// Fill this in BP_Lab_GameInstance's Class Defaults with map paths to randomly
	// pick from. Example: "/Game/MultiplayerStuff/lvl1"
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Multiplayer")
	TArray<FString> MapPool;

	// Picks a random map from MapPool and calls HostGame with it.
	// Add at least one entry to MapPool in BP_Lab_GameInstance's Class Defaults.
	UFUNCTION(BlueprintCallable, Category = "Multiplayer")
	void HostGameFromPool(int32 MaxPlayers = 3);

	// ── Known hosts ──────────────────────────────────────────────────────────────

	// Preset IPs shown in the quick-connect dropdown in the menu.
	// Add entries in BP_Lab_GameInstance's Class Defaults.
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Multiplayer")
	TArray<FKnownHost> KnownHosts;

	// ── Username ─────────────────────────────────────────────────────────────────

	// The name this local player typed in the menu. Persists across level loads.
	// Stored in GameInstance so it survives seamless travel to the game map.
	UPROPERTY(BlueprintReadOnly, Category = "Player")
	FString LocalUsername;

	// Called by WBP_Menu when the player confirms their name. Already called
	// automatically when they click HOST or JOIN — no manual wiring needed.
	UFUNCTION(BlueprintCallable, Category = "Player")
	void SetLocalUsername(const FString& Name);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Player")
	FString GetLocalUsername() const;

	// How many players the host chose for this session (3–6). Set by HostGame.
	UPROPERTY(BlueprintReadOnly, Category = "Multiplayer")
	int32 SessionPlayerCount = 3;

private:
	IOnlineSessionPtr SessionInterface;

	// Kept alive between FindSessions() and HandleFindSessionsComplete() — OSS needs the
	// same TSharedRef used to start the search to still be valid when results come back.
	TSharedPtr<FOnlineSessionSearch> SessionSearch;

	// Password typed into the Join box, consumed the moment HandleJoinSessionComplete fires.
	FString PendingJoinPassword;

	FDelegateHandle OnCreateSessionHandle;
	FDelegateHandle OnDestroySessionHandle;
	FDelegateHandle OnFindSessionsHandle;
	FDelegateHandle OnJoinSessionHandle;
	FDelegateHandle OnInviteAcceptedHandle;

	void HandleCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void HandleDestroySessionComplete(FName SessionName, bool bWasSuccessful);
	void HandleFindSessionsComplete(bool bWasSuccessful);
	void HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void HandleSessionUserInviteAccepted(const bool bWasSuccessful, const int32 ControllerId,
	                                     FUniqueNetIdPtr UserId, const FOnlineSessionSearchResult& InviteResult);
};
