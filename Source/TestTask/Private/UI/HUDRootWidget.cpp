#include "UI/HUDRootWidget.h"
#include "UI/MotorPanel.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "GameFramework/PlayerController.h"

void UHUDRootWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (!ensure(WidgetLayer))
    {
        return;
    }
    SetIsEnabled(true);
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    WidgetLayer->SetIsEnabled(true);
    WidgetLayer->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

    if (APlayerController* PC = GetOwningPlayer())
    {
        PC->SetShowMouseCursor(true);
        PC->SetInputMode(FInputModeGameAndUI());
    }

    // Сохраняем уже добавленные слои при повторном AddToViewport.
    if (bUseNativeMotorPanel)
    {
        AddHUDWidget(UMotorPanel::StaticClass());
        return;
    }

    for (const auto& WidgetClass : InitialWidgets)
    {
        AddHUDWidget(WidgetClass);
    }
    if (ActiveLayers.IsEmpty())
    {
        AddHUDWidget(UMotorPanel::StaticClass());
    }
}

UUserWidget* UHUDRootWidget::AddHUDWidget(TSubclassOf<UUserWidget> WidgetClass)
{
    // Корневой HUD нельзя вложить в самого себя.
    if (!WidgetLayer || !WidgetClass || WidgetClass->IsChildOf(UHUDRootWidget::StaticClass()) ||
        WidgetClass->HasAnyClassFlags(CLASS_Abstract))
    {
        return nullptr;
    }

    if (const TObjectPtr<UUserWidget>* Existing = ActiveLayers.Find(WidgetClass))
    {
        if (IsValid(*Existing) && (*Existing)->GetParent() == WidgetLayer.Get())
        {
            return Existing->Get();
        }
    }

    UUserWidget* Child = CreateWidget<UUserWidget>(this, WidgetClass);
    if (!Child)
    {
        return nullptr;
    }

    UOverlaySlot* LayerSlot = WidgetLayer->AddChildToOverlay(Child);
    if (!LayerSlot)
    {
        return nullptr;
    }
    LayerSlot->SetHorizontalAlignment(HAlign_Fill);
    LayerSlot->SetVerticalAlignment(VAlign_Fill);
    ActiveLayers.Add(WidgetClass, Child);
    return Child;
}
