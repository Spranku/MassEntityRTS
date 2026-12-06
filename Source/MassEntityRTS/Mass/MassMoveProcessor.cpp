// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/MassMoveProcessor.h"
#include "MassExecutionContext.h"
#include "MassEntityQuery.h"
#include "MassEntityManager.h"
#include "Mass/Fragments.h"
#include "MassCommonFragments.h"
#include "Mass/MassProxyRegistry.h"
#include "Mass/MassUnitProxy.h"

UMassMoveProcessor::UMassMoveProcessor() : Query(*this)
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::All;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    bAutoRegisterWithProcessingPhases = true;
    bRequiresGameThreadExecution = true;
}

void UMassMoveProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    Query.AddRequirement<FCombatFragment>(EMassFragmentAccess::ReadOnly);
    Query.AddRequirement<FMoveTargetFragment>(EMassFragmentAccess::ReadWrite);
    Query.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadWrite);
    Query.AddRequirement<FHealthFragment>(EMassFragmentAccess::ReadOnly);
}

void UMassMoveProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    const float Dt = Context.GetDeltaTimeSeconds();

    Query.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
        {
            const auto Combats = Ctx.GetFragmentView<FCombatFragment>();
            auto       Moves = Ctx.GetMutableFragmentView<FMoveTargetFragment>();
            auto       Trans = Ctx.GetMutableFragmentView<FTransformFragment>();
            const auto Health = Ctx.GetFragmentView<FHealthFragment>();

            const int32 N = Ctx.GetNumEntities();
            for (int32 i = 0; i < N; ++i)
            {
                if (Health[i].bDead) continue;
                if (!EntityManager.IsEntityValid(Combats[i].Target)) continue;

                /* Transform fragment */
                const auto* TT = EntityManager.GetFragmentDataPtr<FTransformFragment>(Combats[i].Target);
                if (!TT) continue;

                FVector Pos = Trans[i].GetTransform().GetLocation();
                const FVector Goal = TT->GetTransform().GetLocation();
                const FVector Dir = Goal - Pos;
                const float Dist = Dir.Size2D();

                /* Inside attack radius - idle */
                if (Dist <= Combats[i].AttackRange * 0.95f) continue;

                constexpr float Speed = 400.f;   
                const FVector Step = Dir.GetSafeNormal2D() * Speed * Dt;
                Pos += Step;

                FTransform NewT = Trans[i].GetTransform();
                NewT.SetLocation(Pos);

                /* Rotate to direction (Yaw only) */
                const FRotator Desired(0.f, Dir.Rotation().Yaw, 0.f);
                const FRotator Current = NewT.Rotator();
                const FRotator Smoothed = FMath::RInterpTo(Current, Desired, Dt, 8.f);
                NewT.SetRotation(Smoothed.Quaternion());

                Trans[i].SetTransform(NewT);
            }
        });
}
