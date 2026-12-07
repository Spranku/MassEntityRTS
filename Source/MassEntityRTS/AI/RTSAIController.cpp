// Fill out your copyright notice in the Description page of Project Settings.


#include "AI/RTSAIController.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"

ARTSAIController::ARTSAIController()
{

    bAttachToPawn = true;
    bWantsPlayerState = false;
}

void ARTSAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);

    UE_LOG(LogTemp, Warning, TEXT("[%s] RTS_AIController possessed %s"),
        *GetName(), InPawn ? *InPawn->GetName() : TEXT("NULL"));
}
