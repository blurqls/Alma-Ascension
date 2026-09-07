// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_CardDropZone.h"
#include "UI/CNF_CardWidget.h"
#include "Blueprint/DragDropOperation.h"
#include "CodeNeonForge.h"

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

	UE_LOG(LogCNF, Log, TEXT("[CardDropZone] 카드 드롭 수신: HandIndex=%d → OnCardDroppedInZone 브로드캐스트"), DroppedCard->HandIndex);
	DroppedCard->ResetDragVisualState();
	OnCardDroppedInZone.Broadcast(DroppedCard);

	return true;
}

void UCNF_CardDropZone::NativeOnDragEnter(const FGeometry& InGeometry, const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragEnter(InGeometry, InDragDropEvent, InOperation);
	// TODO: 필요하면 여기서 하이라이트 비주얼 On 처리
}

void UCNF_CardDropZone::NativeOnDragLeave(const FDragDropEvent& InDragDropEvent, UDragDropOperation* InOperation)
{
	Super::NativeOnDragLeave(InDragDropEvent, InOperation);
	// TODO: 필요하면 여기서 하이라이트 비주얼 Off 처리
}
