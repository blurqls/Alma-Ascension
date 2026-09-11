// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CNF_MonsterSpawnPoint.generated.h"

class USceneComponent;
class UArrowComponent;

/**
 * 레벨에 "딱 하나만" 배치해 몬스터 무리가 스폰될 기준 위치/방향을 지정하는 마커 액터.
 * ACNF_GameMode::GetMonsterSpawnTransform()이 이 액터를 태그(MonsterSpawnPointTag)로 찾아
 * 이 액터의 위치를 원점, 정면(Forward) 방향을 기준 축으로 삼는다. 몹이 여러 마리일 때는
 * 기존과 동일하게 이 축을 따라 MonsterSpawnDistance/MonsterSpawnSpacing만큼 한 줄로 늘어서고,
 * 회전은 이 축의 반대 방향(액터를 향한 쪽)을 보도록 자동 계산된다 - 이전에 "플레이어 위치"가
 * 하던 역할을 그대로 이 액터가 대신할 뿐이라, 몹 마릿수와 무관하게 액터 1개만 놓으면 된다.
 * 화살표(Arrow) 컴포넌트로 에디터 뷰포트에서 위치와 기준 축 방향을 눈으로 확인할 수 있다.
 */
UCLASS()
class CODENEONFORGE_API ACNF_MonsterSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	ACNF_MonsterSpawnPoint();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Spawn")
	TObjectPtr<USceneComponent> Root;

#if WITH_EDITORONLY_DATA
	// 에디터에서만 보이는 방향 표시용 화살표. 게임에는 아무 영향 없음.
	UPROPERTY(VisibleAnywhere, Category = "Spawn")
	TObjectPtr<UArrowComponent> EditorArrow;
#endif
};
