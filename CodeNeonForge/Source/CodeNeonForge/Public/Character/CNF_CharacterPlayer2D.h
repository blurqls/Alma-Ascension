// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/CNF_CharacterBase.h"
#include "CNF_CharacterPlayer2D.generated.h"

class UPaperFlipbookComponent;
class UPaperZDAnimationComponent;

/* ACNF_CharacterBase의 GAS/전투 로직은 그대로 두고, 3D 스켈레탈 메시 대신
   PaperZD 2D 스프라이트로 렌더링하기 위한 실험용 서브클래스. */
UCLASS()
class CODENEONFORGE_API ACNF_CharacterPlayer2D : public ACNF_CharacterBase
{
	GENERATED_BODY()

public:
	ACNF_CharacterPlayer2D();

protected:
	/* 체력바/상태바 자동 배치 기준을 캡슐 대신 FlipbookComponent 바운드로 재정의한다. */
	virtual float GetAutoWidgetTopOffset() const override;
	virtual float GetAutoWidgetBottomOffset() const override;

	/* 하이라이트(CustomDepth) 대상을 3D 메시(숨겨져 있음) 대신 FlipbookComponent로 재정의한다. */
	virtual UPrimitiveComponent* GetHighlightTargetComponent() const override;

	/* 몬스터/캐릭터 데이터의 IdleFlipbook을 FlipbookComponent에 비동기로 반영한다. */
	virtual void ApplySpriteFlipbook(const TSoftObjectPtr<class UPaperFlipbook>& InIdleFlipbook) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PaperZD", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperFlipbookComponent> FlipbookComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "PaperZD", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UPaperZDAnimationComponent> PaperZDAnimComponent;
};
