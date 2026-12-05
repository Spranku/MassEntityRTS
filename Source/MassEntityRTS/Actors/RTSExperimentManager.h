#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RTSExperimentManager.generated.h"

class ARTSActorSpawner;
class ARTS_BasePawn;

UENUM(BlueprintType)
enum class EExperimentMode : uint8
{
    OOP  UMETA(DisplayName = "OOP (Actor+Component)"),
    Mass UMETA(DisplayName = "Mass Entity")
};

UCLASS()
class MASSENTITYRTS_API ARTSExperimentManager : public AActor
{
    GENERATED_BODY()
public:
    ARTSExperimentManager();

    /* Experiment mode sets from GamemMode */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment")
    EExperimentMode Mode = EExperimentMode::OOP;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment")
    FString RunTag = TEXT("default");

    /* How much unit by the fraction */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment")
    int32 UnitsPerSide = 100;

    /*  Spawners for two fractions 
     *  (for enemy Seed+1 & FractionID=2). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment")
    TArray<ARTSActorSpawner*> PlayerSpawners;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment")
    TArray<ARTSActorSpawner*> EnemySpawners;

    /* Count of second before attack comand */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment") 
    float WarmupTime = 2.f;
    /* Time of battle */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment") 
    float DurationTime = 30.f;
    /* Friquenct of set CSV data */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment") 
    float SampleInterval = 0.5f;

    /** Save path CSV.  Saved/Profiling/. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment")
    FString CsvSubfolder = TEXT("RTSExperiment");

    UFUNCTION(BlueprintCallable) void StartExperiment();

protected:
    virtual void BeginPlay() override;

    virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
    FTimerHandle WarmupTimer;
    FTimerHandle SampleTimer;
    FTimerHandle EndTimer;

    double ExperimentStartTime = 0.0;
    double CombatStartTime = 0.0;
    int32  SampleIndex = 0;

    FString CsvFilePath;
    TArray<FString> CsvLines;

    void OnWarmupEnd();
    void OnSampleTick();
    void OnExperimentEnd();

    void WriteCsvHeader();
    void AppendCsvLine();
    void FlushCsv();

    void IssueAttackOrder();
    int32 CountAlive(int32 FractionID, int32& OutEngaged) const;
};