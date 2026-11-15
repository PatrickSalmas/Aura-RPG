// Copyright Salmas Corporation

#pragma once

#include "CoreMinimal.h"
#include "AuraAbilityTypes.h"
#include "AbilitySystem/Abilities/AuraGameplayAbility.h"
#include "AbilitySystem/Data/AbilityTuningData.h"
#include "Interaction/CombatInterface.h"
#include "AuraDamageGameplayAbility.generated.h"

/**
 * 
 */
UCLASS()
class AURA_API UAuraDamageGameplayAbility : public UAuraGameplayAbility
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable)
	void CauseDamage(AActor* TargetActor);

	UFUNCTION(BlueprintPure)
	FDamageEffectParams MakeDamageEffectParamsFromClassDefaults(
		AActor* TargetActor = nullptr,
		FVector InRadialDamageOrigin = FVector::ZeroVector,
		bool bOverrideKnockbackDirection = false,
		FVector KnockBackDirectionOverride = FVector::ZeroVector,
		bool bOverrideDeathImpulse = false,
		FVector DeathImpulseDirectionOverride = FVector::ZeroVector,
		bool bOverridePitch = false,
		float PitchOverride = 0.f,
		float DebuffDurationOverride = 0.f) const;

	UFUNCTION(BlueprintPure)
	float GetDamageAtLevel() const;
	
	UFUNCTION(BlueprintCallable, Category = "Ground Trace")
	bool GetGroundLocationFromTarget(const FVector& TargetLocation, FVector& OutGroundLocation, 
			AActor* ActorToIgnore = nullptr) const;
	
	// This version makes it so the returned ground location won't be on top of an enemy. It will find
	// the nearest valid ground location if the target happens to be on an enemy
	UFUNCTION(BlueprintCallable, Category = "Targeting")
	bool GetNearestValidGroundLocationFromTarget(const FVector& MouseHitLocation, AActor* MouseHitActor,
		FVector& OutGroundLocation, FVector& OutTeleportLocation, float ExtraDistanceFromTarget = 90.f) const;
	
protected:
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	FGameplayTag DamageType;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	FScalableFloat Damage;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CriticalDamageEffectiveness = 1.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	bool bCanApplySchoolDebuff = true;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	bool bCanApplyReactionStatus = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	bool bCanTriggerReaction = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	float SchoolDebuffChance = 0.0f;


	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float DebuffChance = 20.f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float DebuffDamage = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float DebuffFrequency = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float DebuffDuration = 5.f;
	
	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float ReactiveStatusChance = 10.f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float DeathImpulseMagnitude = 60.f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float KnockBackChance = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	float KnockBackImpulseMagnitude = 1000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Damage")
	bool bIsRadialDamage = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	float RadialDamageInnerRadius = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	float RadialDamageOuterRadius = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	bool bShouldHitReact = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage|Foresight")
	bool bCanUseForesight = false;
	
	UFUNCTION(BlueprintPure)
	FTaggedMontage GetRandomTaggedMontageFromArray(const TArray<FTaggedMontage>& TaggedMontages);
	
	float GetDebuffChanceAtLevel() const;
	float GetDebuffDamageAtLevel() const;
	float GetDebuffDurationAtLevel() const;
	float GetDebuffFrequencyAtLevel() const;
	float GetReactiveStatusChanceAtLevel() const;
	float GetReactiveStatusDamageAtLevel() const;
	float GetReactiveStatusCriticalDamageEffectivenessAtLevel() const;
	float GetReactiveStatusDurationAtLevel() const;
	float GetReactiveStatusFrequencyAtLevel() const;
	float GetKnockBackChanceAtLevel() const;
	float GetStunChanceAtLevel() const;
	// float GetSlowChanceAtLevel() const;
	
private:
	static bool IsValidTeleportGround(const FHitResult& Hit);
	
};
