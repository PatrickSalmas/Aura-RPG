#include "AbilitySystem/ExecCalc/ExecCalc_PeriodicDamage.h"

#include "AuraGameplayTags.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "GameplayEffect.h"

struct FAuraPeriodicDamageStatics
{
    DECLARE_ATTRIBUTE_CAPTUREDEF(CriticalHitChance);
    DECLARE_ATTRIBUTE_CAPTUREDEF(CriticalHitDamage);

    FAuraPeriodicDamageStatics()
    {
        DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, CriticalHitChance, Source, false);
        DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, CriticalHitDamage, Source, false);
    }
};

static const FAuraPeriodicDamageStatics& PeriodicDamageStatics()
{
    static FAuraPeriodicDamageStatics Statics;
    return Statics;
}

UExecCalc_PeriodicDamage::UExecCalc_PeriodicDamage()
{
    RelevantAttributesToCapture.Add(PeriodicDamageStatics().CriticalHitChanceDef);
    RelevantAttributesToCapture.Add(PeriodicDamageStatics().CriticalHitDamageDef);
}

void UExecCalc_PeriodicDamage::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
    FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
    const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
    FGameplayEffectContextHandle EffectContextHandle = Spec.GetContext();

    // Reset the result each tick because the periodic effect reuses its context.
    UAuraAbilitySystemLibrary::SetIsCriticalHit(EffectContextHandle, false);

    const float BaseDamage = Spec.GetSetByCallerMagnitude(FAuraGameplayTags::Get().ReactiveStatus_Damage, false, 0.f);
    if (!FMath::IsFinite(BaseDamage) || BaseDamage <= 0.f)
    {
        return;
    }

    FAggregatorEvaluateParameters EvaluationParameters;
    EvaluationParameters.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
    EvaluationParameters.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

    float SourceCriticalHitChance = 0.f;
    ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(
        PeriodicDamageStatics().CriticalHitChanceDef, EvaluationParameters, SourceCriticalHitChance);

    const bool bCriticalHit = UAuraAbilitySystemLibrary::RollCriticalHit(SourceCriticalHitChance);
    UAuraAbilitySystemLibrary::SetIsCriticalHit(EffectContextHandle, bCriticalHit);

    float Damage = BaseDamage;

    if (bCriticalHit)
    {
        float SourceCriticalHitDamage = 0.f;
        ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(
            PeriodicDamageStatics().CriticalHitDamageDef, EvaluationParameters, SourceCriticalHitDamage);

        SourceCriticalHitDamage = FMath::Max(SourceCriticalHitDamage, 0.f);

        // Provisional alpha value. Scales the additional damage awarded by a crit.
        const FGameplayTag EffectivenessTag = FAuraGameplayTags::Get().Damage_CriticalDamageEffectiveness;
        const float CriticalDamageEffectiveness = FMath::Clamp(Spec.GetSetByCallerMagnitude(EffectivenessTag, false, 0.5f), 0.f, 1.f);
        Damage += CriticalDamageEffectiveness * (BaseDamage + SourceCriticalHitDamage);
    }

    OutExecutionOutput.AddOutputModifier(
        FGameplayModifierEvaluatedData(UAuraAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, Damage));
}