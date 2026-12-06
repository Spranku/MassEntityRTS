// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/MassRetargetProcessor.h"
#include "MassExecutionContext.h"
#include "MassEntityQuery.h"
#include "MassEntityManager.h"
#include "Mass/Fragments.h"
#include "MassCommonFragments.h"
#include "Mass/MassProxyRegistry.h"
#include "Mass/MassUnitProxy.h"

UMassRetargetProcessor::UMassRetargetProcessor() : Query(*this)
{
	ExecutionFlags = (int32)EProcessorExecutionFlags::All;
	ProcessingPhase = EMassProcessingPhase::PrePhysics;
	bAutoRegisterWithProcessingPhases = true;
}

void UMassRetargetProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Query.AddRequirement<FCombatFragment>(EMassFragmentAccess::ReadWrite);
	Query.AddRequirement<FFractionFragment>(EMassFragmentAccess::ReadOnly);
	Query.AddRequirement<FHealthFragment>(EMassFragmentAccess::ReadOnly);
	Query.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
}

void UMassRetargetProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    /* At begin gets all entities with want fragments */
    TArray<FMassEntityHandle> All;
    {
        FMassEntityQuery AllQuery(EntityManager.AsShared()); // temp query
        AllQuery.AddRequirement<FHealthFragment>(EMassFragmentAccess::ReadOnly);
        AllQuery.AddRequirement<FFractionFragment>(EMassFragmentAccess::ReadOnly);
        AllQuery.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
        AllQuery.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
            {
                for (int32 i = 0; i < Ctx.GetNumEntities(); ++i)
                    All.Add(Ctx.GetEntity(i));
            });
    }

    Query.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
        {
            auto        Combats = Ctx.GetMutableFragmentView<FCombatFragment>();
            const auto  Fractions = Ctx.GetFragmentView<FFractionFragment>();
            const auto  Health = Ctx.GetFragmentView<FHealthFragment>();
            const auto  Trans = Ctx.GetFragmentView<FTransformFragment>();
            const int32 N = Ctx.GetNumEntities();

            for (int32 i = 0; i < N; ++i)
            {
                if (Health[i].bDead) continue;

                /* Already has alive target - stay */
                if (EntityManager.IsEntityValid(Combats[i].Target))
                {
                    /* Health fragment */
                    const auto* TH = EntityManager.GetFragmentDataPtr<FHealthFragment>(Combats[i].Target);
                    if (TH && !TH->bDead) continue;
                }

                const FVector MyLoc = Trans[i].GetTransform().GetLocation();
                const int32   MyFac = Fractions[i].ID;
                const FMassEntityHandle Self = Ctx.GetEntity(i);

                FMassEntityHandle Best;
                float BestSq = FLT_MAX;

                for (FMassEntityHandle Other : All)
                {
                    if (Other == Self) continue;

                    /* Health fragment */
                    const auto* OH = EntityManager.GetFragmentDataPtr<FHealthFragment>(Other);
                    if (!OH || OH->bDead) continue;

                    /* Fraction fragment */
                    const auto* OF = EntityManager.GetFragmentDataPtr<FFractionFragment>(Other);
                    if (!OF || OF->ID == MyFac) continue;

                    /* Transform fragment */
                    const auto* OT = EntityManager.GetFragmentDataPtr<FTransformFragment>(Other);
                    if (!OT) continue;

                    const float D = FVector::DistSquared2D(MyLoc, OT->GetTransform().GetLocation());
                    if (D < BestSq) { BestSq = D; Best = Other; }
                }
                Combats[i].Target = Best;
            }
        });
}
