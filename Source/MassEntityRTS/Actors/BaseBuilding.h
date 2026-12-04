// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/SelectableInterface.h"
#include "Interfaces/FractionInterface.h"
#include "BaseBuilding.generated.h"

class UStaticMeshComponent;

UCLASS()
class MASSENTITYRTS_API ABaseBuilding : public AActor, public ISelectableInterface, public IFractionInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ABaseBuilding();

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Pawn, meta = (AllowPrivateAccess = "true"))
	int32 FractionID = 0;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	virtual void SelectActor_Implementation(const bool bSelect) override;

private:	

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Building, meta = (AllowPrivateAccess = true))
	TObjectPtr<UStaticMeshComponent> StaticMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Building, meta = (AllowPrivateAccess = true))
	TObjectPtr<UStaticMeshComponent> SelectedIndicator;

	int32 GetFraction_Implementation() const override { return FractionID; }

	void SetFraction_Implementation(int32 NewFraction) override { FractionID = NewFraction; }
};
