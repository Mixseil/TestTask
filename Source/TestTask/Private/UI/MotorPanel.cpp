#include "UI/MotorPanel.h"
#include "UI/MotorButton.h"
#include "Components/DemoEngineComponent.h"
#include "Components/DemoFuelTankComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Components/SpinBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "GameFramework/Actor.h"
#include "Math/UnrealMathUtility.h"

TSharedRef<SWidget> UMotorPanel::RebuildWidget()
{
    // У Blueprint уже есть дерево из Designer. Для встроенной панели создаём его один раз.
    if (WidgetTree && !WidgetTree->RootWidget && GetClass() == StaticClass())
    {
        UBorder* Background = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), NAME_None);
        WidgetTree->RootWidget = Background;
        Background->SetBrushColor(FLinearColor(0.015f, 0.025f, 0.04f, 0.88f));
        Background->SetPadding(FMargin(24.f));
        Background->SetHorizontalAlignment(HAlign_Left);
        Background->SetVerticalAlignment(VAlign_Top);
        UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), NAME_None);
        Background->SetContent(Column);
        VehicleList = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), NAME_None);
        Readout = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), NAME_None);
        FuelReadout = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), NAME_None);
        LoadInput = WidgetTree->ConstructWidget<USpinBox>(USpinBox::StaticClass(), NAME_None);
        StartButton = CreateWidget<UMotorButton>(this, UMotorButton::StaticClass());
        StopButton = CreateWidget<UMotorButton>(this, UMotorButton::StaticClass());
        if (!ensure(StartButton && StopButton))
        {
            return Super::RebuildWidget();
        }
        StartButton->SetButtonText(FText::FromString(TEXT("Запустить")));
        StopButton->SetButtonText(FText::FromString(TEXT("Остановить")));
        Column->AddChildToVerticalBox(VehicleList);
        Column->AddChildToVerticalBox(Readout)->SetPadding(FMargin(0.f, 8.f));
        Column->AddChildToVerticalBox(FuelReadout);
        Column->AddChildToVerticalBox(LoadInput)->SetPadding(FMargin(0.f, 8.f));
        Column->AddChildToVerticalBox(StartButton);
        Column->AddChildToVerticalBox(StopButton)->SetPadding(FMargin(0.f, 6.f));
    }
    return Super::RebuildWidget();
}

void UMotorPanel::NativeConstruct()
{
    Super::NativeConstruct();
    if (!ensure(VehicleList && StartButton && StopButton && Readout && FuelReadout && LoadInput))
    {
        return;
    }
    SetIsEnabled(true);
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    VehicleList->SetIsEnabled(true);
    VehicleList->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    LoadInput->SetVisibility(ESlateVisibility::Visible);
    Readout->SetVisibility(ESlateVisibility::HitTestInvisible);
    FuelReadout->SetVisibility(ESlateVisibility::HitTestInvisible);
    StartButton->OnButtonClicked.AddUniqueDynamic(this, &UMotorPanel::RequestStart);
    StopButton->OnButtonClicked.AddUniqueDynamic(this, &UMotorPanel::RequestStop);
    LoadInput->SetMinValue(0.f);
    LoadInput->SetMaxValue(100.f);
    LoadInput->SetMinSliderValue(0.f);
    LoadInput->SetMaxSliderValue(100.f);
    LoadInput->OnValueChanged.AddUniqueDynamic(this, &UMotorPanel::ChangeLoad);

    RefreshVehicleList();
}

void UMotorPanel::NativeDestruct()
{
    ClearVehicleList();
    if (StartButton && StopButton && LoadInput)
    {
        StartButton->OnButtonClicked.RemoveDynamic(this, &UMotorPanel::RequestStart);
        StopButton->OnButtonClicked.RemoveDynamic(this, &UMotorPanel::RequestStop);
        LoadInput->OnValueChanged.RemoveDynamic(this, &UMotorPanel::ChangeLoad);
    }
    Super::NativeDestruct();
}

void UMotorPanel::ClearVehicleList()
{
    Disconnect();
    for (const auto& Entry : ButtonVehicles)
    {
        if (IsValid(Entry.Key))
        {
            Entry.Key->OnButtonClicked.RemoveDynamic(this, &UMotorPanel::HandleVehicleClick);
            VehicleList->RemoveChild(Entry.Key.Get());
        }
    }
    ButtonVehicles.Reset();
    VehicleNames.Reset();
}

void UMotorPanel::RegisterVehicle(AActor* Vehicle, const FText& VehicleName)
{
    if (IsValid(Vehicle) && Vehicle->FindComponentByClass<UDemoEngineComponent>())
    {
        // Имена могут повторяться. Ключом служит сам объект.
        VehicleNames.Add(Vehicle,
                         VehicleName.IsEmpty() ? FText::FromString(Vehicle->GetActorNameOrLabel()) : VehicleName);
    }
}

void UMotorPanel::RefreshVehicleList()
{
    if (!VehicleList || !StartButton || !StopButton || !Readout || !FuelReadout || !LoadInput || !GetWorld())
    {
        return;
    }
    TWeakObjectPtr<AActor> PreviousVehicle = SelectedVehicle.Get();
    ClearVehicleList();
    CollectVehicles();
    // Запасной поиск при пустом результате BPI. Бак для регистрации не требуется.
    if (VehicleNames.IsEmpty())
    {
        for (TActorIterator<AActor> It(GetWorld()); It; ++It)
        {
            RegisterVehicle(*It, FText::GetEmpty());
        }
    }
    // По умолчанию используем тот же виджет, что и для запуска двигателя.
    TSubclassOf<UMotorButton> ButtonClass = VehicleButtonClass;
    if (!ButtonClass || ButtonClass->HasAnyClassFlags(CLASS_Abstract))
    {
        ButtonClass = StartButton->GetClass();
    }

    VehicleNames.ValueSort([](const FText& Left, const FText& Right) { return Left.CompareTo(Right) < 0; });

    AActor* FirstVehicle = nullptr;
    for (const auto& Entry : VehicleNames)
    {
        if (!IsValid(Entry.Key))
        {
            continue;
        }
        UMotorButton* Button = CreateWidget<UMotorButton>(this, ButtonClass);
        if (!Button)
        {
            continue;
        }
        if (!FirstVehicle)
        {
            FirstVehicle = Entry.Key.Get();
        }
        Button->SetIsEnabled(true);
        Button->SetButtonText(Entry.Value);
        Button->OnButtonClicked.AddUniqueDynamic(this, &UMotorPanel::HandleVehicleClick);
        ButtonVehicles.Add(Button, Entry.Key);
        VehicleList->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.f, 2.f));
    }

    if (PreviousVehicle.IsValid() && VehicleNames.Contains(PreviousVehicle.Get()))
    {
        SelectVehicle(PreviousVehicle.Get());
    }
    else
    {
        SelectVehicle(FirstVehicle);
    }
}

void UMotorPanel::HandleVehicleClick(UMotorButton* Sender)
{
    if (const TObjectPtr<AActor>* Vehicle = ButtonVehicles.Find(Sender))
    {
        SelectVehicle(Vehicle->Get());
    }
}

void UMotorPanel::Disconnect()
{
    if (IsValid(EngineComponent))
    {
        EngineComponent->OnEngineChanged.RemoveDynamic(this, &UMotorPanel::RefreshPanel);
    }
    if (IsValid(FuelComponent))
    {
        FuelComponent->OnFuelChanged.RemoveDynamic(this, &UMotorPanel::RefreshFuel);
    }
    SelectedVehicle = nullptr;
    EngineComponent = nullptr;
    FuelComponent = nullptr;
}

void UMotorPanel::SelectVehicle(AActor* NewVehicle)
{
    if (!StartButton || !StopButton || !Readout || !FuelReadout || !LoadInput)
    {
        return;
    }
    // Сначала отключаем события предыдущего транспорта.
    Disconnect();
    if (IsValid(NewVehicle) && VehicleNames.Contains(NewVehicle))
    {
        SelectedVehicle = NewVehicle;
        EngineComponent = NewVehicle->FindComponentByClass<UDemoEngineComponent>();
        FuelComponent = NewVehicle->FindComponentByClass<UDemoFuelTankComponent>();
    }
    if (IsValid(EngineComponent))
    {
        EngineComponent->OnEngineChanged.AddUniqueDynamic(this, &UMotorPanel::RefreshPanel);
    }
    if (IsValid(FuelComponent))
    {
        FuelComponent->OnFuelChanged.AddUniqueDynamic(this, &UMotorPanel::RefreshFuel);
    }
    // Доступность управляющих элементов меняется только при выборе объекта.
    LoadInput->SetIsEnabled(IsValid(EngineComponent));
    StartButton->SetIsEnabled(IsValid(EngineComponent) && IsValid(FuelComponent));
    StopButton->SetIsEnabled(IsValid(EngineComponent));
    // При выборе сразу показываем данные, даже если двигатель выключен.
    RefreshFuel();
    RefreshPanel();

    UE_LOG(LogTemp, Display,
           TEXT("[MotorUI] Vehicles=%d Buttons=%d Selected=%s Engine=%s Tank=%s PanelEnabled=%d StartEnabled=%d"),
           VehicleNames.Num(), ButtonVehicles.Num(), *GetNameSafe(SelectedVehicle.Get()),
           *GetNameSafe(EngineComponent.Get()), *GetNameSafe(FuelComponent.Get()), GetIsEnabled(),
           StartButton->GetIsEnabled());
}

void UMotorPanel::RequestStart(UMotorButton* Sender)
{
    if (IsValid(EngineComponent))
    {
        const bool bStarted = EngineComponent->StartEngine();
        UE_LOG(LogTemp, Display, TEXT("[MotorUI] Start accepted=%d"), bStarted);
    }
}

void UMotorPanel::RequestStop(UMotorButton* Sender)
{
    if (IsValid(EngineComponent))
    {
        EngineComponent->StopEngine();
    }
}

void UMotorPanel::ChangeLoad(float Value)
{
    if (!bUpdatingInput && IsValid(EngineComponent))
    {
        // Компонент может отправить событие ещё во время обработки ввода.
        bUpdatingInput = true;
        EngineComponent->SetLoadPercent(Value);
        bUpdatingInput = false;
    }
}

void UMotorPanel::RefreshFuel()
{
    const FString Value = IsValid(FuelComponent)
                              ? FString::Printf(TEXT("Топливо: %.2f л"), FuelComponent->GetFuelLiters())
                              : FString(TEXT("Топливо: --"));
    FuelReadout->SetText(FText::FromString(Value));
}

void UMotorPanel::RefreshPanel()
{
    const FString Label = VehicleNames.FindRef(SelectedVehicle).ToString();
    const bool bHasEngine = IsValid(EngineComponent);

    if (!bHasEngine)
    {
        bUpdatingInput = true;
        LoadInput->SetValue(0.f);
        bUpdatingInput = false;
        const FString Message = IsValid(SelectedVehicle) ? Label + TEXT(" | Нет двигателя")
                                                         : FString(TEXT("На уровне нет Actor с Demo Engine Component"));
        Readout->SetText(FText::FromString(Message));
        return;
    }

    const double Load = EngineComponent->GetLoadPercent();
    const float InputValue = FMath::RoundToInt(Load * 100.0) / 100.0f;
    if (!bUpdatingInput && !FMath::IsNearlyEqual(LoadInput->GetValue(), InputValue))
    {
        bUpdatingInput = true;
        LoadInput->SetValue(InputValue);
        bUpdatingInput = false;
    }

    const bool bHasTank = IsValid(FuelComponent);
    const double Fuel = bHasTank ? FuelComponent->GetFuelLiters() : 0.0;
    // Перегрев и пустой бак могут совпасть.
    FString Warning;
    if (!bHasTank)
    {
        Warning = TEXT("Бак отсутствует");
    }
    else if (Fuel <= 0.0)
    {
        Warning = TEXT("Нет топлива");
    }
    if (EngineComponent->IsOverheated())
    {
        if (!Warning.IsEmpty())
        {
            Warning += TEXT(" + ");
        }
        Warning += TEXT("Перегрев");
    }
    const FString Summary =
        FString::Printf(TEXT("%s | %s\nНагрузка: %.1f%%\nТемпература: %.2f °C\nПредупреждения: %s"), *Label,
                        EngineComponent->IsRunning() ? TEXT("Работает") : TEXT("Выключен"), Load,
                        EngineComponent->GetTemperatureC(), Warning.IsEmpty() ? TEXT("Нет") : *Warning);
    Readout->SetText(FText::FromString(Summary));
}
