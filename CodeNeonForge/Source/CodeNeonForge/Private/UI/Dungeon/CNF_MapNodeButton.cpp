// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_MapNodeButton.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "CodeNeonForge.h"

void UCNF_MapNodeButton::NativeConstruct()
{
	Super::NativeConstruct();

	if (NodeButton)
	{
		NodeButton->OnClicked.AddUniqueDynamic(this, &UCNF_MapNodeButton::HandleClicked);
	}
	else
	{
		UE_LOG(LogCNF, Warning, TEXT("[MapNodeButton] NativeConstruct: NodeButton이 null - BindWidget 실패 가능성"));
	}
}

void UCNF_MapNodeButton::SetupNode(int32 InRow, int32 InColumn, ECNF_NodeType InType, UTexture2D* IconTexture, bool bSelectable, bool bIsCurrent)
{
	RowIndex = InRow;
	ColumnIndex = InColumn;
	NodeType = InType;

	if (NodeIcon)
	{
		if (IconTexture)
		{
			NodeIcon->SetBrushFromTexture(IconTexture);
		}
		else
		{
			UE_LOG(LogCNF, Verbose, TEXT("[MapNodeButton] SetupNode: NodeType=%d 아이콘 텍스처 미설정"), (int32)InType);
		}
	}

	if (NodeButton)
	{
		// 현재 위치 노드는 이미 지나온 지점이라 다시 선택할 수 없고, 다음 행의 연결된 노드만 눌러야 한다.
		NodeButton->SetIsEnabled(bSelectable);
	}

	const FLinearColor Tint = bIsCurrent ? CurrentTint : (bSelectable ? SelectableTint : LockedTint);
	SetColorAndOpacity(Tint);
}

void UCNF_MapNodeButton::HandleClicked()
{
	OnMapNodeClicked.Broadcast(this);
}
