// Copyright Salmas Corporation


#include "AbilitySystem/ExecCalc/ExecCalc_Damage.h"

#include "AbilitySystemComponent.h"
#include "AuraAbilityTypes.h"
#include "AuraGameplayTags.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "AbilitySystem/Data/CharacterClassInfo.h"
#include "Character/AuraCharacterBase.h"
#include "Interaction/CombatInterface.h"
#include "Kismet/GameplayStatics.h"

struct AuraDamageStatics
{
	DECLARE_ATTRIBUTE_CAPTUREDEF(Armor);
	DECLARE_ATTRIBUTE_CAPTUREDEF(ArmorPenetration);	
	DECLARE_ATTRIBUTE_CAPTUREDEF(BlockChance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(CriticalHitChance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(CriticalHitResistance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(CriticalHitDamage);
	
	DECLARE_ATTRIBUTE_CAPTUREDEF(FireResistance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(LightningResistance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(ArcaneResistance);
	DECLARE_ATTRIBUTE_CAPTUREDEF(PhysicalResistance);
	
	TMap<FGameplayTag, FGameplayEffectAttributeCaptureDefinition> TagsToCaptureDefs;
	AuraDamageStatics()
	{
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, Armor, Target, false);		
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, BlockChance, Target, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, CriticalHitResistance, Target, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, ArmorPenetration, Source, false);		
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, CriticalHitChance, Source, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, CriticalHitDamage, Source, false);
		
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, FireResistance, Source, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, LightningResistance, Source, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, ArcaneResistance, Source, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UAuraAttributeSet, PhysicalResistance, Source, false);
	}
};

static const AuraDamageStatics& DamageStatics()
{
	static AuraDamageStatics DStatics;
	return DStatics;
}

UExecCalc_Damage::UExecCalc_Damage()
{
	RelevantAttributesToCapture.Add(DamageStatics().ArmorDef);
	RelevantAttributesToCapture.Add(DamageStatics().BlockChanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().ArmorPenetrationDef);
	RelevantAttributesToCapture.Add(DamageStatics().CriticalHitChanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().CriticalHitResistanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().CriticalHitDamageDef);
	
	RelevantAttributesToCapture.Add(DamageStatics().FireResistanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().LightningResistanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().ArcaneResistanceDef);
	RelevantAttributesToCapture.Add(DamageStatics().PhysicalResistanceDef);
}

void UExecCalc_Damage::DetermineDebuff(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
                                       const FGameplayEffectSpec& Spec,
                                       FAggregatorEvaluateParameters EvaluationParameters,
                                       const TMap<FGameplayTag, FGameplayEffectAttributeCaptureDefinition>&
                                       InTagsToDefs) const
{
	FGameplayEffectContextHandle EffectContextHandle = Spec.GetContext();
	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();
	for (TTuple<FGameplayTag, FGameplayTag> Pair : GameplayTags.DamageTypesToDebuffs)
	{
		const FGameplayTag& DamageType = Pair.Key;
		const FGameplayTag& DebuffType = Pair.Value;
		const float TypeDamage = Spec.GetSetByCallerMagnitude(DamageType, false, -1.f);
		if (TypeDamage > -.5f) // .5 padding for floating point imprecision
		{
			// Determine if there was a successful debuff
			const float SourceDebuffChance = Spec.GetSetByCallerMagnitude(GameplayTags.Debuff_Chance, false, -1.f);

			float TargetDebuffResistance = 0.f;
			if (GameplayTags.DamageTypesToResistances.Contains(DamageType))
			{
				const FGameplayTag& ResistanceTag = GameplayTags.DamageTypesToResistances[DamageType];
				ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(InTagsToDefs[ResistanceTag],
				                                                           EvaluationParameters, TargetDebuffResistance);
			}
			TargetDebuffResistance = FMath::Max<float>(TargetDebuffResistance, 0.f);
			const float EffectiveDebuffChance = FMath::Clamp(SourceDebuffChance * (100.f - TargetDebuffResistance) / 100.f,
										0.f,100.f);

			const bool bDebuff =FMath::FRandRange(0.f, 100.f) < EffectiveDebuffChance;
			if (bDebuff)
			{
				UAuraAbilitySystemLibrary::SetIsSuccessfulDebuff(EffectContextHandle, bDebuff);
				UAuraAbilitySystemLibrary::SetDamageType(EffectContextHandle, DamageType);

				const float DebuffDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Debuff_Damage, false, -1.f);
				const float DebuffDuration = Spec.GetSetByCallerMagnitude(GameplayTags.Debuff_Duration, false, -1.f);
				const float DebuffFrequency = Spec.GetSetByCallerMagnitude(GameplayTags.Debuff_Frequency, false, -1.f);
				
				UAuraAbilitySystemLibrary::SetDebuffDamage(EffectContextHandle, DebuffDamage);
				UAuraAbilitySystemLibrary::SetDebuffDuration(EffectContextHandle, DebuffDuration);
				UAuraAbilitySystemLibrary::SetDebuffFrequency(EffectContextHandle, DebuffFrequency);
			}
		}
	}
}

void UExecCalc_Damage::DetermineReactiveStatus(const FGameplayEffectCustomExecutionParameters& ExecutionParams, const FGameplayEffectSpec& Spec) const
{
    if (!UAuraAbilitySystemLibrary::GetCanApplyReactionStatus(Spec.GetContext()))
    {
        return;
    }

    const UAbilitySystemComponent* SourceASC = ExecutionParams.GetSourceAbilitySystemComponent();

    if (!SourceASC)
    {
        return;
    }

    FGameplayEffectContextHandle EffectContextHandle = Spec.GetContext();
    const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();

    const float LightningDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_Lightning, false, -1.f);
    const float FireDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_Fire, false, -1.f);

    float ArcaneDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_Arcane, false, -1.f);

    if (ArcaneDamage <= -1.f)
    {
        ArcaneDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_ArcaneSlow50, false, -1.f);
    }

    if (ArcaneDamage <= -1.f)
    {
        ArcaneDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_ArcaneSlow75, false, -1.f);
    }

    if (ArcaneDamage <= -1.f)
    {
        ArcaneDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_ArcaneImmobilize, false, -1.f);
    }

    FGameplayTag ReactiveDamageType;

    if (LightningDamage > 0.f)
    {
        ReactiveDamageType = GameplayTags.Damage_Lightning;
    }
    else if (FireDamage > 0.f)
    {
        ReactiveDamageType = GameplayTags.Damage_Fire;
    }
    else if (ArcaneDamage > 0.f)
    {
        ReactiveDamageType = GameplayTags.Damage_Arcane;
    }

    if (!ReactiveDamageType.IsValid())
    {
        return;
    }

    const FGameplayTag* ReactiveStatus = GameplayTags.DamageTypesToReactiveStatuses.Find(ReactiveDamageType);

    if (!ReactiveStatus)
    {
        UE_LOG(LogTemp, Error, TEXT("DetermineReactiveStatus: No Reactive Status mapped to damage type %s."), *ReactiveDamageType.ToString());
        return;
    }

    const FGameplayTag* RequiredMastery = GameplayTags.ReactiveStatusesToMasteries.Find(*ReactiveStatus);

    if (!RequiredMastery)
    {
        UE_LOG(LogTemp, Error, TEXT("DetermineReactiveStatus: No mastery mapped to Reactive Status %s."), *ReactiveStatus->ToString());
        return;
    }

    if (!SourceASC->HasMatchingGameplayTag(*RequiredMastery))
    {
        return;
    }

    const float ApplyReactiveStatusChance = Spec.GetSetByCallerMagnitude(GameplayTags.ReactiveStatus_Chance, false, 0.f);
    const bool bApplyReactiveStatus = FMath::FRandRange(0.f, 100.f) < FMath::Clamp(ApplyReactiveStatusChance, 0.f, 100.f);

    if (!bApplyReactiveStatus)
    {
        return;
    }

    const float ReactiveStatusDamage = Spec.GetSetByCallerMagnitude(GameplayTags.ReactiveStatus_Damage, false, -1.f);
    const float ReactiveStatusDuration = Spec.GetSetByCallerMagnitude(GameplayTags.ReactiveStatus_Duration, false, -1.f);
    const float ReactiveStatusFrequency = Spec.GetSetByCallerMagnitude(GameplayTags.ReactiveStatus_Frequency, false, -1.f);

    UAuraAbilitySystemLibrary::SetReactiveStatusDamage(EffectContextHandle, ReactiveStatusDamage);
    UAuraAbilitySystemLibrary::SetReactiveStatusDuration(EffectContextHandle, ReactiveStatusDuration);
    UAuraAbilitySystemLibrary::SetReactiveStatusFrequency(EffectContextHandle, ReactiveStatusFrequency);
    UAuraAbilitySystemLibrary::SetDamageType(EffectContextHandle, ReactiveDamageType);
    UAuraAbilitySystemLibrary::SetSuccessfulReactiveStatus(EffectContextHandle, *ReactiveStatus);
    UAuraAbilitySystemLibrary::SetIsSuccessfulReactiveStatus(EffectContextHandle, true);
}

void UExecCalc_Damage::DetermineReaction(const FGameplayEffectCustomExecutionParameters& ExecutionParams, const FGameplayEffectSpec& Spec) const
{
    if (!UAuraAbilitySystemLibrary::GetCanTriggerReaction(Spec.GetContext()))
    {
        return;
    }

    const UAbilitySystemComponent* SourceASC = ExecutionParams.GetSourceAbilitySystemComponent();
    const UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();

    if (!SourceASC || !TargetASC)
    {
        return;
    }

    const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();

    const bool bHasCharged = TargetASC->HasMatchingGameplayTag(GameplayTags.ReactiveStatus_Charged);
    const bool bHasBurning = TargetASC->HasMatchingGameplayTag(GameplayTags.ReactiveStatus_Burning);
    const bool bHasUnstable = TargetASC->HasMatchingGameplayTag(GameplayTags.ReactiveStatus_Unstable);

    if (!bHasCharged && !bHasBurning && !bHasUnstable)
    {
        return;
    }

    const float FireDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_Fire, false, -1.f);
    const float LightningDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_Lightning, false, -1.f);

    float ArcaneDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_Arcane, false, -1.f);

    if (ArcaneDamage <= -1.f)
    {
        ArcaneDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_ArcaneSlow50, false, -1.f);
    }

    if (ArcaneDamage <= -1.f)
    {
        ArcaneDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_ArcaneSlow75, false, -1.f);
    }

    if (ArcaneDamage <= -1.f)
    {
        ArcaneDamage = Spec.GetSetByCallerMagnitude(GameplayTags.Damage_ArcaneImmobilize, false, -1.f);
    }

    FGameplayTag TriggeredReaction;
    FGameplayTag ReactionToConsume;

    if (bHasCharged)
    {
        ReactionToConsume = GameplayTags.ReactiveStatus_Charged;

        if (FireDamage > 0.f)
        {
            TriggeredReaction = GameplayTags.Reaction_FireOnCharged;
        }
        else if (ArcaneDamage > 0.f)
        {
            TriggeredReaction = GameplayTags.Reaction_ArcaneOnCharged;
        }
        else if (LightningDamage > 0.f)
        {
            TriggeredReaction = GameplayTags.Reaction_LightningOnCharged;
        }
    }
    else if (bHasBurning)
    {
        ReactionToConsume = GameplayTags.ReactiveStatus_Burning;

        if (FireDamage > 0.f)
        {
            TriggeredReaction = GameplayTags.Reaction_FireOnBurning;
        }
        else if (LightningDamage > 0.f)
        {
            TriggeredReaction = GameplayTags.Reaction_LightningOnBurning;
        }
        else if (ArcaneDamage > 0.f)
        {
            TriggeredReaction = GameplayTags.Reaction_ArcaneOnBurning;
        }
    }
    else if (bHasUnstable)
    {
        ReactionToConsume = GameplayTags.ReactiveStatus_Unstable;

        if (FireDamage > 0.f)
        {
            TriggeredReaction = GameplayTags.Reaction_FireOnUnstable;
        }
        else if (LightningDamage > 0.f)
        {
            TriggeredReaction = GameplayTags.Reaction_LightningOnUnstable;
        }
        else if (ArcaneDamage > 0.f)
        {
            TriggeredReaction = GameplayTags.Reaction_ArcaneOnUnstable;
        }
    }

    if (!TriggeredReaction.IsValid() || !ReactionToConsume.IsValid())
    {
        return;
    }

    const FGameplayTag* RequiredReactionUnlock = GameplayTags.ReactionsToUnlocks.Find(TriggeredReaction);

    if (!RequiredReactionUnlock)
    {
        UE_LOG(LogTemp, Error, TEXT("DetermineReaction: No unlock mapped to reaction %s."), *TriggeredReaction.ToString());
        return;
    }

    if (!SourceASC->HasMatchingGameplayTag(*RequiredReactionUnlock))
    {
        return;
    }

    FGameplayEffectContextHandle ContextHandle = Spec.GetContext();
    const FGameplayEffectContext* RawContext = ContextHandle.Get();

    if (!RawContext)
    {
        UE_LOG(LogTemp, Error, TEXT("DetermineReaction: Effect context is null."));
        return;
    }

    const UScriptStruct* ActualContextStruct = RawContext->GetScriptStruct();

    if (ActualContextStruct != FAuraGameplayEffectContext::StaticStruct())
    {
        UE_LOG(LogTemp, Error, TEXT("DetermineReaction: Wrong context type. Actual=%s Expected=%s"), *GetNameSafe(ActualContextStruct), *GetNameSafe(FAuraGameplayEffectContext::StaticStruct()));
        return;
    }

    UAuraAbilitySystemLibrary::SetTriggeredReaction(ContextHandle, TriggeredReaction);
    UAuraAbilitySystemLibrary::SetReactiveStatusToConsume(ContextHandle, ReactionToConsume);
}

// void UExecCalc_Damage::DetermineStun(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
// 	const FGameplayEffectSpec& Spec, FAggregatorEvaluateParameters EvaluationParameters) const
// {
// 	FGameplayEffectContextHandle EffectContextHandle = Spec.GetContext();
// 	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();
// 	const float SourceStunChance = Spec.GetSetByCallerMagnitude(GameplayTags.Stun_Chance, false, -1.f);
// 	const bool bStun = FMath::RandRange(1, 100) < SourceStunChance;
// }

void UExecCalc_Damage::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams,
                                              FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	TMap<FGameplayTag, FGameplayEffectAttributeCaptureDefinition> TagsToCaptureDefs;
	const FAuraGameplayTags& Tags = FAuraGameplayTags::Get();
	TagsToCaptureDefs.Add(Tags.Attributes_Secondary_Armor, DamageStatics().ArmorDef);
	TagsToCaptureDefs.Add(Tags.Attributes_Secondary_BlockChance, DamageStatics().BlockChanceDef);
	TagsToCaptureDefs.Add(Tags.Attributes_Secondary_ArmorPenetration, DamageStatics().ArmorDef);
	TagsToCaptureDefs.Add(Tags.Attributes_Secondary_CriticalHitChance, DamageStatics().CriticalHitChanceDef);
	TagsToCaptureDefs.Add(Tags.Attributes_Secondary_CriticalHitDamage, DamageStatics().CriticalHitDamageDef);
	TagsToCaptureDefs.Add(Tags.Attributes_Secondary_CriticalHitResistance, DamageStatics().CriticalHitResistanceDef);

	TagsToCaptureDefs.Add(Tags.Attributes_Resistance_Fire, DamageStatics().FireResistanceDef);
	TagsToCaptureDefs.Add(Tags.Attributes_Resistance_Arcane, DamageStatics().ArcaneResistanceDef);
	TagsToCaptureDefs.Add(Tags.Attributes_Resistance_Lightning, DamageStatics().LightningResistanceDef);
	TagsToCaptureDefs.Add(Tags.Attributes_Resistance_Physical, DamageStatics().PhysicalResistanceDef);
	
	const UAbilitySystemComponent* SourceASC = ExecutionParams.GetSourceAbilitySystemComponent();
	const UAbilitySystemComponent* TargetASC = ExecutionParams.GetTargetAbilitySystemComponent();

	AActor* SourceAvatar = SourceASC ? SourceASC->GetAvatarActor() : nullptr;
	AActor* TargetAvatar = TargetASC ? TargetASC->GetAvatarActor() : nullptr;

	int32 SourcePlayerLevel = 1;
	if (SourceAvatar->Implements<UCombatInterface>())
	{
		SourcePlayerLevel =	ICombatInterface::Execute_GetPlayerLevel(SourceAvatar);
	}

	int32 TargetPlayerLevel = 1;
	if (TargetAvatar == nullptr) return;
	if (TargetAvatar->Implements<UCombatInterface>())
	{
		TargetPlayerLevel = ICombatInterface::Execute_GetPlayerLevel(TargetAvatar);
	}
	
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	FGameplayEffectContextHandle EffectContextHandle = Spec.GetContext();

	const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	const FGameplayTagContainer* TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();
	FAggregatorEvaluateParameters EvaluationParameters;
	EvaluationParameters.SourceTags = SourceTags;
	EvaluationParameters.TargetTags = TargetTags;

	DetermineReaction(ExecutionParams, Spec);
	
	//DetermineReactiveStatus
	DetermineReactiveStatus(ExecutionParams, Spec);
	
	// Debuff
	DetermineDebuff(ExecutionParams, Spec, EvaluationParameters, TagsToCaptureDefs);
	
	// Get Damage Set by Caller Magnitude
	float Damage = 0.f;
	for (const auto& Pair : FAuraGameplayTags::Get().DamageTypesToResistances)
	{
		const FGameplayTag DamageTag = Pair.Key;
		const FGameplayTag ResistanceTag = Pair.Value;
		
		checkf(TagsToCaptureDefs.Contains(ResistanceTag),
		       TEXT("TagsToCaptureDefs doesn't contain Tag: [%s] in ExecCalc_Damage"), *ResistanceTag.ToString())
		const FGameplayEffectAttributeCaptureDefinition CaptureDef = TagsToCaptureDefs[ResistanceTag];
		
		float DamageTypeValue = Spec.GetSetByCallerMagnitude(Pair.Key, false);
		if (DamageTypeValue <= 0.f)
		{
			continue;
		}

		float Resistance = 0.f;
		ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(CaptureDef, EvaluationParameters, Resistance);
		Resistance = FMath::Clamp(Resistance, 0.f, 100.f);

		DamageTypeValue *= ( 100.f - Resistance ) / 100.f;

		if (UAuraAbilitySystemLibrary::IsRadialDamage(EffectContextHandle))
		{
			// 1. override TakeDamage in AuraCharacterBase.  *
			// 2. Create delegate OnDamageDelegate, broadcast damage in TakeDamage  *
			// 3. Bind lambda to OnDamageDelegate on the Victim here   *
			// 4. Call UGameplayStatics::ApplyRadialDamageWithFalloff to cause damage (this will result in TakeDamage being call
			//		on the Victim, which will then broadcast OnDamageDelegate)   *
			// 5. In Lambda, set DamageTypeValue to the damage received from the broadcast   *

			if(ICombatInterface* CombatInterface = Cast<ICombatInterface>(TargetAvatar))
			{
				CombatInterface->GetOnDamageSignature().AddLambda([&](float DamageAmount)
				{
					DamageTypeValue = DamageAmount;
				});
			}
			UGameplayStatics::ApplyRadialDamageWithFalloff(TargetAvatar, DamageTypeValue, 0,
			                                               UAuraAbilitySystemLibrary::GetRadialDamageOrigin(
				                                               EffectContextHandle),
			                                               UAuraAbilitySystemLibrary::GetRadialDamageInnerRadius(
				                                               EffectContextHandle),
			                                               UAuraAbilitySystemLibrary::GetRadialDamageOuterRadius(
				                                               EffectContextHandle), 1.f, UDamageType::StaticClass(),
			                                               TArray<AActor*>(), SourceAvatar, nullptr);
		}
		
		Damage += DamageTypeValue;
	}
	
	// Capture BlockChance on Target, and determine if there was a successful block
	float TargetBlockChance = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().BlockChanceDef, EvaluationParameters, TargetBlockChance);
	TargetBlockChance = FMath::Max<float>(TargetBlockChance, 0.0f);
	
	const bool bBlocked = FMath::RandRange(1, 100) < TargetBlockChance;
	
	UAuraAbilitySystemLibrary::SetIsBlockedHit(EffectContextHandle, bBlocked);
	
	// If Block, halve the damage.
	Damage = bBlocked ? Damage / 2.f : Damage;

	float TargetArmor = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().ArmorDef, EvaluationParameters, TargetArmor);
	TargetArmor = FMath::Max<float>(TargetArmor, 0.0f);

	float SourceArmorPenetration = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().ArmorPenetrationDef, EvaluationParameters, SourceArmorPenetration);
	SourceArmorPenetration = FMath::Max<float>(SourceArmorPenetration, 0.0f);

	const UCharacterClassInfo* CharacterClassInfo = UAuraAbilitySystemLibrary::GetCharacterClassInfo(SourceAvatar);
	// TODO: Should check if CharacterClassInfo is not null. Or perhaps additionally, this code probably shouldn't run
	// at all if the Character is dead
	const FRealCurve* ArmorPenetrationCurve = CharacterClassInfo->DamageCalculationCoefficients->FindCurve(FName("ArmorPenetration"), FString());
	const float ArmorPenetrationCoefficient = ArmorPenetrationCurve->Eval(SourcePlayerLevel);
	
	// ArmorPenetration ignores a percentage of the Target's Armor
	const float EffectiveArmor = TargetArmor * (100 - SourceArmorPenetration * ArmorPenetrationCoefficient) / 100.0f;

	const FRealCurve* EffectiveArmorCurve = CharacterClassInfo->DamageCalculationCoefficients->FindCurve(FName("EffectiveArmor"), FString());
	const float EffectiveArmorCoefficient = EffectiveArmorCurve->Eval(TargetPlayerLevel);
	// Armor ignores a percentage of incoming damage
	Damage *=  (100 - EffectiveArmor * EffectiveArmorCoefficient) / 100.0f;

	float SourceCriticalHitChance = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().CriticalHitChanceDef, EvaluationParameters, SourceCriticalHitChance);

	UAuraAbilitySystemComponent* SourceAuraASC = Cast<UAuraAbilitySystemComponent>(ExecutionParams.GetSourceAbilitySystemComponent());

	const bool bForesightEligible = Spec.GetSetByCallerMagnitude(Tags.Damage_ForesightEligible, false, 0.f) > 0.5f;
	const bool bCanUseForesight = bForesightEligible && SourceAuraASC != nullptr && Damage > 0.f;

	const float ForesightBonus = bCanUseForesight ? SourceAuraASC->GetForesightCriticalHitChanceBonus() : 0.f;
	const float EffectiveCriticalHitChance = FMath::Clamp(SourceCriticalHitChance + ForesightBonus, 0.f, 100.f);

	const bool bCriticalHit = UAuraAbilitySystemLibrary::RollCriticalHit(EffectiveCriticalHitChance);

	UE_LOG(LogTemp, Warning, TEXT("Foresight crit: Source=%s Eligible=%s Natural=%.1f Bonus=%.1f Final=%.1f Critical=%s"),
		*GetNameSafe(SourceAvatar), bCanUseForesight ? TEXT("true") : TEXT("false"),
		SourceCriticalHitChance, ForesightBonus, EffectiveCriticalHitChance, bCriticalHit ? TEXT("true") : TEXT("false"));

	if (bCriticalHit && bCanUseForesight)
	{
		SourceAuraASC->ConsumeForesightStack();
	}

	float SourceCriticalHitDamage = 0.f;
	if (Damage > 0)
	{
		ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().CriticalHitDamageDef, EvaluationParameters, SourceCriticalHitDamage);
		SourceCriticalHitDamage = FMath::Max<float>(SourceCriticalHitDamage, 0.f);
	}


	UAuraAbilitySystemLibrary::SetIsCriticalHit(EffectContextHandle, bCriticalHit);

	const FGameplayTag EffectivenessTag = FAuraGameplayTags::Get().Damage_CriticalDamageEffectiveness;
	const float CriticalDamageEffectiveness = FMath::Clamp(Spec.GetSetByCallerMagnitude(EffectivenessTag, false, 1.f), 0.f, 1.f);

	if (bCriticalHit)
	{
		Damage += CriticalDamageEffectiveness * (Damage + SourceCriticalHitDamage);
	}
	
	const FGameplayModifierEvaluatedData EvaluatedData(UAuraAttributeSet::GetIncomingDamageAttribute(), EGameplayModOp::Additive, Damage);
	OutExecutionOutput.AddOutputModifier(EvaluatedData);
}
