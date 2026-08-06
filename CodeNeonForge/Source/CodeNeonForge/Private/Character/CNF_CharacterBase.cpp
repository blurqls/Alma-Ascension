// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "Component/CNF_DeckComponent.h"
// #include "Component/CNF_RelicComponent.h"
// #include "Component/CNF_PotionComponent.h"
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
	// RelicComponent  = CreateDefaultSubobject<UCNF_RelicComponent> (TEXT("RelicComponent"));
	// PotionComponent = CreateDefaultSubobject<UCNF_PotionComponent>(TEXT("PotionComponent"));
}

UAbilitySystemComponent* ACNF_CharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACNF_CharacterBase::BeginPlay()
{
	// 플레이어 캐릭터(TeamID==0)는 GameInstance 의 마스터 덱 카드 ID 리스트를 읽어와 DeckComponent 에 주입
	if (TeamID == 0 && DeckComponent && CardDataTable)
	{
		DeckComponent->MasterDeck.Empty();

		if (const UCNF_GameInstance* GI = Cast<UCNF_GameInstance>(GetGameInstance()))
		{
			for (const FName& CardID : GI->MasterDeckCardIDs)
			{
				const FCNF_CardDataRow* Row = CardDataTable->FindRow<FCNF_CardDataRow>(
					CardID, TEXT("CNF_CharacterBase::BeginPlay"));

				if (Row && Row->AbilityClass)
				{
					DeckComponent->MasterDeck.Add(Row->AbilityClass);
				}
			}
		}
	}

	Super::BeginPlay();

	// 덱 주입 및 셔플이 100% 완반된 안전한 시점에 GAS 어빌리티 일괄 등록
	InitializeAbilities();
}

void ACNF_CharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (!AbilitySystemComponent)
	{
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
	if (!HasAuthority() || !AbilitySystemComponent || !DeckComponent)
	{
		return;
	}

	// 덱에 등록된 카드 어빌리티를 GAS 에 일괄 등록
	for (TSubclassOf<UCNF_Ability_CardBase> CardClass : DeckComponent->Deck)
	{
		if (CardClass)
		{
			FGameplayAbilitySpec AbilitySpec(CardClass, 1, -1, this);
			AbilitySystemComponent->GiveAbility(AbilitySpec);
		}
	}
}

void ACNF_CharacterBase::HandleDeath(AActor* DeadActor)
{
	if (DeadActor != this)
	{
		return;
	}

	// 래그돌 피직스 전환
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetSimulatePhysics(true);
		MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	// 승패 판정은 CheckWinCondition에 위임 — 직접 Broadcast 시 이중 호출 발생
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	if (ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(
		UGameplayStatics::GetActorOfClass(World, ACNF_BattleManager::StaticClass())))
	{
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
