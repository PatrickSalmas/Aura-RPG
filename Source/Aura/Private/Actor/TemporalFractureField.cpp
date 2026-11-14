#include "Actor/TemporalFractureField.h"

#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "Character/AuraCharacterBase.h"
#include "Character/AuraEnemy.h"
#include "Engine/EngineTypes.h"
#include "Interaction/CombatInterface.h"
#include "Kismet/KismetSystemLibrary.h"

ATemporalFractureField::ATemporalFractureField()
{
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;
	SetReplicateMovement(true);

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ATemporalFractureField::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		const FVector Start = GetActorLocation() + FVector(0.f, 0.f, 100.f);
		const FVector End = GetActorLocation() - FVector(0.f, 0.f, 2000.f);

		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(this);

		if (AActor* FieldOwner = GetOwner())
		{
			QueryParams.AddIgnoredActor(FieldOwner);
		}

		FHitResult GroundHit;

		if (GetWorld()->LineTraceSingleByChannel(GroundHit, Start, End, ECC_WorldStatic, QueryParams))
		{
			SetActorLocation(GroundHit.ImpactPoint);
		}

		SetLifeSpan(FieldDuration);
	}
}

void ATemporalFractureField::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (HasAuthority())
    {
        for (const TWeakObjectPtr<AAuraCharacterBase>& EnemyKey : AffectedEnemies)
        {
            if (AAuraCharacterBase* Enemy = EnemyKey.Get())
            {
                Enemy->RemoveTemporalFractureSlow(this);
            }
        }

        AffectedEnemies.Empty();
    }

    Super::EndPlay(EndPlayReason);
}

void ATemporalFractureField::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const FVector DrawLocation = GetActorLocation() + FVector(0.f, 0.f, 10.f);

	DrawDebugCircle(GetWorld(), DrawLocation, FieldRadius, 48, FColor::Purple, false, -1.f, 0, 3.f, FVector::ForwardVector, FVector::RightVector, false);
	
	if (HasAuthority())
	{
		TimeUntilNextScan -= DeltaTime;

		if (TimeUntilNextScan <= 0.f)
		{
			TimeUntilNextScan = 0.10f;
			UpdateAffectedEnemies();
		}
	}
}

void ATemporalFractureField::UpdateAffectedEnemies()
{
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	TArray<AActor*> ActorsToIgnore;
	TArray<AActor*> NearbyActors;

	const FVector FieldLocation = GetActorLocation();
	const FVector QueryExtent(FieldRadius, FieldRadius, 250.f);

	UKismetSystemLibrary::BoxOverlapActors(this, FieldLocation, QueryExtent, ObjectTypes, AAuraEnemy::StaticClass(), ActorsToIgnore, NearbyActors);

	TSet<TWeakObjectPtr<AAuraCharacterBase>> EnemiesInside;

	for (AActor* Actor : NearbyActors)
	{
		AAuraCharacterBase* Enemy = Cast<AAuraCharacterBase>(Actor);

		if (!IsValid(Enemy) || ICombatInterface::Execute_IsDead(Enemy))
		{
			continue;
		}

		const FVector EnemyLocation = Enemy->GetActorLocation();

		if (FVector::DistSquared2D(EnemyLocation, FieldLocation) > FMath::Square(FieldRadius))
		{
			continue;
		}

		if (FMath::Abs(EnemyLocation.Z - FieldLocation.Z) > 250.f)
		{
			continue;
		}

		const TWeakObjectPtr<AAuraCharacterBase> EnemyKey(Enemy);
		EnemiesInside.Add(EnemyKey);

		if (!AffectedEnemies.Contains(EnemyKey))
		{
			Enemy->SetTemporalFractureSlow(this, SlowFraction);
		}
	}

	for (const TWeakObjectPtr<AAuraCharacterBase>& EnemyKey : AffectedEnemies)
	{
		if (!EnemiesInside.Contains(EnemyKey))
		{
			if (AAuraCharacterBase* Enemy = EnemyKey.Get())
			{
				Enemy->RemoveTemporalFractureSlow(this);
			}
		}
	}

	AffectedEnemies = MoveTemp(EnemiesInside);
}
