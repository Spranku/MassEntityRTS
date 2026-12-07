// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/RTS_PlayerController.h"
#include "InputMappingContext.h"
#include "ActorComponents/HealthComponent.h"
#include "ActorComponents/CombatComponent.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Core/RTS_BasePawn.h"
#include "HUD/RTSHUD.h"
#include "Engine/OverlapResult.h"
#include "EngineUtils.h"

ARTS_PlayerController::ARTS_PlayerController()
{
	bShowMouseCursor = true;
}

void ARTS_PlayerController::BeginPlay()
{
	Super::BeginPlay();

	RTSHUD = Cast<ARTSHUD>(GetHUD());
}

void ARTS_PlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	static float LastStatTime = 0.f;
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastStatTime < 1.f) return;
	LastStatTime = Now;

	int32 AliveP = 0, EngagedP = 0, AliveE = 0, EngagedE = 0;
	for (TActorIterator<ARTS_BasePawn> It(GetWorld()); It; ++It)
	{
		const bool bDead = It->HealthComponent && It->HealthComponent->IsDead();
		const bool bEng = It->CombatComponent && It->CombatComponent->IsInCombat();
		if (It->FractionID == FractionID)
		{
			if (!bDead) { ++AliveP; if (bEng) ++EngagedP; }
		}
		else
		{
			if (!bDead) { ++AliveE; if (bEng) ++EngagedE; }
		}
	}
}

void ARTS_PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (!DefaultInputMappingContext) return;

	if (auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Subsystem->AddMappingContext(DefaultInputMappingContext, 0);
		//UE_LOG(LogTemp, Warning, TEXT("Success add maxipng context"));
	}

	if (auto* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
	{
		//UE_LOG(LogTemp, Warning, TEXT("Action bound"));
		EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Completed, this, &ARTS_PlayerController::Select);
		EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Started, this, &ARTS_PlayerController::SelectStart);
		EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Triggered, this, &ARTS_PlayerController::SelectOnGoing);
		EnhancedInputComponent->BindAction(AttackAction, ETriggerEvent::Started, this, &ARTS_PlayerController::TryAttack);
		EnhancedInputComponent->BindAction(SelectAction, ETriggerEvent::Completed, this, &ARTS_PlayerController::SelectEnd);
		EnhancedInputComponent->BindAction(CommandAction, ETriggerEvent::Completed, this, &ARTS_PlayerController::CommandSelectedActors);
	}
}

void ARTS_PlayerController::Select(const FInputActionValue& Value)
{
	FHitResult HitResult;
	GetHitResultUnderCursor(ECollisionChannel::ECC_Camera, false, HitResult);

	// Deselect previously selected actor
	if (SelectedActor)
	{
		if (SelectedActor->GetClass()->ImplementsInterface(USelectableInterface::StaticClass()))
		{
			ISelectableInterface::Execute_SelectActor(SelectedActor, false);
		}
	}

	SelectedActor = HitResult.GetActor();

	if (SelectedActor)
	{
		if (SelectedActor->GetClass()->ImplementsInterface(USelectableInterface::StaticClass()))
		{
			ISelectableInterface::Execute_SelectActor(SelectedActor, true);
		}
	}
}

void ARTS_PlayerController::CommandSelectedActors(const FInputActionValue& Value)
{
	FHitResult HitResult;
	GetHitResultUnderCursor(ECollisionChannel::ECC_Camera, false, HitResult);
	if (!HitResult.bBlockingHit) return;


	/* Any actors */
	if (SelectedActors.Num() > 0)
	{
		int i = SelectedActors.Num() / -2;
 		for (auto* Actor : SelectedActors)
		{
			if (Actor)
			{
				if (Actor->GetClass()->ImplementsInterface(UFractionInterface::StaticClass()))
				{
					int32 ActorFraction = IFractionInterface::Execute_GetFraction(Actor);
					if (FractionID != ActorFraction) continue;
				}

				if (Actor && Actor->GetClass()->ImplementsInterface(UNavigableInterface::StaticClass()))
				{
					INavigableInterface::Execute_MoveToLocation(Actor, HitResult.Location + FVector(0, 100 * i, 0));
					++i;
				}
			}
		}
	}
	else 
	{
		/* Once actor */
		if (SelectedActor)
		{
			if (SelectedActor->GetClass()->ImplementsInterface(UFractionInterface::StaticClass()))
			{
				int32 ActorFraction = IFractionInterface::Execute_GetFraction(SelectedActor);
				if (FractionID != ActorFraction) return;
			}

			//UE_LOG(LogTemp, Warning, TEXT("CommandAction: %s"), *SelectedActor->GetName());

			if (SelectedActor->GetClass()->ImplementsInterface(UNavigableInterface::StaticClass()))
			{
				INavigableInterface::Execute_MoveToLocation(SelectedActor, HitResult.Location);
			}
		}
	}
}

void ARTS_PlayerController::SelectStart(const FInputActionValue& Value)
{
	float MouseX, MouseY;
	GetMousePosition(MouseX, MouseY);

	SelectionStartPosition = FVector2D(MouseX, MouseY);
	//UE_LOG(LogTemp, Display, TEXT("Selection started"));
}

void ARTS_PlayerController::SelectOnGoing(const FInputActionValue& Value)
{
	float MouseX, MouseY;
	GetMousePosition(MouseX, MouseY);
	SelectionSize = FVector2D(MouseX - SelectionStartPosition.X, MouseY - SelectionStartPosition.Y);
	//UE_LOG(LogTemp, Warning, TEXT("SelectOnGoing"));
	if (RTSHUD)
	{
		RTSHUD->ShowSelectionRect(SelectionStartPosition, SelectionSize);
	}
}

void ARTS_PlayerController::SelectEnd(const FInputActionValue& Value)
{
	//UE_LOG(LogTemp, Warning, TEXT("Select End"));
	constexpr float DELAY_TIME = 0.2f;

	if (!RTSHUD) return;
	RTSHUD->HideSelectionRect();

	FTimerHandle TimerHandle;
	auto World = GetWorld();
	if (World)
	{
		World->GetTimerManager().SetTimer(TimerHandle, this, &ARTS_PlayerController::SelectMultiplyActors, DELAY_TIME, false);
	}

}

void ARTS_PlayerController::TryAttack(const FInputActionValue& Value)
{
	if (SelectedActors.IsEmpty()) return;

	TArray<AActor*> Units = SelectedActors;
	if (Units.IsEmpty() && IsValid(SelectedActor)) Units.Add(SelectedActor);
	if (Units.IsEmpty()) return;

	FHitResult Hit;
	GetHitResultUnderCursor(ECC_Visibility, false, Hit);
	if (!Hit.bBlockingHit) return;

	/* Get all enemies near click point */
	constexpr float ClickRadius = 1200.f;
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams ObjParams(ECC_Pawn);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ClickAcquire), false, this);
	GetWorld()->OverlapMultiByObjectType(
		Overlaps, Hit.Location, FQuat::Identity, ObjParams,
		FCollisionShape::MakeSphere(ClickRadius), Params);

	TArray<AActor*> Enemies;
	Enemies.AddUnique(Hit.GetActor());
	for (const FOverlapResult& O : Overlaps)
	{
		auto* A = O.GetActor();
		if (!IsValid(A)) continue;
		if (!A->GetClass()->ImplementsInterface(UFractionInterface::StaticClass())) continue;
		if (IFractionInterface::Execute_GetFraction(A) == FractionID) continue;
		if (auto* HC = A->FindComponentByClass<UHealthComponent>(); HC && HC->IsDead()) continue;
		Enemies.AddUnique(A);
	}
	if (Enemies.IsEmpty()) return;

	/* Near enemy for every unit */
	for (AActor* Unit : Units)
	{
		if (!IsValid(Unit)) continue;
		if (!Unit->GetClass()->ImplementsInterface(UActionsInterface::StaticClass())) continue;

		/* Sort by distance */
		Enemies.Sort([Unit](const AActor& A, const AActor& B)
			{
				return FVector::DistSquared2D(Unit->GetActorLocation(), A.GetActorLocation())
					< FVector::DistSquared2D(Unit->GetActorLocation(), B.GetActorLocation());
			});

		const int32 Pick = FMath::RandRange(0, FMath::Min(2, Enemies.Num() - 1));
		IActionsInterface::Execute_Attack(Unit, Enemies[Pick]);
	}
}

void ARTS_PlayerController::SelectMultiplyActors()
{
	if (!RTSHUD) return;

	/* Deselect old selected actors */
	for (auto* i : SelectedActors)
	{
		if (i && i->GetClass()->ImplementsInterface(USelectableInterface::StaticClass()))
		{
			ISelectableInterface::Execute_SelectActor(i, false);
		}
	}

	/* Select new actors */
	SelectedActors.Empty();
	RTSHUD->HideSelectionRect();
	TArray<ARTS_BasePawn*> AllSelectedActors = RTSHUD->GetSelectedActors();

	/* Alone actor */
	if (AllSelectedActors.Num() == 1)
	{
		auto* Actor = AllSelectedActors[0];
		if (Actor && Actor->GetClass()->ImplementsInterface(USelectableInterface::StaticClass()))
		{
			ISelectableInterface::Execute_SelectActor(Actor, true);
			SelectedActors.AddUnique(Actor);
		}
	}
	else
	{
		for (auto* Actor : AllSelectedActors)
		{
			if (Actor && Actor->GetClass()->ImplementsInterface(USelectableInterface::StaticClass()))
			{
				int32 ActorFraction = IFractionInterface::Execute_GetFraction(Actor);
				if (FractionID != ActorFraction) { continue; }
			}

			if (Actor && Actor->GetClass()->ImplementsInterface(USelectableInterface::StaticClass()))
			{
				ISelectableInterface::Execute_SelectActor(Actor, true);
				SelectedActors.AddUnique(Actor);
			}
		}
	}
	OnActorSelectedDelegate.Broadcast(SelectedActors);
}
