// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/MassUnitSpawner.h"
#include "Mass/MassUnitProxy.h"
#include "Mass/Fragments.h"
#include "Mass/Tags.h"
#include "MassEntitySubsystem.h"
#include "MassEntityManager.h"
#include "MassCommonFragments.h"
#include "MassEntityHandle.h"
#include "Engine/World.h"
#include "MassProxyRegistry.h"

// Sets default values
AMassUnitSpawner::AMassUnitSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

}

void AMassUnitSpawner::SpawnUnits()
{
    auto* World = GetWorld();
    if (!World || NumOfSpawnActors <= 0 || !ProxyClass) return;

    auto* MassSub = World->GetSubsystem<UMassEntitySubsystem>();
    if (!MassSub) { UE_LOG(LogTemp, Error, TEXT("MassEntitySubsystem missing")); return; }
    FMassEntityManager& EM = MassSub->GetMutableEntityManager();

    const FVector  Origin = GetActorLocation();
    const FRotator Rotation = GetActorRotation();
    const FVector  Forward = Rotation.Vector();
    const FVector  Right = FRotationMatrix(Rotation).GetUnitAxis(EAxis::Y);

    for (int32 i = 0; i < NumOfSpawnActors; ++i)
    {
        /* Step 1. Position (like OOP-spawner) */
        const int32 Row = i / FMath::Max(1, NumColumns);
        const int32 Col = i % FMath::Max(1, NumColumns);
        const FVector Loc = Origin + Forward * (Row * CellSize) + Right * (Col * CellSize);

        /* Step 2. Proxy (visual + collision) */
        auto* Proxy = World->SpawnActor<AMassUnitProxy>(ProxyClass, Loc, Rotation);
        if (!Proxy) continue;

        /* Step 3. Entity*/
        FMassArchetypeHandle Archetype = EM.CreateArchetype(
            {
                FTransformFragment::StaticStruct(),
                FHealthFragment::StaticStruct(),
                FFractionFragment::StaticStruct(),
                FCombatFragment::StaticStruct(),
                FMoveTargetFragment::StaticStruct(),
                //FPlayerTag::StaticStruct(),
                //FEnemyTag::StaticStruct()
            });

        FMassEntityHandle Entity = EM.CreateEntity(Archetype);

        /* Step 4. Fill fragments */
        FTransformFragment& TF = EM.GetFragmentDataChecked<FTransformFragment>(Entity);
        TF.SetTransform(FTransform(Rotation, Loc));

        FFractionFragment& FF = EM.GetFragmentDataChecked<FFractionFragment>(Entity);
        FF.ID = FractionID;

        FHealthFragment& HF = EM.GetFragmentDataChecked<FHealthFragment>(Entity);
        HF.Current = 100.f; HF.Max = 100.f; HF.bDead = false;

        FCombatFragment& CF = EM.GetFragmentDataChecked<FCombatFragment>(Entity);
        CF.Damage = 10.f;
        CF.AttackRange = 220.f;
        CF.AttackCooldown = 1.f;
        CF.bCombatEnabled = false;
        CF.LastAttackTime = -BIG_NUMBER;


        /* Tag of fraction */
        if (FractionID == 1) 
            EM.AddTagToEntity(Entity, FPlayerTag::StaticStruct());
        else                 
            EM.AddTagToEntity(Entity, FEnemyTag::StaticStruct());

        /* Link entiny <-> proxy: storage proxt in SpawnedProxies, and entity in SpawnedEntities */
        SpawnedProxies.Add(Proxy);
        FMassProxyRegistry::Register(Entity, Proxy);
        SpawnedEntities.Add(Entity);

        /* Callback for Sync processor: Actor`s Tag to entity */
        Proxy->SetFolderPath(FName(*FString::Printf(TEXT("MassUnit_%d"), i)));   /* Just marker */
    }

    UE_LOG(LogTemp, Warning, TEXT("[MassSpawner] %d units, fraction=%d"),
        SpawnedProxies.Num(), FractionID);
}

void AMassUnitSpawner::ClearUnits()
{
    auto* World = GetWorld();
    if (!World) return;

    auto* MassSub = World->GetSubsystem<UMassEntitySubsystem>();
    if (MassSub)
    {
        FMassEntityManager& EM = MassSub->GetMutableEntityManager();
        for (FMassEntityHandle E : SpawnedEntities)
            if (EM.IsEntityValid(E))
            {
                FMassProxyRegistry::Unregister(E);
                EM.DestroyEntity(E);
            }
    }

    for (AMassUnitProxy* P : SpawnedProxies) if (P) P->Destroy();
    SpawnedProxies.Reset();
    SpawnedEntities.Reset();
}


