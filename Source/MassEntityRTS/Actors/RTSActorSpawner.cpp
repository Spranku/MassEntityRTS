// Fill out your copyright notice in the Description page of Project Settings.


#include "Actors/RTSActorSpawner.h"
#include "Core/RTS_BasePawn.h"

// Sets default values
ARTSActorSpawner::ARTSActorSpawner()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;

}

void ARTSActorSpawner::SpawnActors()
{
    auto* World = GetWorld();
    if (!World) return;

    if (NumOfSpawnActors <= 0) return;

    if (!SpawnClass) return;

    FActorSpawnParameters SpawnParams;
    SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    const auto Origin = GetActorLocation();
    const auto Rotation = GetActorRotation();

    for (int32 i = 0; i < NumOfSpawnActors; ++i)
    {
        FVector Offset(FMath::RandRange(-SpawnSpread.X, SpawnSpread.X),
            FMath::RandRange(-SpawnSpread.Y, SpawnSpread.Y), 0.f);

        FVector SpawnLocation = Origin + Offset;
        FTransform SpawnTransform(Rotation, SpawnLocation);

        auto* Spawned = World->SpawnActor<ARTS_BasePawn>(SpawnClass, SpawnTransform, SpawnParams);
        if (Spawned)
        {
            UE_LOG(LogTemp, Log, TEXT("Spawned %s at %s"), *Spawned->GetName(), *SpawnLocation.ToString());
        }
        else
        {
            UE_LOG(LogTemp, Error, TEXT("Failed to spawn actor #%d"), i);
        }
    }
}

// Called when the game starts or when spawned
void ARTSActorSpawner::BeginPlay()
{
	Super::BeginPlay();
}


