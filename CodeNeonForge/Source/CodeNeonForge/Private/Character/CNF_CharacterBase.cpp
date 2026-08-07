// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_CharacterBase.h"
#include "CodeNeonForge.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Component/CNF_PotionComponent.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameInstance.h"
#include "Data/CNF_CardDataRow.h"
#include "Kismet/GameplayStatics.h"

ACNF_CharacterBase::ACNF_CharacterBase()
	: TeamID(0)
{
	PrimaryActorTick.bCanEverTick = false;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet    = CreateDefaultSubobject<UCNF_AttributeSet>   (TEXT("AttributeSet"));
	DeckComponent   = CreateDefaultSubobject<UCNF_DeckComponent>  (TEXT("DeckComponent"));
	RelicComponent  = CreateDefaultSubobject<UCNF_RelicComponent> (TEXT("RelicComponent"));
	PotionComponent = CreateDefaultSubobject<UCNF_PotionComponent>(TEXT("PotionComponent"));
}

UAbilitySystemComponent* ACNF_CharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACNF_CharacterBase::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] BeginPlay: %s (TeamID=%d)"), *GetName(), TeamID);

	// 플레이어 캐릭터(TeamID==0)는 GameInstance 의 마스터 덱 카드 ID 리스트를 읽어와 DeckComponent 에 주입
	if (TeamID == 0 && DeckComponent)
	{
		if (const UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
		{
			DeckComponent->MasterDeck = GI->MasterDeckCardIDs;
			UE_LOG(LogCNF, Log, TEXT("[CharacterBase] GameInstance에서 덱 주입: %d장"), GI->MasterDeckCardIDs.Num());
		}
		else
		{
			UE_LOG(LogCNF, Warning, TEXT("[CharacterBase] GameInstance 캐스트 실패 - 덱 주입 불가"));
		}

		DeckComponent->InitDeck();
		UE_LOG(LogCNF, Log, TEXT("[CharacterBase] InitDeck 완료: DrawPile=%d장"), DeckComponent->Deck.Num());
	}

	// 덱 주입 및 셔플이 100% 완반된 안전한 시점에 GAS 어빌리티 일괄 등록
	InitializeAbilities();
}

void ACNF_CharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] PossessedBy: %s → Controller=%s"),
		*GetName(), NewController ? *NewController->GetName() : TEXT("nullptr"));

	if (!AbilitySystemComponent)
	{
		UE_LOG(LogCNF, Error, TEXT("[CharacterBase] PossessedBy: ASC가 null - GAS 초기화 불가"));
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	// 체력 소진 시 HandleDeath 바인딩
	if (AttributeSet)
	{
		AttributeSet->OnOutOfHealth.AddDynamic(this, &ACNF_CharacterBase::HandleDeath);
	}
}

void ACNF_CharacterBase::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
	}
}

void ACNF_CharacterBase::InitializeAbilities()
{
	if (!HasAuthority())
	{
		return;
	}
	if (!AbilitySystemComponent || !DeckComponent || !DeckComponent->CardDataTable)
	{
		UE_LOG(LogCNF, Warning, TEXT("[CharacterBase] InitializeAbilities 스킵 (%s): ASC=%s, Deck=%s, CardDataTable=%s"),
			*GetName(),
			AbilitySystemComponent ? TEXT("OK") : TEXT("null"),
			DeckComponent          ? TEXT("OK") : TEXT("null"),
			(DeckComponent && DeckComponent->CardDataTable) ? TEXT("OK") : TEXT("null (BP에서 설정 필요)"));
		return;
	}

	int32 RegisteredCount = 0;
	for (const FName& CardID : DeckComponent->Deck)
	{
		if (const FCNF_CardDataRow* Row = DeckComponent->CardDataTable->FindRow<FCNF_CardDataRow>(CardID, TEXT("InitializeAbilities")))
		{
			if (Row->AbilityClass)
			{
				FGameplayAbilitySpec AbilitySpec(Row->AbilityClass, 1, -1, this);
				AbilitySystemComponent->GiveAbility(AbilitySpec);
				++RegisteredCount;
			}
		}
	}

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] InitializeAbilities 완료 (%s): %d / %d 어빌리티 등록"),
		*GetName(), RegisteredCount, DeckComponent->Deck.Num());
}

void ACNF_CharacterBase::HandleDeath(AActor* DeadActor)
{
	if (DeadActor != this)
	{
		return;
	}

	UE_LOG(LogCNF, Log, TEXT("[CharacterBase] %s 사망 (TeamID=%d)"), *GetName(), TeamID);

	// 래그돌 피직스 전환
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetSimulatePhysics(true);
		MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	// BattleManager 에서 사망자 제거 및 승패 판정
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(
		UGameplayStatics::GetActorOfClass(World, ACNF_BattleManager::StaticClass())))
	{
		BM->Combatants.Remove(this);
		UE_LOG(LogCNF, Log, TEXT("[CharacterBase] BattleManager에서 제거 후 승패 판정"));
		BM->CheckWinCondition();
	}
}

void ACNF_CharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ACNF_CharacterBase::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}
