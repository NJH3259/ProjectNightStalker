ï»?// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/Components/ROPPendingHitComponent.h"
#include <AbilitySystem/Abilities/Common/ROPGA_ComboAttackBase.h>
#include <Character/Components/ROPCharacterMovementComponent.h>
#include <Character/Components/ROPDefenseWindowComponent.h>
#include <FunctionLibrary/ROPGameplayFunctionLibrary.h>
#include <Data/SkillHit/ROPSkillHitRow.h>
#include <GlobalDefines/ROPLogDefines.h>
#include <GlobalDefines/ROPGameplayTags.h>

#include <Engine/World.h>
#include <Engine/NetConnection.h>
#include <GameFramework/Character.h>
#include <GameFramework/PlayerController.h>
#include <HAL/IConsoleManager.h>
#include <AbilitySystemComponent.h>
#include <AbilitySystemGlobals.h>
#include <GameplayEffect.h>
#include <AbilitySystem/Attributes/ROPAttributeSetPlayer.h>
#include <Item/Data/Property/ROPItemProperty.h>

namespace
{
    // ?””ë²„ê·¸ ë¡œê·¸ (ROP.Debug.HitTrace 1 ?´?ƒ)
    bool IsPendingHitDebugEnabled()
    {
        static const IConsoleVariable* HitTraceDebugCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("ROP.Debug.HitTrace"));
        return HitTraceDebugCVar && HitTraceDebugCVar->GetInt() >= 1;
    }

    // ë¡œê·¸?š© ê²°ê³¼ ?´ë¦?
    const TCHAR* GetPendingHitResultName(EROPPendingHitResult Result)
    {
        switch (Result)
        {
        case EROPPendingHitResult::Hit:             return TEXT("Hit");
        case EROPPendingHitResult::Dodged:          return TEXT("Dodged");
        case EROPPendingHitResult::PerfectGuarded:  return TEXT("PerfectGuarded");
        case EROPPendingHitResult::Guarded:         return TEXT("Guarded");
        case EROPPendingHitResult::Discarded:       return TEXT("Discarded");
        default:                                    return TEXT("Unknown");
        }
    }
}

// Sets default values for this component's properties
UROPPendingHitComponent::UROPPendingHitComponent()
{
    // ë³´ë¥˜ ì¤‘ì¸ Hitê°€ ?ˆ?„ ?•Œë§? ?‹±
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.bStartWithTickEnabled = false;

    SetIsReplicatedByDefault(false);
}


// Called when the game starts
void UROPPendingHitComponent::BeginPlay()
{
	Super::BeginPlay();

    if (GetOwner() && GetOwner()->HasAuthority())
    {
        if (UROPCharacterMovementComponent* MoveComp = GetOwnerMovementComponent())
        {
            TimeStampResetHandle = MoveComp->OnServerClientMoveTimeStampReset.AddUObject(this, &ThisClass::OnClientMoveTimeStampReset);
        }
    }
}

void UROPPendingHitComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (TimeStampResetHandle.IsValid())
    {
        if (UROPCharacterMovementComponent* MoveComp = GetOwnerMovementComponent())
        {
            MoveComp->OnServerClientMoveTimeStampReset.Remove(TimeStampResetHandle);
        }
        TimeStampResetHandle.Reset();
    }

    // ?‚¬?¼ì§€?Š” ìºë¦­?„°?˜ ë³´ë¥˜ Hit?Š” ë²„ë¦¼
    PendingHits.Reset();

    Super::EndPlay(EndPlayReason);
}


// Called every frame
void UROPPendingHitComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    ProcessPendingHits();
}

void UROPPendingHitComponent::AddPendingHit(const FGameplayEffectSpecHandle& SpecHandle, const FROPHitResult& HitResult, const FROPSkillHitRow* SkillHitRow)
{
    const UWorld* World = GetWorld();
    // ë¹? ?Š¤?™(?°ë¯¸ì?€ 0)?„ ë³´ë¥˜ -> ?šŒ?”¼/ê°€?“œ ?Œ? •ê³? ?”¼ê²? ë¦¬ì•¡?…˜??€ ê°™ì´, HP ?°ë¯¸ì?€ë§? ?—†?Œ (?™•? • ?•Œ ApplyHitDamageSpec?´ ë¬´ì‹œ)
    if (nullptr == World || nullptr == GetOwner() || false == GetOwner()->HasAuthority())
    {
        return;
    }

    const float RawRoundTripTime = GetOwnerRoundTripTime();
    const float RoundTripTime = FMath::Clamp(RawRoundTripTime, 0.0f, MaxHoldTime);

    FPendingHit& PendingHit = PendingHits.AddDefaulted_GetRef();
    PendingHit.SpecHandle = SpecHandle;
    PendingHit.HitResult = HitResult;
    PendingHit.SkillHitRow = SkillHitRow;
    PendingHit.HitTime = GetDefenseTimeNow();
    PendingHit.QueryTime = PendingHit.HitTime + RoundTripTime;
    PendingHit.AddedServerTime = World->GetTimeSeconds();

    if (IsPendingHitDebugEnabled())
    {
        UE_LOG(LogROPAbility, Log, TEXT("PendingHit Add : %s -> %s (Bone : %s, M0 : %.3f, M1 : %.3f, RTT : %.0f ms (Raw : %.0f ms), Pending : %d)"),
            *GetNameSafe(HitResult.Attacker.Get()), *GetNameSafe(GetOwner()), *HitResult.HitBone.ToString(),
            PendingHit.HitTime, PendingHit.QueryTime, RoundTripTime * 1000.f, RawRoundTripTime * 1000.f, PendingHits.Num());
    }

    SetComponentTickEnabled(true);

    // ì§€?—°?´ ?—†?œ¼ë©? ë°”ë¡œ ?™•? • (ë¦¬ìŠ¨ ?˜¸?Š¤?Š¸ ?“±..)
    ProcessPendingHits();
}

void UROPPendingHitComponent::ProcessPendingHits()
{
    const UWorld* World = GetWorld();
    if (nullptr == World)
    {
        return;
    }

    const double ServerNow = World->GetTimeSeconds();
    const float TimeNow = GetDefenseTimeNow();

    // ë§ì?€ ?ˆœ?„œ??€ë¡? ì²˜ë¦¬ -> ?• Hitê°€ ?•„ì§? ì²˜ë¦¬ê°€ ?•ˆ??œ¼ë©? ?’¤?˜ Hit?„ ê¸°ë‹¤ë¦?
    int32 NumReady = 0;
    TArray<bool, TInlineAllocator<4>> TimedOutFlags;
    for (; NumReady < PendingHits.Num(); ++NumReady)
    {
        const FPendingHit& PendingHit = PendingHits[NumReady];
        const bool bReached = TimeNow >= PendingHit.QueryTime;
        const bool bTimedOut = (ServerNow - PendingHit.AddedServerTime) >= MaxHoldTime;
        if (false == bReached && false == bTimedOut)
        {
            break;
        }
        TimedOutFlags.Add(false == bReached);
    }

    if (NumReady > 0)
    {
        // ?™•? •ì¤? ?°ë¯¸ì?€ ì²˜ë¦¬ê°€ ëª©ë¡?„ ê±´ë“œ? ¤?„ ?•ˆ? „?•˜ê²? ë¨¼ì?€ êº¼ë‚´ê¸?
        TArray<FPendingHit> ReadyHits(PendingHits.GetData(), NumReady);
        PendingHits.RemoveAt(0, NumReady);

        for (int32 Index = 0; Index < ReadyHits.Num(); ++Index)
        {
            ConfirmPendingHit(ReadyHits[Index], TimedOutFlags[Index], ServerNow);
        }
    }

    if (PendingHits.IsEmpty())
    {
        SetComponentTickEnabled(false);
    }
}

EROPPendingHitResult UROPPendingHitComponent::ResolvePendingHit(const FPendingHit& PendingHit) const
{
    // ?• Hitë¡? ?´ë¯? ?‚¬ë§? | ê¸°ì ˆ -> ?’¤?˜ Hit?Š” ë²„ë¦¼
    if (UROPGameplayFunctionLibrary::IsDownedOrDead(GetOwner()))
    {
        return EROPPendingHitResult::Discarded;
    }

    const UROPDefenseWindowComponent* DefenseWindow = UROPGameplayFunctionLibrary::GetDefenseWindowComponent(GetOwner());
    if (nullptr == DefenseWindow)
    {
        return EROPPendingHitResult::Hit;
    }

    // ?ˆ?Š¸ ?°?´?„°ê°€ ?—†?œ¼ë©? ë¬´ì‹œ ?”Œ?˜ê·? ?—†?Œ?œ¼ë¡? ë´?
    const FROPSkillHitRow* SkillHitRow = PendingHit.SkillHitRow;
    const float QueryTime = PendingHit.QueryTime;

    // ?šŒ?”¼
    const bool bIgnoreDodge = (nullptr != SkillHitRow) && SkillHitRow->bIgnoreDodge;
    if (false == bIgnoreDodge && DefenseWindow->WasDefenseActiveAt(ROPGameplayTags::DefenseWindow_Dodge, QueryTime))
    {
        return EROPPendingHitResult::Dodged;
    }

    // ?¼?™?Š¸ ê°€?“œ (?›?‘?—?„œ ?¼?™?Š¸ ê°€?“œ = ?Œ¨ë¦? -> ?‘ ë¬´ì‹œ ?”Œ?˜ê·? ì¤? ?•˜?‚˜?¼?„ ì¼œì ¸ ?ˆ?œ¼ë©? ê±´ë„ˆ??€)
    const bool bIgnorePerfectGuard = (nullptr != SkillHitRow) && (SkillHitRow->bIgnorePerfectGuard || SkillHitRow->bIgnoreParry);
    if (false == bIgnorePerfectGuard && DefenseWindow->WasDefenseActiveAt(ROPGameplayTags::DefenseWindow_Parry, QueryTime))
    {
        return EROPPendingHitResult::PerfectGuarded;
    }

    // ?¼ë°? ê°€?“œ
    const bool bIgnoreGuard = (nullptr != SkillHitRow) && SkillHitRow->bIgnoreGuard;
    if (false == bIgnoreGuard && DefenseWindow->WasDefenseActiveAt(ROPGameplayTags::DefenseWindow_Guard, QueryTime) && IsAttackerInGuardAngle(PendingHit))
    {
        return EROPPendingHitResult::Guarded;
    }

    return EROPPendingHitResult::Hit;
}

void UROPPendingHitComponent::ConfirmPendingHit(const FPendingHit& PendingHit, bool bTimedOut, double ServerNow) const
{
    const EROPPendingHitResult Result = ResolvePendingHit(PendingHit);

    if (IsPendingHitDebugEnabled())
    {
        UE_LOG(LogROPAbility, Log, TEXT("PendingHit Confirm : %s -> %s (Bone : %s, Wait : %.0f ms, Reason : %s, Result : %s)"),
            *GetNameSafe(PendingHit.HitResult.Attacker.Get()), *GetNameSafe(GetOwner()), *PendingHit.HitResult.HitBone.ToString(),
            (ServerNow - PendingHit.AddedServerTime) * 1000.0, bTimedOut ? TEXT("Timeout") : TEXT("Reached"),
            GetPendingHitResultName(Result));
    }

    // ê·¸ë?€ë¡? ë§ìŒ : ?°ë¯¸ì?€ ? „ë¶€ / ê°€?“œ : ?Š¤?ƒœë¯¸ë‚˜ ?°ë¯¸ì?€ + ì¤„ì–´?“  ?°ë¯¸ì?€
    if (EROPPendingHitResult::Hit == Result)
    {
        UROPGA_ComboAttackBase::ApplyHitDamageSpec(PendingHit.SpecHandle, GetOwner());
    }
    else if (EROPPendingHitResult::Guarded == Result)
    {
        ApplyGuardedHit(PendingHit);
    }

    // ?”¼ê²? ë¦¬ì•¡?…˜ : ê·¸ë?€ë¡? ë§ì•˜?„ ?•Œë§?
    if (EROPPendingHitResult::Hit == Result)
    {
        UROPGA_HitReact::SendHitReactEvent(PendingHit.HitResult, PendingHit.SkillHitRow);
    }

    // ?¼?™?Š¸ ê°€?“œ : ?˜?´ë¸? ì¶©ì „
    if (EROPPendingHitResult::PerfectGuarded == Result)
    {
        ApplyFableGainOnPerfectGuard(PendingHit);
    }

    OnPendingHitResolved.Broadcast(PendingHit.HitResult, PendingHit.SkillHitRow, Result);
}

void UROPPendingHitComponent::ApplyFableGainOnPerfectGuard(const FPendingHit& PendingHit) const
{
    if (!FableGainEffectClass)
    {
        return;
    }

    UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
    if (nullptr == ASC || nullptr == ASC->GetSet<UROPAttributeSetPlayer>())
    {
        return;
    }

    const FROPItemProperty_Weapon* Weapon = UROPGameplayFunctionLibrary::GetEquippedWeaponProperty(GetOwner());
    const float Gain = Weapon ? Weapon->FableGainOnPerfectGuard : 0.f;

    // ë¡œê·¸ (ROP.Debug.Fable 1 ?´?ƒ)
    static const IConsoleVariable* FableDebugCVar = IConsoleManager::Get().FindConsoleVariable(TEXT("ROP.Debug.Fable"));
    if (FableDebugCVar && FableDebugCVar->GetInt() >= 1)
    {
        UE_LOG(LogROPAbility, Log, TEXT("Fable gain (perfect guard) : %s <- %s (Row : %s, Gain : %.1f)"),
            *GetNameSafe(GetOwner()), *GetNameSafe(PendingHit.HitResult.Attacker.Get()), *PendingHit.HitResult.SkillHitRowName.ToString(), Gain);
    }

    if (Gain <= 0.f)
    {
        return;
    }

    const FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(FableGainEffectClass, 1.f, ASC->MakeEffectContext());
    if (!SpecHandle.IsValid())
    {
        return;
    }

    SpecHandle.Data->SetSetByCallerMagnitude(ROPGameplayTags::Data_Fable_Gain, Gain);
    ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
}

bool UROPPendingHitComponent::IsAttackerInGuardAngle(const FPendingHit& PendingHit) const
{
    const AActor* Owner = GetOwner();
    const AActor* Attacker = PendingHit.HitResult.Attacker.Get();
    if (nullptr == Owner)
    {
        return false;
    }

    // ?™•? • ?‹œ? ?˜ ë°©í–¥ = ?”¼ê²©ì ?™”ë©´ì—?„œ ê³µê²©?´ ?‹¿??€ ?•Œ?˜ ë°©í–¥
    const FVector ToAttack = Attacker ? (Attacker->GetActorLocation() - Owner->GetActorLocation()).GetSafeNormal2D() : PendingHit.HitResult.DirectionToAttack.GetSafeNormal2D();

    // ?œ„ì¹˜ê?€ ê²¹ì³ ë°©í–¥?„ ?•Œ ?ˆ˜ ?—†?œ¼ë©? ? •ë©´ìœ¼ë¡? ë´?
    if (ToAttack.IsNearlyZero())
    {
        return true;
    }

    const float Dot = FVector::DotProduct(Owner->GetActorForwardVector().GetSafeNormal2D(), ToAttack);
    return Dot >= FMath::Cos(FMath::DegreesToRadians(GuardHalfAngle));
}

void UROPPendingHitComponent::ApplyGuardedHit(const FPendingHit& PendingHit) const
{
    const FROPItemProperty_WeaponInfo* WeaponInfo = UROPGameplayFunctionLibrary::GetEquippedWeaponInfo(GetOwner());
    const float DamageReduction = WeaponInfo ? WeaponInfo->PhysicalReduction / 100.f : 0.f;
    const float StaminaReduction = WeaponInfo ? WeaponInfo->GuardStaminaReduction / 100.f : 0.f;

    const float StaminaDamage = ApplyGuardStaminaDamage(PendingHit, StaminaReduction);

    // ?„?‹œ ê³„ì‚°?‹ : ?°ë¯¸ì?€ x (1 - ë¬´ê¸° ê°ì†Œ?œ¨) x ê´€?†µ ë°°ìœ¨, ?›?˜ ?°ë¯¸ì?€ë¥? ?„˜ì§€ ?•Š?Œ
    const float PenetrationRatio = PendingHit.SkillHitRow ? PendingHit.SkillHitRow->GuardPenetrationRatio : 1.f;
    const float DamageScale = FMath::Clamp((1.f - DamageReduction) * PenetrationRatio, 0.f, 1.f);

    float Damage = 0.f;
    if (PendingHit.SpecHandle.IsValid())
    {
        // ?›ë³? ?Š¤?™??€ ê·¸ë?€ë¡? ?‘ê³? ë³µì‚¬ë³¸ì˜ ?°ë¯¸ì?€ë§? ë°”ê¿ˆ
        FGameplayEffectSpecHandle GuardSpec(new FGameplayEffectSpec(*PendingHit.SpecHandle.Data.Get()));
        Damage = GuardSpec.Data->GetSetByCallerMagnitude(ROPGameplayTags::Data_Damage, false, 0.f) * DamageScale;

        if (Damage > 0.f)
        {
            GuardSpec.Data->SetSetByCallerMagnitude(ROPGameplayTags::Data_Damage, Damage);
            UROPGA_ComboAttackBase::ApplyHitDamageSpec(GuardSpec, GetOwner());
        }
    }

    if (IsPendingHitDebugEnabled())
    {
        const UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
        const float Stamina = ASC ? ASC->GetNumericAttribute(UROPAttributeSetPlayer::GetStaminaAttribute()) : 0.f;
        UE_LOG(LogROPAbility, Log, TEXT("Guarded : %s <- %s (Row : %s, Scale : %.3f, Damage : %.1f, StaminaDamage : %.1f, Stamina : %.1f)"),
            *GetNameSafe(GetOwner()), *GetNameSafe(PendingHit.HitResult.Attacker.Get()),
            *PendingHit.HitResult.SkillHitRowName.ToString(), DamageScale, Damage, StaminaDamage, Stamina);
    }
}

float UROPPendingHitComponent::ApplyGuardStaminaDamage(const FPendingHit& PendingHit, float StaminaReduction) const
{
    UAbilitySystemComponent* ASC = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
    if (!GuardStaminaCostEffectClass || nullptr == ASC || nullptr == ASC->GetSet<UROPAttributeSetPlayer>())
    {
        return 0.f;
    }

    const float Ratio = PendingHit.SkillHitRow ? PendingHit.SkillHitRow->GuardStaminaDamageRatio : 1.f;
    const float StaminaDamage = GuardStaminaDamageBase * Ratio * FMath::Clamp(1.f - StaminaReduction, 0.f, 1.f);
    if (StaminaDamage <= 0.f)
    {
        return 0.f;
    }

    const FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(GuardStaminaCostEffectClass, 1.f, ASC->MakeEffectContext());
    if (false == SpecHandle.IsValid())
    {
        return 0.f;
    }

    // Stamina?— ?”?•˜?Š” GE?¼ ?Œ?ˆ˜ë¡? ?„£?Œ
    SpecHandle.Data->SetSetByCallerMagnitude(ROPGameplayTags::Data_Stat_Player_Stamina, -StaminaDamage);
    ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
    return StaminaDamage;
}

float UROPPendingHitComponent::GetDefenseTimeNow() const
{
    // ?›ê²? ?”Œ? ˆ?´?–´ = ?„œë²„ê?€ ì²˜ë¦¬ ì¤‘ì¸ ?´?¼?´?–¸?Š¸ ?´?™ ?‹œê°?
    // ë°©ì–´ êµ¬ê°„ê³? ê°™ì?€ ê¸°ì?€?„ ?‚¬?š©
    if (const UROPDefenseWindowComponent* DefenseWindow = UROPGameplayFunctionLibrary::GetDefenseWindowComponent(GetOwner()))
    {
        return DefenseWindow->GetDefenseTimeNow();
    }

    const UWorld* World = GetWorld();
    return World ? World->GetTimeSeconds() : 0.0f;
}

float UROPPendingHitComponent::GetOwnerRoundTripTime() const
{
    // ? ‘?†?˜ ?‰ê·? ?™•ë³? ì§€?—° (ì´?) -> ë¦¬ìŠ¨ ?˜¸?Š¤?Š¸ ?“± ?›ê²? ? ‘?†?´ ?—†?œ¼ë©? 0
    const APawn* OwnerPawn = Cast<APawn>(GetOwner());
    const APlayerController* PlayerController = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
    const UNetConnection* Connection = PlayerController ? PlayerController->GetNetConnection() : nullptr;

    return Connection ? Connection->AvgLag : 0.f;
}

void UROPPendingHitComponent::OnClientMoveTimeStampReset(float ResetAmount)
{
    for (FPendingHit& PendingHit : PendingHits)
    {
        PendingHit.HitTime -= ResetAmount;
        PendingHit.QueryTime -= ResetAmount;
    }
}

UROPCharacterMovementComponent* UROPPendingHitComponent::GetOwnerMovementComponent() const
{
    const ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner());
    return OwnerCharacter ? Cast<UROPCharacterMovementComponent>(OwnerCharacter->GetCharacterMovement()) : nullptr;
}