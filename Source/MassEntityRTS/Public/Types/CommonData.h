#pragma once

#include "CoreMinimal.h"
#include "CommonData.generated.h"  

UENUM(BlueprintType)
enum class EPawnType : uint8
{
	Villager UMETA(DisplayName = "Villager"),
	Knight UMETA(DisplayName = "Knight"),
	Archer UMETA(DisplayName = "Archer")
};

UENUM(BlueprintType)
enum class EResourceTypes : uint8
{
	None UMETA(DisplayName = "None"),
	Wood UMETA(DisplayName = "Wood"),
	Food UMETA(DisplayName = "Food"),
	Gold UMETA(DisplayName = "Gold"),
	Stone UMETA(DisplayName = "Stone"),
	Population UMETA(DisplayName = "Population"),
};

USTRUCT(BlueprintType)
struct FResourceData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	EResourceTypes ResourceType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	TSoftObjectPtr<UTexture2D> Texture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	int32 DefaultValue;
};

USTRUCT(BlueprintType)
struct FPawnData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	EPawnType PawnType = EPawnType::Villager;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	FString DisplayName = TEXT("");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	TSoftObjectPtr<UTexture2D> Texture = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Resource")
	int32 BaseHealth = 100;
};

USTRUCT(BlueprintType)
struct FFractionData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fraction")
	FString FractionName = TEXT("");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fraction")
	FLinearColor FractionColor = FLinearColor::Red;
};

