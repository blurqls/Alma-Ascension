// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "CNF_CardDropZone.generated.h"

class UCNF_CardWidget;
class UDragDropOperation;
class UBorder;

/* 이 구역에 카드가 드롭됐을 때 브로드캐스트. 실제 카드 사용 처리(서버 RPC, 손패 갱신 등)는
   이 델리게이트를 구독하는 쪽(주로 UCNF_DungeonWidget)에서 담당한다.
   DropScreenPosition은 실제로 마우스를 놓은 화면(절대) 좌표 - 카드 사용 확정 시 "놓은 자리에서부터
   드롭존 중앙으로 날아가는" 이펙트의 시작점 계산에 쓰인다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCardDroppedInZone, UCNF_CardWidget*, DroppedCard, FVector2D, DropScreenPosition);

/* 드롭존 위로 카드가 드래그 진입하거나 이탈했을 때 브로드캐스트 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCardDragHoverChanged, bool, bIsHovered, UCNF_CardWidget*, DraggedCard);

/**
 * 카드를 "사용"하는 것으로 인정되는 전용 드롭 구역.
 * UCNF_DungeonWidget 화면 전체가 아니라 이 위젯 위에 정확히 드롭했을 때만 카드가 사용되도록,
 * WBP_DungeonUI 안에 이 위젯을 원하는 위치/크기로 배치해서 사용한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_CardDropZone : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardDroppedInZone OnCardDroppedInZone;

	UPROPERTY(BlueprintAssignable, Category = "Card")
	FOnCardDragHoverChanged OnCardDragHoverChanged;

	UFUNCTION(BlueprintPure, Category = "Card")
	bool IsDragHovered() const { return bIsDragHovered; }

	UFUNCTION(BlueprintPure, Category = "Card")
	UCNF_CardWidget* GetCurrentDraggedCard() const { return CurrentHoveredCard.Get(); }

	UFUNCTION(BlueprintCallable, Category = "Card|Visual")
	void SetDropZoneHighlight(bool bHighlight);

protected:
	virtual void NativeConstruct() override;
	virtual bool NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;
	virtual void NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation) override;

	/* WBP에서 비주얼 이펙트나 사운드/애니메이션을 추가로 제어할 수 있는 블루프린트 구현 이벤트 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Card|Visual")
	void OnDragHoverVisualChanged(bool bHighlight, UCNF_CardWidget* DraggedCard);

	UPROPERTY(meta = (BindWidgetOptional), BlueprintReadOnly, Category = "Card|Visual")
	TObjectPtr<UBorder> DropZoneBorder;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Visual")
	FLinearColor NormalBrushColor = FLinearColor(0.f, 0.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Card|Visual")
	FLinearColor HighlightBrushColor = FLinearColor(0.15f, 0.6f, 1.0f, 0.35f);

private:
	UPROPERTY(Transient)
	bool bIsDragHovered = false;

	TWeakObjectPtr<UCNF_CardWidget> CurrentHoveredCard = nullptr;
};
