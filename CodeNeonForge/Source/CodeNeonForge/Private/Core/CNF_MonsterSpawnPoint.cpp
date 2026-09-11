// Fill out your copyright notice in the Description page of Project Settings.

#include "Core/CNF_MonsterSpawnPoint.h"
#include "Components/SceneComponent.h"

#if WITH_EDITORONLY_DATA
#include "Components/ArrowComponent.h"
#endif

ACNF_MonsterSpawnPoint::ACNF_MonsterSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

#if WITH_EDITORONLY_DATA
	EditorArrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("EditorArrow"));
	if (EditorArrow)
	{
		EditorArrow->SetupAttachment(Root);
		EditorArrow->ArrowSize = 1.5f;
		EditorArrow->SetHiddenInGame(true);
	}
#endif
}
