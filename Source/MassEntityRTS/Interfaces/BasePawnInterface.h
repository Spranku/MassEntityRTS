// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Types/CommonData.h"
#include "BasePawnInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UBasePawnInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class MASSENTITYRTS_API IBasePawnInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Navigable Interface")
	EPawnType GetPawnType() const;
};
