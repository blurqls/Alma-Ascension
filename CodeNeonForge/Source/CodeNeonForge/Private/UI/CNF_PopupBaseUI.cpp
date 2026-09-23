// Fill out your copyright notice in the Description page of Project Settings.


#include "UI/CNF_PopupBaseUI.h"
#include "Subsystem/CNF_LocSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Input/Reply.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Framework/Application/SlateApplication.h"
#include "CodeNeonForge.h"

TArray<TWeakObjectPtr<UCNF_PopupBaseUI>> UCNF_PopupBaseUI::ActivePopupStack;

void UCNF_PopupBaseUI::NativeConstruct()
{
	Super::NativeConstruct();

	// 새로 뜬 팝업의 WBP 텍스트를 첫 페인트 전에 즉시 현지화 → 한글이 잠깐 보였다 바뀌는 깜빡임 방지
	if (UCNF_LocSubsystem* LocSub = UCNF_LocSubsystem::Get(this))
	{
		LocSub->LocalizeWidgetNow(this);
	}

	SetIsFocusable(true);

	// 🛡️ 모달 팝업 오픈 시 Slate 드래그 즉시 강제 취소 (드롭존 고착 및 고스트 위젯 잔류 방어)
	if (FSlateApplication::IsInitialized() && FSlateApplication::Get().IsDragDropping())
	{
		FSlateApplication::Get().CancelDragDrop();
	}

	// 스택 정리: 유효하지 않거나 이미 소멸된 팝업 제거
	ActivePopupStack.RemoveAll([this](const TWeakObjectPtr<UCNF_PopupBaseUI>& Ptr)
	{
		UCNF_PopupBaseUI* Popup = Ptr.Get();
		return !Popup || Popup == this || !Popup->IsInViewport();
	});

	// 최신 팝업을 스택 최상단에 등록
	ActivePopupStack.Add(this);

	if (APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
	{
		FInputModeUIOnly InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		if (TSharedPtr<SWidget> CachedWidget = GetCachedWidget())
		{
			InputMode.SetWidgetToFocus(CachedWidget.ToSharedRef());
		}
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}

	UE_LOG(LogCNF, Log, TEXT("[PopupBaseUI] 팝업 생성 및 UI 포커스 적용: %s (활성 팝업 스택: %d개)"),
		*GetName(), ActivePopupStack.Num());
}

void UCNF_PopupBaseUI::NativeDestruct()
{
	// 스택에서 현재 팝업 제거
	ActivePopupStack.Remove(this);

	// 부모/상위 팝업 잔여 상태를 확인하여 안전하게 InputMode 및 포커스 복원
	RestoreAppropriateInputMode(GetWorld());

	Super::NativeDestruct();
}

FReply UCNF_PopupBaseUI::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (bCloseOnEscape && InKeyEvent.GetKey() == EKeys::Escape)
	{
		ClosePopup();
		return FReply::Handled(); 
	}
	
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UCNF_PopupBaseUI::ClosePopup()
{
	const bool bWasInView = (IsInViewport() || GetParent() != nullptr);
	ActivePopupStack.Remove(this);

	if (bWasInView)
	{
		RemoveFromParent();
	}
	else
	{
		// 뷰포트나 부모가 없어 NativeDestruct가 호출되지 않는 경우에만 직접 입력 모드 복원
		RestoreAppropriateInputMode(GetWorld());
	}
}

void UCNF_PopupBaseUI::RestoreAppropriateInputMode(UWorld* World)
{
	if (!World || World->bIsTearingDown)
	{
		ActivePopupStack.Empty();
		return;
	}

	APlayerController* PC = World->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	// 1. 스택 정리: 이미 화면에서 내려갔거나 유효하지 않은 팝업 제거
	ActivePopupStack.RemoveAll([](const TWeakObjectPtr<UCNF_PopupBaseUI>& Ptr)
	{
		UCNF_PopupBaseUI* Popup = Ptr.Get();
		return !Popup || !Popup->IsInViewport();
	});

	// 2. 스택 역순(LIFO)으로 최상단 유효 팝업 탐색
	UCNF_PopupBaseUI* TopPopup = nullptr;
	for (int32 i = ActivePopupStack.Num() - 1; i >= 0; --i)
	{
		if (UCNF_PopupBaseUI* P = ActivePopupStack[i].Get())
		{
			if (P->IsInViewport() && P->GetVisibility() != ESlateVisibility::Collapsed && P->GetVisibility() != ESlateVisibility::Hidden)
			{
				TopPopup = P;
				break;
			}
		}
	}

	// 3. 만약 스택이 비어있더라도 혹시 뷰포트에 잔류 중인 UCNF_PopupBaseUI가 있는지 2차 점검 (안전망)
	if (!TopPopup)
	{
		TArray<UUserWidget*> FoundPopups;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, FoundPopups, UCNF_PopupBaseUI::StaticClass(), false);
		for (UUserWidget* W : FoundPopups)
		{
			if (UCNF_PopupBaseUI* Other = Cast<UCNF_PopupBaseUI>(W))
			{
				if (Other->IsInViewport() && Other->GetVisibility() != ESlateVisibility::Collapsed && Other->GetVisibility() != ESlateVisibility::Hidden)
				{
					TopPopup = Other;
					ActivePopupStack.AddUnique(Other);
					break;
				}
			}
		}
	}

	// 4. 활성 팝업이 아직 남아있다면 UIOnly 모드 유지 및 상위 팝업으로 포커스 인계
	if (TopPopup)
	{
		FInputModeUIOnly InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		if (TSharedPtr<SWidget> TopWidget = TopPopup->GetCachedWidget())
		{
			InputMode.SetWidgetToFocus(TopWidget.ToSharedRef());
		}
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
		TopPopup->SetFocus();
		UE_LOG(LogCNF, Log, TEXT("[PopupBaseUI] 상위 팝업(%s) 포커스 복원 (남은 팝업 스택: %d개)"),
			*TopPopup->GetName(), ActivePopupStack.Num());
	}
	else
	{
		// 5. 모든 팝업이 닫힌 경우에만 안전하게 GameAndUI 모드로 복귀
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
		UE_LOG(LogCNF, Log, TEXT("[PopupBaseUI] 모든 팝업 종료: GameAndUI 입력 모드 복원"));
	}
}
