// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "Core/CNF_NodeTypes.h"
#include "CNF_MapNodeButton.generated.h"

class UButton;
class UImage;
class UTexture2D;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UCNF_MapNodeButton;

/* 노드 버튼 클릭 시 브로드캐스트. UCNF_NodeSelectUI가 구독해 서버에 선택을 전달한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMapNodeClicked, UCNF_MapNodeButton*, ClickedNode);

/**
 * 던전 노드맵(WBP_NodeSelectUI)에 표시되는 노드 하나(칸)의 버튼.
 * 노드 타입에 맞는 아이콘을 보여주고, 지금 선택 가능한(현재 위치와 연결된) 노드인지에 따라
 * 활성 상태가 갱신된다. 플레이어가 현재 머무르는 노드는 색조 대신 별도의 이펙트 머티리얼
 * 이미지(CurrentNodeEffectImage)를 켜서 강조하고, 지금 선택 가능한 노드들(스테이지 클리어
 * 직후 등 노드 선택을 기다리는 상황)은 별도의 이펙트 머티리얼 이미지(SelectableNodeEffectImage)
 * 로 강조한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_MapNodeButton : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "Map")
	FOnMapNodeClicked OnMapNodeClicked;

	// 이 노드의 지도 데이터상 위치 (NodeSelectUI가 생성 직후 SetupNode로 세팅).
	UPROPERTY(BlueprintReadOnly, Category = "Map")
	int32 RowIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Map")
	int32 ColumnIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Map")
	ECNF_NodeType NodeType = ECNF_NodeType::None;

	/* 노드 타입 아이콘/위치 정보와 현재 선택 가능 여부(bSelectable), 플레이어의 현재 위치인지
	   (bIsCurrent)를 세팅해 버튼의 활성 상태와 현재 위치 이펙트 표시 여부를 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "Map")
	void SetupNode(int32 InRow, int32 InColumn, ECNF_NodeType InType, UTexture2D* IconTexture, bool bSelectable, bool bIsCurrent);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	// 없으면 노드를 클릭할 방법이 없어 지도에서 진행이 완전히 막히므로 필수 바인딩으로 지정.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> NodeButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NodeIcon;

	// 플레이어가 현재 머무르는 노드일 때만 보여줄 이펙트 이미지. CurrentNodeEffectMaterial로
	// 만든 동적 머티리얼 인스턴스를 입혀서 사용(글로우/펄스 등 애니메이션 연출용) - 그 외에는
	// Collapsed로 숨긴다. 없어도(구버전 레이아웃) 동작에는 지장 없음. 버튼 클릭을 가리지 않도록
	// HitTestInvisible로 켜지므로, NodeButton 위/아래 어디에 겹쳐 놓아도 클릭에 영향 없다.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> CurrentNodeEffectImage;

	// CurrentNodeEffectImage에 입힐 이펙트 머티리얼. NativeConstruct에서 동적 인스턴스로 만들어
	// 한 번만 입혀두고, 이후에는 SetupNode에서 Visibility만 토글한다.
	UPROPERTY(EditDefaultsOnly, Category = "Map")
	TObjectPtr<UMaterialInterface> CurrentNodeEffectMaterial;

	// 지금 선택 가능한(현재 위치와 연결된) 노드일 때만 보여줄 이펙트 이미지. 스테이지 클리어
	// 직후처럼 노드 선택을 기다리는 상황에서, 실제로 고를 수 있는 노드가 어디인지 강조한다.
	// SelectableNodeEffectMaterial로 만든 동적 머티리얼 인스턴스를 입혀서 사용하고, 선택 불가능한
	// 노드에서는 Collapsed로 숨긴다. HitTestInvisible로 켜지므로 NodeButton 클릭에 영향 없다.
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> SelectableNodeEffectImage;

	// SelectableNodeEffectImage에 입힐 이펙트 머티리얼. NativeConstruct에서 동적 인스턴스로 만들어
	// 한 번만 입혀두고, 이후에는 SetupNode에서 Visibility만 토글한다.
	UPROPERTY(EditDefaultsOnly, Category = "Map")
	TObjectPtr<UMaterialInterface> SelectableNodeEffectMaterial;

private:
	// CurrentNodeEffectMaterial로부터 만든 동적 인스턴스. 머티리얼 파라미터를 런타임에 바꿀 일이
	// 생기면 이걸 통해 접근.
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> CurrentNodeEffectMID;

	// SelectableNodeEffectMaterial로부터 만든 동적 인스턴스.
	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> SelectableNodeEffectMID;

	UFUNCTION()
	void HandleClicked();
};
