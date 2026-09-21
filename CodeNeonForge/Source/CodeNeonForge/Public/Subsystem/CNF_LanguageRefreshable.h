// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CNF_LanguageRefreshable.generated.h"

UINTERFACE(MinimalAPI, BlueprintType)
class UCNF_LanguageRefreshable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 언어 즉시 갱신 인터페이스.
 *
 * 파라미터가 포함된 동적 텍스트(예: "피해 {dmg}를 준다")나 DataTable/코드 기반으로
 * 이미 SetText 된 텍스트는, 언어가 바뀌어도 소유 위젯이 다시 그리기 전까지 갱신되지 않는다.
 * 이 인터페이스를 구현한 위젯은 언어 전환 시 UCNF_LocSubsystem 이 자동으로 찾아
 * OnLanguageRefreshed() 를 1회 호출한다. 각 화면은 이 메서드에서 기존 populate/refresh
 * 함수를 호출해 스스로를 다시 그리면 된다. (구독/해제 라이프사이클 관리 불필요)
 */
class ICNF_LanguageRefreshable
{
	GENERATED_BODY()

public:
	/* 언어가 바뀐 직후(DataTable 오버레이 적용 후) 1회 호출된다. 기존 갱신 함수를 여기서 호출할 것. */
	UFUNCTION(BlueprintNativeEvent, Category = "Loc")
	void OnLanguageRefreshed();
};
