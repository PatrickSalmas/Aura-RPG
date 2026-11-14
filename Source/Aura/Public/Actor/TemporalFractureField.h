#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TemporalFractureField.generated.h"

class AAuraCharacterBase;

UCLASS()
class AURA_API ATemporalFractureField : public AActor
{
	GENERATED_BODY()

public:
	ATemporalFractureField();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Temporal Fracture")
	float FieldRadius = 250.f;

	UPROPERTY(EditDefaultsOnly, Category = "Temporal Fracture")
	float FieldDuration = 10.f;
	
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, Category = "Temporal Fracture", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float SlowFraction = 0.50f;
	
private:
	void UpdateAffectedEnemies();

	TSet<TWeakObjectPtr<AAuraCharacterBase>> AffectedEnemies;
	float TimeUntilNextScan = 0.f;
};