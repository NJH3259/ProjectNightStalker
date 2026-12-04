// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <GameFramework/PlayerController.h>
#include "ROPPlayerController.generated.h"

class UROPInputComponent;
class UROPInputConfig;
struct FInputActionValue;
struct FGameplayTag;

/* Ability Input 델리게이트 */
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnAbilityInputEvent, const FInputActionValue& InputActionValue, FGameplayTag InInputTag);

/**
 * 
 */
UCLASS(Abstract)
class RISEOFP_API AROPPlayerController : public APlayerController
{
	GENERATED_BODY()

#pragma region [Member Functions]
private:
    virtual void SetupInputComponent() override;

    virtual void PreClientTravel(const FString& PendingURL, ETravelType TravelType, bool bIsSeamlessTravel) override;
    virtual void SeamlessTravelTo(class APlayerController* NewPC) override;
    virtual void SeamlessTravelFrom(class APlayerController* OldPC) override;
    virtual void PostSeamlessTravel() override;
    virtual void NotifyLoadedWorld(FName WorldPackageName, bool bFinalDest) override;
#pragma endregion

#pragma region [Input Callbacks]
public:
    /* AbilityInput - Started 델리게이트 */
    FOnAbilityInputEvent OnAbilityInputEvent_Started;

    /* AbilityInput - Triggered 델리게이트 */
    FOnAbilityInputEvent OnAbilityInputEvent_Triggered;

    /* AbilityInput - Completed 델리게이트 */
    FOnAbilityInputEvent OnAbilityInputEvent_Completed;

    /* AbilityInput - Ongoing 델리게이트 */
    FOnAbilityInputEvent OnAbilityInputEvent_Ongoing;

    /* AbilityInput - Canceled 델리게이트 */
    FOnAbilityInputEvent OnAbilityInputEvent_Canceled;

private:
    void OnNativeActionInput_Started(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);
    void OnNativeActionInput_Triggered(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);
    void OnNativeActionInput_Completed(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);
    void OnNativeActionInput_Ongoing(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);
    void OnNativeActionInput_Canceled(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);

    void OnAbilityInput_Started(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);
    void OnAbilityInput_Triggered(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);
    void OnAbilityInput_Completed(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);
    void OnAbilityInput_Ongoing(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);
    void OnAbilityInput_Canceled(const FInputActionValue& InputActionValue, FGameplayTag InInputTag);

private:
    /* BaseInput - Move 콜백 */
    void OnInput_MoveHeld(const FInputActionValue& InputActionValue);

    /* BaseInput - Look 콜백 */
    void OnInput_LookHeld(const FInputActionValue& InputActionValue);
#pragma endregion

#pragma region [Variables]
protected:
    /* 캐싱된 PlayerInputComponent 약포인터 */
    TWeakObjectPtr<UROPInputComponent> CachedPlayerInputComponent;

    /* BaseInputConfig을 통해 바인딩된 입력 핸들 정보 */
    TArray<uint32> BindingBaseInputHandles;

protected:
    /* 마우스 입력 Yaw Scale */
    UPROPERTY(EditDefaultsOnly, Category = "ROP|Input")
    float MouseInputYawScale = 5.0f;

    /* 마우스 입력 Pitch Scale */
    UPROPERTY(EditDefaultsOnly, Category = "ROP|Input")
    float MouseInputPitchScale = 5.0f;

    /* Base Input 설정 */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ROP|Input", meta = (AllowPrivateAccess = "true"))
    TObjectPtr<UROPInputConfig> BaseInputConfig;
#pragma endregion
};
