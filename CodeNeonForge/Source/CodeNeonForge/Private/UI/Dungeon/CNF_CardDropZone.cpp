// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardDropZone.h"
#include "UI/CNF_CardWidget.h"
#include "Components/Border.h"
#include "Blueprint/DragDropOperation.h"
#include "CodeNeonForge.h"

void UCNF_CardDropZone::NativeConstruct()
{
	Super::NativeConstruct();

	bIsDragHovered = false;
	CurrentHoveredCard.Reset();

	if (DropZoneBorder)
	{
		DropZoneBorder->SetBrushColor(NormalBrushColor);
	}
}

bool UCNF_CardDropZone::NativeOnDrop(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDrop(InGeometry, InDragDropEvent, InOperation);

	if (!InOperation)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardDropZone] NativeOnDrop: InOperation이 null"));
		return false;
	}

	UCNF_CardWidget* DroppedCard = Cast<UCNF_CardWidget>(InOperation->Payload);
	if (!DroppedCard)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CardDropZone] NativeOnDrop: Payload가 카드 위젯이 아님 - 무시"));
		return false;
	}

	// 드롭 완료 시 호버 하이라이트 상태 해제
	if (bIsDragHovered)
	{
		bIsDragHovered = false;
		CurrentHoveredCard.Reset();
		SetDropZoneHighlight(false);
		OnCardDragHoverChanged.Broadcast(false, DroppedCard);
		OnDragHoverVisualChanged(false, DroppedCard);
	}

	UE_LOG(LogCNF, Log, TEXT("[CardDropZone] 카드 드롭 수신: HandIndex=%d → OnCardDroppedInZone 브로드캐스트"), DroppedCard->HandIndex);
	DroppedCard->ResetDragVisualState();
	OnCardDroppedInZone.Broadcast(DroppedCard, InDragDropEvent.GetScreenSpacePosition());

	return true;
}

void UCNF_CardDropZone::NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragEnter(InGeometry, InDragDropEvent, InOperation);

	if (!InOperation || !InOperation->Payload)
	{
		return;
	}

	UCNF_CardWidget* DraggedCard = Cast<UCNF_CardWidget>(InOperation->Payload);
	if (!DraggedCard)
	{
		return;
	}

	bIsDragHovered = true;
	CurrentHoveredCard = DraggedCard;

	SetDropZoneHighlight(true);
	OnCardDragHoverChanged.Broadcast(true, DraggedCard);
	OnDragHoverVisualChanged(true, DraggedCard);

	UE_LOG(LogCNF, Verbose, TEXT("[CardDropZone] NativeOnDragEnter: DraggedCard=%s (HandIndex=%d)"),
		*DraggedCard->CardID.ToString(), DraggedCard->HandIndex);
}

void UCNF_CardDropZone::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragLeave(InDragDropEvent, InOperation);

	if (bIsDragHovered)
	{
		UCNF_CardWidget* PrevCard = CurrentHoveredCard.Get();
		bIsDragHovered = false;
		CurrentHoveredCard.Reset();

		SetDropZoneHighlight(false);
		OnCardDragHoverChanged.Broadcast(false, PrevCard);
		OnDragHoverVisualChanged(false, PrevCard);

		UE_LOG(LogCNF, Verbose, TEXT("[CardDropZone] NativeOnDragLeave: Highlight Off"));
	}
}

void UCNF_CardDropZone::SetDropZoneHighlight(bool bHighlight)
{
	if (DropZoneBorder)
	{
		DropZoneBorder->SetBrushColor(bHighlight ? HighlightBrushColor : NormalBrushColor);
	}
}
