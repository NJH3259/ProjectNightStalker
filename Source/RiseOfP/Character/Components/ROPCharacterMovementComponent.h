// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <Character/Components/ROPMovementPrediction.h>
#include "ROPCharacterMovementComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnActiveMovementStateChanged, EROPMovementStateFlags /*OldMovementStateFlags*/, EROPMovementStateFlags /*NewMovementStateFlags*/);

/**
 * @class UROPCharacterMovementComponent
 * @brief 캐릭터 이동 및 Locomotion 상태 관리
 * @author KJY
 */

UCLASS()
class RISEOFP_API UROPCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

    friend class FROPSavedMove_Character;

public:
    UROPCharacterMovementComponent();
	
private:
    /* 커스텀 네트워크 예측 데이터 반환 */
    virtual class FNetworkPredictionData_Client* GetPredictionData_Client() const override;

    /** 서버 보정으로 SavedMove를 재실행하는 동안 현재 이동 입력/상태 플래그를 보존하고, 재실행이 끝나면 복원한다. */
    virtual bool ClientUpdatePositionAfterServerUpdate() override;

    /** 이동 직전에 입력 플래그로부터 실제 이동 상태 플래그를 결정한다. (클라이언트 예측, 서버, 재실행 모두에서 호출) */
    virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;

    /* Locomotion 상태에 따른 최대 걷기 속도 분기 반환 */
    virtual float GetMaxSpeed() const override;

    /** 이동 직후 업데이트 과정에서 호출*/
    virtual void OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity) override;

    /* 리플리케이션 변수 지정 */
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

    /** 서버에서 수신한 이동 입력 플래그를 적용한 뒤 해당 이동을 시뮬레이션한다. 클라이언트 재실행 시에는 PrepMoveFor()에서 복원한 입력을 사용한다. */
    virtual void MoveAutonomous(float ClientTimeStamp, float DeltaTime, uint8 CompressedFlags, const FVector& NewAccel) override;

public:
    /* 현재 실제로 질주 상태인지 여부 반환 (이동 상태 플래그 기준) */
    UFUNCTION(BlueprintCallable, Category = "ROP | Locomotion")
    bool IsSprinting() const;

public:
    /* 현재 이동 입력 플래그(입력 의도) 반환 */
    FORCEINLINE EROPMovementInputFlags GetMovementInputFlags() const { return MovementInputFlags; }

    /* 현재 이동 상태 플래그(실제 상태) 반환 */
    FORCEINLINE EROPMovementStateFlags GetMovementStateFlags() const { return MovementStateFlags; }

    /* 현재 실제 수행중인 이동 상태 반환(Authority 전용) */
    FORCEINLINE EROPMovementStateFlags GetActiveMovementStateFlags() const { return ActiveMovementStateFlags; }

public:
    /* Sprint 입력 시작 (입력 의도만 켠다. 실제 상태는 이동 직전에 결정) */
    void StartSprint();

    /* Sprint 입력 종료 */
    void StopSprint();

public:
    FOnActiveMovementStateChanged OnActiveMovementStateChanged;

private:
    /* MoveAutonomous에서 이동 입력에 대한 플래그 갱신 */
    void OnMoveAutonomous_MovementInputUpdate(const FROPCharacterNetworkMoveData& InNetworkMoveData);

    /* OnMovementUpdated 후 상태 플래그 업데이트 (Authority 전용) */
    void OnPostUpdateMoveStateFlags();

    /* 이동 입력 플래그와 조건으로부터 이동 상태 플래그를 결정 */
    EROPMovementStateFlags ResolveMovementStateFlags() const;

    /* 질주 차단 태그(State.Sprint.Block 및 하위 태그) 보유 여부 */
    bool IsSprintBlocked() const;

private:
    /* 커스텀 이동 동기화를 위한 MoveData Container */
    FROPCharacterNetworkMoveDataContainer CustomNetworkMoveDataContainer;

    /* 이동 입력 플래그(입력 의도). 조작하는 클라이언트 -> 서버로 이동 패킷에 실려 전달된다. */
    EROPMovementInputFlags MovementInputFlags = EROPMovementInputFlags::None;

    /* 실제 수행 중인 이동 상태 플래그(이동 직후 결정, Authority 전용).
    상태 플래그가 켜져 있고 실제로 그 이동이 일어나고 있을 때만 켜진다. 스태미나 소모 등에 사용 */
    EROPMovementStateFlags ActiveMovementStateFlags = EROPMovementStateFlags::None;

    /* 이동 상태 플래그(실제 상태). 서버 -> 다른 클라이언트(SimulatedProxy)로 복제된다. */
    UPROPERTY(Replicated)
    EROPMovementStateFlags MovementStateFlags = EROPMovementStateFlags::None;

private:
    /* Sprint 이동 속도 */
    UPROPERTY(EditDefaultsOnly, Category = "Locomotion | Property")
    float SprintMaxWalkSpeed = 700.f;

    /* 기본 이동 속도 */
    UPROPERTY(EditDefaultsOnly, Category = "Locomotion | Property")
    float BaseMaxWalkSpeed = 400.f;

    /* 질주 상태를 판단하는 최소 수평 속도 */
    UPROPERTY(EditDefaultsOnly, Category = "Locomotion | Property")
    float MinSprintDrainSpeed = 200.f;
};
