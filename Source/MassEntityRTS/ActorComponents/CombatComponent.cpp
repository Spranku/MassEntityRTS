// Fill out your copyright notice in the Description page of Project Settings.


#include "ActorComponents/CombatComponent.h"
#include "ActorComponents/HealthComponent.h"
#include "Core/RTS_BasePawn.h"
#include "Interfaces/ActionsInterface.h"
#include "Interfaces/FractionInterface.h"
#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetMathLibrary.h"
#include "Navigation/PathFollowingComponent.h"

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
	bIsChasing = false;
	TimeSinceMoveAttempt = 0.f;
	UE_LOG(LogTemp, Warning, TEXT("[%s] StartAttack OK -> %s"), *GetOwner()->GetName(), *Target->GetName());
	return true;
}

void UCombatComponent::StopCombat()
{
	CurrentTarget.Reset();
	bIsChasing = false;
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
		if (AAIController* AI = Cast<AAIController>(Pawn->GetController()))
			AI->StopMovement();
}

void UCombatComponent::ApplyDamageToTarget()
{
	AActor* Target = CurrentTarget.Get();
	if (!IsValid(Target)) return;
	if (auto* HC = Target->FindComponentByClass<UHealthComponent>())
		HC->ApplyDamage(Damage, GetOwner());
}


// Called when the game starts
void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(LogTemp, Warning, TEXT("[%s] CombatComponent BeginPlay, tickEnabled=%d, canEverTick=%d"),
		*GetOwner()->GetName(),
		PrimaryComponentTick.bStartWithTickEnabled,
		PrimaryComponentTick.bCanEverTick);
	// ...
	
}


// Called every frame
void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	//UE_LOG(LogTemp, Warning, TEXT("[%s] Tick inCombat=%d"),
	//	*GetOwner()->GetName(), IsInCombat());
	AActor* Target = CurrentTarget.Get();
	if (!Target) return;

	
	if (auto* HC = Target->FindComponentByClass<UHealthComponent>(); HC && HC->IsDead())
	{
		StopCombat();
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
	const float RangeSq = AttackRange * AttackRange;

	if (DistSq <= RangeSq)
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

	
	TimeSinceMoveAttempt += DeltaTime;
	if (bIsChasing) return;
	if (TimeSinceMoveAttempt < 0.3f) return;

	TimeSinceMoveAttempt = 0.f;
	AAIController* AI = Cast<AAIController>(Pawn->GetController());
	if (!AI) return;

	const float Accept = FMath::Max(AttackRange * 0.85f, 50.f);
	auto Res = AI->MoveToActor(Target, Accept, /*bStopOnOverlap*/ true, /*bUsePathfinding*/ true, false);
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
	AActor* Owner = GetOwner();
	if (!IsValid(Owner) || !IsValid(Other) || Other == Owner) return false;
	if (!Owner->GetClass()->ImplementsInterface(UFractionInterface::StaticClass())) return false;
	if (!Other->GetClass()->ImplementsInterface(UFractionInterface::StaticClass())) return false;
	return IFractionInterface::Execute_GetFraction(Owner)
		!= IFractionInterface::Execute_GetFraction(Other);
}

