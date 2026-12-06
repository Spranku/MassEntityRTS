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
	Query.ForEachEntityChunk(Context, [](FMassExecutionContext& ChunkContext)
		{
			/* Transform fragment */
			const TConstArrayView<FTransformFragment> Transforms = ChunkContext.GetFragmentView<FTransformFragment>();
			const int32 N = ChunkContext.GetNumEntities();

			for (int32 i = 0; i < N; ++i)
			{
				const FMassEntityHandle E = ChunkContext.GetEntity(i);
				if (AMassUnitProxy* P = FMassProxyRegistry::Find(E))
				{
					const FTransform& Transform = Transforms[i].GetTransform();
					P->SetActorLocationAndRotation(Transform.GetLocation(), Transform.GetRotation());
				}
			}
		});
}
