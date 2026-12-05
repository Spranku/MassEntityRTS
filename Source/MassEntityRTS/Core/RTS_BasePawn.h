// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/SelectableInterface.h"
#include "Interfaces/NavigableInterface.h"
#include "Interfaces/BasePawnInterface.h"
#include "Interfaces/FractionInterface.h"
#include "Interfaces/ActionsInterface.h"
#include "Types/CommonData.h"
#include "RTS_BasePawn.generated.h"

class UCapsuleComponent;
class USkeletalMeshComponent;
class UFloatingPawnMovement;
class UHealthComponent;
class UCombatComponent;

UCLASS()
class MASSENTITYRTS_API ARTS_BasePawn : public APawn, public ISelectableInterface, public INavigableInterface, public IBasePawnInterface, public IFractionInterface, public IActionsInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	ARTS_BasePawn();

	virtual void SelectActor_Implementation(const bool bSelect) override;

	virtual void MoveToLocation_Implementation(const FVector TargetLocation) override;

	void Attack_Implementation(AActor* Target) override;

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	UFUNCTION()
	void DeselectActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RTS")
	UHealthComponent* HealthComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RTS")
	UCombatComponent* CombatComponent;

private:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Collision, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCapsuleComponent> CapsuleComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Pawn, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> SelectedIndicator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Collision, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFloatingPawnMovement> FloatingPawnMovement;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Pawn, meta = (AllowPrivateAccess = "true"))
	EPawnType PawnType = EPawnType::Villager;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Pawn, meta = (AllowPrivateAccess = "true"))
	int32 FractionID = 1;

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	void OrientPawnToMovement();

	UFUNCTION() 
	void HandleDeath(AActor* Killer);

	UFUNCTION() 
	void HandleDamageTaken(float Amount, AActor* DamageInstigator);

	bool bMoving = false;

	FVector MoveTargetLocation = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Pawn Settings")
	float AcceptanceDistance = 50.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Pawn Settings")
	float CharacterMoveSpeed = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Pawn Settings")
	float CharacterTurnSpeed = 5.0f;

private:	

	int32 GetFraction_Implementation() const override { return FractionID; }

	EPawnType GetPawnType_Implementation() const override { return PawnType; }

	void SetFraction_Implementation(int32 NewFraction) override { FractionID = NewFraction; }

};
