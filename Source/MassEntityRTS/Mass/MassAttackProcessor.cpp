// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/MassAttackProcessor.h"
#include "MassExecutionContext.h"
#include "MassEntityQuery.h"
#include "MassEntityManager.h"
#include "Mass/Fragments.h"
#include "MassCommonFragments.h"
#include "Mass/MassProxyRegistry.h"
#include "Mass/MassUnitProxy.h"

UMassAttackProcessor::UMassAttackProcessor() : Query(*this)
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::All;
    ProcessingPhase = EMassProcessingPhase::PrePhysics;
    bAutoRegisterWithProcessingPhases = true;
}

void UMassAttackProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    Query.AddRequirement<FCombatFragment>(EMassFragmentAccess::ReadWrite);
    Query.AddRequirement<FHealthFragment>(EMassFragmentAccess::ReadOnly);
    Query.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
}

void UMassAttackProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    const float Now = Context.GetWorld()->GetTimeSeconds();

    Query.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
        {
            auto       Combats = Ctx.GetMutableFragmentView<FCombatFragment>();
            const auto Health = Ctx.GetFragmentView<FHealthFragment>();
            const auto Trans = Ctx.GetFragmentView<FTransformFragment>();
            const int32 N = Ctx.GetNumEntities();

            for (int32 i = 0; i < N; ++i)
            {
                if (!Combats[i].bCombatEnabled) continue;
                if (Health[i].bDead) continue;
                if (!EntityManager.IsEntityValid(Combats[i].Target)) continue;

                /* Transform fragment*/
                const auto* TT = EntityManager.GetFragmentDataPtr<FTransformFragment>(Combats[i].Target);
                if (!TT) continue;

                const float D = FVector::Dist2D(Trans[i].GetTransform().GetLocation(),
                                                TT->GetTransform().GetLocation());

                if (D > Combats[i].AttackRange) continue;
                if (Now - Combats[i].LastAttackTime < Combats[i].AttackCooldown) continue;

                Combats[i].LastAttackTime = Now;

                /* Health fragment */
                auto* TH = EntityManager.GetFragmentDataPtr<FHealthFragment>(Combats[i].Target);
                if (!TH || TH->bDead) continue;

                TH->Current -= Combats[i].Damage;
                if (TH->Current <= 0.f)
                {
                    TH->Current = 0.f;
                    TH->bDead = true;
                }
            }
        });
}
