#include "Actors/RTSExperimentManager.h"
#include "Actors/RTSActorSpawner.h"
#include "Core/RTS_BasePawn.h"
#include "MassEntitySubsystem.h"
#include "MassEntityManager.h"
#include "Mass/Fragments.h"
#include "Mass/MassProxyRegistry.h"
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
#include "Kismet/KismetSystemLibrary.h"
#include "Algo/MaxElement.h"
#include "Mass/MassUnitSpawner.h"

ARTSExperimentManager::ARTSExperimentManager()
{
    PrimaryActorTick.bCanEverTick = false;
}

void ARTSExperimentManager::RestartExperiment()
{
    StartExperiment();
}

void ARTSExperimentManager::AdvanceToNextN()
{
    if (NSequence.Num() == 0) return;

    ++CurrentNIndex;
    if (CurrentNIndex >= NSequence.Num())
    {
        UE_LOG(LogTemp, Warning, TEXT("[Experiment] series done (%d runs)"), NSequence.Num());
        OnExperimentFinished.Broadcast();

        if (bQuitOnSeriesEnd)
        {
            if (auto* PC = GetWorld()->GetFirstPlayerController())
                UKismetSystemLibrary::QuitGame(GetWorld(), PC, EQuitPreference::Quit, false);
        }
        return;
    }

    UnitsPerSide = NSequence[CurrentNIndex];
    RestartExperiment();
}

void ARTSExperimentManager::SwitchToMode(EExperimentMode NewMode)
{
    Mode = NewMode;
   
    CurrentNIndex = 0;
    UnitsPerSide = NSequence.Num() > 0 ? NSequence[0] : UnitsPerSide;
    RestartExperiment();
}

void ARTSExperimentManager::RunMassEntityTest()
{
    UE_LOG(LogTemp, Warning, TEXT("[Experiment] switching to Mass, starting series"));
    SwitchToMode(EExperimentMode::Mass);
}

bool ARTSExperimentManager::IsLastNInSequence() const
{
    return NSequence.Num() == 0 || CurrentNIndex >= NSequence.Num() - 1;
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

    CleanupExperiment();
    SpawnAll();

    // CSV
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
    CombatStartTime = 0.0;
    SampleIndex = 0;

    World->GetTimerManager().SetTimer(WarmupTimer, this, &ARTSExperimentManager::OnWarmupEnd, WarmupTime, false);

    UE_LOG(LogTemp, Warning, TEXT("[Experiment] start %s N=%d -> %s"),
        *ModeStr, UnitsPerSide, *CsvFilePath);
}


void ARTSExperimentManager::OnWarmupEnd()
{
    CombatStartTime = FPlatformTime::Seconds();

    if (Mode == EExperimentMode::Mass)
    {
        /* Enable battle for all entities */
        auto* World = GetWorld();
        if (World)
        {
            auto* MassSub = World->GetSubsystem<UMassEntitySubsystem>();
            if (MassSub)
            {
                FMassEntityManager& EM = MassSub->GetMutableEntityManager();
                for (auto& Pair : FMassProxyRegistry::Get())
                {
                    if (FCombatFragment* C = EM.GetFragmentDataPtr<FCombatFragment>(Pair.Key))
                        C->bCombatEnabled = true;
                }
            }
        }
    }
    else
    {
        // OOP
        IssueAttackOrder();
    }

    auto* World = GetWorld();
    if (!World) return;

    World->GetTimerManager().SetTimer(SampleTimer, this, &ARTSExperimentManager::OnSampleTick,
        SampleInterval, true, 0.f);
    World->GetTimerManager().SetTimer(EndTimer, this, &ARTSExperimentManager::OnExperimentEnd,
        DurationTime, false);
}

void ARTSExperimentManager::CleanupExperiment()
{
    auto* World = GetWorld();
    if (!World) return;

    World->GetTimerManager().ClearTimer(WarmupTimer);
    World->GetTimerManager().ClearTimer(SampleTimer);
    World->GetTimerManager().ClearTimer(EndTimer);

    /* Delete all spawnable actors */
    for (TActorIterator<ARTS_BasePawn> It(World); It; ++It)
    {
        It->Destroy();
    }

    /* Mass - clear entities and proxy */
    for (TActorIterator<AMassUnitSpawner> It(World); It; ++It)
        It->ClearUnits();
    FMassProxyRegistry::Clear();

    for (ARTSActorSpawner* S : PlayerSpawners) if (S) S->GetSpawned();   
    PlayerSpawners.Empty();
    EnemySpawners.Empty();
    CombatStartTime = 0.0;

    LastSummary = FRTSExperimentSummary{};
    CombatStartTime = 0.0;
}

void ARTSExperimentManager::SpawnAll()
{
    auto* World = GetWorld();
    if (!World) return;

    if (Mode == EExperimentMode::Mass)
    {
        TArray<AMassUnitSpawner*> MassPlayer, MassEnemy;
        for (TActorIterator<AMassUnitSpawner> It(World); It; ++It)
        {
            if (It->FractionID == 1) MassPlayer.Add(*It);
            else                     MassEnemy.Add(*It);
        }

        auto DistributeAndSpawn = [this](TArray<AMassUnitSpawner*>& Arr)
            {
                if (Arr.Num() == 0) return;
                const int32 Base = UnitsPerSide / Arr.Num();
                const int32 Rem = UnitsPerSide % Arr.Num();
                for (int32 i = 0; i < Arr.Num(); ++i)
                {
                    Arr[i]->NumOfSpawnActors = Base + (i < Rem ? 1 : 0);
                    Arr[i]->SpawnUnits();
                }
            };
        DistributeAndSpawn(MassPlayer);
        DistributeAndSpawn(MassEnemy);

        return;
    }

    // OOP
    TArray<ARTSActorSpawner*> OopPlayer, OopEnemy;
    for (TActorIterator<ARTSActorSpawner> It(World); It; ++It)
    {
        if (It->FractionID == 1)      OopPlayer.AddUnique(*It);
        else if (It->FractionID == 2) OopEnemy.AddUnique(*It);
    }

    auto DistributeOOP = [this](TArray<ARTSActorSpawner*>& Arr)
        {
            if (Arr.Num() == 0) return;
            const int32 Base = UnitsPerSide / Arr.Num();
            const int32 Rem = UnitsPerSide % Arr.Num();
            for (int32 i = 0; i < Arr.Num(); ++i)
            {
                Arr[i]->NumOfSpawnActors = Base + (i < Rem ? 1 : 0);
                Arr[i]->SpawnActors();
            }
        };
    DistributeOOP(OopPlayer);
    DistributeOOP(OopEnemy);
}

void ARTSExperimentManager::IssueAttackOrder()
{
    auto* World = GetWorld();
    if (!World) return;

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

    auto AssignTargets = [](TArray<ARTS_BasePawn*>& Self, TArray<ARTS_BasePawn*>& Other)
        {
            for (ARTS_BasePawn* S : Self)
            {
                if (!S) continue;
                ARTS_BasePawn* Best = nullptr;
                float BestSq = FLT_MAX;
                for (ARTS_BasePawn* O : Other)
                {
                    if (!O || !O->HealthComponent || O->HealthComponent->IsDead()) continue;
                    const float D = FVector::DistSquared2D(S->GetActorLocation(), O->GetActorLocation());
                    if (D < BestSq) { BestSq = D; Best = O; }
                }
                if (Best && S->GetClass()->ImplementsInterface(UActionsInterface::StaticClass()))
                    IActionsInterface::Execute_Attack(S, Best);
            }
        };

    AssignTargets(Players, Enemies);
    AssignTargets(Enemies, Players);
}

void ARTSExperimentManager::OnSampleTick()
{
    AppendCsvLine();
    ++SampleIndex;
}

void ARTSExperimentManager::OnExperimentEnd()
{
    auto* World = GetWorld();
    if (World) World->GetTimerManager().ClearTimer(SampleTimer);

    AppendCsvLine();
    FlushCsv();
    UE_LOG(LogTemp, Warning, TEXT("[Experiment] done -> %s"), *CsvFilePath);
    OnExperimentFinished.Broadcast();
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

float ARTSExperimentManager::Percentile(TArray<float> Values, float P)
{
    if (Values.Num() == 0) return 0.f;
    Values.Sort();
    const float Idx = FMath::Clamp(P, 0.f, 1.f) * (Values.Num() - 1);
    const int32 Lo = FMath::FloorToInt(Idx);
    const int32 Hi = FMath::Min(Lo + 1, Values.Num() - 1);
    return FMath::Lerp(Values[Lo], Values[Hi], Idx - Lo);
}

float ARTSExperimentManager::Mean(const TArray<float>& Values)
{
    if (Values.Num() == 0) return 0.f;
    float S = 0.f;
    for (float X : Values) S += X;
    return S / Values.Num();
}

void ARTSExperimentManager::BuildSummaryFromCsv()
{
    LastSummary = FRTSExperimentSummary{};

    const FString ModeStr = (Mode == EExperimentMode::OOP) ? TEXT("OOP") : TEXT("Mass");
    LastSummary.Mode = ModeStr;
    LastSummary.RunTag = RunTag;
    LastSummary.UnitsPerSide = UnitsPerSide;
    LastSummary.RunIndex = CurrentNIndex + 1;
    LastSummary.RunTotal = FMath::Max(1, NSequence.Num());
    LastSummary.CsvPath = CsvFilePath;

    if (CsvLines.Num() <= 1) return;   

    //  0 timestamp_s
    //  1 combat_s
    //  2 sample_idx
    //  3 mode
    //  4 tag
    //  5 units_per_side
    //  6 frame_ms
    //  7 fps
    //  8 gpu_ms
    //  9 draw_calls
    // 10 primitives
    // 11 alive_p
    // 12 engaged_p
    // 13 alive_e
    // 14 engaged_e

    TArray<float> FrameMs, Fps, GpuMs, DrawCalls;
    TArray<float> AliveP, EngagedP, AliveE, EngagedE;
    FrameMs.Reserve(CsvLines.Num());
    Fps.Reserve(CsvLines.Num());
    GpuMs.Reserve(CsvLines.Num());
    DrawCalls.Reserve(CsvLines.Num());
    AliveP.Reserve(CsvLines.Num());
    EngagedP.Reserve(CsvLines.Num());
    AliveE.Reserve(CsvLines.Num());
    EngagedE.Reserve(CsvLines.Num());

    for (int32 i = 1; i < CsvLines.Num(); ++i)  
    {
        TArray<FString> Tokens;
        CsvLines[i].ParseIntoArray(Tokens, TEXT(","), /*InCullEmpty*/ false);
        if (Tokens.Num() < 15) continue;

        FrameMs.Add(FCString::Atof(*Tokens[6]));
        Fps.Add(FCString::Atof(*Tokens[7]));
        GpuMs.Add(FCString::Atof(*Tokens[8]));
        DrawCalls.Add(FCString::Atof(*Tokens[9]));
        AliveP.Add(FCString::Atof(*Tokens[11]));
        EngagedP.Add(FCString::Atof(*Tokens[12]));
        AliveE.Add(FCString::Atof(*Tokens[13]));
        EngagedE.Add(FCString::Atof(*Tokens[14]));

        LastSummary.FrameMsHistory.Add(FrameMs.Last());
        LastSummary.EngagedPHistory.Add(EngagedP.Last());
        LastSummary.EngagedEHistory.Add(EngagedE.Last());
    }

    if (FrameMs.Num() == 0) return;

    if (FrameMs.Num() > 0)
        LastSummary.DurationSec = SampleIndex * SampleInterval;

    LastSummary.AvgFps = Mean(Fps);
    LastSummary.AvgFrameMs = Mean(FrameMs);
    LastSummary.P95FrameMs = Percentile(FrameMs, 0.95f);
    LastSummary.MaxFrameMs = Percentile(FrameMs, 1.0f);
    LastSummary.AvgGpuMs = Mean(GpuMs);
    LastSummary.AvgDrawCalls = Mean(DrawCalls);

    LastSummary.AvgEngagedP = Mean(EngagedP);
    LastSummary.AvgEngagedE = Mean(EngagedE);
    LastSummary.PeakAliveP = static_cast<int32>(*Algo::MaxElement(AliveP));
    LastSummary.PeakAliveE = static_cast<int32>(*Algo::MaxElement(AliveE));
    LastSummary.SurvivorsP = static_cast<int32>(AliveP.Last());
    LastSummary.SurvivorsE = static_cast<int32>(AliveE.Last());

    // ---- Warnings ----
    if (LastSummary.PeakAliveP > 0 && LastSummary.AvgEngagedP < 0.7f * LastSummary.PeakAliveP)
        LastSummary.Warnings.Add(TEXT("EngagedP < 70% by PeakAliveP — some units idle"));

    if (LastSummary.PeakAliveE > 0 && LastSummary.AvgEngagedE < 0.7f * LastSummary.PeakAliveE)
        LastSummary.Warnings.Add(TEXT("EngagedE < 70% by PeakAliveE — some units idle"));

    if (LastSummary.AvgFrameMs > 0.f && LastSummary.P95FrameMs > 3.f * LastSummary.AvgFrameMs)
        LastSummary.Warnings.Add(TEXT("P95 Frame >> Mean Frame — frame (GC / streaming?)"));

    if (LastSummary.PeakAliveP > 0 && LastSummary.SurvivorsP == 0 && LastSummary.SurvivorsE == 0)
        LastSummary.Warnings.Add(TEXT("Maybe battle not finished"));

    if (LastSummary.AvgEngagedP + LastSummary.AvgEngagedE == 0.f)
        LastSummary.Warnings.Add(TEXT("Battle not begin"));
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

    BuildSummaryFromCsv();   

    CsvLines.Reset();
}