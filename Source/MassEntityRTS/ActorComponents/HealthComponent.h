// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "HealthComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDamageTaken, float, Amount, AActor*, Instigator);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeath, AActor*, Killer);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MASSENTITYRTS_API UHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UHealthComponent();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Health") 
	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Health") 
	float Health = 100.f;

	UPROPERTY(BlueprintAssignable) 
	FOnDamageTaken OnDamageTaken;

	UPROPERTY(BlueprintAssignable) 
	FOnDeath OnDeath;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Health")
	TArray<TSoftObjectPtr<UAnimMontage>> DeathMontages;

	UFUNCTION(BlueprintCallable) 
	void ApplyDamage(float Amount, AActor* DamageInstigator);

	UFUNCTION(BlueprintCallable) 
	void Heal(float Amount);

	UFUNCTION(BlueprintPure) 
	bool IsDead() const { return Health <= 0.f; }

	UFUNCTION(BlueprintPure) 
	float GetHealthPercent() const { return MaxHealth > 0.f ? Health / MaxHealth : 0.f; }

protected:
	// Called when the game starts
	virtual void BeginPlay() override;	
};
