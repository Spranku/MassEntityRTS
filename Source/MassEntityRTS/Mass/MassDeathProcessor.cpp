// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/MassDeathProcessor.h"
#include "Async/Async.h"
#include "Engine/World.h"
#include "MassEntitySubsystem.h"
#include "MassExecutionContext.h"
#include "MassEntityQuery.h"
#include "MassEntityManager.h"
#include "Mass/Fragments.h"
#include "MassCommonFragments.h"
#include "Mass/MassProxyRegistry.h"
#include "Mass/MassUnitProxy.h"

UMassDeathProcessor::UMassDeathProcessor() : Query(*this)
{
    ExecutionFlags = (int32)EProcessorExecutionFlags::All;
    ProcessingPhase = EMassProcessingPhase::PostPhysics;
    bAutoRegisterWithProcessingPhases = true;
}

void UMassDeathProcessor::ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager)
{
    Query.AddRequirement<FHealthFragment>(EMassFragmentAccess::ReadOnly);
}

void UMassDeathProcessor::Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context)
{
    TArray<FMassEntityHandle> ToKill;

    Query.ForEachEntityChunk(Context, [&](FMassExecutionContext& Ctx)
        {
            const auto Health = Ctx.GetFragmentView<FHealthFragment>();
            for (int32 i = 0; i < Ctx.GetNumEntities(); ++i)
                if (Health[i].bDead)
                    ToKill.Add(Ctx.GetEntity(i));
        });

    if (ToKill.Num() == 0) return;

    auto* World = Context.GetWorld();
    TWeakObjectPtr<UWorld> WeakWorld = World;
    TSharedPtr<TArray<FMassEntityHandle>> Shared = MakeShared<TArray<FMassEntityHandle>>(MoveTemp(ToKill));

    AsyncTask(ENamedThreads::GameThread, [Shared, WeakWorld]()
        {
            auto* W = WeakWorld.Get();
            if (!W) return;
            auto* MassSub = W->GetSubsystem<UMassEntitySubsystem>();
            if (!MassSub) return;
            FMassEntityManager& EM = MassSub->GetMutableEntityManager();

            for (FMassEntityHandle E : *Shared)
            {
                if (AMassUnitProxy* P = FMassProxyRegistry::Find(E))
                    P->Destroy();
                FMassProxyRegistry::Unregister(E);
                if (EM.IsEntityValid(E))
                    EM.DestroyEntity(E);
            }
        });
}
