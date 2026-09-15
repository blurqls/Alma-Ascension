// Fill out your copyright notice in the Description page of Project Settings.

#include "Data/CNF_TowerThemeData.h"
#include "Subsystem/CNF_LocSubsystem.h"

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
	// GetThemeNameKR: 이름은 KR 이지만 현재 언어 오버레이가 있으면 번역문을 반환한다(첨탑 층 표시용).
	switch (Theme)
	{
	case ECNF_TowerTheme::Library:     return CNFLOC("UI.Theme.Library", "도서관").ToString();
	case ECNF_TowerTheme::Ocean:       return CNFLOC("UI.Theme.Ocean", "바다").ToString();
	case ECNF_TowerTheme::Forest:      return CNFLOC("UI.Theme.Forest", "숲").ToString();
	case ECNF_TowerTheme::MachineCity: return CNFLOC("UI.Theme.MachineCity", "기계도시").ToString();
	case ECNF_TowerTheme::Cave:        return CNFLOC("UI.Theme.Cave", "바위터널").ToString();
	case ECNF_TowerTheme::Lava:        return CNFLOC("UI.Theme.Lava", "용암지대").ToString();
	case ECNF_TowerTheme::Ice:         return CNFLOC("UI.Theme.Ice", "설원지대").ToString();
	case ECNF_TowerTheme::Fog:         return CNFLOC("UI.Theme.Fog", "안개지대").ToString();
	case ECNF_TowerTheme::Sky:         return CNFLOC("UI.Theme.Sky", "천공").ToString();
	case ECNF_TowerTheme::Space:       return CNFLOC("UI.Theme.Space", "우주").ToString();
	case ECNF_TowerTheme::HolyAltar:   return CNFLOC("UI.Theme.HolyAltar", "신성한 제단").ToString();
	default:                           return CNFLOC("UI.Theme.Library", "도서관").ToString();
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
