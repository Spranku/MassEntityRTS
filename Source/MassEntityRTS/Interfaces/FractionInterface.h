// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "FractionInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UFractionInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class MASSENTITYRTS_API IFractionInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Fraction")
	int32 GetFraction() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Fraction")
	void SetFraction(int32 NewFraction);

};
