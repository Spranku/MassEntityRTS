#include "Actors/RTSActorSpawner.h"
#include "Core/RTS_BasePawn.h"
#include "Interfaces/FractionInterface.h"

ARTSActorSpawner::ARTSActorSpawner()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ARTSActorSpawner::SpawnActors()
{
    auto* World = GetWorld();
    if (!World || NumOfSpawnActors <= 0 || !SpawnClass) return;

    SpawnedActors.Reset();
    SpawnedActors.Reserve(NumOfSpawnActors);

    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    const FVector   Origin = GetActorLocation();
    const FRotator  Rotation = GetActorRotation();
    const FVector   Forward = Rotation.Vector();
    const FVector   Right = FRotationMatrix(Rotation).GetUnitAxis(EAxis::Y);

    FRandomStream Stream(Seed);

    const int32 Columns = FMath::Max(1, NumColumns);
    for (int32 i = 0; i < NumOfSpawnActors; ++i)
    {
        FVector Offset;
        if (bUseGrid)
        {
            const int32 Row = i / Columns;
            const int32 Col = i % Columns;
            Offset = Forward * (Row * CellSize) + Right * (Col * CellSize);
        }
        else
        {
            Offset = FVector(
                Stream.FRandRange(-SpawnSpread.X, SpawnSpread.X),
                Stream.FRandRange(-SpawnSpread.Y, SpawnSpread.Y),
                0.f);
        }

        const FTransform T(Rotation, Origin + Offset);
        auto* Spawned = World->SpawnActor<ARTS_BasePawn>(SpawnClass, T, Params);
        if (!Spawned) continue;

        /*if (Spawned->GetClass()->ImplementsInterface(UFractionInterface::StaticClass()))
            IFractionInterface::Execute_SetFraction(Spawned, FractionID);*/

        SpawnedActors.Add(Spawned);
    }

    //UE_LOG(LogTemp, Log, TEXT("[Spawner %s] spawned %d / %d (grid=%d seed=%d)"),
    //    *GetName(), SpawnedActors.Num(), NumOfSpawnActors, bUseGrid ? 1 : 0, Seed);
}

void ARTSActorSpawner::BeginPlay()
{
    Super::BeginPlay();
}