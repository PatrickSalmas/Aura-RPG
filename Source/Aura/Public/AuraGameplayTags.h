// Copyright Salmas Coporation

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

/**
 * AuraGameplayTags
 *
 * Singleton containing native Gameplay Tags
 */

struct FAuraGameplayTags
{
public:
	static const FAuraGameplayTags& Get() { return GameplayTags; }
	static void InitializeNativeGameplayTags();

	FGameplayTag Actor_Player;
	FGameplayTag Actor_Enemy;
	
	FGameplayTag Attributes_Primary_Strength;
	FGameplayTag Attributes_Primary_Intelligence;
	FGameplayTag Attributes_Primary_Resilience;
	FGameplayTag Attributes_Primary_Vigor;
	
	FGameplayTag Attributes_Secondary_Armor;
	FGameplayTag Attributes_Secondary_ArmorPenetration;
	FGameplayTag Attributes_Secondary_BlockChance;
	FGameplayTag Attributes_Secondary_CriticalHitChance;
	FGameplayTag Attributes_Secondary_CriticalHitDamage;
	FGameplayTag Attributes_Secondary_CriticalHitResistance;
	FGameplayTag Attributes_Secondary_HealthRegeneration;
	FGameplayTag Attributes_Secondary_ManaRegeneration;
	FGameplayTag Attributes_Secondary_MaxHealth;
	FGameplayTag Attributes_Secondary_MaxMana;
	
	FGameplayTag Attributes_Meta_IncomingXP;
	
	FGameplayTag InputTag_LMB;
	FGameplayTag InputTag_RMB;
	FGameplayTag InputTag_1;
	FGameplayTag InputTag_2;
	FGameplayTag InputTag_3;
	FGameplayTag InputTag_4;
	FGameplayTag InputTag_PassiveAbility_1;
	FGameplayTag InputTag_PassiveAbility_2;
	
	FGameplayTag InputTag_Ability_1;
	FGameplayTag InputTag_Ability_2;
	FGameplayTag InputTag_Ability_3;
	FGameplayTag InputTag_Ability_4;
	FGameplayTag InputTag_Ability_5;
	FGameplayTag InputTag_Ability_6;

	FGameplayTag Damage;
	FGameplayTag Damage_Fire;
	FGameplayTag Damage_Lightning;
	FGameplayTag Damage_Arcane;
	FGameplayTag Damage_ArcaneFire;
	FGameplayTag Damage_ArcaneImmobilize;
	FGameplayTag Damage_ArcaneSlow50;
	FGameplayTag Damage_ArcaneSlow75;
	FGameplayTag Damage_Physical;
	FGameplayTag Damage_CriticalDamageEffectiveness;
	FGameplayTag Damage_ForesightEligible;

	FGameplayTag Attributes_Resistance_Fire;
	FGameplayTag Attributes_Resistance_Lightning;
	FGameplayTag Attributes_Resistance_Arcane;
	FGameplayTag Attributes_Resistance_Physical;

	FGameplayTag Buff_ResonantCharge;
	
	FGameplayTag Debuff_Burn;
	FGameplayTag Debuff_Stun;
	FGameplayTag Debuff_Charged;
	FGameplayTag Debuff_Burning;
	FGameplayTag Debuff_Unstable;
	FGameplayTag Debuff_Exploitable;
	FGameplayTag Debuff_Immobilize;
	FGameplayTag Debuff_Slow50;
	FGameplayTag Debuff_Slow75;
	FGameplayTag Debuff_Knockback;
	FGameplayTag Debuff_Arcane;
	FGameplayTag Debuff_ArcaneFire;
	FGameplayTag Debuff_Physical;

	FGameplayTag Debuff_Chance;
	FGameplayTag Debuff_Damage;
	FGameplayTag Debuff_Duration;
	FGameplayTag Debuff_Frequency;
	
	FGameplayTag ReactiveStatus_Chance;
	FGameplayTag ReactiveStatus_Damage;
	FGameplayTag ReactiveStatus_Duration;
	FGameplayTag ReactiveStatus_Frequency;
	FGameplayTag ReactiveStatus_CriticalDamageEffectiveness;
	
	FGameplayTag ReactiveStatus_Burning;
	FGameplayTag ReactiveStatus_Unstable;
	FGameplayTag ReactiveStatus_Charged;
	
	FGameplayTag Reaction_FireOnCharged;
	FGameplayTag Reaction_ArcaneOnCharged;
	FGameplayTag Reaction_LightningOnCharged;
	FGameplayTag Reaction_FireOnBurning;
	FGameplayTag Reaction_LightningOnBurning;
	FGameplayTag Reaction_ArcaneOnBurning;
	FGameplayTag Reaction_FireOnUnstable;
	FGameplayTag Reaction_LightningOnUnstable;
	FGameplayTag Reaction_ArcaneOnUnstable;
	
	FGameplayTag Progression_Selection_StartingSpell;
	FGameplayTag Progression_Selection_AOESpell;
	FGameplayTag Progression_Selection_ReactiveMastery;
	
	FGameplayTag Progression_Mastery_Burning;
	FGameplayTag Progression_Mastery_Charged;
	FGameplayTag Progression_Mastery_Unstable;
	
	FGameplayTag Progression_Completed_StartingSpell;
	FGameplayTag Progression_Completed_AOESpell;
	FGameplayTag Progression_Completed_ReactiveMastery;
	
	FGameplayTag Progression_Completed_ReactionUnlock;
	
	FGameplayTag Abilities_Fire;
	FGameplayTag Abilities_Lightning;
	FGameplayTag Abilities_Arcane;

	
	FGameplayTag Progression_Reaction_FireOnBurning;
	FGameplayTag Progression_Reaction_LightningOnBurning;
	FGameplayTag Progression_Reaction_ArcaneOnBurning;
	FGameplayTag Progression_Reaction_FireOnCharged;
	FGameplayTag Progression_Reaction_LightningOnCharged;
	FGameplayTag Progression_Reaction_ArcaneOnCharged;
	FGameplayTag Progression_Reaction_FireOnUnstable;
	FGameplayTag Progression_Reaction_LightningOnUnstable;
	FGameplayTag Progression_Reaction_ArcaneOnUnstable;
	
	TMap<FGameplayTag, FGameplayTag> ReactiveStatusesToMasteries;
	TMap<FGameplayTag, FGameplayTag> ReactionsToUnlocks;
	
	FGameplayTag Hit_ReactionInert;
	
	FGameplayTag Mechanic_Charged_Unlocked;

	FGameplayTag KnockBack_ImpulseMagnitude;
	FGameplayTag Stun_Chance;

	FGameplayTag Abilities_None;

	FGameplayTag Abilities_Attack;
	FGameplayTag Abilities_Summon;
	FGameplayTag Abilities_Buff;
	FGameplayTag Abilities_Physical_ChargeAttack;
	FGameplayTag Abilities_Physical_SpinAttack;
	
	FGameplayTag Abilities_HitReact;

	FGameplayTag Abilities_Status_Locked;
	FGameplayTag Abilities_Status_Eligible;
	FGameplayTag Abilities_Status_Unlocked;
	FGameplayTag Abilities_Status_Equipped;

	FGameplayTag Abilities_Type_Offensive;
	FGameplayTag Abilities_Type_Passive;
	FGameplayTag Abilities_Type_None;
	
	FGameplayTag Abilities_Fire_FireBolt;
	FGameplayTag Abilities_Fire_FireBlast;
	FGameplayTag Abilities_Fire_FlameFlurry;
	FGameplayTag Abilities_Fire_FlameRupture;
	FGameplayTag Abilities_Fire_ShieldSurge;
	FGameplayTag Abilities_Fire_ShieldFlameThrower;
	FGameplayTag Abilities_Lightning_LightningBolt;
	FGameplayTag Abilities_Lightning_Electrocute;
	FGameplayTag Abilities_Lightning_ElectricSurge;
	FGameplayTag Abilities_Lightning_ElectricDomination;
	FGameplayTag Abilities_Lightning_LightningStep;
	FGameplayTag Abilities_Lightning_LightningNova;
	FGameplayTag Abilities_Arcane_ArcaneShards;
	FGameplayTag Abilities_Arcane_ArcaneExplosion;
	FGameplayTag Abilities_Arcane_ArcaneMine;
	FGameplayTag Abilities_Arcane_TimeDilation;
	FGameplayTag Abilities_Hybrid_PhaseJolt;
	
	FGameplayTag Abilities_Passive_HaloOfProtection;
	FGameplayTag Abilities_Passive_LifeSiphon;
	FGameplayTag Abilities_Passive_ManaSiphon;
	
	/* Player Cooldowns */
	FGameplayTag Cooldown_Fire_FireBolt;
	FGameplayTag Cooldown_Fire_FireBlast;
	FGameplayTag Cooldown_Fire_FlameFlurry;
	FGameplayTag Cooldown_Fire_FlameRupture;
	FGameplayTag Cooldown_Lightning_Electrocute;
	FGameplayTag Cooldown_Lightning_ElectricDomination;
	FGameplayTag Cooldown_Lightning_LightningStep;
	FGameplayTag Cooldown_Lightning_LightningNova;
	FGameplayTag Cooldown_Lightning_LightningBolt;
	FGameplayTag Cooldown_Arcane_ArcaneShards;
	FGameplayTag Cooldown_Arcane_ArcaneMine;
	FGameplayTag Cooldown_Arcane_TimeDilation;
	FGameplayTag Cooldown_Arcane_ArcaneExplosion;
	
	
	/* Enemy Cooldowns */
	FGameplayTag Cooldown_Fire_LavaCannonShot;
	FGameplayTag Cooldown_Buff_ApplySpeedToAllies;
	FGameplayTag Cooldown_ChargeAttack;
	
	FGameplayTag CombatSocket_Weapon;
	FGameplayTag CombatSocket_RightHand;
	FGameplayTag CombatSocket_LeftHand;
	FGameplayTag CombatSocket_Tail;
	FGameplayTag CombatSocket_LeftTentacle1;
	FGameplayTag CombatSocket_LeftTentacle2;
	FGameplayTag CombatSocket_RightTentacle1;
	FGameplayTag CombatSocket_RightTentacle2;
	
	FGameplayTag Montage_Attack_1;
	FGameplayTag Montage_Attack_2;
	FGameplayTag Montage_Attack_3;
	FGameplayTag Montage_Attack_4;

	TMap<FGameplayTag, FGameplayTag> DamageTypesToResistances;
	TMap<FGameplayTag, FGameplayTag> DamageTypesToDebuffs;
	TMap<FGameplayTag, FGameplayTag> DamageTypesToReactiveStatuses;
	
	FGameplayTag SuccessfulReactiveStatus;
	
	FGameplayTag Effects_HitReact;

	FGameplayTag Player_Block_InputPressed;
	FGameplayTag Player_Block_InputHeld;
	FGameplayTag Player_Block_InputReleased;
	FGameplayTag Player_Block_CursorTrace;

	FGameplayTag GameplayCue_FireBlast;
	FGameplayTag GameplayCue_Resonant_ReflectionImpact;
	
	FGameplayTag Data_ResonantReflectionDamage;
	
	FGameplayTag Effects_Damage_ResonantReflection;
	
protected:

private:
	static FAuraGameplayTags GameplayTags;
};
