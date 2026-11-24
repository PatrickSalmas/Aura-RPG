// Copyright Salmas Corporation


#include "Character/AuraEnemy.h"

#include "AbilitySystem/AuraAbilitySystemComponent.h"
#include "AbilitySystem/AuraAbilitySystemLibrary.h"
#include "AbilitySystem/AuraAttributeSet.h"
#include "Aura/Aura.h"
#include "Components/WidgetComponent.h"
#include "UI/Widget/AuraUserWidget.h"
#include "AuraGameplayTags.h"
#include "AI/AuraAIController.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetStringLibrary.h"

AAuraEnemy::AAuraEnemy()
{
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	AbilitySystemComponent = CreateDefaultSubobject<UAuraAbilitySystemComponent>("AbilitySystemComponent");
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bUseControllerDesiredRotation = true;
	
	AttributeSet = CreateDefaultSubobject<UAuraAttributeSet>("AttributeSet");

	HealthBar = CreateDefaultSubobject<UWidgetComponent>("HealthBar");
	HealthBar->SetupAttachment(GetRootComponent());

	BaseWalkSpeed = 250.f;
}

void AAuraEnemy::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if(!HasAuthority()) return;
	AuraAIController = Cast<AAuraAIController>(NewController);
	AuraAIController->GetBlackboardComponent()->InitializeBlackboard(*BehaviorTree->BlackboardAsset);
	AuraAIController->RunBehaviorTree(BehaviorTree);
	AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("HitReacting"), false);
	AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("Immobilized"), false);
	if (CharacterClass == ECharacterClass::Warrior)
	{
		AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("RangedAttacker"), false);
	}
	else if (CharacterClass == ECharacterClass::Ranger || CharacterClass == ECharacterClass::Elementalist)
	{
		AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("RangedAttacker"), true);
	}
}

void AAuraEnemy::ApplySpeedBuff(float PercentBuff)
{
	CurrentWalkSpeed = BaseWalkSpeed + (BaseWalkSpeed * PercentBuff);
	GetCharacterMovement()->MaxWalkSpeed = GetClampedCurrentWalkSpeed();
}

void AAuraEnemy::RevertToBaseWalkSpeed()
{
	CurrentWalkSpeed = BaseWalkSpeed;
	GetCharacterMovement()->MaxWalkSpeed = GetClampedCurrentWalkSpeed();
}

void AAuraEnemy::BeginPlay()
{
	Super::BeginPlay();
	GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;
	InitAbilityActorInfo();

	if (HasAuthority())
	{
		UAuraAbilitySystemLibrary::GiveStartupAbilities(this, AbilitySystemComponent, CharacterClass);
	}

	if (UAuraUserWidget* AuraUserWidget = Cast<UAuraUserWidget>(HealthBar->GetUserWidgetObject()))
	{
		AuraUserWidget->SetWidgetController(this);
	}
	
	if (const UAuraAttributeSet* AuraAS = CastChecked<UAuraAttributeSet>(AttributeSet))
	{
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAS->GetHealthAttribute()).AddLambda(
			[this](const FOnAttributeChangeData& Data)
			{
				OnHealthChanged.Broadcast(Data.NewValue);
			}
		);
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAS->GetMaxHealthAttribute()).AddLambda(
			[this](const FOnAttributeChangeData& Data)
			{
				OnMaxHealthChanged.Broadcast(Data.NewValue);
			}
		);
		
		AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AuraAS->GetSpeedBuffAttribute()).AddLambda(
			[this](const FOnAttributeChangeData& Data)
			{
				OnSpeedBuffChanged.Broadcast(Data.NewValue);
			}
		);
		
		AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().Effects_HitReact, EGameplayTagEventType::NewOrRemoved).AddUObject(
			this,
			&AAuraEnemy::HitReactTagChanged
		);

		OnHealthChanged.Broadcast(AuraAS->GetHealth());
		OnMaxHealthChanged.Broadcast(AuraAS->GetMaxHealth());
	}
}

void AAuraEnemy::HitReactTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	bHitReacting = NewCount > 0;
	float NewWalkSpeed = bHitReacting ? 0.f : GetClampedCurrentWalkSpeed();
	// UE_LOG(LogTemp, Warning, TEXT("HitReact %s %f"), bHitReacting ? TEXT("true") : TEXT("false"), NewWalkSpeed);
	GetCharacterMovement()->MaxWalkSpeed = NewWalkSpeed;
	if (AuraAIController && AuraAIController->GetBlackboardComponent())
	{
		AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("HitReacting"), bHitReacting);
	}
}

void AAuraEnemy::InitAbilityActorInfo()
{
	AbilitySystemComponent->InitAbilityActorInfo(this, this);
	Cast<UAuraAbilitySystemComponent>(AbilitySystemComponent)->AbilityActorInfoSet();
	AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().Debuff_Stun,
												 EGameplayTagEventType::NewOrRemoved).AddUObject(
													this, &AAuraEnemy::StunTaggedChanged);
	
	AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().ReactiveStatus_Charged,
											 EGameplayTagEventType::NewOrRemoved).AddUObject(
												this, &AAuraEnemy::ChargeTagChanged);
	
	AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().ReactiveStatus_Burning,
										 EGameplayTagEventType::NewOrRemoved).AddUObject(
											this, &AAuraEnemy::BurningTagChanged);
	
	AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().Debuff_ArcaneFire,
									 EGameplayTagEventType::NewOrRemoved).AddUObject(
										this, &AAuraEnemy::ArcaneFireTagChanged);
	
	AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().ReactiveStatus_Unstable,
									 EGameplayTagEventType::NewOrRemoved).AddUObject(
										this, &AAuraEnemy::UnstableTagChanged);

	AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().Debuff_Immobilize,
											 EGameplayTagEventType::NewOrRemoved).AddUObject(
												this, &AAuraEnemy::ImmobilizedTagChanged);

	AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().Debuff_Slow50,
										 EGameplayTagEventType::NewOrRemoved).AddUObject(
											this, &AAuraEnemy::SlowedTag50Changed);
	
	AbilitySystemComponent->RegisterGameplayTagEvent(FAuraGameplayTags::Get().Debuff_Slow75,
									 EGameplayTagEventType::NewOrRemoved).AddUObject(
										this, &AAuraEnemy::SlowedTag75Changed);

	if (HasAuthority())
	{
		InitializeDefaultAttributes();
	}
	OnASCRegistered.Broadcast(AbilitySystemComponent);
}

void AAuraEnemy::InitializeDefaultAttributes() const
{
	UAuraAbilitySystemLibrary::InitializeDefaultAttributes(this, CharacterClass, Level, AbilitySystemComponent);
}

void AAuraEnemy::StunTaggedChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	Super::StunTaggedChanged(CallbackTag, NewCount);

	if (AuraAIController && AuraAIController->GetBlackboardComponent())
	{
		AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("Stunned"), bIsStunned);
		UAuraAbilitySystemComponent* EnemyASC = Cast<UAuraAbilitySystemComponent>(GetAbilitySystemComponent());
		EnemyASC->CancelAbilitiesOnStun();
	}
}

void AAuraEnemy::ImmobilizedTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
{
	Super::ImmobilizedTagChanged(CallbackTag, NewCount);

	if (AuraAIController && AuraAIController->GetBlackboardComponent())
	{
		AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("Immobilized"), bIsImmobilized);
	}
}

// void AAuraEnemy::SlowedTagChanged(const FGameplayTag CallbackTag, int32 NewCount)
// {
// 	Super::SlowedTagChanged(CallbackTag, NewCount);
// }

void AAuraEnemy::HightlightActor()
{
	GetMesh()->SetRenderCustomDepth(true);
	GetMesh()->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);
	Weapon->SetRenderCustomDepth(true);
	Weapon->SetCustomDepthStencilValue(CUSTOM_DEPTH_RED);
}

void AAuraEnemy::UnHightlightActor()
{
	GetMesh()->SetRenderCustomDepth(false);
	Weapon->SetRenderCustomDepth(false);
}

int32 AAuraEnemy::GetPlayerLevel_Implementation()
{
	return Level;
}

void AAuraEnemy::Die(const FVector& DeathImpulse)
{
	SetLifeSpan(LifeSpan);
	if (AuraAIController) AuraAIController->GetBlackboardComponent()->SetValueAsBool(FName("Dead"), true);


	for (AActor* AttachedActor : AttachedActors)
	{
		if (AttachedActor)
		{
			AttachedActor->Destroy();
		}
	}

	OnDeathEvent();
	Super::Die(DeathImpulse);
}

void AAuraEnemy::SetCombatTarget_Implementation(AActor* InCombatTarget)
{
	CombatTarget = InCombatTarget;
}

AActor* AAuraEnemy::GetCombatTarget_Implementation() const
{
	return CombatTarget;
}
