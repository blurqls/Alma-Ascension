// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/CNF_MonsterDataRow.h"
#include "CNF_EnemyIntentDescription.generated.h"

class UTextBlock;
class ACNF_CharacterBase;

/**
 * 마우스 커서를 적 몸통 위에 올렸을 때 커서 근처에 띄우는 "의도 설명" 위젯.
 * WBP에서 이 클래스를 부모로 지정하고, 아래 이름과 동일한 TextBlock을 배치하면 BindWidget이 연결된다.
 * 각 TextBlock은 모두 옵셔널이므로 필요한 것만 배치해도 된다.
 */
UCLASS()
class CODENEONFORGE_API UCNF_EnemyIntentDescription : public UUserWidget
{
	GENERATED_BODY()

public:
	/* 적 캐릭터의 AIController에서 현재 의도를 읽어 설명 텍스트를 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "IntentDescription")
	void UpdateFromEnemy(ACNF_CharacterBase* Enemy);

protected:
	/* 의도 유형명 (공격/방어/강화/약화) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IntentNameText;

	/* 의도 수치 (대미지/방어도 등). Buff/Debuff는 숨김 처리. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IntentValueText;

	/* 의도 설명 본문 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IntentDescriptionText;

	/* 적이 보유한 상태효과(취약/약화/감전 등) 설명. 활성 효과가 없으면 숨김 처리. 행동 설명 아래에 배치. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusEffectText;

	// ─── 유형별 설명 문구 포맷. {0}에 의도 수치가 채워진다. WBP 디폴트에서 수정 가능. ───
	// 예) "{0}의 피해를 줍니다", "{0}의 방어도를 얻습니다"

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|DescFormat")
	FText AttackDescFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|DescFormat")
	FText DefendDescFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|DescFormat")
	FText BuffDescFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|DescFormat")
	FText DebuffDescFormat;

	// ─── 유형명 라벨 (WBP에서 커스터마이즈 가능). 기본값은 생성자에서 지정. ───

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|TypeName")
	FText AttackTypeName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|TypeName")
	FText DefendTypeName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|TypeName")
	FText BuffTypeName;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|TypeName")
	FText DebuffTypeName;

	// ─── 상태효과 설명 문구. {0}에 남은 턴 수/스택 수가 채워진다. 활성 효과만 행동 설명 아래에 나열. ───
	// WBP 디폴트에서 수정 가능. 문구가 비어 있으면 해당 효과는 표시에서 제외된다.

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|StatusEffect")
	FText VulnerableStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|StatusEffect")
	FText WeakStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|StatusEffect")
	FText ShockStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|StatusEffect")
	FText StunStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|StatusEffect")
	FText StrengthStatusFormat;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|StatusEffect")
	FText DexterityStatusFormat;

	UCNF_EnemyIntentDescription(const FObjectInitializer& ObjectInitializer);
};
