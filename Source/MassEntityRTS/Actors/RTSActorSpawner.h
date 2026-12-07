// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RTSActorSpawner.generated.h"

class ARTS_BasePawn;

UCLASS()
class MASSENTITYRTS_API ARTSActorSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ARTSActorSpawner();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	int32 NumOfSpawnActors = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner")
	FVector2D SpawnSpread = FVector2D(100.f, 100.f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner") 
	float CellSize = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner") 
	int32 NumColumns = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner") 
	int32 Seed = 1337;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner") 
	bool bUseGrid = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner") 
	TSubclassOf<ARTS_BasePawn> SpawnClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Spawner") 
	int32 FractionID = 1;

	UFUNCTION(BlueprintCallable)
	void SpawnActors();

	UFUNCTION(BlueprintPure)
	TArray<ARTS_BasePawn*> GetSpawned() const { return SpawnedActors; }

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:
	UPROPERTY() 
	TArray<ARTS_BasePawn*> SpawnedActors;
};
