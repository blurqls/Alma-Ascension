// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "TimerManager.h"
#include "CNF_HealthBarWidget.generated.h"

class UProgressBar;
class UTextBlock;
class UMaterialInterface;

/**
 * 캐릭터 헤드 위에 WidgetComponent로 띄우는 체력바. WBP_HealthBar에서 이 클래스를 부모로
 * 지정하고, ProgressBar를 "HealthBar" 이름으로 배치해야 BindWidget이 연결된다.
 * 수치 표시가 필요하면 TextBlock을 "HealthText" 이름으로 추가 배치한다(선택 사항).
 * Fill/Background 색상·머티리얼은 WBP 디폴트값(클래스 디폴트) 또는 개별 인스턴스에서 지정 가능하다.
 *
 * 피격 시 "깎이는 부분만 잠깐 빨갛게 보이다 사라지는" 연출을 넣으려면 ProgressBar를 하나 더
 * "DamageBar" 이름으로 HealthBar 바로 뒤(아래)에 겹쳐 배치한다(선택 사항, Overlay 패널 권장).
 * HealthBar는 항상 실제 체력을 즉시 반영하고 배경이 투명해지며, DamageBar는 피격 직전 값에
 * 머물러 있다가 지연 후 새 값까지 줄어들어 그 차이만큼만 빨간 잔상이 보이다 사라진다.
 *
 * 방어도(Shield)를 표시하려면 ProgressBar를 "ShieldBar" 이름으로 HealthBar/DamageBar보다
 * 위(Overlay 자식 순서상 마지막)에 겹쳐 배치한다(선택 사항). 방어도는 최대치 개념이 없어
 * 비율 표시가 불가능하므로, 1 이상이면 항상 가득 찬 상태(Percent=1)로 HP를 덮어 보여주고
 * 0이면 완전히 숨긴다. 보간 연출 없이 즉시 반영된다. 텍스트도 방어도가 있으면 HealthText에
 * HP 수치 대신 방어도 수치만 표시한다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_HealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/* 현재/최대 체력 및 방어도로 게이지 비율과 수치 텍스트를 갱신한다.
	   Shield가 0보다 크면 ShieldBar가 HP를 덮고 텍스트도 방어도 수치만 표시한다. */
	UFUNCTION(BlueprintCallable, Category = "HealthBar")
	void UpdateHealth(float CurrentHealth, float MaxHealth, float Shield = 0.0f);

	/* 체력이 남아있는 부분(Fill) 색상. FillMaterial이 지정되면 색상은 해당 머티리얼의 틴트로만 쓰인다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HealthBar|Style")
	FLinearColor FillColor = FLinearColor(0.0f, 1.0f, 0.0f, 1.0f);

	/* 체력이 빠진 부분(Background/Empty) 색상. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HealthBar|Style")
	FLinearColor BackgroundColor = FLinearColor(0.05f, 0.05f, 0.05f, 1.0f);

	/* Fill 이미지에 사용할 머티리얼(선택). 지정 시 단색 대신 이 머티리얼로 렌더링된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HealthBar|Style")
	TObjectPtr<UMaterialInterface> FillMaterial;

	/* Background 이미지에 사용할 머티리얼(선택). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HealthBar|Style")
	TObjectPtr<UMaterialInterface> BackgroundMaterial;

	/* DamageBar가 새 목표치까지 줄어드는 속도(초당). 값이 클수록 빨리 사라진다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HealthBar|Style")
	float DamageBarInterpSpeed = 4.0f;

	/* DamageBar(피격 잔상) 색. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HealthBar|Style")
	FLinearColor HitFlashColor = FLinearColor(1.0f, 0.0f, 0.0f, 1.0f);

	/* 피격 직후 DamageBar가 이전 값에 그대로 머무는 시간(초). 이 시간이 지나야 줄어들기 시작한다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HealthBar|Style")
	float HitFlashDelay = 0.15f;

	/* 방어도(ShieldBar) 색. ShieldMaterial이 지정되면 색상은 해당 머티리얼의 틴트로만 쓰인다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HealthBar|Style")
	FLinearColor ShieldColor = FLinearColor(0.0f, 0.4f, 1.0f, 1.0f);

	/* ShieldBar Fill 이미지에 사용할 머티리얼(선택). 지정 시 단색 대신 이 머티리얼로 렌더링된다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "HealthBar|Style")
	TObjectPtr<UMaterialInterface> ShieldMaterial;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/* FillColor/BackgroundColor/FillMaterial/BackgroundMaterial/HitFlashColor 현재 값을 HealthBar·DamageBar에 적용한다. */
	UFUNCTION(BlueprintCallable, Category = "HealthBar|Style")
	void ApplyBarStyle();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	/* 피격 시 깎이는 구간만 잠깐 빨갛게 보여주는 뒷배경 바. WBP에 미배치 시 잔상 연출 없이 동작한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> DamageBar;

	/* "45 / 80" 형식으로 체력 수치를 표시(방어도가 있으면 방어도 수치만 표시). WBP에 미배치 시 무시된다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HealthText;

	/* 방어도가 있을 때 HealthBar/DamageBar를 덮는 진행바. WBP에 미배치 시 방어도 표시 없이 동작한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ShieldBar;

private:
	/* DamageBar가 실제로 보간해서 향하는 목표 비율(=HealthBar의 새 값). UpdateHealth()가 갱신한다. */
	float TargetPercent = 1.0f;

	/* 현재 DamageBar에 표시 중인(보간 중인) 비율. NativeTick이 매 프레임 갱신한다. */
	float DisplayedPercent = 1.0f;

	/* 최초 1회 호출 여부. 스폰 직후 DamageBar가 100%→실제 HP로 애니메이션 재생되는 걸 막기 위한 스냅 처리용. */
	bool bDisplayedPercentInitialized = false;

	/* 피격 지연 중 대기 중인 목표 비율. 딜레이가 끝나면 TargetPercent로 옮겨진다. */
	float PendingTargetPercent = 1.0f;

	FTimerHandle HitFlashTimerHandle;

	void OnHitFlashElapsed();
};
