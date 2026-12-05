#include "DemoFuelTankComponent.h"

void UDemoFuelTankComponent::BeginPlay()
{
    Super::BeginPlay();
    FuelLiters = FMath::Max(0.0, InitialFuelLiters);
    OnFuelChanged.Broadcast();
}

void UDemoFuelTankComponent::ConsumeFuel(double Liters)
{
    if (Liters <= 0.0 || FuelLiters <= 0.0)
    {
        return;
    }

    // Остаток хранится только в баке.
    FuelLiters = FMath::Max(0.0, FuelLiters - Liters);
    OnFuelChanged.Broadcast();
}
