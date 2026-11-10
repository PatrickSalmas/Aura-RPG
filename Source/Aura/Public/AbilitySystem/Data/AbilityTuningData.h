#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "ScalableFloat.h"
#include "AbilityTuningData.generated.h"

USTRUCT(BlueprintType)
struct FAbilityTuningRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	FScalableFloat Damage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	FScalableFloat ManaCost;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Core")
	FScalableFloat Cooldown;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procs")
	FScalableFloat DebuffChance;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debuff")
	FScalableFloat DebuffDamage;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debuff")
	FScalableFloat DebuffDuration;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Debuff")
	FScalableFloat DebuffFrequency;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reactive Status")
	FScalableFloat ReactiveStatusChance;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reactive Status")
	FScalableFloat ReactiveStatusDamage;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reactive Status")
	FScalableFloat ReactiveStatusDuration;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reactive Status")
	FScalableFloat ReactiveStatusFrequency;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reactive Status")
	FScalableFloat ReactiveStatusCriticalDamageEffectiveness = FScalableFloat(0.5f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procs")
	FScalableFloat KnockbackChance;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procs")
	FScalableFloat StunChance;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Procs")
	FScalableFloat SlowChance;
};