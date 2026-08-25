// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CNF_TowerThemeData.generated.h"

/**
 * [오르마(Orma) 탑] 층별 11개 테마 구획 Enum
 */
UENUM(BlueprintType)
enum class ECNF_TowerTheme : uint8
{
	Library     UMETA(DisplayName = "1~10층: 도서관 (Library)"),
	Ocean       UMETA(DisplayName = "11~20층: 바다 (Ocean)"),
	Forest      UMETA(DisplayName = "21~30층: 숲 (Forest)"),
	MachineCity UMETA(DisplayName = "31~40층: 기계도시 (Machine City)"),
	Cave        UMETA(DisplayName = "41~50층: 바위터널 (Cave)"),
	Lava        UMETA(DisplayName = "51~60층: 용암지대 (Lava Zone)"),
	Ice         UMETA(DisplayName = "61~70층: 설원지대 (Ice Field Zone)"),
	Fog         UMETA(DisplayName = "71~80층: 안개지대 (Fog Zone)"),
	Sky         UMETA(DisplayName = "81~90층: 천공 (Sky)"),
	Space       UMETA(DisplayName = "91~100층: 우주 (Space)"),
	HolyAltar   UMETA(DisplayName = "101층: 신성한 제단 (Holy Altar)")
};

/**
 * 층별 테마 정보 구조체
 */
USTRUCT(BlueprintType)
struct FCNF_TowerThemeInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower")
	ECNF_TowerTheme Theme = ECNF_TowerTheme::Library;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower")
	FString ThemeName = TEXT("도서관");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower")
	FString Description = TEXT("모든 것이 기록된 공간");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower")
	FString GimmickDescription = TEXT("특수 기믹 없음");

	/* 5턴 이상 지속 시 발동하는 환경 기믹 (예: 용암=화상, 설원=동상, 안개=10% 빗나감) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tower")
	FName EnvironmentalGimmickTag = NAME_None;
};

/**
 * [오르마 탑] 층별 테마 연산 및 블루프린트 노드 제공 유틸리티 라이브러리
 */
UCLASS()
class CODENEONFORGE_API UCNF_TowerThemeLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/* 층수(1~101)를 기반으로 해당 층의 테마를 반환 */
	UFUNCTION(BlueprintPure, Category = "Tower|Theme")
	static ECNF_TowerTheme GetThemeForFloor(int32 BabelFloor);

	/* 스테이지 인덱스(1~11)로 테마 반환 */
	UFUNCTION(BlueprintPure, Category = "Tower|Theme")
	static ECNF_TowerTheme GetThemeForStage(int32 StageIndex);

	/* 테마 한글 이름 반환 (상단 던전 상태 바 표출용) */
	UFUNCTION(BlueprintPure, Category = "Tower|Theme")
	static FString GetThemeNameKR(ECNF_TowerTheme Theme);

	/* 데이터테이블 행 조회를 위한 테마 식별 접두사 (예: "Library_", "Ocean_") */
	UFUNCTION(BlueprintPure, Category = "Tower|Theme")
	static FString GetThemePrefix(ECNF_TowerTheme Theme);
};

// 기존 C++ 호환용 헬퍼 타입 별칭
using FCNF_TowerThemeHelper = UCNF_TowerThemeLibrary;
