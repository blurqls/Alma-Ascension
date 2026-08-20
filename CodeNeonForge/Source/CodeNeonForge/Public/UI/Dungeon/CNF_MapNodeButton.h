// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/CNF_NodeTypes.h"
#include "CNF_MapNodeButton.generated.h"

class UButton;
class UImage;
class UTexture2D;
class UCNF_MapNodeButton;

/* 노드 버튼 클릭 시 브로드캐스트. UCNF_NodeSelectUI가 구독해 서버에 선택을 전달한다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMapNodeClicked, UCNF_MapNodeButton*, ClickedNode);

/**
 * 던전 노드맵(WBP_NodeSelectUI)에 표시되는 노드 하나(칸)의 버튼.
 * 노드 타입에 맞는 아이콘을 보여주고, 지금 선택 가능한(현재 위치와 연결된) 노드인지에 따라
 * 활성/잠김 상태와 색조를 다르게 표시한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_MapNodeButton : public UUserWidget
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
	   (bIsCurrent)를 세팅해 버튼의 활성 상태와 색조를 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "Map")
	void SetupNode(int32 InRow, int32 InColumn, ECNF_NodeType InType, UTexture2D* IconTexture, bool bSelectable, bool bIsCurrent);

protected:
	virtual void NativeConstruct() override;

	// 없으면 노드를 클릭할 방법이 없어 지도에서 진행이 완전히 막히므로 필수 바인딩으로 지정.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> NodeButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> NodeIcon;

	// 선택 불가(연결되지 않음/이미 지나간 노드) 상태일 때 곱해질 색조.
	UPROPERTY(EditDefaultsOnly, Category = "Map")
	FLinearColor LockedTint = FLinearColor(0.35f, 0.35f, 0.35f, 1.f);

	// 지금 선택 가능한(현재 위치와 연결된) 노드일 때 곱해질 색조.
	UPROPERTY(EditDefaultsOnly, Category = "Map")
	FLinearColor SelectableTint = FLinearColor::White;

	// 플레이어가 현재 위치한 노드를 강조할 색조.
	UPROPERTY(EditDefaultsOnly, Category = "Map")
	FLinearColor CurrentTint = FLinearColor(0.3f, 0.9f, 1.f, 1.f);

private:
	UFUNCTION()
	void HandleClicked();
};
