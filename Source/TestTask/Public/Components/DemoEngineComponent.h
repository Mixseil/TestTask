#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TimerManager.h"
#include "DemoEngineComponent.generated.h"

class UDemoFuelTankComponent;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDemoEngineChanged);

UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class UDemoEngineComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Engine",
              meta = (DisplayName = "Initial Load", ClampMin = "0", UIMin = "0", ClampMax = "100", UIMax = "100",
                      Units = "%"))
    double InitialLoadPercent = 0.0;

    UPROPERTY(EditAnywhere, Category = "Engine",
              meta = (DisplayName = "Idle Consumption (L/s)", ClampMin = "0", UIMin = "0", ClampMax = "1000",
                      UIMax = "1000"))
    double IdleLitersPerSecond = 0.2;

    UPROPERTY(EditAnywhere, Category = "Engine",
              meta = (DisplayName = "Full Load Consumption (L/s)", ClampMin = "0", UIMin = "0", ClampMax = "1000",
                      UIMax = "1000"))
    double FullLitersPerSecond = 1.0;

    UPROPERTY(EditAnywhere, Category = "Temperature",
              meta = (DisplayName = "Ambient Temperature", ClampMin = "-273.15", UIMin = "-273.15", ClampMax = "999",
                      UIMax = "999", Units = "Celsius"))
    double AmbientC = 20.0;

    UPROPERTY(EditAnywhere, Category = "Temperature",
              meta = (DisplayName = "Full Load Heating (°C/s)", ClampMin = "0", UIMin = "0", ClampMax = "1000",
                      UIMax = "1000"))
    double FullHeatingPerSecond = 10.0;

    UPROPERTY(EditAnywhere, Category = "Temperature",
              meta = (DisplayName = "Cooling (°C/s)", ClampMin = "0", UIMin = "0", ClampMax = "1000", UIMax = "1000"))
    double CoolingPerSecond = 5.0;

    UPROPERTY(EditAnywhere, Category = "Temperature",
              meta = (DisplayName = "Overheat Temperature", ClampMin = "-273.14", UIMin = "-273.14", ClampMax = "1000",
                      UIMax = "1000", Units = "Celsius"))
    double OverheatC = 100.0;

    UPROPERTY(EditAnywhere, Category = "Temperature",
              meta = (DisplayName = "Restart Temperature", ClampMin = "-273.15", UIMin = "-273.15", ClampMax = "999.99",
                      UIMax = "999.99", Units = "Celsius"))
    double RestartC = 80.0;

    UPROPERTY(BlueprintAssignable, Category = "Engine")
    FDemoEngineChanged OnEngineChanged;

    UFUNCTION(BlueprintCallable, Category = "Engine")
    bool StartEngine();

    UFUNCTION(BlueprintCallable, Category = "Engine")
    void StopEngine();

    UFUNCTION(BlueprintCallable, Category = "Engine")
    void SetLoadPercent(double Percent);

    UFUNCTION(BlueprintPure, Category = "Engine")
    bool IsRunning() const
    {
        return bRunning;
    }

    UFUNCTION(BlueprintPure, Category = "Engine")
    bool IsOverheated() const
    {
        return bOverheated;
    }

    UFUNCTION(BlueprintPure, Category = "Engine")
    double GetTemperatureC() const
    {
        return TemperatureC;
    }

    UFUNCTION(BlueprintPure, Category = "Engine")
    double GetLoadPercent() const
    {
        return LoadPercent;
    }

protected:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
    void UpdateSimulation();
    void UpdateTimer();

    FTimerHandle SimulationTimer;
    double LastUpdateTime = 0.0;

    UPROPERTY(Transient)
    TObjectPtr<UDemoFuelTankComponent> Tank = nullptr;

    bool bRunning = false;
    bool bOverheated = false;
    double LoadPercent = 0.0;
    double TemperatureC = 20.0;
};
