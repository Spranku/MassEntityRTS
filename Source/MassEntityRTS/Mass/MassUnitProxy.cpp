// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/MassUnitProxy.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"

// Sets default values
AMassUnitProxy::AMassUnitProxy()
{
	PrimaryActorTick.bCanEverTick = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;

	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	SkeletalMesh->SetupAttachment(Root);
	SkeletalMesh->SetCollisionProfileName(TEXT("Pawn"));
}

void AMassUnitProxy::PlayAttackMontage()
{
	if (AttackMontages.Num() == 0) return;

	const int32 Idx = FMath::RandRange(0, AttackMontages.Num() - 1);
	auto* AnimMontage = AttackMontages[Idx].LoadSynchronous();
	if (!AnimMontage) return;

	if (auto* AnimInstance = SkeletalMesh->GetAnimInstance())
		AnimInstance->Montage_Play(AnimMontage);
}

void AMassUnitProxy::PlayDeathMontage()
{
	if (DeathMontages.Num() == 0) return;
	const int32 Idx = FMath::RandRange(0, DeathMontages.Num() - 1);
	UAnimMontage* AnimMontage = DeathMontages[Idx].LoadSynchronous();
	if (!AnimMontage) return;

	if (auto* AnimInstance = SkeletalMesh->GetAnimInstance())
		AnimInstance->Montage_Play(AnimMontage);
	SkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}


