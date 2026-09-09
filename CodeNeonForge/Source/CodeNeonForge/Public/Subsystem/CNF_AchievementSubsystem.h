// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/CNF_AchievementDataRow.h"
#include "CNF_AchievementSubsystem.generated.h"

class UDataTable;
class UCNF_SaveGameSubsystem;
class FUniqueNetId;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FCNF_OnAchievementUnlocked, FName, AchievementRowName, const FString&, SteamApiName);

UCLASS()
class CODENEONFORGE_API UCNF_AchievementSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UPROPERTY(BlueprintAssignable, Category = "Achievement")
	FCNF_OnAchievementUnlocked OnAchievementUnlocked;

	UFUNCTION(BlueprintCallable, Category = "Achievement")
	void UnlockAchievement(FName AchievementRowName);

	UFUNCTION(BlueprintCallable, Category = "Achievement")
	void ReportStat(FName StatId, int32 Value);

	UFUNCTION(BlueprintCallable, Category = "Achievement")
	void AddStat(FName StatId, int32 Delta = 1);

	UFUNCTION(BlueprintPure, Category = "Achievement")
	bool IsUnlocked(FName AchievementRowName) const;

	UFUNCTION(BlueprintPure, Category = "Achievement")
	int32 GetStat(FName StatId) const;

private:
	UDataTable* GetAchievementTable() const;
	UCNF_SaveGameSubsystem* GetSaveSubsystem() const;
	const FCNF_AchievementDataRow* FindRow(FName RowName) const;
	void EvaluateStatAchievements(FName StatId);
	void GrantSteamAchievement(const FString& SteamApiName);
	void QueryThenWrite(const FString& SteamApiName, int32 Attempt);

	void HandleQueryAchievementsForGrant(const FUniqueNetId& PlayerId, const bool bWasSuccessful, FString SteamApiName, int32 Attempt);
	void HandleAchievementWritten(const FUniqueNetId& PlayerId, const bool bWasSuccessful);
};
