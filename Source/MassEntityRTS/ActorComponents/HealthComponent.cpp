// Fill out your copyright notice in the Description page of Project Settings.


#include "ActorComponents/HealthComponent.h"

// Sets default values for this component's properties
UHealthComponent::UHealthComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = false;

	// ...
}


void UHealthComponent::ApplyDamage(float Amount, AActor* DamageInstigator)
{
	if (Amount <= 0.f || IsDead()) return;
	Health = FMath::Max(0.f, Health - Amount);
	OnDamageTaken.Broadcast(Amount, DamageInstigator);
	if (Health <= 0.f) OnDeath.Broadcast(DamageInstigator);
}

void UHealthComponent::Heal(float Amount)
{
	if (Amount <= 0.f || IsDead()) return;
	Health = FMath::Min(MaxHealth, Health + Amount);
}

// Called when the game starts
void UHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	// ...
	
}


