// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include "ROPCharacterEnums.generated.h"

/* 이동, 회전 계산에 사용하는 입력 의도 플래그. 여러 플래그를 OR로 조합할 수 있다. */
UENUM(meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EROPMovementInputFlags : uint8
{
    None = 0            UMETA(Hidden),
    Sprint = 1 << 0,
    Guard = 1 << 1,
    Focus = 1 << 2,
};
ENUM_CLASS_FLAGS(EROPMovementInputFlags);

/**
 * 실제 이동 상태 플래그. 이동 컴포넌트가 매 이동 직전에 입력 의도(EROPMovementInputFlags)와
 * 조건을 보고 결정한다. 이동 속도, 애니메이션, 다른 클라이언트로의 복제는 이 값을 쓴다.
 */
UENUM(meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EROPMovementStateFlags : uint8
{
    None = 0            UMETA(Hidden),
    Sprint = 1 << 0,
    Guard = 1 << 1,
    Focus = 1 << 2,
};
ENUM_CLASS_FLAGS(EROPMovementStateFlags);