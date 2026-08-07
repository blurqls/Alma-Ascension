// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "Data/CNF_MonsterDataRow.h"
#include "CNF_CharacterBase.generated.h"

class UAbilitySystemComponent;
class UCNF_AttributeSet;
class UCNF_DeckComponent;
class UCNF_Ability_CardBase;
class UDataTable;
class UCNF_RelicComponent;
class UCNF_PotionComponent;

UCLASS()
class CODENEONFORGE_API ACNF_CharacterBase : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	ACNF_CharacterBase();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;

	UFUNCTION(BlueprintPure, Category = "Team")
	int32 GetTeamID() const { return TeamID; }

	/* 몬스터 DataTable 행으로 체력 및 AI Intent 패턴 초기화. */
	UFUNCTION(BlueprintCallable, Category = "Monster")
	void InitializeFromMonsterData(const FCNF_MonsterDataRow& MonsterRow);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_PlayerState() override;

	void InitializeAbilities();

	UFUNCTION()
	void HandleDeath(AActor* DeadActor);

public:
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "GAS", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCNF_AttributeSet> AttributeSet;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Deck", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCNF_DeckComponent> DeckComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Relic", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCNF_RelicComponent> RelicComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Potion", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCNF_PotionComponent> PotionComponent;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Team", meta = (AllowPrivateAccess = "true"))
	int32 TeamID;
};
