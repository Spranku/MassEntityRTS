// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MassUnitProxy.generated.h"

class USkeletalMeshComponent;
class USceneComponent;

UCLASS()
class MASSENTITYRTS_API AMassUnitProxy : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AMassUnitProxy();

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<USceneComponent> SceneComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	UPROPERTY(EditAnywhere, Category = "Anim") 
	TArray<TSoftObjectPtr<UAnimMontage>> AttackMontages;

	UPROPERTY(EditAnywhere, Category = "Anim") 
	TArray<TSoftObjectPtr<UAnimMontage>> DeathMontages;

	UPROPERTY(BlueprintReadWrite, Category = "Anim") 
	float SpeedForAnim = 0.f;

	UPROPERTY(BlueprintReadWrite, Category = "Anim") 
	bool bIsMoving = false;

	UPROPERTY(BlueprintReadWrite, Category = "Anim") 
	bool bIsDead = false;


	UPROPERTY() 
	float LastPlayedAttackTime = -BIG_NUMBER;

	UFUNCTION(BlueprintCallable) 
	void PlayAttackMontage();

	UFUNCTION(BlueprintCallable) 
	void PlayDeathMontage();
};
