#include "Lab_MenuWidget.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Views/SListView.h"
#include "Widgets/SBoxPanel.h"

TSharedRef<SWidget> ULab_MenuWidget::RebuildWidget()
{
	BindGameInstanceDelegates();

	// Populate map options from MapPool
	MapOptions.Empty();
	if (ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>())
	{
		for (const FString& Path : GI->MapPool)
		{
			FString Name = Path;
			int32 SlashIdx;
			if (Path.FindLastChar(TEXT('/'), SlashIdx))
				Name = Path.RightChop(SlashIdx + 1);
			MapOptions.Add(MakeShared<FString>(Name));
		}
	}
	if (MapOptions.IsEmpty())
		MapOptions.Add(MakeShared<FString>(TEXT("(no maps in pool)")));
	SelectedMap = MapOptions[0];

	return SNew(SBox)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(420.f)
			[
				SNew(SVerticalBox)

				// Title
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(0.f, 0.f, 0.f, 24.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("LABRYNTH")))
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 28))
				]

				// Status line
				+ SVerticalBox::Slot()
				.AutoHeight()
				.HAlign(HAlign_Center)
				.Padding(0.f, 0.f, 0.f, 16.f)
				[
					SNew(STextBlock)
					.Text_UObject(this, &ULab_MenuWidget::GetStatusText)
					.Font(FCoreStyle::GetDefaultFontStyle("Italic", 12))
				]

				// Username label + input
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 4.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Username")))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 16.f)
				[
					SAssignNew(UsernameInputBox, SEditableTextBox)
					.HintText(FText::FromString(TEXT("Enter your name...")))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				]

				// Map label + dropdown
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 4.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Map")))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 16.f)
				[
					SNew(SComboBox<TSharedPtr<FString>>)
					.OptionsSource(&MapOptions)
					.OnSelectionChanged_Lambda([this](TSharedPtr<FString> Item, ESelectInfo::Type)
					{
						if (Item.IsValid()) SelectedMap = Item;
					})
					.OnGenerateWidget_UObject(this, &ULab_MenuWidget::MakeMapOptionWidget)
					.InitiallySelectedItem(SelectedMap)
					[
						SNew(STextBlock)
						.Text_UObject(this, &ULab_MenuWidget::GetSelectedMapText)
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
					]
				]

				// Password label + input (used for both hosting a private lobby and joining one)
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 4.f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("Password (optional)")))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 16.f)
				[
					SAssignNew(PasswordInputBox, SEditableTextBox)
					.HintText(FText::FromString(TEXT("Leave blank for a public lobby...")))
					.IsPassword(true)
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				]

				// HOST + INVITE buttons
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 24.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					.Padding(0.f, 0.f, 8.f, 0.f)
					[
						SNew(SButton)
						.HAlign(HAlign_Center)
						.OnClicked_UObject(this, &ULab_MenuWidget::OnHostClicked)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("HOST GAME")))
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
						]
					]
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					[
						SAssignNew(InviteButton, SButton)
						.HAlign(HAlign_Center)
						.IsEnabled_UObject(this, &ULab_MenuWidget::IsInviteEnabled)
						.OnClicked_UObject(this, &ULab_MenuWidget::OnInviteClicked)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("INVITE FRIENDS")))
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
						]
					]
				]

				// Lobby browser label + refresh
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 4.f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot()
					.FillWidth(1.f)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("Lobbies")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
					]
					+ SHorizontalBox::Slot()
					.AutoWidth()
					[
						SNew(SButton)
						.OnClicked_UObject(this, &ULab_MenuWidget::OnRefreshClicked)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("Refresh")))
							.Font(FCoreStyle::GetDefaultFontStyle("Regular", 12))
						]
					]
				]

				// Lobby list
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.f, 0.f, 0.f, 12.f)
				[
					SNew(SBox)
					.HeightOverride(160.f)
					[
						SAssignNew(LobbyListView, SListView<TSharedPtr<FLobbySearchResult>>)
						.ListItemsSource(&LobbyItems)
						.OnGenerateRow(SListView<TSharedPtr<FLobbySearchResult>>::FOnGenerateRow::CreateUObject(
							this, &ULab_MenuWidget::MakeLobbyRow))
						.OnSelectionChanged(SListView<TSharedPtr<FLobbySearchResult>>::FOnSelectionChanged::CreateUObject(
							this, &ULab_MenuWidget::OnLobbySelectionChanged))
						.SelectionMode(ESelectionMode::Single)
					]
				]

				// JOIN SELECTED button
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(SButton)
					.HAlign(HAlign_Center)
					.OnClicked_UObject(this, &ULab_MenuWidget::OnJoinSelectedClicked)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("JOIN SELECTED")))
						.Font(FCoreStyle::GetDefaultFontStyle("Regular", 16))
					]
				]
			]
		];
}

void ULab_MenuWidget::NativeDestruct()
{
	UnbindGameInstanceDelegates();
	Super::NativeDestruct();
}

void ULab_MenuWidget::BindGameInstanceDelegates()
{
	if (ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>())
	{
		GI->OnHostSessionResult.AddDynamic(this, &ULab_MenuWidget::HandleHostResult);
		GI->OnFindSessionsResult.AddDynamic(this, &ULab_MenuWidget::HandleFindSessionsResult);
		GI->OnJoinSessionResult.AddDynamic(this, &ULab_MenuWidget::HandleJoinSessionResult);
	}
}

void ULab_MenuWidget::UnbindGameInstanceDelegates()
{
	if (ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>())
	{
		GI->OnHostSessionResult.RemoveDynamic(this, &ULab_MenuWidget::HandleHostResult);
		GI->OnFindSessionsResult.RemoveDynamic(this, &ULab_MenuWidget::HandleFindSessionsResult);
		GI->OnJoinSessionResult.RemoveDynamic(this, &ULab_MenuWidget::HandleJoinSessionResult);
	}
}

TSharedRef<SWidget> ULab_MenuWidget::MakeMapOptionWidget(TSharedPtr<FString> Item) const
{
	return SNew(STextBlock)
		.Text(FText::FromString(Item.IsValid() ? *Item : TEXT("")))
		.Font(FCoreStyle::GetDefaultFontStyle("Regular", 14));
}

FText ULab_MenuWidget::GetSelectedMapText() const
{
	return FText::FromString(SelectedMap.IsValid() ? *SelectedMap : TEXT(""));
}

FText ULab_MenuWidget::GetStatusText() const
{
	return StatusMessage;
}

TSharedRef<ITableRow> ULab_MenuWidget::MakeLobbyRow(TSharedPtr<FLobbySearchResult> Item,
                                                    const TSharedRef<STableViewBase>& OwnerTable)
{
	const FString Lock = (Item.IsValid() && Item->bHasPassword) ? TEXT(" [locked]") : TEXT("");
	const FString RowText = Item.IsValid()
		? FString::Printf(TEXT("%s  (%d/%d)%s"), *Item->HostName, Item->CurrentPlayers, Item->MaxPlayers, *Lock)
		: TEXT("");

	return SNew(STableRow<TSharedPtr<FLobbySearchResult>>, OwnerTable)
		[
			SNew(STextBlock)
			.Text(FText::FromString(RowText))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 13))
		];
}

void ULab_MenuWidget::OnLobbySelectionChanged(TSharedPtr<FLobbySearchResult> Item, ESelectInfo::Type)
{
	SelectedLobby = Item;
}

bool ULab_MenuWidget::IsInviteEnabled() const
{
	return bHasHostedSession;
}

void ULab_MenuWidget::SaveUsername() const
{
	if (!UsernameInputBox.IsValid()) return;

	FString Name = UsernameInputBox->GetText().ToString().TrimStartAndEnd();
	if (Name.IsEmpty()) Name = TEXT("Player");

	if (ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>())
		GI->SetLocalUsername(Name);
}

FReply ULab_MenuWidget::OnHostClicked()
{
	if (MapOptions.IsEmpty() || !SelectedMap.IsValid())
		return FReply::Handled();

	ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>();
	if (!GI) return FReply::Handled();

	FString MapPath;
	for (int32 i = 0; i < GI->MapPool.Num(); ++i)
	{
		FString Name = GI->MapPool[i];
		int32 SlashIdx;
		if (Name.FindLastChar(TEXT('/'), SlashIdx))
			Name = Name.RightChop(SlashIdx + 1);

		if (Name == *SelectedMap)
		{
			MapPath = GI->MapPool[i];
			break;
		}
	}

	if (MapPath.IsEmpty()) return FReply::Handled();

	SaveUsername();

	const FString Password = PasswordInputBox.IsValid()
		? PasswordInputBox->GetText().ToString()
		: FString();

	StatusMessage = FText::FromString(TEXT("Hosting..."));
	GI->HostGame(MapPath, 3, Password);

	return FReply::Handled();
}

FReply ULab_MenuWidget::OnRefreshClicked()
{
	if (ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>())
	{
		StatusMessage = FText::FromString(TEXT("Searching for lobbies..."));
		GI->FindSessions();
	}
	return FReply::Handled();
}

FReply ULab_MenuWidget::OnJoinSelectedClicked()
{
	if (!SelectedLobby.IsValid())
	{
		StatusMessage = FText::FromString(TEXT("Select a lobby first."));
		return FReply::Handled();
	}

	ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>();
	if (!GI) return FReply::Handled();

	const int32 Index = LobbyItems.IndexOfByKey(SelectedLobby);
	if (Index == INDEX_NONE) return FReply::Handled();

	SaveUsername();

	const FString Password = PasswordInputBox.IsValid()
		? PasswordInputBox->GetText().ToString()
		: FString();

	StatusMessage = FText::FromString(TEXT("Joining..."));
	GI->JoinSessionAtIndex(Index, Password);

	return FReply::Handled();
}

FReply ULab_MenuWidget::OnInviteClicked()
{
	if (ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>())
	{
		GI->ShowInviteUI();
	}
	return FReply::Handled();
}

void ULab_MenuWidget::HandleHostResult(bool bWasSuccessful)
{
	bHasHostedSession = bWasSuccessful;
	StatusMessage = bWasSuccessful
		? FText::FromString(TEXT("Hosted! Waiting for players..."))
		: FText::FromString(TEXT("Failed to host. Try again."));
}

void ULab_MenuWidget::HandleFindSessionsResult(bool bWasSuccessful)
{
	LobbyItems.Empty();
	SelectedLobby.Reset();

	if (bWasSuccessful)
	{
		if (ULab_GameInstance* GI = GetGameInstance<ULab_GameInstance>())
		{
			for (const FLobbySearchResult& Result : GI->LobbySearchResults)
			{
				LobbyItems.Add(MakeShared<FLobbySearchResult>(Result));
			}
		}
		StatusMessage = LobbyItems.IsEmpty()
			? FText::FromString(TEXT("No lobbies found."))
			: FText::GetEmpty();
	}
	else
	{
		StatusMessage = FText::FromString(TEXT("Lobby search failed."));
	}

	if (LobbyListView.IsValid())
	{
		LobbyListView->RequestListRefresh();
	}
}

void ULab_MenuWidget::HandleJoinSessionResult(bool bWasSuccessful)
{
	StatusMessage = bWasSuccessful
		? FText::GetEmpty()
		: FText::FromString(TEXT("Failed to join — lobby may be full or password incorrect."));
}
