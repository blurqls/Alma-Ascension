// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/CNF_DialogueWidget.h"
#include "Character/CNF_HallPlayerController.h"
#include "Subsystem/CNF_SaveGameSubsystem.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "Core/CNF_GameInstance.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/PanelWidget.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "UObject/ConstructorHelpers.h"
#include "TimerManager.h"
#include "Kismet/GameplayStatics.h"
#include "Framework/Application/SlateApplication.h"
#include "CodeNeonForge.h"

UCNF_DialogueChoiceButton::UCNF_DialogueChoiceButton()
{
	OnClicked.AddDynamic(this, &UCNF_DialogueChoiceButton::HandleClicked);
}

void UCNF_DialogueChoiceButton::HandleClicked()
{
	if (ParentWidget.IsValid())
	{
		ParentWidget->SelectChoice(ChoiceIndex);
	}
}

UCNF_DialogueWidget::UCNF_DialogueWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UDataTable> DTFinder(TEXT("/Game/Data/DT_DialogueData"));
	if (DTFinder.Succeeded())
	{
		DialogueDataTable = DTFinder.Object;
	}
}

void UCNF_DialogueWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Next)
	{
		Btn_Next->OnClicked.RemoveDynamic(this, &UCNF_DialogueWidget::AdvanceDialogue);
		Btn_Next->OnClicked.AddDynamic(this, &UCNF_DialogueWidget::AdvanceDialogue);
	}

	if (Btn_Skip)
	{
		Btn_Skip->OnClicked.RemoveDynamic(this, &UCNF_DialogueWidget::CloseDialogue);
		Btn_Skip->OnClicked.AddDynamic(this, &UCNF_DialogueWidget::CloseDialogue);
	}
}

void UCNF_DialogueWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TypewriterTimerHandle);
	}

	if (Btn_Next)
	{
		Btn_Next->OnClicked.RemoveDynamic(this, &UCNF_DialogueWidget::AdvanceDialogue);
	}

	if (Btn_Skip)
	{
		Btn_Skip->OnClicked.RemoveDynamic(this, &UCNF_DialogueWidget::CloseDialogue);
	}

	Super::NativeDestruct();
}

FReply UCNF_DialogueWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	if (Key == EKeys::SpaceBar || Key == EKeys::Enter)
	{
		AdvanceDialogue();
		return FReply::Handled();
	}
	else if (Key == EKeys::LeftControl || Key == EKeys::RightControl)
	{
		bIsFastForwarding = true;
		if (bIsTyping)
		{
			// 빠른 타이핑으로 타이머 갱신
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().ClearTimer(TypewriterTimerHandle);
				World->GetTimerManager().SetTimer(TypewriterTimerHandle, this, &UCNF_DialogueWidget::OnTypewriterTick, FastForwardCharDelay, true);
			}
		}
		return FReply::Handled();
	}
	else if (Key == EKeys::Escape)
	{
		CloseDialogue();
		return FReply::Handled();
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UCNF_DialogueWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		AdvanceDialogue();
		return FReply::Handled();
	}

	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UCNF_DialogueWidget::OnLanguageRefreshed_Implementation()
{
	// 캐시된 행은 전환 전 언어의 FText 복사본이므로, 저장된 ID로 DataTable에서 다시 조회해 번역문을 가져온다.
	if (!CurrentDialogueID.IsNone() && DialogueDataTable)
	{
		if (const FCNF_DialogueDataRow* Row = DialogueDataTable->FindRow<FCNF_DialogueDataRow>(CurrentDialogueID, TEXT("OnLanguageRefreshed")))
		{
			CurrentDialogueRow = *Row;
		}
	}
	UpdateAffinityUI();
	DisplayLine(CurrentLineIndex); // 현재 줄(또는 끝이면 선택지) 재표시
}

void UCNF_DialogueWidget::StartDialogue(FName InDialogueID)
{
	if (!DialogueDataTable)
	{
		if (UCNF_GameInstance* GI = UCNF_GameInstance::Get(this))
		{
			DialogueDataTable = GI->GetDialogueDataTable();
		}
	}

	if (!DialogueDataTable)
	{
		UE_LOG(LogCNF, Error, TEXT("[DialogueWidget] DialogueDataTable을 찾을 수 없습니다!"));
		CloseDialogue();
		return;
	}

	const FCNF_DialogueDataRow* FoundRow = DialogueDataTable->FindRow<FCNF_DialogueDataRow>(InDialogueID, TEXT("StartDialogue"));
	if (!FoundRow)
	{
		UE_LOG(LogCNF, Warning, TEXT("[DialogueWidget] DialogueID '%s' 행을 찾을 수 없습니다."), *InDialogueID.ToString());
		CloseDialogue();
		return;
	}

	CurrentDialogueRow = *FoundRow;
	CurrentDialogueID = InDialogueID;
	CurrentLineIndex = 0;

	// 호감도 UI 업데이트
	UpdateAffinityUI();

	// 첫 번째 대사 출력
	DisplayLine(0);

	UE_LOG(LogCNF, Log, TEXT("[DialogueWidget] 대화 시작: ID=%s (총 %d줄, 화자: %s)"),
		*InDialogueID.ToString(), CurrentDialogueRow.DialogueLines.Num(), *CurrentDialogueRow.DefaultSpeakerName.ToString());
}

void UCNF_DialogueWidget::DisplayLine(int32 LineIndex)
{
	if (!CurrentDialogueRow.DialogueLines.IsValidIndex(LineIndex))
	{
		// 대사가 끝났을 때 선택지 팝업
		PresentChoices();
		return;
	}

	// 기존 선택지 숨김
	if (Panel_ChoiceContainer)
	{
		Panel_ChoiceContainer->ClearChildren();
		Panel_ChoiceContainer->SetVisibility(ESlateVisibility::Collapsed);
	}

	const FCNF_DialogueLine& Line = CurrentDialogueRow.DialogueLines[LineIndex];

	// 1. 화자 이름 갱신
	if (Text_SpeakerName)
	{
		const FText DisplaySpeaker = !Line.SpeakerName.IsEmpty() ? Line.SpeakerName : CurrentDialogueRow.DefaultSpeakerName;
		Text_SpeakerName->SetText(DisplaySpeaker);
	}

	// 2. 2D 스탠딩 일러스트 갱신 (오버라이드가 있으면 우선 로드)
	if (Image_Portrait)
	{
		TSoftObjectPtr<UTexture2D> PortraitToLoad = !Line.PortraitOverride.IsNull() ? Line.PortraitOverride : CurrentDialogueRow.DefaultPortrait;
		if (!PortraitToLoad.IsNull())
		{
			if (UTexture2D* LoadedTexture = PortraitToLoad.LoadSynchronous())
			{
				Image_Portrait->SetBrushFromTexture(LoadedTexture);
				Image_Portrait->SetVisibility(ESlateVisibility::Visible);
			}
		}
	}

	// 3. 타자기 텍스트 초기화 및 타이머 개시
	FullCurrentLineString = Line.DialogueText.ToString();
	CurrentCharCount = 0;
	bIsTyping = true;
	bIsFastForwarding = FSlateApplication::IsInitialized() && FSlateApplication::Get().GetModifierKeys().IsControlDown();

	if (Text_DialogueContent)
	{
		Text_DialogueContent->SetText(FText::GetEmpty());
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(TypewriterTimerHandle);
		const float Delay = bIsFastForwarding ? FastForwardCharDelay : TypewriterCharDelay;
		World->GetTimerManager().SetTimer(TypewriterTimerHandle, this, &UCNF_DialogueWidget::OnTypewriterTick, Delay, true);
	}
}

void UCNF_DialogueWidget::OnTypewriterTick()
{
	if (!bIsTyping)
	{
		return;
	}

	const bool bCtrlDown = FSlateApplication::IsInitialized() && FSlateApplication::Get().GetModifierKeys().IsControlDown();
	if (bIsFastForwarding != bCtrlDown)
	{
		bIsFastForwarding = bCtrlDown;
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(TypewriterTimerHandle);
			const float Delay = bIsFastForwarding ? FastForwardCharDelay : TypewriterCharDelay;
			World->GetTimerManager().SetTimer(TypewriterTimerHandle, this, &UCNF_DialogueWidget::OnTypewriterTick, Delay, true);
		}
	}

	++CurrentCharCount;
	if (CurrentCharCount <= FullCurrentLineString.Len())
	{
		const FString SubStr = FullCurrentLineString.Left(CurrentCharCount);
		if (Text_DialogueContent)
		{
			Text_DialogueContent->SetText(FText::FromString(SubStr));
		}
	}
	else
	{
		// 한 줄 타이핑 완료
		bIsTyping = false;
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(TypewriterTimerHandle);
		}

		// 마지막 대사였다면 선택지 팝업
		if (CurrentLineIndex >= CurrentDialogueRow.DialogueLines.Num() - 1)
		{
			PresentChoices();
		}
	}
}

void UCNF_DialogueWidget::AdvanceDialogue()
{
	if (bIsTyping)
	{
		// 타자기 애니메이션 즉시 완성
		bIsTyping = false;
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(TypewriterTimerHandle);
		}
		if (Text_DialogueContent)
		{
			Text_DialogueContent->SetText(FText::FromString(FullCurrentLineString));
		}

		if (CurrentLineIndex >= CurrentDialogueRow.DialogueLines.Num() - 1)
		{
			PresentChoices();
		}
		return;
	}

	// 다음 줄로 진행
	++CurrentLineIndex;
	if (CurrentLineIndex < CurrentDialogueRow.DialogueLines.Num())
	{
		DisplayLine(CurrentLineIndex);
	}
	else
	{
		// 모든 대사가 끝남: 선택지가 있으면 대기, 없으면 대화 종료 또는 다음 대화로 전이
		if (CurrentDialogueRow.Choices.Num() == 0)
		{
			if (!CurrentDialogueRow.DefaultNextDialogueID.IsNone())
			{
				StartDialogue(CurrentDialogueRow.DefaultNextDialogueID);
			}
			else
			{
				CloseDialogue();
			}
		}
	}
}

void UCNF_DialogueWidget::PresentChoices()
{
	if (!Panel_ChoiceContainer)
	{
		return;
	}

	Panel_ChoiceContainer->ClearChildren();

	if (CurrentDialogueRow.Choices.Num() == 0)
	{
		Panel_ChoiceContainer->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	Panel_ChoiceContainer->SetVisibility(ESlateVisibility::Visible);
	Panel_ChoiceContainer->SetIsEnabled(true);

	UCNF_SaveGameSubsystem* SaveSub = nullptr;
	if (UGameInstance* GI = GetGameInstance())
	{
		SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>();
	}

	const int32 CurrentAffinityLevel = SaveSub ? SaveSub->GetNPCAffinityLevel(CurrentDialogueRow.NPCID) : 1;

	// 동적 선택지 버튼 생성
	for (int32 i = 0; i < CurrentDialogueRow.Choices.Num(); ++i)
	{
		const FCNF_DialogueChoice& Choice = CurrentDialogueRow.Choices[i];

		UCNF_DialogueChoiceButton* ChoiceBtn = NewObject<UCNF_DialogueChoiceButton>(this);
		UTextBlock* ChoiceText = NewObject<UTextBlock>(this);

		if (ChoiceBtn && ChoiceText)
		{
			ChoiceBtn->ChoiceIndex = i;
			ChoiceBtn->ParentWidget = this;

			ChoiceText->SetText(Choice.ChoiceText);
			ChoiceText->SetJustification(ETextJustify::Center);

			ChoiceBtn->AddChild(ChoiceText);

			// 요구 호감도 레벨 검사
			const bool bMeetsAffinity = (Choice.RequiredAffinityLevel <= 0) || (CurrentAffinityLevel >= Choice.RequiredAffinityLevel);
			ChoiceBtn->SetIsEnabled(bMeetsAffinity);

			Panel_ChoiceContainer->AddChild(ChoiceBtn);
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[DialogueWidget] 선택지 %d개 제시 완료"), CurrentDialogueRow.Choices.Num());
}

void UCNF_DialogueWidget::SelectChoice(int32 ChoiceIndex)
{
	if (!CurrentDialogueRow.Choices.IsValidIndex(ChoiceIndex))
	{
		return;
	}

	// 🛡️ 선택지 중복 클릭/연타로 인한 호감도 무한 증식 및 다중 콜백 원천 차단
	if (Panel_ChoiceContainer)
	{
		if (!Panel_ChoiceContainer->GetIsEnabled())
		{
			return;
		}
		Panel_ChoiceContainer->SetIsEnabled(false);
	}

	const FCNF_DialogueChoice& SelectedChoice = CurrentDialogueRow.Choices[ChoiceIndex];

	// 호감도 증가 처리
	if (SelectedChoice.AffinityGainOnSelect > 0 && !CurrentDialogueRow.NPCID.IsNone())
	{
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UCNF_SaveGameSubsystem* SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>())
			{
				SaveSub->AddNPCAffinity(CurrentDialogueRow.NPCID, SelectedChoice.AffinityGainOnSelect);
				UpdateAffinityUI();
			}
		}
	}

	// 델리게이트 브로드캐스트
	OnDialogueChoiceSelected.Broadcast(SelectedChoice.ActionTag, ChoiceIndex);

	UE_LOG(LogCNF, Log, TEXT("[DialogueWidget] 선택지 [%d] 선택: ActionTag=%s, NextDialogueID=%s"),
		ChoiceIndex, *SelectedChoice.ActionTag.ToString(), *SelectedChoice.NextDialogueID.ToString());

	// 🎭 선택지 ActionTag가 "Action.StartDungeon" 또는 "Action.SelectCharacter"일 때만 캐릭터 선택 UI 팝업!
	const FString TagStr = SelectedChoice.ActionTag.ToString();
	if (TagStr.Contains(TEXT("StartDungeon")) || TagStr.Contains(TEXT("SelectCharacter")))
	{
		CloseDialogue();
		if (APlayerController* PC = GetOwningPlayer())
		{
			if (ACNF_HallPlayerController* HallPC = Cast<ACNF_HallPlayerController>(PC))
			{
				HallPC->OpenCharacterSelectUI();
			}
		}
		return;
	}

	// 다음 대화 분기 이동 또는 종료
	if (!SelectedChoice.NextDialogueID.IsNone())
	{
		StartDialogue(SelectedChoice.NextDialogueID);
	}
	else
	{
		CloseDialogue();
	}
}

void UCNF_DialogueWidget::UpdateAffinityUI()
{
	if (!Widget_AffinityContainer)
	{
		return;
	}

	if (CurrentDialogueRow.NPCID.IsNone())
	{
		Widget_AffinityContainer->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	Widget_AffinityContainer->SetVisibility(ESlateVisibility::Visible);

	UCNF_SaveGameSubsystem* SaveSub = nullptr;
	if (UGameInstance* GI = GetGameInstance())
	{
		SaveSub = GI->GetSubsystem<UCNF_SaveGameSubsystem>();
	}

	if (SaveSub)
	{
		const int32 TotalPoints = SaveSub->GetNPCAffinity(CurrentDialogueRow.NPCID);
		const int32 Level = SaveSub->GetNPCAffinityLevel(CurrentDialogueRow.NPCID);
		const int32 PointsInLevel = TotalPoints % 100;
		const float Percent = (float)PointsInLevel / 100.0f;

		if (Text_AffinityLevel)
		{
			Text_AffinityLevel->SetText(FText::Format(
				CNFLOC("UI.Dialogue.AffinityFmt", "💖 호감도 Lv.{0} ({1}/100)"),
				FText::AsNumber(Level), FText::AsNumber(PointsInLevel)));
		}

		if (ProgressBar_Affinity)
		{
			ProgressBar_Affinity->SetPercent(Percent);
		}
	}
}

void UCNF_DialogueWidget::CloseDialogue()
{
	const FName CompletedID = CurrentDialogueRow.DialogueID;
	OnDialogueCompleted.Broadcast(CompletedID);

	ClosePopup();

	UE_LOG(LogCNF, Log, TEXT("[DialogueWidget] 대화창 닫힘 (DialogueID=%s)"), *CompletedID.ToString());
}
