#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "HUDRootWidget.generated.h"

class UOverlay;

UCLASS(Abstract)
class UHUDRootWidget : public UUserWidget
{
    GENERATED_BODY()

public:
    UFUNCTION(BlueprintCallable, Category = "HUD", meta = (DeterminesOutputType = "WidgetClass"))
    UUserWidget* AddHUDWidget(TSubclassOf<UUserWidget> WidgetClass);

protected:
    virtual void NativeConstruct() override;

    // Для запуска без разметки дочерних WBP и без графа поиска транспорта.
    UPROPERTY(EditDefaultsOnly, Category = "HUD")
    bool bUseNativeMotorPanel = false;

    // Порядок элементов определяет порядок слоёв от заднего к переднему.
    UPROPERTY(EditDefaultsOnly, Category = "HUD")
    TArray<TSubclassOf<UUserWidget>> InitialWidgets;

    UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
    TObjectPtr<UOverlay> WidgetLayer;

private:
    UPROPERTY(Transient)
    TMap<TSubclassOf<UUserWidget>, TObjectPtr<UUserWidget>> ActiveLayers;
};
