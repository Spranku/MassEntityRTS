// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CombatComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAttackPerformed, AActor*, Target);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MASSENTITYRTS_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UCombatComponent();

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") 
    float Damage = 10.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") 
    float AttackRange = 150.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") 
    float AttackCooldown = 1.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") 
    float FaceTurnSpeed = 8.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat") 
    bool bUseAnimNotifyForDamage = false;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
    float MoveRefreshRate = 0.4f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
    float AutoAcquireRadius = 1500.f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat")
    bool bAutoAcquireOnTargetDeath = true;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
    TArray<TSoftObjectPtr<UAnimMontage>> AttackMontages;

    UPROPERTY(BlueprintAssignable) 
    FOnAttackPerformed OnAttackPerformed;

    UFUNCTION(BlueprintCallable) 
    bool StartAttack(AActor* Target);

    UFUNCTION(BlueprintCallable) 
    void StopCombat();

    UFUNCTION(BlueprintCallable)
    void ApplyDamageToTarget();

    UFUNCTION(BlueprintPure) bool IsInCombat() const { return CurrentTarget.IsValid(); }
    UFUNCTION(BlueprintPure) AActor* GetTarget() const { return CurrentTarget.Get(); }

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:	
	
    TWeakObjectPtr<AActor> CurrentTarget;
    float LastAttackTime = -BIG_NUMBER;
    float TimeSinceMoveAttempt = 0.f;
    bool bIsChasing = false;

    void UpdateChaseOrAttack(float DeltaTime);

    void FaceTarget(APawn* Pawn, AActor* Target, float DeltaTime);

    void TryPerformAttack();

    bool IsHostile(AActor* Other) const;

    AActor* FindNearestHostile(float Radius) const;

    float LateralOffset = 0.f;
};
