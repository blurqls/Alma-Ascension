// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_CharacterBase.h"
#include "CodeNeonForge.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "Character/CNF_AIController.h"
#include "Component/CNF_DeckComponent.h"
#include "Component/CNF_RelicComponent.h"
#include "Component/CNF_PotionComponent.h"
#include "Core/CNF_BattleManager.h"
#include "Core/CNF_GameInstance.h"
#include "Data/CNF_CardDataRow.h"
#include "Kismet/GameplayStatics.h"
#include "Components/WidgetComponent.h"
#include "UI/Battle/CNF_HealthBarWidget.h"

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

	// HealthBarWidgetClass가 지정된 캐릭터(주로 몬스터)에서만 BeginPlay 시 활성화된다.
	HealthBarWidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("HealthBarWidgetComponent"));
	HealthBarWidgetComponent->SetupAttachment(RootComponent);
	HealthBarWidgetComponent->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBarWidgetComponent->SetDrawSize(FVector2D(120.0f, 16.0f));
	HealthBarWidgetComponent->SetVisibility(false);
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

	// HealthBarWidgetClass가 지정된 캐릭터(주로 몬스터)만 헤드 위 체력바를 띄운다.
	// HealthBarHeightOffset은 BP 디폴트값이 적용된 이후인 여기서 반영해야 한다(생성자 시점엔 아직 BP 오버라이드 전).
	if (HealthBarWidgetComponent && HealthBarWidgetClass)
	{
		HealthBarWidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, HealthBarHeightOffset));
		HealthBarWidgetComponent->SetWidgetClass(HealthBarWidgetClass);
		HealthBarWidgetComponent->SetVisibility(true);
		HealthBarWidgetComponent->InitWidget();
		UpdateHealthBarWidget();
	}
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

	// 체력바 위젯이 매 체력 변화에 실시간으로 갱신되도록 바인딩
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetHealthAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleHealthAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(UCNF_AttributeSet::GetMaxHealthAttribute())
		.AddUObject(this, &ACNF_CharacterBase::HandleHealthAttributeChanged);
	UpdateHealthBarWidget();

	// BattleManager에 전투 참여자로 등록
	if (ACNF_BattleManager* BM = Cast<ACNF_BattleManager>(
		UGameplayStatics::GetActorOfClass(GetWorld(), ACNF_BattleManager::StaticClass())))
	{
		BM->RegisterCombatant(this);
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

void ACNF_CharacterBase::HandleHealthAttributeChanged(const FOnAttributeChangeData& Data)
{
	UpdateHealthBarWidget();
}

void ACNF_CharacterBase::UpdateHealthBarWidget()
{
	if (!HealthBarWidgetComponent || !AttributeSet)
	{
		return;
	}

	if (UCNF_HealthBarWidget* HealthBarWidget = Cast<UCNF_HealthBarWidget>(HealthBarWidgetComponent->GetUserWidgetObject()))
	{
		HealthBarWidget->UpdateHealth(AttributeSet->GetHealth(), AttributeSet->GetMaxHealth());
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

void ACNF_CharacterBase::InitializeFromMonsterData(const FCNF_MonsterDataRow& MonsterRow)
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetMaxHealthAttribute(), MonsterRow.MaxHealth);
		AbilitySystemComponent->SetNumericAttributeBase(UCNF_AttributeSet::GetHealthAttribute(), MonsterRow.MaxHealth);
	}

	// TODO:: 비동기 방식으로 변경하기. 현재는 동기 로드(LoadSynchronous)로 임시 처리.
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		if (USkeletalMesh* LoadedMesh = MonsterRow.MonsterMesh.LoadSynchronous())
		{
			MeshComp->SetSkeletalMesh(LoadedMesh);
		}
	}

	if (ACNF_AIController* AIController = Cast<ACNF_AIController>(GetController()))
	{
		AIController->MonsterData = MonsterRow;

		// OnPossess 시점엔 MonsterData가 비어있어 CurrentIntent가 기본값(Attack, Value=0)으로 잡히므로,
		// 데이터가 채워진 지금 다시 선택해서 첫 턴 Intent를 유효한 값으로 갱신.
		AIController->SelectNextIntent();
	}
}
