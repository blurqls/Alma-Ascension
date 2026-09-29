// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "Data/CNF_RelicDataRow.h"
#include "Subsystem/CNF_LanguageRefreshable.h"
#include "CNF_RelicBarWidget.generated.h"

class UWrapBox;
class UCNF_RelicSlotWidget;
class UCNF_RelicComponent;
class UCNF_EnemyIntentDescription;
class UTexture2D;

/**
 * 보유 성유물을 나열하는 바. 플레이어의 RelicComponent를 읽어
 * 보유 개수만큼 RelicSlotWidget을 동적으로 생성해 채운다.
 * 성유물 획득 델리게이트(OnRelicObtained)에 바인딩해 자동 갱신한다. (개수 고정 없음)
 */
UCLASS()
class CODENEONFORGE_API UCNF_RelicBarWidget : public UCNF_WidgetBase, public ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	//~ 언어 즉시 갱신
	virtual void OnLanguageRefreshed_Implementation() override;

	/* RelicComponent의 현재 보유 목록으로 슬롯을 전부 다시 그린다. */
	UFUNCTION(BlueprintCallable, Category = "Relic")
	void RefreshRelics();

	/* 슬롯 hover 시 호출. 적 의도 설명과 같은 패널을 유물용으로 채워 슬롯 위에 띄운다. */
	void ShowRelicDescription(const FGeometry& AnchorGeometry, const FText& Name, const FText& Description, UTexture2D* Icon);

	/* 슬롯에서 커서가 벗어나면 설명 패널을 숨긴다. */
	void HideRelicDescription();

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/* 슬롯들이 담기는 컨테이너. WBP에서 이 이름으로 WrapBox를 배치한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWrapBox> Box_Relics;

	/* 슬롯 하나를 만들 때 사용할 위젯 클래스(WBP_RelicSlot을 지정). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	TSubclassOf<UCNF_RelicSlotWidget> RelicSlotClass;

	/* 유물 설명 패널로 쓸 위젯 클래스. 적 의도 설명 WBP(WBP_EnemyIntentDescription)나
	   그 복제본을 지정하면 hover 시 같은 스타일 패널이 뜬다. 비어 있으면 설명 패널을 띄우지 않음. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	TSubclassOf<UCNF_EnemyIntentDescription> RelicDescriptionClass;

	/* 지연 생성되는 설명 패널 런타임 인스턴스. */
	UPROPERTY()
	TObjectPtr<UCNF_EnemyIntentDescription> RelicDescription;

	/* 슬롯 하단 왼쪽 기준에서 패널을 미세 조정할 화면(뷰포트) 오프셋. 양수 Y면 아래로. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Relic")
	FVector2D RelicDescScreenOffset = FVector2D(0.0f, 6.0f);

	/* 성유물을 얻으면 컴포넌트가 브로드캐스트 → 바를 자동 갱신. */
	UFUNCTION()
	void HandleRelicObtained(FCNF_RelicItem NewRelic);

	/* 유물 목록이 변경(시작 유물 주입/전투 개시 등)되면 컴포넌트가 브로드캐스트 → 바를 자동 갱신. */
	UFUNCTION()
	void HandleRelicsChanged();

private:
	UCNF_RelicComponent* GetRelicComponent() const;
	void EnsureComponentBound();

	UPROPERTY()
	TWeakObjectPtr<UCNF_RelicComponent> CachedRelicComp;
};
