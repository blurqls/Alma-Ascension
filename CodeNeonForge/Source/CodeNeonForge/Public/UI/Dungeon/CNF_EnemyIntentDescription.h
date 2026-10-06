// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UI/CNF_WidgetBase.h"
#include "Data/CNF_MonsterDataRow.h"
#include "CNF_EnemyIntentDescription.generated.h"

class UTextBlock;
class UImage;
class UTexture2D;
class UWidget;
class ACNF_CharacterBase;
class UCNF_EnemyStatusPanel;


UCLASS()
class CODENEONFORGE_API UCNF_EnemyIntentDescription : public UCNF_WidgetBase
{
	GENERATED_BODY()

public:
	/* 적 캐릭터의 AIController에서 현재 의도를 읽어 설명 텍스트를 갱신한다. */
	UFUNCTION(BlueprintCallable, Category = "IntentDescription")
	void UpdateFromEnemy(ACNF_CharacterBase* Enemy);

	/* 같은 패널을 성유물 설명용으로 채운다. 아이콘/이름/설명을 표시하고
	   적 전용 요소(수치, 상태효과 박스)는 숨긴다. 유물 전용 텍스트(RelicNameText/
	   RelicDescText)가 WBP에 있으면 그걸 쓰고, 없으면 적 이름/설명 칸을 재사용한다. */
	UFUNCTION(BlueprintCallable, Category = "IntentDescription")
	void UpdateFromRelic(const FText& RelicName, const FText& RelicDescription, UTexture2D* RelicIcon);

protected:
	virtual void NativePreConstruct() override;

	// 번역 길이가 달라도 배경이 본문 너비에 맞춰 늘어나도록 줄바꿈 폭을 제한한다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|Layout", meta = (ClampMin = "1.0"))
	float TitleWrapWidth = 180.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|Layout", meta = (ClampMin = "1.0"))
	float BodyWrapWidth = 240.0f;

	/* 의도 유형 아이콘 (공격/방어/강화/약화). 슬더스처럼 유형명 옆/위에 배치. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> IntentIcon;

	/* 의도 유형명 (공격/방어/강화/약화) */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IntentNameText;

	/* 의도 수치 (대미지/방어도 등). Buff/Debuff는 숨김 처리. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IntentValueText;

	/* 의도 설명 본문 */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IntentDescriptionText;

	/* 상태효과 박스(배경 Image + 상태 텍스트를 감싼 컨테이너). 활성 효과가 없으면 박스 통째로 숨긴다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StatusBox;

	/* 적이 보유한 상태효과(취약/약화/감전 등) 설명. 활성 효과가 없으면 숨김 처리. 행동 설명 아래에 배치.
	   StatusPanel이 WBP에 배치돼 있으면 이 칸은 쓰이지 않고 StatusPanel이 대신 담당한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> StatusEffectText;

	/* (선택) 상태효과를 별도 위젯으로 분리해 담당하는 패널. WBP에 배치돼 있으면 상태효과 갱신을
	   전부 이 패널에 위임하고, 위의 StatusBox/StatusEffectText(레거시)는 건드리지 않는다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCNF_EnemyStatusPanel> StatusPanel;

	/* (선택) 성유물 전용 이름 텍스트. 없으면 IntentNameText를 재사용한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RelicNameText;

	/* (선택) 성유물 전용 설명 텍스트. 없으면 IntentDescriptionText를 재사용한다. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RelicDescText;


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



	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|Icons")
	TObjectPtr<UTexture2D> AttackIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|Icons")
	TObjectPtr<UTexture2D> DefendIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|Icons")
	TObjectPtr<UTexture2D> BuffIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|Icons")
	TObjectPtr<UTexture2D> DebuffIcon;
	

	/* 행동 유형명(공격/방어 등) 색상. 기본 노란색. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|Color")
	FLinearColor TypeNameColor;

	/* 수치(대미지/방어도) 색상. 기본 빨간색. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "IntentDescription|Color")
	FLinearColor ValueColor;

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
