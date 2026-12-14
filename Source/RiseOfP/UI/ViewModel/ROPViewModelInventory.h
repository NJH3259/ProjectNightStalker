// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "ROPViewModelInventory.generated.h"

/**
 * 인벤토리 UI의 ViewModel
 * 
 * 인벤토리는 이미 ESC 메뉴에서 버튼을 누르면 화면이 나오도록 구성이 되어있다 (화면 스택에 등록되어 있는 UI)
 * 따라서 MVVMViewModelBase를 상속받는다.
 */
UCLASS()
class RISEOFP_API UROPViewModelInventory : public UMVVMViewModelBase
{
    GENERATED_BODY()
};
