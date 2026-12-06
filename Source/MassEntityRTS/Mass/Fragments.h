#pragma once
#include "CoreMinimal.h"
#include "MassEntityTypes.h"
#include "MassEntityHandle.h"
#include "Fragments.generated.h"

/* ECS components */
USTRUCT()
struct FHealthFragment : public FMassFragment
{
    GENERATED_BODY()

    float Current = 100.f;
    float Max = 100.f;
    bool  bDead = false;
};

USTRUCT()
struct FFractionFragment : public FMassFragment
{
    GENERATED_BODY()

    int32 ID = 0;
};

USTRUCT()
struct FCombatFragment : public FMassFragment
{
    GENERATED_BODY()

    float Damage = 10.f;
    float AttackRange = 220.f;
    float AttackCooldown = 1.f;
    bool bCombatEnabled = false;
    float LastAttackTime = -BIG_NUMBER;
    FMassEntityHandle Target; 
};

USTRUCT()
struct FMoveTargetFragment : public FMassFragment
{
    GENERATED_BODY()

    FVector  Goal = FVector::ZeroVector;
    float    AcceptRadius = 30.f;
    float    TimeSinceMove = 0.f;
    bool     bChasing = false;
};