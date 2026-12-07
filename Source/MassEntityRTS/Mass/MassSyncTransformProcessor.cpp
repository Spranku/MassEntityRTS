// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/MassSyncTransformProcessor.h"
#include "MassCommonFragments.h"
#include "MassExecutionContext.h"
#include "MassEntityQuery.h"
#include "Mass/Fragments.h"
#include "Mass/MassProxyRegistry.h"
#include "Mass/MassUnitProxy.h"

UMassSyncTransformProcessor::UMassSyncTransformProcessor() : Query(*this) // Auto registration Query in processor (replacing Query.RegisterWithProcessor(*this))
{
	ExecutionFlags = (int32)EProcessorExecutionFlags::All;
	ProcessingPhase = EMassProcessingPhase::PrePhysics;
	bAutoRegisterWithProcessingPhases = true;
	bRequiresGameThreadExecution = true;
}

void UMassSyncTransformProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
	Query.AddRequirement<FTransformFragment>(EMassFragmentAccess::ReadOnly);
}

void UMassSyncTransformProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    Query.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
        {
            const auto Transforms = Ctx.GetFragmentView<FTransformFragment>();
            const int32 N = Ctx.GetNumEntities();

            for (int32 i = 0; i < N; ++i)
            {
                const FMassEntityHandle E = Ctx.GetEntity(i);
                AMassUnitProxy* P = FMassProxyRegistry::Find(E);
                if (!P) continue;

                /* Death won`t move or animated */
                if (const FHealthFragment* H = EntityManager.GetFragmentDataPtr<FHealthFragment>(E); H && H->bDead)
                {
                    if (!P->bIsDead) { P->bIsDead = true; P->SpeedForAnim = 0.f; }
                    continue;
                }

                const FTransform& T = Transforms[i].GetTransform();
                const float Delta = FVector::Dist2D(P->GetActorLocation(), T.GetLocation());

                P->SpeedForAnim = (Delta > 0.5f) ? 600.0f : 0.f;

                if (const FCombatFragment* C = EntityManager.GetFragmentDataPtr<FCombatFragment>(E))
                {
                    if (C->LastAttackTime > P->LastPlayedAttackTime)
                    {
                        P->LastPlayedAttackTime = C->LastAttackTime;
                        P->PlayAttackMontage();
                    }
                }

                P->SetActorLocationAndRotation(T.GetLocation(), T.GetRotation());
            }
        });
}
