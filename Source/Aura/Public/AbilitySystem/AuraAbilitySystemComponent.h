// Copyright Salmas Corporation

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "AuraAbilitySystemComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FEffectAssetTags, const FGameplayTagContainer& /*AssetTags*/);
DECLARE_MULTICAST_DELEGATE(FAbilitiesGiven);
DECLARE_DELEGATE_OneParam(FForEachAbility, const FGameplayAbilitySpec&);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FAbilityStatusChanged, const FGameplayTag& /*AbilityTag*/, const FGameplayTag& /*StatusTag*/, int32 /* AbilityLevel */ )
DECLARE_MULTICAST_DELEGATE_FourParams(FAbilityEquipped, const FGameplayTag& /*AbilityTag*/,
                                      const FGameplayTag& /*StatusTag*/, const FGameplayTag& /*SlotTag*/,
                                      const FGameplayTag& /*PrevSlotTag*/)
DECLARE_MULTICAST_DELEGATE_OneParam(FDeactivatePassiveAbility, const FGameplayTag& /* AbilityTag */);
DECLARE_MULTICAST_DELEGATE_TwoParams(FActivatePassiveEffect, const FGameplayTag& /* AbilityTag */, bool /* bActivate */)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FProgressionSelectionResolved, FGameplayTag, SelectionTag, FGameplayTag, RewardTag, bool, bSuccess);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDerivedReactionRewardResolved, FGameplayTag, ReactionUnlockTag, bool, bSuccess);
DECLARE_MULTICAST_DELEGATE_TwoParams(FForesightStacksChangedSignature, int32, int32);


struct FGameplayEffectRemovalInfo;

enum class ETemporalFractureEndReason : uint8
{
	Expired,
	Death,
	Reaction,
	Removed
};

/**
 * 
 */
UCLASS()
class AURA_API UAuraAbilitySystemComponent : public UAbilitySystemComponent
{
	GENERATED_BODY()
public:
	void AbilityActorInfoSet();

	FEffectAssetTags EffectAssetTags;
	FAbilitiesGiven AbilitiesGivenDelegate;
	FAbilityStatusChanged AbilityStatusChangedDelegate;
	FAbilityEquipped AbilityEquippedDelegate;
	FDeactivatePassiveAbility DeactivatePassiveAbilityDelegate;
	FActivatePassiveEffect ActivatePassiveEffectDelegate;

	void AddCharacterAbilities(const TArray<TSubclassOf<UGameplayAbility>>& StartupAbilities);
	void AddCharacterSystemAbilities(const TArray<TSubclassOf<UGameplayAbility>>& StartupSystemAbilities);
	void AddCharacterPassiveAbilities(const TArray<TSubclassOf<UGameplayAbility>>& StartupPassiveAbilities);
	bool bStartupAbilitiesGiven = false;

	void AbilityInputTagPressed(const FGameplayTag& InputTag);
	void AbilityInputTagHeld(const FGameplayTag& InputTag);
	void AbilityInputTagReleased(const FGameplayTag& InputTag);
	void ForEachAbility(const FForEachAbility& Delegate);

	static FGameplayTag GetAbilityTagFromSpec(const FGameplayAbilitySpec& AbilitySpec);
	static FGameplayTag GetInputTagFromSpec(const FGameplayAbilitySpec& AbilitySpec);
	static FGameplayTag GetStatusFromSpec(const FGameplayAbilitySpec& AbilitySpec);
	FGameplayTag GetStatusFromAbilityTag(const FGameplayTag& AbilityTag);
	FGameplayTag GetSlotFromAbilityTag(const FGameplayTag& AbilityTag);
	bool SlotIsEmpty(const FGameplayTag& Slot);
	static bool AbilityHasSlot(const FGameplayAbilitySpec& Spec, const FGameplayTag& Slot);
	static bool AbilityHasAnySlot(const FGameplayAbilitySpec& Spec);
	FGameplayAbilitySpec* GetSpecWithSlot(const FGameplayTag& Slot);
	bool IsPassiveAbility(const FGameplayAbilitySpec& Spec);
	static void AssignSlotToAbility(FGameplayAbilitySpec& Spec, const FGameplayTag& Slot);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastActivatePassiveEffect(const FGameplayTag& AbilityTag, bool bActivate);

	FGameplayAbilitySpec* GetSpecFromAbilityTag(const FGameplayTag& AbilityTag);
	
	void UpgradeAttribute(const FGameplayTag& AttributeTag);

	UFUNCTION(Server, Reliable)
	void ServerUpgradeAttribute(const FGameplayTag& AttributeTag);

	void UpdateAbilityStatuses(int32 Level);

	UFUNCTION(Server, Reliable)
	void ServerSpendSpellPoint(const FGameplayTag& AbilityTag);

	UFUNCTION(Server, Reliable)
	void ServerEquipAbility(const FGameplayTag& AbilityTag, const FGameplayTag& Slot);

	UFUNCTION(Client, Reliable)
	void ClientEquipAbility(const FGameplayTag& AbilityTag, const FGameplayTag& Status, const FGameplayTag& Slot, const FGameplayTag& PreviousSlot);

	bool GetDescriptionsByAbilityTag(const FGameplayTag& AbilityTag, FString& OutDescription, FString& OutNextLevelDescription);

	static void ClearSlot(FGameplayAbilitySpec* AbilitySpec);
	void ClearAbilitiesOfSlot(const FGameplayTag& SlotTag);
	static bool AbilityHasSlot(FGameplayAbilitySpec* AbilitySpec, const FGameplayTag& SlotTag);
	
	UFUNCTION(BlueprintCallable, Category = "Progression")
	void UnlockProgressionTag(const FGameplayTag& UnlockTag);

	UFUNCTION(BlueprintPure, Category = "Progression")
	bool HasProgressionUnlock(const FGameplayTag& UnlockTag) const;
	
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Progression")
	bool GrantAbilityReward(const FGameplayTag& AbilityTag, const FGameplayTag& SlotTag);
	
	UFUNCTION(BlueprintPure, Category = "Progression")
	bool HasOwnedAbilityMatchingTag(const FGameplayTag& RequiredAbilityTag);

	UFUNCTION(BlueprintPure, Category = "Progression")
	bool MeetsProgressionRequirements(const FGameplayTagContainer& RequiredOwnedAbilityTags, const FGameplayTagContainer& RequiredProgressionTags);
	
	UPROPERTY(BlueprintAssignable, Category="Progression")
	FProgressionSelectionResolved ProgressionSelectionResolvedDelegate;

	UFUNCTION(BlueprintCallable, Category="Progression")
	void SubmitProgressionSelection(const FGameplayTag& SelectionTag, const FGameplayTag& RewardTag);
	
	UPROPERTY(BlueprintAssignable, Category="Progression")
	FDerivedReactionRewardResolved DerivedReactionRewardResolvedDelegate;

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Progression")
	void GrantDerivedReactionReward();
	
	void ResolveTemporalFractureOnDeath();
	int32 ConsumeTemporalFractureForReaction();
	
	UFUNCTION(BlueprintPure, Category = "Arcane Mastery")
	int32 GetForesightStacks() const { return ForesightStacks; }

	void ResetForesightStacks();
	
	float GetForesightCriticalHitChanceBonus() const;
	void ConsumeForesightStack();
	
	FForesightStacksChangedSignature ForesightStacksChangedDelegate;

	int32 GetMaxForesightStacks() const { return MaxForesightStacks; }
	
	void CancelAbilitiesOnStun();
	void CancelAbilitiesOnKnockback();
	
	UFUNCTION(BlueprintCallable, Category = "Aura|Ability")
	void CancelAbilitiesByTags(const FGameplayTagContainer& AbilityTags);
	
protected:

	virtual void OnRep_ActivateAbilities() override;

	UFUNCTION(Client, Reliable)
	void ClientEffectApplied(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayEffectSpec& EffectSpec, FActiveGameplayEffectHandle ActiveEffectHandle);

	UFUNCTION(Client, Reliable)
	void ClientUpdateAbilityStatus(const FGameplayTag& AbilityTag, const FGameplayTag& StatusTag, int32 AbilityLevel);
	
	UFUNCTION(Server, Reliable)
	void ServerUnlockProgressionTag(const FGameplayTag& UnlockTag);
	
	UFUNCTION(Server, Reliable)
	void ServerSubmitProgressionSelection(const FGameplayTag& SelectionTag, const FGameplayTag& RewardTag);

	UFUNCTION(Client, Reliable)
	void ClientProgressionSelectionResolved(const FGameplayTag& SelectionTag, const FGameplayTag& RewardTag, bool bSuccess);
	
	UFUNCTION(Client, Reliable)
	void ClientDerivedReactionRewardResolved(const FGameplayTag& ReactionUnlockTag, bool bSuccess);
	
private:
	bool IsValidProgressionUnlock(const FGameplayTag& UnlockTag) const;
	
	void GrantProgressionUnlock(const FGameplayTag& UnlockTag);
	
	FGameplayAbilitySpec* UnlockAbilityInternal(const FGameplayTag& AbilityTag);
	
	bool EquipAbilityToEmptySlotInternal(FGameplayAbilitySpec& AbilitySpec, const FGameplayTag& SlotTag);
	
	void SetAbilityStatusInternal(FGameplayAbilitySpec& AbilitySpec, const FGameplayTag& NewStatus);
	
	bool CommitProgressionSelection(const FGameplayTag& SelectionTag, const FGameplayTag& RewardTag);
	
	FGameplayTag GetAbilitySchoolFromAbilityTag(const FGameplayTag& AbilityTag) const;
	
	bool ResolveDerivedReactionReward(FGameplayTag& OutReactionUnlockTag, FGameplayTag& OutMasteryTag);
	
	bool CommitDerivedReactionReward(FGameplayTag& OutReactionUnlockTag);
	
	void TemporalFractureEffectApplied(UAbilitySystemComponent* SourceASC, const FGameplayEffectSpec& EffectSpec, FActiveGameplayEffectHandle EffectHandle);
	void TemporalFractureEffectRemoved(const FGameplayEffectRemovalInfo& RemovalInfo, FActiveGameplayEffectHandle EffectHandle);

	FDelegateHandle TemporalFractureAppliedDelegateHandle;
	TSet<FActiveGameplayEffectHandle> TrackedTemporalFractureHandles;
	
	void ResolveTemporalFracture(FActiveGameplayEffectHandle EffectHandle, ETemporalFractureEndReason EndReason);
	ETemporalFractureEndReason TemporalFractureRemovalReason = ETemporalFractureEndReason::Removed;
	
	void AddForesightStack();

	UPROPERTY(VisibleAnywhere, Category = "Arcane Mastery")
	int32 ForesightStacks = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Arcane Mastery", meta = (ClampMin = "1"))
	int32 MaxForesightStacks = 5;

	TMap<FActiveGameplayEffectHandle, TWeakObjectPtr<UAuraAbilitySystemComponent>> TemporalFractureSources;
	
	UPROPERTY(EditDefaultsOnly, Category = "Arcane Mastery", meta = (ClampMin = "0.0"))
	float ForesightCriticalHitChancePerStack = 10.f;
};