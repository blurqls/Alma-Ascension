// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Interfaces/OnlineIdentityInterface.h"
#include "CNF_SteamAuthSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FCNF_OnSteamLoginComplete, bool, bSuccess, const FString&, DisplayName, const FString&, ErrorMessage);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FCNF_OnSteamLogoutComplete, bool, bSuccess);

UCLASS()
class CODENEONFORGE_API UCNF_SteamAuthSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UPROPERTY(BlueprintAssignable, Category = "Steam|Auth")
	FCNF_OnSteamLoginComplete OnLoginComplete;

	UPROPERTY(BlueprintAssignable, Category = "Steam|Auth")
	FCNF_OnSteamLogoutComplete OnLogoutComplete;

	UFUNCTION(BlueprintCallable, Category = "Steam|Auth")
	void Login();

	UFUNCTION(BlueprintCallable, Category = "Steam|Auth")
	void Logout();

	UFUNCTION(BlueprintPure, Category = "Steam|Auth")
	bool IsLoggedIn() const;

	UFUNCTION(BlueprintPure, Category = "Steam|Auth")
	bool IsSteamAvailable() const;

	UFUNCTION(BlueprintPure, Category = "Steam|Auth")
	FString GetPlayerDisplayName() const { return CachedDisplayName; }

	UFUNCTION(BlueprintPure, Category = "Steam|Auth")
	FString GetSteamIdString() const { return CachedSteamId; }

private:
	static constexpr int32 LocalUserNum = 0;

	void HandleLoginComplete(int32 InLocalUserNum, bool bWasSuccessful, const FUniqueNetId& UserId, const FString& Error);

	void HandleLogoutComplete(int32 InLocalUserNum, bool bWasSuccessful);

	IOnlineIdentityPtr GetIdentityInterface() const;

	void CacheLoginInfo();

	FDelegateHandle LoginCompleteHandle;
	FDelegateHandle LogoutCompleteHandle;

	UPROPERTY()
	FString CachedDisplayName;

	UPROPERTY()
	FString CachedSteamId;
};
