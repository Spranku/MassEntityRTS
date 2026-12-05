// Fill out your copyright notice in the Description page of Project Settings.


#include "ActorComponents/CombatComponent.h"
#include "ActorComponents/HealthComponent.h"
#include "ActorComponents/AggroComponent.h"
#include "Core/RTS_BasePawn.h"
#include "Interfaces/ActionsInterface.h"
#include "Interfaces/FractionInterface.h"
#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetMathLibrary.h"
#include "Navigation/PathFollowingComponent.h"
#include "Engine/OverlapResult.h"

// Sets default values for this component's properties
UCombatComponent::UCombatComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;   
	// ...
}


bool UCombatComponent::StartAttack(AActor* Target)
{
	if (!IsValid(Target)) { UE_LOG(LogTemp, Warning, TEXT("[%s] StartAttack: invalid target"), *GetOwner()->GetName()); return false; }
	if (!IsHostile(Target)) { UE_LOG(LogTemp, Warning, TEXT("[%s] StartAttack: NOT hostile -> %s"), *GetOwner()->GetName(), *Target->GetName()); return false; }
	if (!IsValid(Target) || !IsHostile(Target)) return false;

	if (auto* HC = Target->FindComponentByClass<UHealthComponent>(); HC && HC->IsDead())
		return false;

	CurrentTarget = Target;
	LateralOffset = FMath::FRandRange(-0.9f, 0.9f) * AttackRange; 
	bIsChasing = false;
	TimeSinceMoveAttempt = 1.f;
	return true;
}

void UCombatComponent::StopCombat()
{
	CurrentTarget.Reset();
	bIsChasing = false;
	TimeSinceMoveAttempt = 0.f;
	if (auto* Pawn = Cast<APawn>(GetOwner())) if (AAIController* AI = Cast<AAIController>(Pawn->GetController())) 
		AI->StopMovement();
}

void UCombatComponent::ApplyDamageToTarget()
{
	auto* Target = CurrentTarget.Get();
	if (!IsValid(Target)) return;
	if (auto* HC = Target->FindComponentByClass<UHealthComponent>())
		HC->ApplyDamage(Damage, GetOwner());
}


// Called when the game starts
void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	LateralOffset = FMath::FRandRange(-0.6f, 0.6f) * AttackRange;
	// ...
	
}


// Called every frame
void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	auto* Target = CurrentTarget.Get();
	if (!Target) { bIsChasing = false; return; }

	if (auto* HC = Target->FindComponentByClass<UHealthComponent>(); HC && HC->IsDead())
	{
		StopCombat();
		if (bAutoAcquireOnTargetDeath)
		{
			if (auto* Next = FindNearestHostile(AutoAcquireRadius))
			{
				StartAttack(Next);
			}
		}
		return;
	}

	UpdateChaseOrAttack(DeltaTime);
}

void UCombatComponent::UpdateChaseOrAttack(float DeltaTime)
{
	APawn* Pawn = Cast<APawn>(GetOwner());
	AActor* Target = CurrentTarget.Get();
	if (!Pawn || !Target) return;

	const float DistSq = FVector::DistSquared2D(Pawn->GetActorLocation(), Target->GetActorLocation());
	const float RangeSq = FMath::Square(AttackRange * 1.1f);
	const bool  bInRange = DistSq <= RangeSq;

	TimeSinceMoveAttempt += DeltaTime;

	if (bInRange)
	{
		if (bIsChasing)
		{
			if (AAIController* AI = Cast<AAIController>(Pawn->GetController()))
				AI->StopMovement();
			bIsChasing = false;
		}
		FaceTarget(Pawn, Target, DeltaTime);
		TryPerformAttack();
		return;
	}

	if (TimeSinceMoveAttempt < MoveRefreshRate) return;
	TimeSinceMoveAttempt = 0.f;

	AAIController* AI = Cast<AAIController>(Pawn->GetController());
	if (!AI) return;

	const FVector ToTarget = (Target->GetActorLocation() - Pawn->GetActorLocation()).GetSafeNormal2D();
	if (ToTarget.IsNearlyZero()) return;

	const FVector Tangent = FVector::CrossProduct(FVector::UpVector, ToTarget);
	const FVector Goal = Target->GetActorLocation()
		- ToTarget * (AttackRange * 0.7f)
		+ Tangent * LateralOffset;

	const float Accept = FMath::Max(AttackRange * 0.25f, 50.f);

	const auto Res = AI->MoveToLocation(
		Goal,
		Accept,
		/*bStopOnOverlap*/ true,
		/*bUsePathfinding*/ true,
		/*bProjectDestinationToNavigation*/ true,
		/*bCanStrafe*/ false);

	bIsChasing = (Res != EPathFollowingRequestResult::Failed);
}

void UCombatComponent::FaceTarget(APawn* Pawn, AActor* Target, float DeltaTime)
{
	const FVector Dir = (Target->GetActorLocation() - Pawn->GetActorLocation()).GetSafeNormal2D();
	if (Dir.IsNearlyZero()) return;
	FRotator Desired = UKismetMathLibrary::MakeRotFromX(Dir);
	Desired.Pitch = 0.f; Desired.Roll = 0.f;
	Pawn->SetActorRotation(FMath::RInterpTo(Pawn->GetActorRotation(), Desired, DeltaTime, FaceTurnSpeed));
}

void UCombatComponent::TryPerformAttack()
{
	const float Now = GetWorld()->GetTimeSeconds();

	if (Now - LastAttackTime < AttackCooldown) return;
	LastAttackTime = Now;

	if (!bUseAnimNotifyForDamage)
		ApplyDamageToTarget();

	UE_LOG(LogTemp, Warning, TEXT("[%s] BROADCAST OnAttackPerformed -> %s"),
		*GetOwner()->GetName(), *CurrentTarget->GetName());

	OnAttackPerformed.Broadcast(CurrentTarget.Get());
}

bool UCombatComponent::IsHostile(AActor* Other) const
{
	auto* Owner = GetOwner();
	if (!IsValid(Owner) || !IsValid(Other) || Other == Owner) return false;
	if (!Owner->GetClass()->ImplementsInterface(UFractionInterface::StaticClass())) return false;
	if (!Other->GetClass()->ImplementsInterface(UFractionInterface::StaticClass())) return false;
	return IFractionInterface::Execute_GetFraction(Owner)
		!= IFractionInterface::Execute_GetFraction(Other);
}

AActor* UCombatComponent::FindNearestHostile(float Radius) const
{
	auto* Owner = GetOwner();
	if (!Owner || !Owner->GetClass()->ImplementsInterface(UFractionInterface::StaticClass()))
		return nullptr;

	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjParams(ECC_Pawn);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(CombatAcquire), false, Owner);
	GetWorld()->OverlapMultiByObjectType(
		Overlaps, Owner->GetActorLocation(), FQuat::Identity,
		ObjParams, FCollisionShape::MakeSphere(Radius), Params);

	TArray<AActor*> Candidates;
	for (const FOverlapResult& O : Overlaps)
	{
		auto* Other = O.GetActor();
		if (!IsHostile(Other)) continue;
		if (auto* HC = Other->FindComponentByClass<UHealthComponent>(); HC && HC->IsDead()) continue;
		Candidates.Add(Other);
	}
	if (Candidates.Num() == 0) return nullptr;

	Candidates.Sort([Owner](const AActor& A, const AActor& B)
		{
			return FVector::DistSquared2D(Owner->GetActorLocation(), A.GetActorLocation())
				< FVector::DistSquared2D(Owner->GetActorLocation(), B.GetActorLocation());
		});

	/* Random enemy from 3 nears */
	const int32 Pick = FMath::RandRange(0, FMath::Min(2, Candidates.Num() - 1));
	return Candidates[Pick];
}

