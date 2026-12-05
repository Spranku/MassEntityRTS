// Fill out your copyright notice in the Description page of Project Settings.


#include "ActorComponents/AggroComponent.h"
#include "ActorComponents/CombatComponent.h"
#include "ActorComponents/HealthComponent.h"
#include "Interfaces/ActionsInterface.h"
#include "Interfaces/FractionInterface.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "TimerManager.h"

// Sets default values for this component's properties
UAggroComponent::UAggroComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UAggroComponent::BeginPlay()
{
	Super::BeginPlay();

    UE_LOG(LogTemp, Warning, TEXT("[%s] AggroComponent BeginPlay bEnabled=%d interval=%.2f world=%d"),
        *GetOwner()->GetName(), bEnabled, AcquireInterval, GetWorld() != nullptr);

	if (bEnabled && AcquireInterval > 0.f)
		GetWorld()->GetTimerManager().SetTimer(TimerHandle, this, &UAggroComponent::AcquireTick, AcquireInterval, true, 0.2f);
	
}

void UAggroComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorld()->GetTimerManager().ClearTimer(TimerHandle);
	Super::EndPlay(Reason);
}

void UAggroComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

#if ENABLE_DRAW_DEBUG
    if (bShowDebugRadius && GetWorld())
    {
        DrawDebugSphere(GetWorld(), GetOwner()->GetActorLocation(),
            AggroRadius, 24, FColor::Red, false, -1.f, 0, 1.f);
    }
#endif
}

void UAggroComponent::AcquireTick()
{
    AActor* Owner = GetOwner();
    if (!bEnabled || !IsValid(Owner)) return;

    if (auto* Combat = Owner->FindComponentByClass<UCombatComponent>(); Combat && Combat->IsInCombat()) return;
    if (auto* HC = Owner->FindComponentByClass<UHealthComponent>(); HC && HC->IsDead()) return;

    TArray<FOverlapResult> Overlaps;
    FCollisionObjectQueryParams ObjParams(ECC_Pawn);
    FCollisionQueryParams Params(SCENE_QUERY_STAT(Aggro), false, Owner);
    GetWorld()->OverlapMultiByObjectType(
        Overlaps, Owner->GetActorLocation(), FQuat::Identity,
        ObjParams, FCollisionShape::MakeSphere(AggroRadius), Params);

    AActor* Best = nullptr;
    float BestDistSq = FLT_MAX;

    for (const FOverlapResult& O : Overlaps)
    {
        auto* Other = O.GetActor();
        if (!IsValid(Other) || Other == Owner) continue;
        if (!Other->GetClass()->ImplementsInterface(UFractionInterface::StaticClass())) continue;
        if (!Other->GetClass()->ImplementsInterface(UActionsInterface::StaticClass()))  continue;

        if (IFractionInterface::Execute_GetFraction(Owner) ==
            IFractionInterface::Execute_GetFraction(Other)) continue;

        if (auto* HC = Other->FindComponentByClass<UHealthComponent>(); HC && HC->IsDead()) continue;

        const float D = FVector::DistSquared2D(Owner->GetActorLocation(), Other->GetActorLocation());
        if (D < BestDistSq) { BestDistSq = D; Best = Other; }
    }

    if (Best && Owner->GetClass()->ImplementsInterface(UActionsInterface::StaticClass()))
        IActionsInterface::Execute_Attack(Owner, Best);
}


