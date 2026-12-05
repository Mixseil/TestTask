#include "Components/DemoEngineComponent.h"
#include "Components/DemoFuelTankComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

void UDemoEngineComponent::BeginPlay()
{
    Super::BeginPlay();
    Tank = GetOwner()->FindComponentByClass<UDemoFuelTankComponent>();
    IdleLitersPerSecond = FMath::Max(0.0, IdleLitersPerSecond);
    FullLitersPerSecond = FMath::Max(IdleLitersPerSecond, FullLitersPerSecond);
    FullHeatingPerSecond = FMath::Max(0.0, FullHeatingPerSecond);
    CoolingPerSecond = FMath::Max(0.0, CoolingPerSecond);
    AmbientC = FMath::Clamp(AmbientC, -273.15, 999.0);
    OverheatC = FMath::Clamp(OverheatC, AmbientC + 0.01, 1000.0);
    RestartC = FMath::Clamp(RestartC, AmbientC, OverheatC - 0.01);
    TemperatureC = AmbientC;
    LoadPercent = FMath::Clamp(InitialLoadPercent, 0.0, 100.0);
    bRunning = false;
    bOverheated = false;
    LastUpdateTime = GetWorld()->GetTimeSeconds();
    OnEngineChanged.Broadcast();
}

void UDemoEngineComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    GetWorld()->GetTimerManager().ClearTimer(SimulationTimer);
    Super::EndPlay(EndPlayReason);
}

void UDemoEngineComponent::UpdateTimer()
{
    FTimerManager& Timers = GetWorld()->GetTimerManager();
    const bool bCooling = TemperatureC > AmbientC && CoolingPerSecond > 0.0;
    if (!bRunning && !bCooling)
    {
        Timers.ClearTimer(SimulationTimer);
        return;
    }

    if (!Timers.IsTimerActive(SimulationTimer))
    {
        constexpr float UpdateInterval = 0.05f;
        LastUpdateTime = GetWorld()->GetTimeSeconds();
        Timers.SetTimer(SimulationTimer, this, &UDemoEngineComponent::UpdateSimulation, UpdateInterval, true);
    }
}

bool UDemoEngineComponent::StartEngine()
{
    UpdateSimulation();
    if (bRunning)
    {
        return true;
    }
    if (!IsValid(Tank) || Tank->GetFuelLiters() <= 0.0 || bOverheated)
    {
        return false;
    }

    bRunning = true;
    UpdateTimer();
    OnEngineChanged.Broadcast();
    return true;
}

void UDemoEngineComponent::StopEngine()
{
    UpdateSimulation();
    if (!bRunning)
    {
        return;
    }

    bRunning = false;
    UpdateTimer();
    OnEngineChanged.Broadcast();
}

void UDemoEngineComponent::SetLoadPercent(double Percent)
{
    const double NewLoad = FMath::Clamp(Percent, 0.0, 100.0);
    if (LoadPercent == NewLoad)
    {
        return;
    }

    // До момента изменения нагрузки двигатель работал со старым расходом.
    UpdateSimulation();
    LoadPercent = NewLoad;
    OnEngineChanged.Broadcast();
}

void UDemoEngineComponent::UpdateSimulation()
{
    if (!SimulationTimer.IsValid())
    {
        return;
    }

    // Учитываем фактически прошедшее игровое время, включая задержки между вызовами.
    const double Now = GetWorld()->GetTimeSeconds();
    double Remaining = Now - LastUpdateTime;
    if (Remaining <= 0.0)
    {
        return;
    }
    LastUpdateTime = Now;

    if (!IsValid(Tank))
    {
        bRunning = false;
    }

    if (bRunning)
    {
        const double Load = LoadPercent / 100.0;
        const double Rate = FMath::Lerp(IdleLitersPerSecond, FullLitersPerSecond, Load);
        const double Heat = FullHeatingPerSecond * Load;
        const double Fuel = Tank->GetFuelLiters();

        // Оба ограничения могут сработать одновременно, например при 8 л и 100% нагрузки.
        double UntilEmpty = TNumericLimits<double>::Max();
        if (Fuel <= 0.0)
        {
            UntilEmpty = 0.0;
        }
        else if (Rate > 0.0)
        {
            UntilEmpty = Fuel / Rate;
        }
        const double UntilHot = Heat > 0.0 ? (OverheatC - TemperatureC) / Heat : TNumericLimits<double>::Max();
        const double RunTime = FMath::Min(Remaining, FMath::Min(UntilEmpty, UntilHot));
        constexpr double TimeTolerance = 1.e-7;
        const bool bEmpty = UntilEmpty <= RunTime + TimeTolerance;
        bOverheated = UntilHot <= RunTime + TimeTolerance;
        TemperatureC = bOverheated ? OverheatC : TemperatureC + Heat * RunTime;
        bRunning = !bEmpty && !bOverheated;
        Remaining -= RunTime;
        Tank->ConsumeFuel(bEmpty ? Fuel : Rate * RunTime);
    }

    // Если двигатель остановился внутри интервала, оставшееся время идёт на охлаждение.
    if (!bRunning)
    {
        TemperatureC = FMath::Max(AmbientC, TemperatureC - CoolingPerSecond * Remaining);
        if (TemperatureC <= RestartC + 1.e-6)
        {
            bOverheated = false;
        }
        UpdateTimer();
    }
    OnEngineChanged.Broadcast();
}
