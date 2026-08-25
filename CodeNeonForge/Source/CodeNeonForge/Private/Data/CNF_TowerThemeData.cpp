// Fill out your copyright notice in the Description page of Project Settings.

#include "Data/CNF_TowerThemeData.h"

ECNF_TowerTheme UCNF_TowerThemeLibrary::GetThemeForFloor(int32 BabelFloor)
{
	if (BabelFloor >= 101) return ECNF_TowerTheme::HolyAltar;
	if (BabelFloor >= 91)  return ECNF_TowerTheme::Space;
	if (BabelFloor >= 81)  return ECNF_TowerTheme::Sky;
	if (BabelFloor >= 71)  return ECNF_TowerTheme::Fog;
	if (BabelFloor >= 61)  return ECNF_TowerTheme::Ice;
	if (BabelFloor >= 51)  return ECNF_TowerTheme::Lava;
	if (BabelFloor >= 41)  return ECNF_TowerTheme::Cave;
	if (BabelFloor >= 31)  return ECNF_TowerTheme::MachineCity;
	if (BabelFloor >= 21)  return ECNF_TowerTheme::Forest;
	if (BabelFloor >= 11)  return ECNF_TowerTheme::Ocean;
	return ECNF_TowerTheme::Library;
}

ECNF_TowerTheme UCNF_TowerThemeLibrary::GetThemeForStage(int32 StageIndex)
{
	return GetThemeForFloor((StageIndex - 1) * 10 + 1);
}

FString UCNF_TowerThemeLibrary::GetThemeNameKR(ECNF_TowerTheme Theme)
{
	switch (Theme)
	{
	case ECNF_TowerTheme::Library:     return TEXT("도서관");
	case ECNF_TowerTheme::Ocean:       return TEXT("바다");
	case ECNF_TowerTheme::Forest:      return TEXT("숲");
	case ECNF_TowerTheme::MachineCity: return TEXT("기계도시");
	case ECNF_TowerTheme::Cave:        return TEXT("바위터널");
	case ECNF_TowerTheme::Lava:        return TEXT("용암지대");
	case ECNF_TowerTheme::Ice:         return TEXT("설원지대");
	case ECNF_TowerTheme::Fog:         return TEXT("안개지대");
	case ECNF_TowerTheme::Sky:         return TEXT("천공");
	case ECNF_TowerTheme::Space:       return TEXT("우주");
	case ECNF_TowerTheme::HolyAltar:   return TEXT("신성한 제단");
	default:                           return TEXT("도서관");
	}
}

FString UCNF_TowerThemeLibrary::GetThemePrefix(ECNF_TowerTheme Theme)
{
	switch (Theme)
	{
	case ECNF_TowerTheme::Library:     return TEXT("Library_");
	case ECNF_TowerTheme::Ocean:       return TEXT("Ocean_");
	case ECNF_TowerTheme::Forest:      return TEXT("Forest_");
	case ECNF_TowerTheme::MachineCity: return TEXT("Machine_");
	case ECNF_TowerTheme::Cave:        return TEXT("Cave_");
	case ECNF_TowerTheme::Lava:        return TEXT("Lava_");
	case ECNF_TowerTheme::Ice:         return TEXT("Ice_");
	case ECNF_TowerTheme::Fog:         return TEXT("Fog_");
	case ECNF_TowerTheme::Sky:         return TEXT("Sky_");
	case ECNF_TowerTheme::Space:       return TEXT("Space_");
	case ECNF_TowerTheme::HolyAltar:   return TEXT("Altar_");
	default:                           return TEXT("Library_");
	}
}
