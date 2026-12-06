// Fill out your copyright notice in the Description page of Project Settings.


#include "Mass/MassUnitProxy.h"

// Sets default values
AMassUnitProxy::AMassUnitProxy()
{
	PrimaryActorTick.bCanEverTick = false;

	SkeletalMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Mesh"));
	RootComponent = SkeletalMesh;
	SkeletalMesh->SetCollisionProfileName(TEXT("Pawn"));
}


