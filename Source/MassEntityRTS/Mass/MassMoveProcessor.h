// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MassProcessor.h"
#include "MassMoveProcessor.generated.h"

/**
 * 
 */
UCLASS()
class MASSENTITYRTS_API UMassMoveProcessor : public UMassProcessor
{
	GENERATED_BODY()

public:

    UMassMoveProcessor();

protected:

    virtual void ConfigureQueries(const TSharedRef<FMassEntityManager>& EntityManager) override;

    virtual void Execute(FMassEntityManager& EntityManager, FMassExecutionContext& Context) override;

private:

    FMassEntityQuery Query;

};
