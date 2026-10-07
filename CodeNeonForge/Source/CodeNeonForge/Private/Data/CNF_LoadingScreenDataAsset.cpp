// Fill out your copyright notice in the Description page of Project Settings.

#include "Data/CNF_LoadingScreenDataAsset.h"

const FPrimaryAssetType UCNF_LoadingScreenDataAsset::PrimaryAssetType(TEXT("LoadingScreen"));

FPrimaryAssetId UCNF_LoadingScreenDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(PrimaryAssetType, GetFName());
}
