// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_PopupBaseUI.generated.h"

/**
 * 다른 UI 위에 띄워지는 팝업 형태의 UI 부모 클래스
 * ESC로 닫기 및 자동 포커스 기능을 포함합니다.
 */

UCLASS()
class CODENEONFORGE_API UCNF_PopupBaseUI : public UCNF_WidgetBase
{
	GENERATED_BODY()
protected:
	// UI가 화면에 추가(AddToViewport)될 때 호출됩니다.
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 위젯에 포커스가 있을 때 키보드 입력을 감지합니다.
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/* ESC 키로 팝업을 닫을 수 있는지 여부 (기본값: false. ESC로 닫혀도 괜찮은 팝업만 각 WBP의
	   Class Defaults에서 개별로 true로 켜서 사용한다) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Popup UI")
	bool bCloseOnEscape = false;

public:
	// UI를 닫고 이전 상태로 되돌리는 함수 (버튼 클릭 등에서도 호출 가능하도록 BlueprintCallable 지정)
	UFUNCTION(BlueprintCallable, Category = "Popup UI")
	virtual void ClosePopup();

	/* 활성화된 팝업들의 정적 스택 (중첩 팝업 시 상위 팝업 포커스 관리용) */
	static TArray<TWeakObjectPtr<UCNF_PopupBaseUI>> ActivePopupStack;

	/* 잔여 팝업 유무에 따라 적절한 InputMode(UIOnly vs GameAndUI) 및 포커스를 자동 복원 */
	static void RestoreAppropriateInputMode(UWorld* World);
};
