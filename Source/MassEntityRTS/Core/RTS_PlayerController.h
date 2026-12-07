// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/FractionInterface.h"
#include "RTS_PlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class ARTS_BasePawn;
class ARTSHUD;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnActorsSelectedDelegate, const TArray<AActor*>&, SelectedActors);

UCLASS()
class MASSENTITYRTS_API ARTS_PlayerController : public APlayerController, public IFractionInterface
{
	GENERATED_BODY()
	
public:

	ARTS_PlayerController();

	UPROPERTY(EditDefaultsOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputMappingContext> DefaultInputMappingContext;

	UPROPERTY(BlueprintAssignable, Category = "Delegates")
	FOnActorsSelectedDelegate OnActorSelectedDelegate;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Pawn, meta = (AllowPrivateAccess = "true"))
	int32 FractionID = 1;

private:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> SelectAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> CommandAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<ARTSHUD> RTSHUD = nullptr;

	UPROPERTY()
	TObjectPtr<AActor> SelectedActor = nullptr;

	UPROPERTY()
	TArray<AActor*> SelectedActors;

	/* Actor selected variables */
	FVector2D SelectionStartPosition = FVector2D(0);

	FVector2D SelectionSize = FVector2D(0);

	int32 GetFraction_Implementation() const override { return FractionID; }

	void SetFraction_Implementation(int32 NewFraction) override { FractionID = NewFraction; }

protected:

	virtual void BeginPlay() override;

	virtual void Tick(float DeltaTime) override;

	virtual void SetupInputComponent() override;

	void Select(const FInputActionValue& Value);

	void CommandSelectedActors(const FInputActionValue& Value);

	/* Actors selected */
	void SelectStart(const FInputActionValue& Value);

	void SelectOnGoing(const FInputActionValue& Value);

	void SelectEnd(const FInputActionValue& Value);

	void TryAttack(const FInputActionValue& Value);

	void SelectMultiplyActors();

};
