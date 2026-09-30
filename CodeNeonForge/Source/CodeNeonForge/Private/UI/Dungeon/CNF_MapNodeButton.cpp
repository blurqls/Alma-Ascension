// Fill out your copyright notice in the Description page of Project Settings.

#include "UI/Dungeon/CNF_MapNodeButton.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Subsystem/CNF_UISFXSubsystem.h"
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

	// 이펙트 머티리얼을 동적 인스턴스로 한 번만 만들어 이미지에 입혀둔다. 실제로 보였다 안
	// 보였다 하는 건 SetupNode에서 Visibility 토글로만 처리(머티리얼을 매번 새로 만들 필요 없음).
	if (CurrentNodeEffectImage)
	{
		if (CurrentNodeEffectMaterial)
		{
			CurrentNodeEffectMID = UMaterialInstanceDynamic::Create(CurrentNodeEffectMaterial, this);
			if (CurrentNodeEffectMID)
			{
				CurrentNodeEffectImage->SetBrushFromMaterial(CurrentNodeEffectMID);
			}
		}
		else
		{
			UE_LOG(LogCNF, Verbose, TEXT("[MapNodeButton] NativeConstruct: CurrentNodeEffectMaterial 미설정 - 현재 위치 이펙트 표시 안 됨"));
		}

		// 시작은 항상 꺼진 상태. 실제 표시 여부는 SetupNode(bIsCurrent)에서 결정한다.
		CurrentNodeEffectImage->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (SelectableNodeEffectImage)
	{
		if (SelectableNodeEffectMaterial)
		{
			SelectableNodeEffectMID = UMaterialInstanceDynamic::Create(SelectableNodeEffectMaterial, this);
			if (SelectableNodeEffectMID)
			{
				SelectableNodeEffectImage->SetBrushFromMaterial(SelectableNodeEffectMID);
			}
		}
		else
		{
			UE_LOG(LogCNF, Verbose, TEXT("[MapNodeButton] NativeConstruct: SelectableNodeEffectMaterial 미설정 - 선택 가능 이펙트 표시 안 됨"));
		}

		// 시작은 항상 꺼진 상태. 실제 표시 여부는 SetupNode(bSelectable)에서 결정한다.
		SelectableNodeEffectImage->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UCNF_MapNodeButton::NativeDestruct()
{
	if (NodeButton)
	{
		NodeButton->OnClicked.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void UCNF_MapNodeButton::SetupNode(int32 InRow, int32 InColumn, ECNF_NodeType InType, UTexture2D* IconTexture, bool bSelectable, bool bIsCurrent)
{
	// 🛡️ 이전 노드 선택 시 연타 방지로 비활성화되었던 위젯 자체(UserWidget)의 활성 상태 복구
	SetIsEnabled(true);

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

	// 색조로 현재 위치를 표시하던 로직은 제거 - 이제 색은 전혀 건드리지 않고(WBP에 설정된
	// 그대로), 대신 CurrentNodeEffectImage(이펙트 머티리얼)를 현재 위치일 때만 켜서 강조한다.
	// HitTestInvisible이라 NodeButton 클릭에는 영향을 주지 않는다.
	if (CurrentNodeEffectImage)
	{
		CurrentNodeEffectImage->SetVisibility(bIsCurrent ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	// 지금 선택 가능한 노드(다음 행의 연결된 노드)만 이펙트로 강조. 스테이지 클리어 직후
	// 노드 선택을 기다리는 상황(bLocalAwaitingSelection)에서 bSelectable이 true가 되므로,
	// 별도 분기 없이 이 하나의 플래그로 자연스럽게 처리된다.
	if (SelectableNodeEffectImage)
	{
		SelectableNodeEffectImage->SetVisibility(bSelectable ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UCNF_MapNodeButton::HandleClicked()
{
	UCNF_UISFXSubsystem::Play(this, ECNF_UISFXType::MapNodeSelect);
	OnMapNodeClicked.Broadcast(this);
}
