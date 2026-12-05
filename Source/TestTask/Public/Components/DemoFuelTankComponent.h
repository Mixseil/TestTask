#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DemoFuelTankComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDemoFuelChanged);

UCLASS(ClassGroup = (Vehicle), meta = (BlueprintSpawnableComponent))
class UDemoFuelTankComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, Category = "Tank",
              meta = (DisplayName = "Initial Fuel (L)", ClampMin = "0", UIMin = "0", ClampMax = "100000",
                      UIMax = "100000"))
    double InitialFuelLiters = 10.0;

    UPROPERTY(BlueprintAssignable, Category = "Tank")
    FDemoFuelChanged OnFuelChanged;

    UFUNCTION(BlueprintPure, Category = "Tank")
    double GetFuelLiters() const
    {
        return FuelLiters;
    }

    void ConsumeFuel(double Liters);

protected:
    virtual void BeginPlay() override;

private:
    double FuelLiters = 0.0;
};
