// Fill out your copyright notice in the Description page of Project Settings.

#include "Character/CNF_CharacterBase.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/CNF_AttributeSet.h"
#include "AbilitySystem/CNF_Ability_CardBase.h"
#include "Component/CNF_DeckComponent.h"

ACNF_CharacterBase::ACNF_CharacterBase()
{
	PrimaryActorTick.bCanEverTick = true;

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	AttributeSet = CreateDefaultSubobject<UCNF_AttributeSet>(TEXT("AttributeSet"));
	DeckComponent = CreateDefaultSubobject<UCNF_DeckComponent>(TEXT("DeckComponent"));

	TeamID = 0;
}

UAbilitySystemComponent* ACNF_CharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ACNF_CharacterBase::BeginPlay()
{
	Super::BeginPlay();

	if (AttributeSet)
	{
		AttributeSet->OnOutOfHealth.AddDynamic(this, &ACNF_CharacterBase::HandleDeath);
	 }
}

void ACNF_CharacterBase::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
		InitializeAbilities();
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

	for (TSubclassOf<UCNF_Ability_CardBase> CardClass : DeckComponent->Deck)
	{
		if (CardClass)
		{
			FGameplayAbilitySpec AbilitySpec(CardClass, 1, -1, this);
			AbilitySystemComponent->GiveAbility(AbilitySpec);
		}
	}

	DeckComponent->DrawCards(3);
}

void ACNF_CharacterBase::HandleDeath(AActor* DeadActor)
{
	if (DeadActor != this)
	{
		return;
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetSimulatePhysics(true);
		MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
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
