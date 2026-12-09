#include "Lab_GameSession.h"
#include "Lab_GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "GenericPlatform/GenericPlatformHttp.h"

FString ALab_GameSession::ApproveLogin(const FString& Options)
{
	// Preserves MaxPlayers enforcement from DefaultGame.ini — must run first.
	FString SuperError = Super::ApproveLogin(Options);
	if (!SuperError.IsEmpty())
	{
		return SuperError;
	}

	ULab_GameInstance* GI = GetWorld() ? GetWorld()->GetGameInstance<ULab_GameInstance>() : nullptr;
	if (!GI || GI->LobbyPassword.IsEmpty())
	{
		return TEXT(""); // No password set on this lobby — nothing to check.
	}

	const FString EncodedPassword = UGameplayStatics::ParseOption(Options, TEXT("Password"));
	const FString DecodedPassword = FGenericPlatformHttp::UrlDecode(EncodedPassword);

	if (DecodedPassword != GI->LobbyPassword)
	{
		return TEXT("Incorrect lobby password.");
	}

	return TEXT("");
}
