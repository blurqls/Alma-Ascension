// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CNF_CardDropZone.generated.h"

class UCNF_CardWidget;
class UDragDropOperation;

/* 이 구역에 카드가 드롭됐을 때 브로드캐스트. 실제 카드 사용 처리(서버 RPC, 손패 갱신 등)는
   이 델리게이트를 구독하는 쪽(주로 UCNF_DungeonWidget)에서 담당한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCardDroppedInZone, UCNF_CardWidget*, DroppedCard);

/**
 * 카드를 "사용"하는 것으로 인정되는 전용 드롭 구역.
 * UCNF_DungeonWidget 화면 전체가 아니라 이 위젯 위에 정확히 드롭했을 때만 카드가 사용되도록,
 * WBP_DungeonUI 안에 이 위젯을 원하는 위치/크기로 배치해서 사용한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_CardDropZone : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardDroppedInZone OnCardDroppedInZone;

protected:
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/* 드래그가 이 구역 위로 들어올 때/벗어날 때. 하이라이트 등 시각 피드백을 넣고 싶으면 WBP에서
	   이 이벤트들을 오버라이드하거나, 필요 시 여기에 C++ 로직을 추가하면 된다. */
	virtual void NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
};
