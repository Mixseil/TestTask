#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MotorPanel.generated.h"

class UMotorButton;
class UVerticalBox;
class USpinBox;
class UTextBlock;
class UDemoEngineComponent;
class UDemoFuelTankComponent;

UCLASS()
class UMotorPanel : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "Vehicles")
    void RefreshVehicleList();

    UFUNCTION(BlueprintCallable, Category = "Vehicles")
    void SelectVehicle(AActor* NewVehicle);

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;

    // В Blueprint вызываем RegisterVehicle для каждого объекта с BPI_Vehicle.
    UFUNCTION(BlueprintImplementableEvent, Category = "Vehicles")
    void CollectVehicles();

    UFUNCTION(BlueprintCallable, Category = "Vehicles")
    void RegisterVehicle(AActor* Vehicle, const FText& VehicleName);

    UPROPERTY(EditDefaultsOnly, Category = "Vehicles")
    TSubclassOf<UMotorButton> VehicleButtonClass;

    UPROPERTY(BlueprintReadOnly, Category = "Controls", meta = (BindWidget))
    TObjectPtr<UVerticalBox> VehicleList;

    UPROPERTY(BlueprintReadOnly, Category = "Controls", meta = (BindWidget))
    TObjectPtr<UMotorButton> StartButton;

    UPROPERTY(BlueprintReadOnly, Category = "Controls", meta = (BindWidget))
    TObjectPtr<UMotorButton> StopButton;

    UPROPERTY(BlueprintReadOnly, Category = "Controls", meta = (BindWidget))
    TObjectPtr<USpinBox> LoadInput;

    UPROPERTY(BlueprintReadOnly, Category = "Controls", meta = (BindWidget))
    TObjectPtr<UTextBlock> Readout;

    UPROPERTY(BlueprintReadOnly, Category = "Controls", meta = (BindWidget))
    TObjectPtr<UTextBlock> FuelReadout;

private:
    UPROPERTY(Transient)
    TMap<TObjectPtr<AActor>, FText> VehicleNames;

    UPROPERTY(Transient)
    TMap<TObjectPtr<UMotorButton>, TObjectPtr<AActor>> ButtonVehicles;

    UPROPERTY(Transient)
    TObjectPtr<AActor> SelectedVehicle;

    UPROPERTY(Transient)
    TObjectPtr<UDemoEngineComponent> EngineComponent;

    UPROPERTY(Transient)
    TObjectPtr<UDemoFuelTankComponent> FuelComponent;

    bool bUpdatingInput = false;

    void ClearVehicleList();
    void Disconnect();

    UFUNCTION()
    void HandleVehicleClick(UMotorButton* Sender);

    UFUNCTION()
    void RequestStart(UMotorButton* Sender);

    UFUNCTION()
    void RequestStop(UMotorButton* Sender);

    UFUNCTION()
    void ChangeLoad(float Value);

    UFUNCTION()
    void RefreshPanel();

    UFUNCTION()
    void RefreshFuel();
};
