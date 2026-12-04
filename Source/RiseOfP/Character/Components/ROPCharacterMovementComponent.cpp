// Fill out your copyright notice in the Description page of Project Settings.


#include "ROPCharacterMovementComponent.h"
#include <GameFramework/Character.h>
#include <AbilitySystemInterface.h>
#include <AbilitySystemComponent.h>
#include <GlobalDefines/ROPGameplayTags.h>
#include <GlobalDefines/ROPLogDefines.h>
#include <Net/UnrealNetwork.h>

float UROPCharacterMovementComponent::GetMaxSpeed() const
{
    switch (MovementMode)
	{
	case MOVE_Walking:
	case MOVE_NavWalking:
		{
			/*if (bIsGuard)
			{
				return GuardMaxWalkSpeed;
			}

			if (bIsAction)
			{
				return ActionMaxWalkSpeed;
			}*/

			if (IsSprinting())
			{
				return SprintMaxWalkSpeed;
			}

			/*if (bIsTargetFocus)
			{
				return TargetFocusMaxWalkSpeed;
			}*/

			return BaseMaxWalkSpeed;
		}
	}

	return Super::GetMaxSpeed();
}

void UROPCharacterMovementComponent::OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity)
{
	Super::OnMovementUpdated(DeltaSeconds, OldLocation, OldVelocity);

	if (ROLE_Authority == GetOwnerRole())
	{
		OnPostUpdateMoveStateFlags();
	}
	
}

UROPCharacterMovementComponent::UROPCharacterMovementComponent()
{
    SetNetworkMoveDataContainer(CustomNetworkMoveDataContainer);
	SetIsReplicatedByDefault(true);
}

FNetworkPredictionData_Client* UROPCharacterMovementComponent::GetPredictionData_Client() const
{
    if (!ClientPredictionData)
    {
        UROPCharacterMovementComponent* MutableThis = const_cast<UROPCharacterMovementComponent*>(this);
        MutableThis->ClientPredictionData = new FROPNetworkPredictionData_Client_Character(*this);
    }

    return ClientPredictionData;
}

bool UROPCharacterMovementComponent::ClientUpdatePositionAfterServerUpdate()
{
    /* 이전 이동 입력/상태 플래그 저장 */
    const EROPMovementInputFlags InputFlagsBeforeReplay = MovementInputFlags;
    const EROPMovementStateFlags StateFlagsBeforeReplay = MovementStateFlags;

    const bool Result = Super::ClientUpdatePositionAfterServerUpdate();

    /* SavedMove실행 직후 이전 이동 입력/상태 플래그 복원 */
    MovementInputFlags = InputFlagsBeforeReplay;
    MovementStateFlags = StateFlagsBeforeReplay;

    return Result;
}

void UROPCharacterMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
    Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);

    /* SimulatedProxy는 서버에서 복제된 상태 플래그를 그대로 쓴다 */
    if (CharacterOwner && CharacterOwner->GetLocalRole() != ROLE_SimulatedProxy)
    {
        MovementStateFlags = ResolveMovementStateFlags();
    }
}

void UROPCharacterMovementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(UROPCharacterMovementComponent, MovementStateFlags, COND_SimulatedOnly);
}

void UROPCharacterMovementComponent::MoveAutonomous(float ClientTimeStamp, 
                                                    float DeltaTime, 
                                                    uint8 CompressedFlags, 
                                                    const FVector& NewAccel)
{
    if (const FROPCharacterNetworkMoveData* CurrentCustomNetworkMoveData = 
        static_cast<FROPCharacterNetworkMoveData*>(GetCurrentNetworkMoveData()))
    {
        /* 이동입력 플래그 갱신 */
        OnMoveAutonomous_MovementInputUpdate(*CurrentCustomNetworkMoveData);
    }

    Super::MoveAutonomous(ClientTimeStamp, DeltaTime, CompressedFlags, NewAccel);
}

bool UROPCharacterMovementComponent::IsSprinting() const
{
    return EnumHasAnyFlags(MovementStateFlags, EROPMovementStateFlags::Sprint);
}

void UROPCharacterMovementComponent::StartSprint()
{
    MovementInputFlags |= EROPMovementInputFlags::Sprint;
}

void UROPCharacterMovementComponent::StopSprint()
{
    MovementInputFlags &= ~EROPMovementInputFlags::Sprint;
}

void UROPCharacterMovementComponent::OnMoveAutonomous_MovementInputUpdate(const FROPCharacterNetworkMoveData& InNetworkMoveData)
{
    MovementInputFlags = InNetworkMoveData.MovementInputFlags;
}

void UROPCharacterMovementComponent::OnPostUpdateMoveStateFlags()
{
	EROPMovementStateFlags NewActiveFlags = EROPMovementStateFlags::None;

	const bool bMoving =
		IsMovingOnGround() &&
		!GetCurrentAcceleration().IsNearlyZero() &&
		Velocity.SizeSquared2D() > FMath::Square(MinSprintDrainSpeed);

	if (IsSprinting() && bMoving)
	{
		NewActiveFlags |= EROPMovementStateFlags::Sprint;
	}

	if (NewActiveFlags != ActiveMovementStateFlags)
	{
		const EROPMovementStateFlags OldActiveFlags = ActiveMovementStateFlags;
		ActiveMovementStateFlags = NewActiveFlags;
		OnActiveMovementStateChanged.Broadcast(OldActiveFlags, NewActiveFlags);
	}
}

EROPMovementStateFlags UROPCharacterMovementComponent::ResolveMovementStateFlags() const
{
    EROPMovementStateFlags NewStateFlags = EROPMovementStateFlags::None;

    /* Sprint : 입력이 켜져 있고 질주 차단 태그가 없을 때만 실제 질주 상태가 된다 */
    if (EnumHasAnyFlags(MovementInputFlags, EROPMovementInputFlags::Sprint) && !IsSprintBlocked())
    {
        NewStateFlags |= EROPMovementStateFlags::Sprint;
    }

    if (EnumHasAnyFlags(MovementInputFlags, EROPMovementInputFlags::Guard))
    {
        NewStateFlags |= EROPMovementStateFlags::Guard;
    }

    if (EnumHasAnyFlags(MovementInputFlags, EROPMovementInputFlags::Focus))
    {
        NewStateFlags |= EROPMovementStateFlags::Focus;
    }

    return NewStateFlags;
}

bool UROPCharacterMovementComponent::IsSprintBlocked() const
{
    const IAbilitySystemInterface* AbilitySystemInterface = Cast<IAbilitySystemInterface>(CharacterOwner);
    const UAbilitySystemComponent* ASC = AbilitySystemInterface ? AbilitySystemInterface->GetAbilitySystemComponent() : nullptr;

    /* 부모 태그로 검사하므로 State.Sprint.Block.Exhausted, State.Sprint.Block.Action 등 하위 태그가 하나라도 있으면 차단 */
    return ASC && ASC->HasMatchingGameplayTag(ROPGameplayTags::State_Sprint_Block);
}
