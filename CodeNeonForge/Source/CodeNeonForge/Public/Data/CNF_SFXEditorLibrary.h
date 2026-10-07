// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CNF_SFXEditorLibrary.generated.h"

class UPaperZDAnimSequence;
class USoundBase;
class UDataTable;

/* 에디터 Python에서 SFX를 일괄 연결하기 위한 헬퍼 (PaperZD 노티파이 배열은 Python에 노출되지 않음). */
UCLASS()
class CODENEONFORGE_API UCNF_SFXEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/* 시퀀스의 기존 CNF Play SFX 노티파이를 지우고 Time 위치에 새로 추가한다. */
	UFUNCTION(BlueprintCallable, Category = "CNF|Editor", meta = (DevelopmentOnly))
	static bool SetSequenceSFX(UPaperZDAnimSequence* Sequence, USoundBase* Sound, float Time = 0.0f);

	UFUNCTION(BlueprintCallable, Category = "CNF|Editor", meta = (DevelopmentOnly))
	static bool SetMonsterDeathSFX(UDataTable* MonsterTable, FName RowName, USoundBase* Sound);
};
