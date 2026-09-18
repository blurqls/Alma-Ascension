#pragma once

#include "CodeNeonForge.h"

// PaperZD 애니메이션(AnimInstance/Notify) 관련 로그 전용 카테고리. LogCNF와 분리해서 Output Log에서
// 애니메이션 쪽만 따로 필터링할 수 있게 한다.
DECLARE_LOG_CATEGORY_EXTERN(LogCNFAnimation, Log, All);

// 사운드(SFX/BGM 재생, 애셋 로드) 관련 로그 전용 카테고리. LogCNF와 분리해서 Output Log에서
// 오디오 쪽만 따로 필터링할 수 있게 한다.
DECLARE_LOG_CATEGORY_EXTERN(LogCNFAudio, Log, All);
