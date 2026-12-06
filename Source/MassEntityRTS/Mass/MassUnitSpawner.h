// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MassEntityTypes.h"
#include "MassUnitSpawner.generated.h"

class AMassUnitProxy;
struct FMassEntityHandle;

UCLASS()
class MASSENTITYRTS_API AMassUnitSpawner : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMassUnitSpawner();

    UPROPERTY(EditAnywhere, Category = "Spawner") 
    int32 NumOfSpawnActors = 100;

    UPROPERTY(EditAnywhere, Category = "Spawner") 
    float CellSize = 100.f;

    UPROPERTY(EditAnywhere, Category = "Spawner") 
    int32 NumColumns = 10;

    UPROPERTY(EditAnywhere, Category = "Spawner") 
    int32 Seed = 1337;

    UPROPERTY(EditAnywhere, Category = "Spawner") 
    int32 FractionID = 1;

    UPROPERTY(EditAnywhere, Category = "Spawner") 
    TSubclassOf<AMassUnitProxy> ProxyClass;

    UFUNCTION(BlueprintCallable) 
    void SpawnUnits();

    UFUNCTION(BlueprintCallable) 
    void ClearUnits();

    TArray<AMassUnitProxy*> SpawnedProxies;

private:

    TArray<FMassEntityHandle> SpawnedEntities;
};
