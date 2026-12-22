ï»?// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include <CoreMinimal.h>
#include <Components/ActorComponent.h>
#include <GameplayEffectTypes.h>
#include <Character/Defines/ROPHitResult.h>
#include <AbilitySystem/Abilities/Common/ROPGA_HitReact.h>
#include "ROPPendingHitComponent.generated.h"

// ? „ë°? ?„ ?–¸
class UROPCharacterMovementComponent;
class UGameplayEffect;

struct FROPSkillHitRow;

// ë³´ë¥˜ Hit?˜ ?™•? • ê²°ê³¼
UENUM(BlueprintType)
enum class EROPPendingHitResult : uint8
{
    Hit,                // ê·¸ë?€ë¡? ë§ìŒ -> ?°ë¯¸ì?€ ? ?š©
    Dodged,             // ?”¼ê²©ì ?™”ë©´ì—?„œ ?šŒ?”¼ êµ¬ê°„ -> ?°ë¯¸ì?€ ?—†?Œ
    PerfectGuarded,     // ?¼?™?Š¸ ê°€?“œ(?Œ¨ë¦?) êµ¬ê°„ -> ?°ë¯¸ì?€ ?—†?Œ
    Guarded,            // ?¼ë°? ê°€?“œ êµ¬ê°„ + ? •ë©? -> ì¤„ì–´?“  ?°ë¯¸ì?€ + ?Š¤?ƒœë¯¸ë‚˜ ?°ë¯¸ì?€
    Discarded           // ?• Hitë¡? ?´ë¯? ?‚¬ë§? | ê¸°ì ˆ -> ë²„ë¦¼
};

// ë³´ë¥˜ Hit ?™•? • ?•Œë¦? (?„œë²?) : ê²°ê³¼ë¥? ê³µê²©? ìª½ì—?„œ ?“°ê¸? ?œ„?•œ ?ë¦? (ëª¬ìŠ¤?„° ì½¤ë³´?˜ ??€ê²? ê²°ê³¼ ì¡°ê±´ ?“±)
DECLARE_MULTICAST_DELEGATE_ThreeParams(
    FOnPendingHitResolved,
    const FROPHitResult&        /*HitResult*/,
    const FROPSkillHitRow*      /*SkillHitRow*/,
    EROPPendingHitResult        /*Result*/);

/*  ë°©ì–´ ?œ ?˜ˆ(?”¼?•´ ë³´ë¥˜) ì»´í¬?„Œ?Š¸ (?„œë²? ? „?š©, ë³µì œ?•˜ì§€ ?•Š?Œ)
    ëª¬ìŠ¤?„° ê³µê²©?´ ?”Œ? ˆ?´?–´?—ê²? ë§ìœ¼ë©? ?°ë¯¸ì?€ë¥? ë°”ë¡œ ì£¼ì?€ ?•Šê³? ë³´ë¥˜?–ˆ?‹¤ê°€, ?”¼ê²©ì ?™”ë©´ì—?„œ ê³µê²©?´ ?‹¿??€ ?‹œê°ê¹Œì§€ ?”¼ê²©ì?˜ ?…? ¥?´ ?„œë²„ì— ?„ì°©í•œ ?’¤ ?™•? •

    ?‹œê°? (ë°©ì–´ êµ¬ê°„ ê¸°ë¡ê³? ê°™ì?€ ê¸°ì?€, UROPDefenseWindowComponent::GetDefenseTimeNow)
    - M0 (HitTime)   : ?„œë²„ì—?„œ ë§ì?€ ?ˆœê°? ?”¼ê²©ì?˜ ?´?™ ?‹œê°?
    - M1 (QueryTime) : M0 + ?™•ë³? ì§€?—° = ?”¼ê²©ì ?™”ë©´ì—?„œ ê³µê²©?´ ?‹¿??€ ?‹œê°? (?™•ë³? ì§€?—°??€ MaxHoldTimeê¹Œì?€)
    - ?”¼ê²©ì?˜ ?´?™ ?‹œê°ì´ M1?„ ì§€?‚˜ë©? ?™•? • -> ?´?™ ?Œ¨?‚·?´ ?˜¤ì§€ ?•Š?œ¼ë©? ?„œë²? ?‹œê°„ìœ¼ë¡? MaxHoldTime ?’¤?— ?™•? •
    - ?´?¼?´?–¸?Š¸ ?´?™ ?‹œê°ì´ ?˜?Œ? ¤ì§€ë©?(240ì´ˆë§ˆ?‹¤) ë³´ê?€?•œ M0 | M1?„ ê°™ì?€ ?–‘ë§Œí¼ ?˜®ê¹€

    ?™•? •??€ ë§ì?€ ?ˆœ?„œ??€ë¡? ì§„í–‰ (?• ?ˆ?Š¸ê°€ ?•„ì§ì´ë©? ?’¤ ?ˆ?Š¸?„ ê¸°ë‹¤ë¦?)

    ?™•? • ê²°ê³¼ (?š°?„ ?ˆœ?œ„) : ?‚¬ë§? | ê¸°ì ˆ > ?šŒ?”¼ > ?¼?™?Š¸ ê°€?“œ > ê°€?“œ > ?”¼ê²?
    - ë°©ì–´ êµ¬ê°„??€ M1 ?‹œê°? ê¸°ì?€?œ¼ë¡? ì¡°íšŒ (UROPDefenseWindowComponent::WasDefenseActiveAt)
    - ?ˆ?Š¸ ?°?´?„°?˜ ë¬´ì‹œ ?”Œ?˜ê·¸ê?€ ì¼œì ¸ ?ˆ?œ¼ë©? ê·? ë°©ì–´?Š” ê±´ë„ˆ??€
*/
UCLASS( ClassGroup=(ROP), meta=(BlueprintSpawnableComponent) )
class RISEOFP_API UROPPendingHitComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UROPPendingHitComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

public:
    // Hitë¥? ë³´ë¥˜ ëª©ë¡?— ?„£?Œ -> ë¹? Spec(?°ë¯¸ì?€ 0)?„ ?„£?Œ : ?™•? • ?•Œ HP ?°ë¯¸ì?€ë§? ê±´ë„ˆ?›°ê³? ?”¼ê²? ë¦¬ì•¡?…˜??€ ê·¸ë?€ë¡?
    void AddPendingHit(const FGameplayEffectSpecHandle& SpecHandle, const FROPHitResult& HitResult, const FROPSkillHitRow* SkillHitRow);

private:
    // ë³´ë¥˜ì¤‘ì¸ Hit ? •ë³?
    struct FPendingHit
    {
        FGameplayEffectSpecHandle SpecHandle;
        FROPHitResult HitResult;
        const FROPSkillHitRow* SkillHitRow = nullptr;

        float HitTime = 0.f;         // M0
        float QueryTime = 0.f;       // M1
        double AddedServerTime = 0.0;
    };

    // ?™•? •?•  ?ˆ˜ ?ˆ?Š” ?ˆ?Š¸ë¥? ë§ì?€ ?ˆœ?„œ??€ë¡? ?™•? •
    void ProcessPendingHits();

    // ?™•? • ê²°ê³¼ ?Œ?‹¨ : ?‚¬ë§? | ê¸°ì ˆ > ?šŒ?”¼ > ?¼?™?Š¸ ê°€?“œ > ê°€?“œ > ?”¼ê²?
    EROPPendingHitResult ResolvePendingHit(const FPendingHit& PendingHit) const;

    // ?™•? • : ?°ë¯¸ì?€ ?Š¤?™ ? ?š©
    void ConfirmPendingHit(const FPendingHit& PendingHit, bool bTimedOut, double ServerNow) const;

    // ?¼?™?Š¸ ê°€?“œ ?„±ê³? : ë§‰ì?€ ?”Œ? ˆ?´?–´(?†Œ?œ ?)?—ê²? ?“  ë¬´ê¸°?˜ FableGainOnPerfectGuardë§Œí¼ ?˜?´ë¸”ì„ ì±„ì?€
    void ApplyFableGainOnPerfectGuard(const FPendingHit& PendingHit) const;

    // ê³µê²©?ê°€ ê°€?“œ ê°ë„ ?•ˆ(? •ë©?)?— ?ˆ?Š”ì§€
    bool IsAttackerInGuardAngle(const FPendingHit& PendingHit) const;

    // ê°€?“œ ?„±ê³? : ?Š¤?ƒœë¯¸ë‚˜ ?°ë¯¸ì?€ -> ì¤„ì–´?“  HP ?°ë¯¸ì?€
    void ApplyGuardedHit(const FPendingHit& PendingHit) const;

    // ê°€?“œ ?Š¤?ƒœë¯¸ë‚˜ ?°ë¯¸ì?€ ? ?š© -> ? ?š©?•œ ?–‘ ë°˜í™˜
    float ApplyGuardStaminaDamage(const FPendingHit& PendingHit, float StaminaReduction) const;

    // ë°©ì–´ êµ¬ê°„ ê¸°ë¡ê³? ê°™ì?€ ê¸°ì?€?˜ ?˜„?¬ ?‹œê°?
    float GetDefenseTimeNow() const;

    // ?†Œ?œ  ?”Œ? ˆ?´?–´?˜ ?™•ë³? ì§€?—° (ì´?) -> ?›ê²? ? ‘?†?´ ?•„?‹ˆë©? 0
    float GetOwnerRoundTripTime() const;

    // ?´?¼?´?–¸?Š¸ ?´?™ ?‹œê°ì´ ?˜?Œ? ¤ì§? -> ë³´ê?€?•œ M0 | M1?„ ê°™ì?€ ?–‘ë§Œí¼ ëº?
    void OnClientMoveTimeStampReset(float ResetAmount);

    UROPCharacterMovementComponent* GetOwnerMovementComponent() const;

public:
    // ë³´ë¥˜ Hitê°€ ?™•? •?  ?•Œë§ˆë‹¤ ?•Œë¦? (?°ë¯¸ì?€ ? ?š© ?’¤)
    FOnPendingHitResolved OnPendingHitResolved;

private:
    TArray<FPendingHit> PendingHits;

    FDelegateHandle TimeStampResetHandle;

    // ë³´ë¥˜ ?ƒ?•œ (ì´?) -> ?™•ë³? ì§€?—°?´ ?´ë³´ë‹¤ ?¬ë©? ?´ ê°’ê¹Œì§€ë§? ë³´ì •
    UPROPERTY(EditDefaultsOnly, Category = "Pending Hit", meta = (ClampMin = "0.0", ClampMax = "0.5"))
    float MaxHoldTime = 0.2f;

    // ?¼?™?Š¸ ê°€?“œ ?˜?´ë¸? ì¶©ì „ GE (Instant, Fable AddBase, SetByCaller Data.Fable.Gain) -> ë¹„ì›Œ ?‘ë©? ì¶©ì „?•˜ì§€ ?•Š?Œ
    UPROPERTY(EditDefaultsOnly, Category = "Pending Hit|Fable")
    TSubclassOf<UGameplayEffect> FableGainEffectClass;

    // ê°€?“œ ê°ë„ : ? •ë©? ê¸°ì?€ ?•œìª? ê°ë„ (?›?‘ ê°’ì?€ ëª? ì°¾ìŒ -> 90?„ë¡? ?‹œ?‘)
    UPROPERTY(EditDefaultsOnly, Category = "Pending Hit|Guard", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg"))
    float GuardHalfAngle = 90.0f;

    // ê°€?“œ ?Š¤?ƒœë¯¸ë‚˜ ?°ë¯¸ì?€ ê¸°ì?€ê°? (?„?‹œ) : ?›?‘??€ ëª¬ìŠ¤?„°ë§ˆë‹¤ ?‹¤ë¦? (30?´ ê°€?¥ ë§ìŒ)
    UPROPERTY(EditDefaultsOnly, Category = "Pending Hit|Guard", meta = (ClampMin = "0.0"))
    float GuardStaminaDamageBase = 30.0f;

    // ?Š¤?ƒœë¯¸ë‚˜ ?†Œëª? GE (Instant, SetByCaller Data.Stat.Player.Stamina) -> GE_ComboStaminaCost
    UPROPERTY(EditDefaultsOnly, Category = "Pending Hit|Guard")
    TSubclassOf<UGameplayEffect> GuardStaminaCostEffectClass;
};
