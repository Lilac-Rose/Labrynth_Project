#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Lab_GameInstance.h"
#include "Lab_MenuWidget.generated.h"

class SEditableTextBox;
class SButton;
template <typename ItemType> class SListView;

/**
 * ULab_MenuWidget
 *
 * Host / Join menu built entirely in Slate (no UMG Designer needed).
 *
 * Create a Blueprint child (WBP_Menu) in Content/MultiplayerStuff/:
 *   Right-click → User Interface → Widget Blueprint → pick Lab_MenuWidget as parent.
 * Then use WBP_Menu in the Lobby Level Blueprint → Create Widget as before.
 * No graph wiring or Designer work needed in the Blueprint child.
 *
 * Offers both a Steam lobby browser (with optional password, invite-friends) and a
 * direct IP Quick Connect section. The widget stays alive after clicking Host —
 * it only disappears when the level actually travels (hosting failure keeps you
 * on the menu so you can see the error and retry).
 */
UCLASS()
class LABRYNTH_PROJECT_API ULab_MenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeDestruct() override;

private:
	TSharedPtr<SEditableTextBox> UsernameInputBox;
	TSharedPtr<SEditableTextBox> PasswordInputBox;
	TSharedPtr<SButton> InviteButton;

	// Quick Connect — direct IP join, kept alongside the Steam lobby browser below.
	TSharedPtr<SEditableTextBox> IPInputBox;
	TArray<TSharedPtr<FString>> HostOptions;
	TSharedPtr<FString> SelectedHost;

	TArray<TSharedPtr<FString>> MapOptions;
	TSharedPtr<FString> SelectedMap;

	TArray<TSharedPtr<FLobbySearchResult>> LobbyItems;
	TSharedPtr<SListView<TSharedPtr<FLobbySearchResult>>> LobbyListView;
	TSharedPtr<FLobbySearchResult> SelectedLobby;

	bool bHasHostedSession = false;
	FText StatusMessage;

	TArray<TSharedPtr<FString>> PlayerCountOptions;
	TSharedPtr<FString> SelectedPlayerCount;
	FText GetSelectedPlayerCountText() const;
	TSharedRef<SWidget> MakePlayerCountWidget(TSharedPtr<FString> Item) const;

	FReply OnHostClicked();
	FReply OnJoinClicked();
	FReply OnRefreshClicked();
	FReply OnJoinSelectedClicked();
	FReply OnInviteClicked();

	void SaveUsername() const;
	void BindGameInstanceDelegates();
	void UnbindGameInstanceDelegates();

	TSharedRef<SWidget> MakeMapOptionWidget(TSharedPtr<FString> Item) const;
	FText GetSelectedMapText() const;
	TSharedRef<SWidget> MakeHostOptionWidget(TSharedPtr<FString> Item) const;
	FText GetSelectedHostText() const;
	FText GetStatusText() const;

	TSharedRef<class ITableRow> MakeLobbyRow(TSharedPtr<FLobbySearchResult> Item,
	                                         const TSharedRef<class STableViewBase>& OwnerTable);
	void OnLobbySelectionChanged(TSharedPtr<FLobbySearchResult> Item, ESelectInfo::Type);
	bool IsInviteEnabled() const;

	UFUNCTION()
	void HandleHostResult(bool bWasSuccessful);

	UFUNCTION()
	void HandleFindSessionsResult(bool bWasSuccessful);

	UFUNCTION()
	void HandleJoinSessionResult(bool bWasSuccessful);
};
