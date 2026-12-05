// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "AggroComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MASSENTITYRTS_API UAggroComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UAggroComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aggro") 
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aggro") 
	float AggroRadius = 800.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aggro") 
	float AcquireInterval = 0.5f;

	UPROPERTY(EditAnywhere, Category = "Aggro|Debug") 
	bool bShowDebugRadius = true;

	void ForceAcquire() { AcquireTick(); };

protected:
	// Called when the game starts
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
private:

	FTimerHandle TimerHandle;
	void AcquireTick();
};
