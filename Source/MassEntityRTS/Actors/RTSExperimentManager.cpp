#include "Actors/RTSExperimentManager.h"
#include "Actors/RTSActorSpawner.h"
#include "Core/RTS_BasePawn.h"
#include "ActorComponents/HealthComponent.h"
#include "ActorComponents/CombatComponent.h"
#include "Interfaces/FractionInterface.h"
#include "Interfaces/ActionsInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFileManager.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "EngineUtils.h"
#include "UnrealClient.h"
#include "RHI.h"
#include "RHIStats.h"

ARTSExperimentManager::ARTSExperimentManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ARTSExperimentManager::BeginPlay()
{
    Super::BeginPlay();
    StartExperiment();
}

void ARTSExperimentManager::EndPlay(const EEndPlayReason::Type Reason)
{
    FlushCsv();

    Super::EndPlay(Reason);
}

void ARTSExperimentManager::StartExperiment()
{
    auto* World = GetWorld();
    if (!World) return;

    /* Get all spawners if don`t have */
    if (PlayerSpawners.Num() == 0 || EnemySpawners.Num() == 0)
    {
        for (TActorIterator<ARTSActorSpawner> It(World); It; ++It)
        {
            if (It->FractionID == 1)      PlayerSpawners.Add(*It);
            else if (It->FractionID == 2) EnemySpawners.Add(*It);
        }
    }

    /* Spawn */
    for (ARTSActorSpawner* S : PlayerSpawners) if (S) S->SpawnActors();
    for (ARTSActorSpawner* S : EnemySpawners)  if (S) S->SpawnActors();

    /* CSV path */
    const FString Dir = FPaths::ProjectSavedDir() / TEXT("Profiling") / CsvSubfolder;
    IPlatformFile& PF = FPlatformFileManager::Get().GetPlatformFile();
    PF.CreateDirectoryTree(*Dir);

    const FString ModeStr = (Mode == EExperimentMode::OOP) ? TEXT("OOP") : TEXT("Mass");

    const FString FileName = FString::Printf(TEXT("%s_%s_N%d_%s.csv"),
                                            *ModeStr, *RunTag, UnitsPerSide,
                                            *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));
                                             CsvFilePath = Dir / FileName;

    WriteCsvHeader();

    ExperimentStartTime = FPlatformTime::Seconds();
    SampleIndex = 0;

    World->GetTimerManager().SetTimer(WarmupTimer, this, &ARTSExperimentManager::OnWarmupEnd, WarmupTime, false);
}

void ARTSExperimentManager::OnWarmupEnd()
{
    CombatStartTime = FPlatformTime::Seconds();
    IssueAttackOrder();

    auto* World = GetWorld();
    if (!World) return;

    World->GetTimerManager().SetTimer(SampleTimer, this, &ARTSExperimentManager::OnSampleTick,
        SampleInterval, true, 0.f);
    World->GetTimerManager().SetTimer(EndTimer, this, &ARTSExperimentManager::OnExperimentEnd,
        DurationTime, false);
}

void ARTSExperimentManager::IssueAttackOrder()
{
    auto* World = GetWorld();
    if (!World) return;

    /* Player attack near enemy */
    TArray<ARTS_BasePawn*> Players, Enemies;
    for (TActorIterator<ARTS_BasePawn> It(World); It; ++It)
    {
        ARTS_BasePawn* P = *It;
        if (!P || !P->HealthComponent || P->HealthComponent->IsDead()) continue;
        if (!P->GetClass()->ImplementsInterface(UFractionInterface::StaticClass())) continue;

        const int32 F = IFractionInterface::Execute_GetFraction(P);
        (F == 1 ? Players : Enemies).Add(P);
    }
    if (Players.Num() == 0 || Enemies.Num() == 0) return;

    for (auto* Player : Players)
    {
        /* Near enemy */
        ARTS_BasePawn* Best = nullptr;
        float BestSq = FLT_MAX;
        for (auto* E : Enemies)
        {
            if (!E->HealthComponent || E->HealthComponent->IsDead()) continue;
            const float D = FVector::DistSquared2D(Player->GetActorLocation(), E->GetActorLocation());
            if (D < BestSq) { BestSq = D; Best = E; }
        }
        if (Best && Player->GetClass()->ImplementsInterface(UActionsInterface::StaticClass()))
            IActionsInterface::Execute_Attack(Player, Best);
    }
}

void ARTSExperimentManager::OnSampleTick()
{
    AppendCsvLine();
    ++SampleIndex;
}

void ARTSExperimentManager::OnExperimentEnd()
{
    auto* World = GetWorld();
    if (World)
    {
        World->GetTimerManager().ClearTimer(SampleTimer);
    }
    AppendCsvLine();   /* final */
    FlushCsv();
    UE_LOG(LogTemp, Warning, TEXT("[Experiment] done -> %s"), *CsvFilePath);
}

int32 ARTSExperimentManager::CountAlive(int32 FactionID, int32& OutEngaged) const
{
    OutEngaged = 0;
    int32 Alive = 0;
    auto* World = GetWorld();
    if (!World) return 0;

    for (TActorIterator<ARTS_BasePawn> It(World); It; ++It)
    {
        const ARTS_BasePawn* P = *It;
        if (!P) continue;
        if (P->HealthComponent && P->HealthComponent->IsDead()) continue;
        if (!P->GetClass()->ImplementsInterface(UFractionInterface::StaticClass())) continue;
        if (IFractionInterface::Execute_GetFraction(const_cast<ARTS_BasePawn*>(P)) != FactionID) continue;
        ++Alive;
        if (P->CombatComponent && P->CombatComponent->IsInCombat()) ++OutEngaged;
    }
    return Alive;
}

void ARTSExperimentManager::WriteCsvHeader()
{
    CsvLines.Add(TEXT(
        "timestamp_s,combat_s,sample_idx,mode,tag,units_per_side,"
        "frame_ms,fps,gpu_ms,draw_calls,primitives,"
        "alive_p,engaged_p,alive_e,engaged_e"));
}

void ARTSExperimentManager::AppendCsvLine()
{
    const double Now = FPlatformTime::Seconds();
    const double ExpT = Now - ExperimentStartTime;
    const double CmbT = (CombatStartTime > 0.0) ? (Now - CombatStartTime) : 0.0;

    const float FrameMs = FApp::GetDeltaTime() * 1000.f;
    const float Fps = FApp::GetDeltaTime() > 0.f ? 1.f / FApp::GetDeltaTime() : 0.f;

    // GPU
    const uint32 GpuCycles = RHIGetGPUFrameCycles(0);
    const float  GpuMs = FPlatformTime::ToMilliseconds(GpuCycles);

    // Draw calls / primitives
    const uint32 DrawCalls = GNumDrawCallsRHI[0];
    const uint32 Primitives = GNumPrimitivesDrawnRHI[0];

    int32 EngP = 0, EngE = 0;
    const int32 AliveP = CountAlive(1, EngP);
    const int32 AliveE = CountAlive(2, EngE);

    const FString ModeStr = (Mode == EExperimentMode::OOP) ? TEXT("OOP") : TEXT("Mass");

    CsvLines.Add(FString::Printf(
        TEXT("%.3f,%.3f,%d,%s,%s,%d,%.3f,%.2f,%.3f,%u,%u,%d,%d,%d,%d"),
        ExpT, CmbT, SampleIndex, *ModeStr, *RunTag, UnitsPerSide,
        FrameMs, Fps, GpuMs, DrawCalls, Primitives,
        AliveP, EngP, AliveE, EngE));
}

void ARTSExperimentManager::FlushCsv()
{
    if (CsvFilePath.IsEmpty() || CsvLines.Num() == 0) return;
    FFileHelper::SaveStringArrayToFile(CsvLines, *CsvFilePath);
    CsvLines.Reset();
}