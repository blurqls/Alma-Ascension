// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Character.h"
#include "Data/CNF_MonsterDataRow.h"
#include "Data/CNF_CharacterDataRow.h"
#include "Data/CNF_CardDataRow.h"
#include "CNF_CharacterBase.generated.h"

class UAbilitySystemComponent;
class UCNF_AttributeSet;
class UCNF_DeckComponent;
class UCNF_RelicComponent;
class UCNF_PotionComponent;
class UWidgetComponent;
class UCNF_HealthBarWidget;
class UCNF_EnemyTooltipWidget;
class UCNF_EnemyIntentWidget;
class UCNF_StatusEffectWidget;
class UPrimitiveComponent;
struct FOnAttributeChangeData;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnCharacterResurrected, ACNF_CharacterBase*, Character, float, RestoredHealth, FName, SourceID);

/* 공격 모션과 실제 "타격"발생 지점 브로드캐스트된다. */
DECLARE_MULTICAST_DELEGATE(FCNF_OnAttackImpact);

/* FinishDeathVisual()이 실제로 끝났을 때(즉시 또는 지연 후) 브로드캐스트된다. */
DECLARE_MULTICAST_DELEGATE(FCNF_OnDeathVisualFinished);

UCLASS()
class CODENEONFORGE_API ACNF_CharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ACNF_CharacterBase();

	/* 캐릭터 부활 시 방송되는 델리게이트 (UI 연출, 사운드, 비주얼 이펙트 바인딩용) */
	UPROPERTY(BlueprintAssignable, Category = "Combat|Death")
	FOnCharacterResurrected OnCharacterResurrected;

	/* 치명상(체력 0 이하) 도달 시 사망 직전 호출되는 가상 훅.
	 * 서브클래스, 유물 컴포넌트, 포션 컴포넌트 등에서 사망을 무효화하고 체력을 회복시킬 수 있음.
	 * true 반환 시 HandleDeath 진행을 즉시 중단하고 캐릭터를 생존시킴. */
	UFUNCTION(BlueprintCallable, Category = "Combat|Death")
	virtual bool TryInterceptFatalDamage();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category = "Team")
	int32 GetTeamID() const { return TeamID; }

	/* 몬스터 DataTable 행으로 체력 및 AI Intent 패턴 초기화. */
	UFUNCTION(BlueprintCallable, Category = "Monster")
	void InitializeFromMonsterData(const FCNF_MonsterDataRow& MonsterRow);

	/* 선택된 플레이어 캐릭터 DataTable 행으로 스프라이트 등 비주얼 초기화. */
	UFUNCTION(BlueprintCallable, Category = "Character")
	void InitializeFromCharacterData(const FCNF_CharacterDataRow& CharacterRow);

	/* 헤드 위에 띄울 체력바 위젯 클래스. 지정된 캐릭터(주로 몬스터)에만 표시된다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCNF_HealthBarWidget> HealthBarWidgetClass;

	/* 체크 해제 시(기본값) 캡슐 콜리전 높이를 기준으로 위젯 위치를 자동 계산한다.
	   체크하면 아래 HeightOffset 값들을 직접 지정한 값 그대로 사용한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	bool bUseManualWidgetOffsets = false;

	/* [수동 모드 전용] 체력바 위젯을 캐릭터 루트 기준 위로 띄울 높이. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI", meta = (EditCondition = "bUseManualWidgetOffsets"))
	float HealthBarHeightOffset = 100.0f;

	/* 체력바 위젯의 화면 픽셀 크기. 수치 텍스트가 바 밖으로 튀어나오면 Y(높이)를 늘린다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	FVector2D HealthBarDrawSize = FVector2D(120.0f, 34.0f);

	/* 머리 위에 항상 표시할 이름 레이블 위젯 클래스 (EnemyTooltipWidget 사용). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCNF_EnemyTooltipWidget> EnemyNameWidgetClass;
	
	/* [폴백 전용] 이름 레이블 월드 Z 오프셋. 아래 EnemyNameScreenOffset(화면 픽셀) 방식이 기본이며,
	   투영이 실패하는 극히 드문 경우에만 이 월드 오프셋으로 폴백한다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	float EnemyNameHeightOffset = 240.0f;

	/* 이름 레이블을 "체력바 화면 위치 기준으로" 정확히 이 픽셀만큼 위에 고정 배치한다.
	   매 프레임 체력바의 실제 화면 좌표를 투영해 재계산하므로 카메라 거리/줌과 무관하게 항상 일정하다.
	   (월드 오프셋 튜닝이 안 먹던 문제의 근본 해결) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0", ClampMax = "300.0"))
	float EnemyNameScreenOffset = 15.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	FVector2D EnemyNameWidgetDrawSize = FVector2D(400.0f, 80.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCNF_EnemyIntentWidget> IntentWidgetClass;

	/* [폴백 전용] 의도 아이콘 월드 Z 오프셋. 아래 IntentScreenOffset(화면 픽셀) 방식이 기본. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	float IntentWidgetHeightOffset = 440.0f;

	/* 의도 아이콘을 "체력바 화면 위치 기준으로" 정확히 이 픽셀만큼 위에 고정 배치한다.
	   이름보다 위에 오도록 EnemyNameScreenOffset 보다 큰 값을 쓴다. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI", meta = (ClampMin = "0.0", ClampMax = "400.0"))
	float IntentScreenOffset = 30.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	FVector2D IntentWidgetDrawSize = FVector2D(256.0f, 256.0f);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void UpdateIntentWidget(ECNF_EnemyIntentType IntentType, float Value);

	/* 캐릭터 발밑에 띄울 상태이상(취약/약화/감전/스턴) 표시바 위젯 클래스. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UCNF_StatusEffectWidget> StatusEffectWidgetClass;

	/* [수동 모드 전용] 상태이상바를 캐릭터 루트 기준 위로 띄울 높이(발밑 배치이므로 보통 음수). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI", meta = (EditCondition = "bUseManualWidgetOffsets"))
	float StatusEffectWidgetHeightOffset = -20.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	FVector2D StatusEffectWidgetDrawSize = FVector2D(140.0f, 32.0f);

	UFUNCTION(BlueprintCallable, Category = "UI")
	void UpdateStatusEffectWidget();

	/* 카드 드래그 중 타겟으로 선택됐을 때 CustomDepth에 씌우는 스텐실 값. 포스트프로세스
	   아웃라인 머티리얼에서 이 값을 기준으로 윤곽선을 그린다 (0은 "하이라이트 없음"으로 예약). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	int32 HighlightStencilValue = 2;

	/* CustomDepth/Stencil로 하이라이트를 켜거나 끈다 (포스트프로세스 아웃라인 머티리얼과 연동).
	   대상 컴포넌트는 GetHighlightTargetComponent()가 결정한다. 반투명/마스크드 머티리얼을 쓰는
	   렌더링 방식(2D 스프라이트 등)은 아웃라인이 제대로 안 그려질 수 있어 서브클래스에서
	   다른 방식(예: 스프라이트 색상 틴트)으로 오버라이드할 수 있다. */
	UFUNCTION(BlueprintCallable, Category = "UI")
	virtual void SetEnemyHighlight(bool bHighlight);

	/* 체력이 0 초과면 true. */
	UFUNCTION(BlueprintPure, Category = "Character")
	bool IsAlive() const;

	/* 이미 사망 처리가 진행되었는지 여부 (중복 사망 호출 방어) */
	UPROPERTY(BlueprintReadOnly, Category = "Character")
	bool bDeathHandled = false;

	/* 공격 애니메이션 몽타주 재생 (몽타주가 없으면 기본 0.6초 딜레이 반환) */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	virtual float PlayAttackAnimation(const TSoftObjectPtr<class UAnimMontage>& OverrideMontage = nullptr);

	/* 공격을 받는 시점(방어도로 완전히 막혔어도)에 호출한다. 피격 모션 재생과 체력바 갱신을 담당한다. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void NotifyHitReceived();

	/* 피격 모션/체력바 갱신을 타격 Notify 시점까지 미룬다. 예약 중엔 속성 변경 즉시 갱신을 건너뛴다. */
	UFUNCTION(BlueprintCallable, Category = "Battle")
	void ReserveDeferredHitVisual();

	/* 이 캐릭터의 공격 모션에 실제로 AttackSequence + Notify가 걸려있어서, 공격 이펙트/피격 반영을
	   타격 시점까지 지연시켜도 안전한지 여부. false면 Notify가 영영 안 오므로 즉시 반영해야 한다.
	   기본은 false(폴백 없음), 렌더링 방식이 다른 서브클래스만 오버라이드한다. */
	UFUNCTION(BlueprintPure, Category = "Battle")
	virtual bool CanDeferAttackImpactToNotify() const;

	/* 공격 모션의 실제 타격 시점에 호출된다 (PaperZD AnimNotify 또는 폴백 경로). OnAttackImpact를 브로드캐스트한다. */
	FCNF_OnAttackImpact OnAttackImpact;
	void NotifyAttackImpact();

	/* FinishDeathVisual() 완료 시점에 브로드캐스트된다. BattleManager가 결과 발표 타이밍을 맞추는 데 사용한다. */
	FCNF_OnDeathVisualFinished OnDeathVisualFinished;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Animation")
	TObjectPtr<class UAnimMontage> DefaultAttackMontage;

	// ─── 턴 지속형 파워 버프 시스템 (악마화, 금속화, 기계학습 등) ──────────────

	/* 턴마다 지속적으로 발동할 활성 파워 버프 목록 */
	UPROPERTY(BlueprintReadOnly, Category = "Combat|Buffs")
	TArray<FCNF_TurnTriggerBuff> ActiveTurnBuffs;

	/* 턴 지속형 파워 버프 등록 (동일 버프 중첩 시 수치 합산) */
	UFUNCTION(BlueprintCallable, Category = "Combat|Buffs")
	void AddTurnBuff(ECNF_TurnBuffEffect EffectType, float Value, FName SourceCardID);

	/* 모든 활성 턴 파워 버프 및 전투 카운터 초기화 (전투 종료/시작 시) */
	UFUNCTION(BlueprintCallable, Category = "Combat|Buffs")
	void ClearTurnBuffs();

	/* 이번 전투에서 체력(HP) 피해를 입은 횟수 (피에는 피 등 코스트 할인 카운터) */
	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	int32 TimesDamagedThisCombat = 0;

	UFUNCTION(BlueprintPure, Category = "Combat")
	int32 GetTimesDamagedThisCombat() const { return TimesDamagedThisCombat; }

	/* 캐릭터 사망 처리. 체력 소진 시 또는 외부 매니저에 의해 호출된다. */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void HandleDeath(AActor* DeadActor);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/* 체력바의 실제 화면 좌표를 투영해, 이름/의도 위젯을 체력바보다 EnemyNameScreenOffset/
	   IntentScreenOffset 픽셀만큼 위에 정확히 고정한다. 카메라 거리와 무관하게 매 프레임 재계산. */
	void UpdateHeadWidgetScreenOffsets();
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;
	virtual void OnRep_PlayerState() override;

	void InitializeAbilities();

	UFUNCTION()
	void HandleRelicBattleStartBonus(FCNF_RelicBattleBonus TotalBonus);

	UFUNCTION()
	void HandleRelicBattleEndHeal(float TotalHeal);

	void HandleHealthAttributeChanged(const FOnAttributeChangeData& Data);
	void HandleBlockAttributeChanged(const FOnAttributeChangeData& Data);
	void HandleStatusEffectAttributeChanged(const FOnAttributeChangeData& Data);
	void HandleMarkTagChanged(const FGameplayTag Tag, int32 NewCount);
	void UnbindASCDelegates();
	void UpdateHealthBarWidget();

	/* 자동 모드에서 머리 위/발밑 위젯 앵커(액터 원점 기준 로컬 Z)를 계산한다. 기본은 캡슐 콜리전 높이
	   기준이며, 렌더링 방식이 다른 서브클래스(예: 2D 스프라이트)는 오버라이드해서 자체 기준을 쓸 수 있다. */
	virtual float GetAutoWidgetTopOffset() const;
	virtual float GetAutoWidgetBottomOffset() const;

	/* SetEnemyHighlight가 CustomDepth/Stencil을 적용할 대상 컴포넌트. 기본은 GetMesh()이며,
	   렌더링 방식이 다른 서브클래스(예: 2D 스프라이트)는 오버라이드해서 실제 보이는 컴포넌트를
	   반환하면 된다. */
	virtual UPrimitiveComponent* GetHighlightTargetComponent() const;

	virtual void ApplySpriteFlipbook(const struct FCNF_SpriteFlipbookSet& InSprites);

	/* 피격 시 스프라이트 전환 훅. 렌더링 방식이 다른 서브클래스만 오버라이드한다. */
	virtual void PlayHitVisual();

	/* 사망 시 스프라이트 전환 훅. 실제로 재생한 길이(초)를 반환해 사망 처리 지연 시간에 반영한다. */
	virtual float ApplyDeathVisual();

	/* 위젯 숨김 + ApplyDeathVisual() + 몬스터 소멸/플레이어 래그돌 처리. HandleDeath()가 즉시 또는 NotifyHitReceived() 시점에 호출한다. */
	void FinishDeathVisual();

private:
	/* 아직 타격 Notify를 못 받은 피격이 있어서 사망 비주얼을 미뤘을 때, 그 Notify가 끝내 안 올 경우의
	   안전장치 대기시간(초). 이 시간이 지나면 강제로 FinishDeathVisual()을 실행한다. */
	static constexpr float DeathVisualNotifyTimeout = 3.0f;

	/* 사망 판정은 났지만 진행 중인 피격 Notify를 기다리느라 FinishDeathVisual()을 아직 안 부른 상태. */
	bool bWaitingToFinishDeathVisual = false;

	/* bWaitingToFinishDeathVisual 대기/타임아웃용 타이머. */
	FTimerHandle DeathVisualTimerHandle;

	/* ReserveDeferredHitVisual()로 예약된, 아직 소비되지 않은 지연 피격 모션 개수 */
	int32 PendingDeferredHitVisualCount = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCNF_AttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Deck", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCNF_DeckComponent> DeckComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Relic", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCNF_RelicComponent> RelicComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Potion", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCNF_PotionComponent> PotionComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Team", meta = (AllowPrivateAccess = "true"))
	int32 TeamID;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> HealthBarWidgetComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> EnemyNameWidgetComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> IntentWidgetComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "UI", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UWidgetComponent> StatusEffectWidgetComponent;
};
