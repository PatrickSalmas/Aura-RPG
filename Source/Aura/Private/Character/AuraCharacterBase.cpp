// Copyright Salmas Corporation


#include "Character/AuraCharacterBase.h"

#include "AbilitySystemComponent.h"
#include "AuraGameplayTags.h"
#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "AbilitySystem/Debuff/DebuffNiagaraComponent.h"
#include "Aura/Aura.h"
#include "AI/AuraAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

// Sets default values
AAuraCharacterBase::AAuraCharacterBase()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// TArray<USceneComponent*> ChildrenComponents;
	// GetRootComponent()->GetChildrenComponents(true, ChildrenComponents);
	// for (USceneComponent* Child : ChildrenComponents)
	// {
	// 	if (Child->ComponentHasTag(FName("CharacterMeshComponent")))
	// 	{
			BurnDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("BurnDebuffComponent"));
			BurnDebuffComponent->SetupAttachment(GetMesh());
			BurnDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Burn;
	
			ArcaneFireDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("ArcaneFireDebuffComponent"));
			ArcaneFireDebuffComponent->SetupAttachment(GetMesh());
			ArcaneFireDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_ArcaneFire;

			StunDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("StunDebuffComponent"));
			StunDebuffComponent->SetupAttachment(GetMesh());
			StunDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Stun;
	
			ChargedDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("ChargedDebuffComponent"));
			ChargedDebuffComponent->SetupAttachment(GetMesh());
			ChargedDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Charged;
	
			UnstableDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("UnstableDebuffComponent"));
			UnstableDebuffComponent->SetupAttachment(GetMesh());
			UnstableDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Unstable;

			ImmobilizeDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("ImmobilizeDebuffComponent"));
			ImmobilizeDebuffComponent->SetupAttachment(GetMesh());
			ImmobilizeDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Immobilize;

			SlowDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("SlowDebuffComponent"));
			SlowDebuffComponent->SetupAttachment(GetMesh());
			SlowDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Slow50;
	// 	}
	// }
	
	// BurnDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("BurnDebuffComponent"));
	// BurnDebuffComponent->SetupAttachment(GetRootComponent());
	// BurnDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Burn;
	//
	// StunDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("StunDebuffComponent"));
	// StunDebuffComponent->SetupAttachment(GetRootComponent());
	// StunDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Stun;
	//
	// ImmobilizeDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("ImmobilizeDebuffComponent"));
	// ImmobilizeDebuffComponent->SetupAttachment(GetRootComponent());
	// ImmobilizeDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Immobilize;
	//
	// SlowDebuffComponent = CreateDefaultSubobject<UDebuffNiagaraComponent>(TEXT("SlowDebuffComponent"));
	// SlowDebuffComponent->SetupAttachment(GetRootComponent());
	// SlowDebuffComponent->DebuffTag = FAuraGameplayTags::Get().Debuff_Slow;

	// ArcanePullComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("ArcanePullComponent"));
	// ArcanePullComponent->SetupAttachment(GetRootComponent());

	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetGenerateOverlapEvents(false);
	GetMesh()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECC_Projectile, ECR_Overlap);
	GetMesh()->SetGenerateOverlapEvents(true);

	Weapon = CreateDefaultSubobject<USkeletalMeshComponent>("Weapon");
	Weapon->SetupAttachment(GetMesh(), FName("WeaponHandSocket"));
	Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	
	WeaponR = CreateDefaultSubobject<USkeletalMeshComponent>("WeaponR");
	WeaponR->SetupAttachment(GetMesh(), FName("WeaponHandSocketR"));
	WeaponR->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	EffectAttachComponent = CreateDefaultSubobject<USceneComponent>(TEXT("EffectAttachPoint"));
	EffectAttachComponent->SetupAttachment(GetRootComponent());
	HaloOfProtectionNiagaraComponent = CreateDefaultSubobject<UPassiveNiagaraComponent>("HaloOfProtectionNiagaraComponent");
	HaloOfProtectionNiagaraComponent->SetupAttachment(EffectAttachComponent);
	LifeSiphonNiagaraComponent = CreateDefaultSubobject<UPassiveNiagaraComponent>("LifeSiphonNiagaraComponent");
	LifeSiphonNiagaraComponent->SetupAttachment(EffectAttachComponent);
	ManaSiphonNiagaraComponent = CreateDefaultSubobject<UPassiveNiagaraComponent>("ManaSiphonNiagaraComponent");
	ManaSiphonNiagaraComponent->SetupAttachment(EffectAttachComponent);
	
	GetCapsuleComponent()->ComponentTags.Add("CollisionCapsule");
}

void AAuraCharacterBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	EffectAttachComponent->SetWorldRotation(FRotator(0, 0, 0));
}

void AAuraCharacterBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AAuraCharacterBase, bIsBurned);
	DOREPLIFETIME(AAuraCharacterBase, bIsStunned);
	DOREPLIFETIME(AAuraCharacterBase, bIsBeingShocked);
}

float AAuraCharacterBase::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent,
	class AController* EventInstigator, AActor* DamageCauser)
{
	const float DamageTaken = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	OnDamageDelegate.Broadcast(DamageTaken);
	return DamageTaken;
}

UAbilitySystemComponent* AAuraCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AAuraCharacterBase::OnLanded(const FVector& HitLocation)
{
	GetCharacterMovement()->MaxWalkSpeed = GetClampedCurrentWalkSpeed();
}

UAnimMontage* AAuraCharacterBase::GetHitReactMontage_Implementation()
{
	return HitReactMontage;
}

void AAuraCharacterBase::Die(const FVector& DeathImpulse)
{
	Weapon->DetachFromComponent(FDetachmentTransformRules(EDetachmentRule::KeepWorld, true));
	MulticastHandleDeath(DeathImpulse);
}

void AAuraCharacterBase::MulticastHandleDeath_Implementation(const FVector& DeathImpulse)
{
	UGameplayStatics::PlaySoundAtLocation(this, DeathSound, GetActorLocation(), GetActorRotation());
	
	Weapon->SetSimulatePhysics(true);
	Weapon->SetEnableGravity(true);
	Weapon->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	Weapon->AddImpulse(DeathImpulse * 0.1f, NAME_None, true);

	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetEnableGravity(true);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::PhysicsOnly);
	GetMesh()->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	GetMesh()->AddImpulse(DeathImpulse, NAME_None, true);
	
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	DestroyAttachedComponents();
	Dissolve();
	bDead = true;
	BurnDebuffComponent->Deactivate();
	StunDebuffComponent->Deactivate();
	
	// TODO: Can OnDeath and OnDeathDelegate be refactored into one?
	// Have to go look back at definitions and trace through logic
	OnDeath.Broadcast(this); // This line may not be needed if we instead simply call BurnDebuffComponent->Deactivate()
									  // and StunDebuffComponent->Deactivate(), etc. If the previous statement is true, then
	                                  // the OnDeath broadcasting shouldn't be needed at all, and we should just have 
									  // OnDeathDelegate broadcast
	OnDeathDelegate.Broadcast(this);
}

void AAuraCharacterBase::StunTaggedChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	bIsStunned = NewCount > 0;
	GetCharacterMovement()->MaxWalkSpeed = bIsStunned ? 0.f : GetClampedCurrentWalkSpeed();
	if (AuraAIController != nullptr)
	{
		AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("HitReacting"), false);
	}
}

void AAuraCharacterBase::ChargeTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	bIsCharged = NewCount > 0;
	if (bIsCharged)
	{
		ChargedDebuffComponent->SetVariableLinearColor(FName("User.Color"), ChargedColor);
		ChargedDebuffComponent->Activate();
		SetChargedDebuffOverlay(true);
	}
	else
	{
		ChargedDebuffComponent->Deactivate();
		SetChargedDebuffOverlay(false);
	}
}

void AAuraCharacterBase::BurningTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	bIsBurned = NewCount > 0;
	if (bIsBurned)
	{
		BurnDebuffComponent->Activate();
		SetBurningDebuffOverlay(true);
	}
	else
	{
		BurnDebuffComponent->Deactivate();
		SetBurningDebuffOverlay(false);
	}
}

void AAuraCharacterBase::ArcaneFireTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	// bIsBurned = NewCount > 0;
	if (NewCount > 0)
	{
		HandleArcaneFireNSActivate();
		// ArcaneFireDebuffComponent->Activate();
	}
	else
	{
		ArcaneFireDebuffComponent->Deactivate();
	}
}

void AAuraCharacterBase::UnstableTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	bIsUnstable = NewCount > 0;
	if (bIsUnstable)
	{
		UnstableDebuffComponent->SetVariableLinearColor(FName("User.Color"), UnstableColor);
		UnstableDebuffComponent->Activate();
		HandleUnstableStatus(true);
	}
	else
	{
		UnstableDebuffComponent->Deactivate();
		HandleUnstableStatus(false);
	}
}

void AAuraCharacterBase::ImmobilizedTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	bIsImmobilized = NewCount > 0;
	float NewWalkSpeed = bIsImmobilized ? 0.f : GetClampedCurrentWalkSpeed();
	// UE_LOG(LogTemp, Warning, TEXT("Immobilized %s %f"), bIsImmobilized ? TEXT("true") : TEXT("false"), NewWalkSpeed);
	GetCharacterMovement()->MaxWalkSpeed = NewWalkSpeed;
}

void AAuraCharacterBase::SlowedTag50Changed(const FGameplayTag CallbackTag, int32 NewCount)
{
	bHasSlow50 = NewCount > 0;
	RefreshSlowMovement();
}

void AAuraCharacterBase::SlowedTag75Changed(const FGameplayTag CallbackTag, int32 NewCount)
{
	bHasSlow75 = NewCount > 0;
	RefreshSlowMovement();
}

void AAuraCharacterBase::OnRep_Stunned()
{
	
}

void AAuraCharacterBase::OnRep_Charged()
{
}

void AAuraCharacterBase::OnRep_Burned()
{
}

void AAuraCharacterBase::AddToAttachActors(AActor* AttachActor)
{
	AttachedActors.Add(AttachActor);
}

float AAuraCharacterBase::GetStrongestSlowMultiplier() const
{
	float Multiplier = 1.f;

	if (bHasSlow50)
	{
		Multiplier = 0.50f;
	}

	if (bHasSlow75)
	{
		Multiplier = 0.25f;
	}

	for (const auto& Entry : TemporalFractureSlows)
	{
		if (Entry.Key.IsValid())
		{
			Multiplier = FMath::Min(Multiplier, 1.f - Entry.Value);
		}
	}

	return Multiplier;
}

void AAuraCharacterBase::RefreshSlowMovement()
{
	bIsSlowed = GetStrongestSlowMultiplier() < 1.f;
	GetCharacterMovement()->MaxWalkSpeed = GetClampedCurrentWalkSpeed();
}

void AAuraCharacterBase::SetTemporalFractureSlow(AActor* FieldSource, float SlowFraction)
{
	if (!HasAuthority() || !IsValid(FieldSource))
	{
		return;
	}

	TemporalFractureSlows.Add(TWeakObjectPtr<AActor>(FieldSource), FMath::Clamp(SlowFraction, 0.f, 1.f));
	RefreshSlowMovement();
}

void AAuraCharacterBase::RemoveTemporalFractureSlow(AActor* FieldSource)
{
	if (!HasAuthority() || !FieldSource)
	{
		return;
	}

	TemporalFractureSlows.Remove(TWeakObjectPtr<AActor>(FieldSource));
	RefreshSlowMovement();
}

// Called when the game starts or when spawned
void AAuraCharacterBase::BeginPlay()
{
	Super::BeginPlay();
	
}

FVector AAuraCharacterBase::GetCombatSocketLocation_Implementation(const FGameplayTag& MontageTag)
{
	const FAuraGameplayTags& GameplayTags = FAuraGameplayTags::Get();
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_Weapon) && IsValid(Weapon))
	{
		return Weapon->GetSocketLocation(WeaponTipSocketName);
	}
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_LeftHand) )
	{
		return GetMesh()->GetSocketLocation(LeftHandSocketName);
	}
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_RightHand))
	{
		return GetMesh()->GetSocketLocation(RightHandSocketName);
	}
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_Tail))
	{
		return GetMesh()->GetSocketLocation(TailSocketName);
	}
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_LeftTentacle1))
	{
		return GetMesh()->GetSocketLocation(LeftTentacle1SocketName);
	}
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_LeftTentacle2))
	{
		return GetMesh()->GetSocketLocation(LeftTentacle2SocketName);
	}
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_RightTentacle1))
	{
		return GetMesh()->GetSocketLocation(RightTentacle1SocketName);
	}
	if (MontageTag.MatchesTagExact(GameplayTags.CombatSocket_RightTentacle2))
	{
		return GetMesh()->GetSocketLocation(RightTentacle2SocketName);
	}
	return FVector();
}

bool AAuraCharacterBase::IsDead_Implementation() const
{
	return bDead;
}

AActor* AAuraCharacterBase::GetAvatar_Implementation()
{
	return this;
}

TArray<FTaggedMontage> AAuraCharacterBase::GetAttackMontages_Implementation()
{
	return AttackMontages;
}

UNiagaraSystem* AAuraCharacterBase::GetBloodEffect_Implementation()
{
	return BloodEffect;
}

FTaggedMontage AAuraCharacterBase::GetTaggedMontageByTag_Implementation(const FGameplayTag& MontageTag)
{
	for (FTaggedMontage TaggedMontage : AttackMontages)
	{
		if (TaggedMontage.MontageTag == MontageTag)
		{
			return TaggedMontage;
		}
	}
	return FTaggedMontage();
}

int32 AAuraCharacterBase::GetMinionCount_Implementation()
{
	return MinionCount;
}

void AAuraCharacterBase::IncrementMinionCount_Implementation(int32 Amount)
{
	MinionCount += Amount;
}

ECharacterClass AAuraCharacterBase::GetCharacterClass_Implementation()
{
	return CharacterClass;
}

FOnASCRegistered& AAuraCharacterBase::GetOnASCRegisteredDelegate()
{
	return OnASCRegistered;
}

FOnDeath* AAuraCharacterBase::GetOnDeathDelegate()
{
	return &OnDeath;
}

FOnDeathSignature& AAuraCharacterBase::GetOnDeathSignatureDelegate()
{
	return OnDeathDelegate;
}

USkeletalMeshComponent* AAuraCharacterBase::GetWeapon_Implementation()
{
	return Weapon;
}

void AAuraCharacterBase::SetIsBeingShocked_Implementation(bool isBeingShocked)
{
	bIsBeingShocked = isBeingShocked;
}

bool AAuraCharacterBase::IsBeingShocked_Implementation() const
{
	return bIsBeingShocked;
}

FOnDamageSignature& AAuraCharacterBase::GetOnDamageSignature()
{
	return OnDamageDelegate;
}

void AAuraCharacterBase::InitAbilityActorInfo()
{
}

void AAuraCharacterBase::ApplyEffectToSelf(TSubclassOf<UGameplayEffect> GameplayEffectClass, float Level) const
{
	check(IsValid(GetAbilitySystemComponent()));
	check(GameplayEffectClass);
	FGameplayEffectContextHandle ContextHandle = GetAbilitySystemComponent()->MakeEffectContext();
	ContextHandle.AddSourceObject(this);
	const FGameplayEffectSpecHandle SpecHandle = GetAbilitySystemComponent()->MakeOutgoingSpec(GameplayEffectClass, Level, ContextHandle);
	GetAbilitySystemComponent()->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), GetAbilitySystemComponent());
}

void AAuraCharacterBase::InitializeDefaultAttributes() const
{
	ApplyEffectToSelf(DefaultPrimaryAttributes, 1.f);
	ApplyEffectToSelf(DefaultSecondaryAttributes, 1.f);
	ApplyEffectToSelf(DefaultVitalAttributes, 1.f);
	ApplyEffectToSelf(DefaultResistanceAttributes, 1.f);
	
	const UAuraAttributeSet* AuraAttributeSet =
	GetAbilitySystemComponent()->GetSet<UAuraAttributeSet>();

	if (IsValid(AuraAttributeSet))
	{
		UE_LOG(
			LogTemp,
			Warning,
			TEXT("%s | ResonantBarrier: %.2f | MaxResonantBarrier: %.2f"),
			*GetNameSafe(this),
			AuraAttributeSet->GetResonantBarrier(),
			AuraAttributeSet->GetMaxResonantBarrier());
	}
}

void AAuraCharacterBase::AddCharacterAbilities()
{
	if (!HasAuthority())
	{
		return;
	}

	UAuraAbilitySystemComponent* AuraASC = CastChecked<UAuraAbilitySystemComponent>(AbilitySystemComponent);

	AuraASC->AddCharacterSystemAbilities(StartupSystemAbilities);
	AuraASC->AddCharacterAbilities(StartupAbilities);
	AuraASC->AddCharacterPassiveAbilities(StartupPassiveAbilities);
	
	// if (AuraASC)
	// {
	// 	AuraASC->UnlockProgressionTag(FAuraGameplayTags::Get().Progression_Mastery_Burning);
	// 	AuraASC->UnlockProgressionTag(FAuraGameplayTags::Get().Progression_Reaction_LightningOnBurning);
	// }
}

void AAuraCharacterBase::Dissolve()
{
	if (IsValid(DissolveMaterialInstance))
	{
		UMaterialInstanceDynamic* DynamicMatInst = UMaterialInstanceDynamic::Create(DissolveMaterialInstance, this);
		GetMesh()->SetMaterial(0, DynamicMatInst);
		StartDissolveTimeline(DynamicMatInst);
	}
	if (IsValid(WeaponDissolveMaterialInstance))
	{
		UMaterialInstanceDynamic* DynamicMatInst = UMaterialInstanceDynamic::Create(WeaponDissolveMaterialInstance, this);
		Weapon->SetMaterial(0, DynamicMatInst);
		StartWeaponDissolveTimeline(DynamicMatInst);
	}
}

float AAuraCharacterBase::GetClampedCurrentWalkSpeed()
{
	if (bIsStunned || bIsImmobilized || bDead)
	{
		return 0.f;
	}

	const float SlowMultiplier = GetStrongestSlowMultiplier();
	const float UnslowedSpeed = FMath::Clamp(CurrentWalkSpeed, MinWalkSpeed, MaxWalkSpeed);
	return FMath::Clamp(UnslowedSpeed * SlowMultiplier, MinWalkSpeed, MaxWalkSpeed);
}

