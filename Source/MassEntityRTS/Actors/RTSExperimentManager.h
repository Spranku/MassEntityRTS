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

USTRUCT(BlueprintType)
struct FRTSExperimentSummary
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly) FString Mode;
    UPROPERTY(BlueprintReadOnly) FString RunTag;
    UPROPERTY(BlueprintReadOnly) int32 UnitsPerSide = 0;
    UPROPERTY(BlueprintReadOnly) int32 RunIndex = 0;      
    UPROPERTY(BlueprintReadOnly) int32 RunTotal = 0;      
    UPROPERTY(BlueprintReadOnly) float DurationSec = 0.f;

    UPROPERTY(BlueprintReadOnly) float AvgFps = 0.f;
    UPROPERTY(BlueprintReadOnly) float AvgFrameMs = 0.f;
    UPROPERTY(BlueprintReadOnly) float P95FrameMs = 0.f;
    UPROPERTY(BlueprintReadOnly) float MaxFrameMs = 0.f;
    UPROPERTY(BlueprintReadOnly) float AvgGpuMs = 0.f;
    UPROPERTY(BlueprintReadOnly) float AvgDrawCalls = 0.f;

    UPROPERTY(BlueprintReadOnly) int32 PeakAliveP = 0;
    UPROPERTY(BlueprintReadOnly) int32 PeakAliveE = 0;
    UPROPERTY(BlueprintReadOnly) float AvgEngagedP = 0.f;
    UPROPERTY(BlueprintReadOnly) float AvgEngagedE = 0.f;

    UPROPERTY(BlueprintReadOnly) int32 SurvivorsP = 0;
    UPROPERTY(BlueprintReadOnly) int32 SurvivorsE = 0;

    UPROPERTY(BlueprintReadOnly) TArray<float> FrameMsHistory;
    UPROPERTY(BlueprintReadOnly) TArray<float> EngagedPHistory;
    UPROPERTY(BlueprintReadOnly) TArray<float> EngagedEHistory;

    UPROPERTY(BlueprintReadOnly) TArray<FString> Warnings;
    UPROPERTY(BlueprintReadOnly) FString CsvPath;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnExperimentFinished);

UCLASS()
class MASSENTITYRTS_API ARTSExperimentManager : public AActor
{
    GENERATED_BODY()
public:
    ARTSExperimentManager();

    UPROPERTY(BlueprintAssignable, Category = "Experiment")
    FOnExperimentFinished OnExperimentFinished;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment")
    TArray<int32> NSequence = { 25, 50, 100, 500, 1000 };

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Experiment")
    int32 CurrentNIndex = 0;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Experiment")
    bool bQuitOnSeriesEnd = false;

    UPROPERTY(BlueprintReadOnly, Category = "Experiment")
    FRTSExperimentSummary LastSummary;

    UFUNCTION(BlueprintCallable) 
    void RestartExperiment();

    UFUNCTION(BlueprintCallable) 
    void AdvanceToNextN();

    UFUNCTION(BlueprintCallable) 
    void SwitchToMode(EExperimentMode NewMode);

    UFUNCTION(BlueprintCallable) 
    void RunMassEntityTest();

    UFUNCTION(BlueprintPure)    
    bool IsLastNInSequence() const;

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

    void CleanupExperiment();
    void SpawnAll();

    void IssueAttackOrder();
    int32 CountAlive(int32 FractionID, int32& OutEngaged) const;

    static float Percentile(TArray<float> Values, float P);
    static float Mean(const TArray<float>& Values);
    void BuildSummaryFromCsv();
};