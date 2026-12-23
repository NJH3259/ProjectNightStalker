#pragma once

#include <CoreMinimal.h>
#include <UI/Widget/ROPUserWidget.h>
#include <FieldNotificationId.h>
#include "ROPWidgetProfileErgo.generated.h"

class UTextBlock;
class UROPViewModelCurrency;

/**
 * 보유 에르고 표시 (원작 Common/UIW_ProfileItem_Ergo). HUD, 인벤토리, 장비 창이 같이 쓴다
 */
UCLASS(Abstract)
class RISEOFP_API UROPWidgetProfileErgo : public UROPUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

private:
    void BindViewModel();
    void UnbindViewModel();
    void HandleErgoChanged(UObject* Object, UE::FieldNotification::FFieldId FieldId);
    void RefreshErgo();

protected:
    /* 보유 에르고 */
    UPROPERTY(meta = (BindWidgetOptional))
        TObjectPtr<UTextBlock> Text_Value;

    /* AROPHUD::CurrencyViewModelName과 같아야 한다 */
    UPROPERTY(EditDefaultsOnly, Category = "Currency")
        FName ViewModelName = TEXT("Currency");

    /* 아직 쓰지 않는 원작 부품 (증감량, 떨어뜨린 에르고, 레벨업 가능, 황금 열매). 초기화 때 숨긴다 */
    UPROPERTY(EditDefaultsOnly, Category = "Currency")
        TArray<FName> UnusedWidgetNames = {
        TEXT("Text_Change"),
        TEXT("Group_DropValue"),
        TEXT("Group_LevelupPossible"),
        TEXT("Group_AvailableLevel"),
        TEXT("Btn_GoldenTree")
    };

private:
    UPROPERTY(Transient)
        TObjectPtr<UROPViewModelCurrency> ViewModel;
};