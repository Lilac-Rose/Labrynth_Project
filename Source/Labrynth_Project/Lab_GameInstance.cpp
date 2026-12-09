#include "Lab_GameInstance.h"
#include "OnlineSubsystem.h"
#include "OnlineSessionSettings.h"
#include "GameFramework/PlayerController.h"
#include "SocketSubsystem.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "GenericPlatform/GenericPlatformHttp.h"
#include "Online/OnlineSessionNames.h"
#include "GameMapsSettings.h"

ULab_GameInstance::ULab_GameInstance() {}

void ULab_GameInstance::Init()
{
	Super::Init();

	IOnlineSubsystem* OSS = IOnlineSubsystem::Get();
	if (OSS)
	{
		SessionInterface = OSS->GetSessionInterface();

		if (SessionInterface.IsValid())
		{
			OnCreateSessionHandle = SessionInterface->OnCreateSessionCompleteDelegates.AddUObject(
				this, &ULab_GameInstance::HandleCreateSessionComplete);

			OnDestroySessionHandle = SessionInterface->OnDestroySessionCompleteDelegates.AddUObject(
				this, &ULab_GameInstance::HandleDestroySessionComplete);

			OnFindSessionsHandle = SessionInterface->OnFindSessionsCompleteDelegates.AddUObject(
				this, &ULab_GameInstance::HandleFindSessionsComplete);

			OnJoinSessionHandle = SessionInterface->OnJoinSessionCompleteDelegates.AddUObject(
				this, &ULab_GameInstance::HandleJoinSessionComplete);

			OnInviteAcceptedHandle = SessionInterface->OnSessionUserInviteAcceptedDelegates.AddUObject(
				this, &ULab_GameInstance::HandleSessionUserInviteAccepted);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning,
		       TEXT("ULab_GameInstance: No Online Subsystem found. "
		            "HostGame will fall back to direct server travel."));
	}
}

void ULab_GameInstance::Shutdown()
{
	if (SessionInterface.IsValid())
	{
		SessionInterface->OnCreateSessionCompleteDelegates.Remove(OnCreateSessionHandle);
		SessionInterface->OnDestroySessionCompleteDelegates.Remove(OnDestroySessionHandle);
		SessionInterface->OnFindSessionsCompleteDelegates.Remove(OnFindSessionsHandle);
		SessionInterface->OnJoinSessionCompleteDelegates.Remove(OnJoinSessionHandle);
		SessionInterface->OnSessionUserInviteAcceptedDelegates.Remove(OnInviteAcceptedHandle);
	}
	Super::Shutdown();
}

void ULab_GameInstance::HostGame(const FString& TravelMapPath, int32 MaxPlayers, const FString& Password)
{
	SessionPlayerCount = FMath::Clamp(MaxPlayers, 3, 6);
	PendingTravelMap = TravelMapPath;
	LobbyPassword = Password;

	// If no session interface is available (e.g. NULL subsystem not fully initialized),
	// skip session creation and travel directly. This is fine for LAN testing.
	if (!SessionInterface.IsValid())
	{
		FString URL = TravelMapPath + TEXT("?listen");
		// bAbsolute=true: this is a fresh travel, not relative to the current context.
		// Defaulting to relative (false) inherits Host from the current WorldContext's
		// LastURL, which under "Play As Listen Server" PIE is non-empty — that makes
		// FURL::IsLocalInternal() false and sends Browse() down the pending-connection
		// path instead of a plain local map load, tripping an ensure in TickWorldTravel.
		GetWorld()->ServerTravel(URL, /*bAbsolute=*/true);
		return;
	}

	// Destroy any existing session first (e.g. if the host returns to the menu and re-hosts).
	// The DestroySession callback will NOT re-call HostGame; call HostGame again manually.
	// For a simple flow where the host only ever hosts once, this is not needed.
	if (SessionInterface->GetNamedSession(NAME_GameSession))
	{
		SessionInterface->DestroySession(NAME_GameSession);
		// HandleDestroySessionComplete will log that a session was destroyed,
		// but we intentionally don't re-host automatically here to keep control explicit.
	}

	FOnlineSessionSettings Settings;
	Settings.NumPublicConnections = MaxPlayers;
	Settings.NumPrivateConnections = 0;

	// bIsLANMatch should be true when using the NULL subsystem (no real backend).
	// When you switch to Steam or EOS, set this to false.
	const bool bUsingNullSubsystem = (IOnlineSubsystem::Get()->GetSubsystemName() == TEXT("NULL"));
	Settings.bIsLANMatch = bUsingNullSubsystem;

	Settings.bUsesPresence       = !bUsingNullSubsystem; // Presence = Steam/EOS friend invites
	Settings.bShouldAdvertise    = true;
	Settings.bAllowJoinInProgress = false; // Prevent players connecting after the game starts
	Settings.bAllowJoinViaPresence = !bUsingNullSubsystem;
	Settings.bUseLobbiesIfAvailable = !bUsingNullSubsystem;

	// Advertise only whether a password is set, never the password itself — the lobby
	// browser uses this to show a lock icon. The real password lives in LobbyPassword
	// and is checked server-side in ULab_GameSession::ApproveLogin.
	Settings.Set(FName("bHasPassword"), !Password.IsEmpty(), EOnlineDataAdvertisementType::ViaOnlineService);

	// AppID 480 (Spacewar) is Valve's shared public test app — every other dev testing
	// Steam integration shows up in a plain lobby search. Tag ours so FindSessions can
	// filter to only Labrynth lobbies instead of the whole internet's test sessions.
	Settings.Set(FName("GameId"), FString(TEXT("Labrynth")), EOnlineDataAdvertisementType::ViaOnlineService);

	SessionInterface->CreateSession(0, NAME_GameSession, Settings);
}

void ULab_GameInstance::HandleCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	OnHostSessionResult.Broadcast(bWasSuccessful);

	if (bWasSuccessful)
	{
		// Travel to the Lobby (not PendingTravelMap directly) so players can wait and
		// ready up — ALab_LobbyGameMode reads PendingTravelMap to know where to travel
		// everyone once the lobby is ready. The Lobby is already the project's default map.
		const UGameMapsSettings* GameMapsSettings = GetDefault<UGameMapsSettings>();
		FString URL = GameMapsSettings->GetGameDefaultMap() + TEXT("?listen");
		GetWorld()->ServerTravel(URL, /*bAbsolute=*/true);
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("ULab_GameInstance: CreateSession failed for '%s'."), *SessionName.ToString());
	}
}

void ULab_GameInstance::HandleDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	UE_LOG(LogTemp, Log, TEXT("ULab_GameInstance: Session '%s' destroyed (success=%d)."),
	       *SessionName.ToString(), bWasSuccessful);
}

void ULab_GameInstance::FindSessions()
{
	if (!SessionInterface.IsValid())
	{
		OnFindSessionsResult.Broadcast(false);
		return;
	}

	const bool bUsingNullSubsystem = (IOnlineSubsystem::Get()->GetSubsystemName() == TEXT("NULL"));

	SessionSearch = MakeShared<FOnlineSessionSearch>();
	SessionSearch->MaxSearchResults = 50;
	SessionSearch->bIsLanQuery = bUsingNullSubsystem;
	// Required because HostGame creates sessions with bUseLobbiesIfAvailable=true —
	// without this, Steam routes the query through the legacy server-browser API
	// instead of ISteamMatchmaking's lobby list and silently returns zero results.
	SessionSearch->QuerySettings.Set(SEARCH_LOBBIES, true, EOnlineComparisonOp::Equals);

	// Only match lobbies this game itself created — see the matching Settings.Set in
	// HostGame. Without this, AppID 480 returns every other dev's test session too.
	SessionSearch->QuerySettings.Set(FName("GameId"), FString(TEXT("Labrynth")), EOnlineComparisonOp::Equals);

	SessionInterface->FindSessions(0, SessionSearch.ToSharedRef());
}

void ULab_GameInstance::HandleFindSessionsComplete(bool bWasSuccessful)
{
	LobbySearchResults.Empty();

	if (bWasSuccessful && SessionSearch.IsValid())
	{
		for (const FOnlineSessionSearchResult& Result : SessionSearch->SearchResults)
		{
			FLobbySearchResult Entry;
			Entry.HostName = Result.Session.OwningUserName;
			Entry.MaxPlayers = Result.Session.SessionSettings.NumPublicConnections;
			Entry.CurrentPlayers = Entry.MaxPlayers - Result.Session.NumOpenPublicConnections;

			bool bHasPw = false;
			Result.Session.SessionSettings.Get(FName("bHasPassword"), bHasPw);
			Entry.bHasPassword = bHasPw;

			LobbySearchResults.Add(Entry);
		}
	}

	OnFindSessionsResult.Broadcast(bWasSuccessful);
}

void ULab_GameInstance::JoinSessionAtIndex(int32 Index, const FString& EnteredPassword)
{
	if (!SessionInterface.IsValid() || !SessionSearch.IsValid() ||
	    !SessionSearch->SearchResults.IsValidIndex(Index))
	{
		OnJoinSessionResult.Broadcast(false);
		return;
	}

	PendingJoinPassword = EnteredPassword;
	SessionInterface->JoinSession(0, NAME_GameSession, SessionSearch->SearchResults[Index]);
}

void ULab_GameInstance::HandleJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	if (Result != EOnJoinSessionCompleteResult::Success)
	{
		UE_LOG(LogTemp, Warning, TEXT("ULab_GameInstance: JoinSession failed (result=%d)."),
		       static_cast<int32>(Result));
		OnJoinSessionResult.Broadcast(false);
		return;
	}

	FString ConnectString;
	if (!SessionInterface->GetResolvedConnectString(SessionName, ConnectString))
	{
		OnJoinSessionResult.Broadcast(false);
		return;
	}

	// FURL splits on '?' for every option, so the password needs encoding in case it
	// contains one — ULab_GameSession::ApproveLogin decodes it back on the server side.
	if (!PendingJoinPassword.IsEmpty())
	{
		ConnectString += TEXT("?Password=") + FGenericPlatformHttp::UrlEncode(PendingJoinPassword);
	}
	PendingJoinPassword.Empty();

	OnJoinSessionResult.Broadcast(true);

	if (APlayerController* PC = GetFirstLocalPlayerController())
	{
		PC->ClientTravel(ConnectString, ETravelType::TRAVEL_Absolute);
	}
}

void ULab_GameInstance::ShowInviteUI()
{
	IOnlineSubsystem* OSS = IOnlineSubsystem::Get();
	if (!OSS) return;

	IOnlineExternalUIPtr ExternalUI = OSS->GetExternalUIInterface();
	if (ExternalUI.IsValid())
	{
		ExternalUI->ShowInviteUI(0, NAME_GameSession);
	}
}

void ULab_GameInstance::HandleSessionUserInviteAccepted(const bool bWasSuccessful, const int32 ControllerId,
                                                          FUniqueNetIdPtr UserId,
                                                          const FOnlineSessionSearchResult& InviteResult)
{
	// An invite from a friend already vouches for you — skip the password prompt.
	// Also fires on a cold launch via Steam's "Join Game" since OSS Steam starts
	// polling Steam callbacks as soon as it initializes, before Init() runs.
	if (!bWasSuccessful || !SessionInterface.IsValid() || !InviteResult.IsValid()) return;

	PendingJoinPassword.Empty();
	SessionInterface->JoinSession(ControllerId, NAME_GameSession, InviteResult);
}

void ULab_GameInstance::DestroyCurrentSession()
{
	if (SessionInterface.IsValid() && SessionInterface->GetNamedSession(NAME_GameSession))
	{
		SessionInterface->DestroySession(NAME_GameSession);
	}
}

void ULab_GameInstance::HostGameFromPool(int32 MaxPlayers)
{
	if (MapPool.IsEmpty())
	{
		UE_LOG(LogTemp, Warning,
		       TEXT("HostGameFromPool: MapPool is empty. "
		            "Add map paths to BP_Lab_GameInstance's MapPool in Class Defaults."));
		return;
	}

	const int32 Index = FMath::RandRange(0, MapPool.Num() - 1);
	HostGame(MapPool[Index], MaxPlayers);
}

void ULab_GameInstance::SetLocalUsername(const FString& Name)
{
	LocalUsername = Name;
}

FString ULab_GameInstance::GetLocalUsername() const
{
	return LocalUsername;
}

FString ULab_GameInstance::GetLocalIPAddress() const
{
	ISocketSubsystem* SocketSS = ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
	if (!SocketSS) return TEXT("Unavailable");

	bool bCanBind = false;
	TSharedRef<FInternetAddr> Addr = SocketSS->GetLocalHostAddr(*GLog, bCanBind);
	if (bCanBind)
	{
		return Addr->ToString(false); // false = don't append port number
	}
	return TEXT("Unavailable");
}
