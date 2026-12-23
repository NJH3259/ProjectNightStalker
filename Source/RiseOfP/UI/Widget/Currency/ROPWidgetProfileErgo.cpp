#include "ROPWidgetProfileErgo.h"
#include <Components/TextBlock.h>
#include <Engine/GameInstance.h>
#include <MVVMGameSubsystem.h>
#include <Types/MVVMViewModelCollection.h>
#include <Types/MVVMViewModelContext.h>
#include <UI/ViewModel/ROPViewModelCurrency.h>
#include <GlobalDefines/ROPLogDefines.h>

void UROPWidgetProfileErgo::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    for (const FName& PartName : UnusedWidgetNames)
    {
        if (UWidget* Part = GetWidgetFromName(PartName))
        {
            Part->SetVisibility(ESlateVisibility::Collapsed);
        }
    }
}

void UROPWidgetProfileErgo::NativeConstruct()
{
    Super::NativeConstruct();

    BindViewModel();
}

void UROPWidgetProfileErgo::NativeDestruct()
{
    UnbindViewModel();

    Super::NativeDestruct();
}

void UROPWidgetProfileErgo::BindViewModel()
{
    UnbindViewModel();

    const UGameInstance* GameInstance = GetGameInstance();
    UMVVMGameSubsystem* MVVMSubsystem = GameInstance ? GameInstance->GetSubsystem<UMVVMGameSubsystem>() : nullptr;
    UMVVMViewModelCollectionObject* Collection = MVVMSubsystem ? MVVMSubsystem->GetViewModelCollection() : nullptr;
    if (Collection)
    {
        FMVVMViewModelContext Context;
        Context.ContextClass = UROPViewModelCurrency::StaticClass();
        Context.ContextName = ViewModelName;
        ViewModel = Cast<UROPViewModelCurrency>(Collection->FindViewModelInstance(Context));
    }

    if (ViewModel)
    {
        ViewModel->AddFieldValueChangedDelegate(
            UROPViewModelCurrency::FFieldNotificationClassDescriptor::Ergo,
            INotifyFieldValueChanged::FFieldValueChangedDelegate::CreateUObject(this, &ThisClass::HandleErgoChanged));
    }
    else
    {
        UE_LOG(LogROPGame, Warning, TEXT("Currency viewmodel [%s] not found. Widget[%s]"), *ViewModelName.ToString(), *GetName());
    }

    RefreshErgo();
}

void UROPWidgetProfileErgo::UnbindViewModel()
{
    if (ViewModel)
    {
        ViewModel->RemoveAllFieldValueChangedDelegates(this);
        ViewModel = nullptr;
    }
}

void UROPWidgetProfileErgo::HandleErgoChanged(UObject* Object, UE::FieldNotification::FFieldId FieldId)
{
    RefreshErgo();
}

void UROPWidgetProfileErgo::RefreshErgo()
{
    if (Text_Value)
    {
        /* 천 단위 구분 (예 : 12,345) */
        Text_Value->SetText(FText::AsNumber(ViewModel ? ViewModel->GetErgo() : 0));
    }
}