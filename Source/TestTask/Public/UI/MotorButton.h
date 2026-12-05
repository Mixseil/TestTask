#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MotorButton.generated.h"

class UButton;
class UTextBlock;
class UMotorButton;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMotorButtonClicked, UMotorButton*, Sender);

UCLASS()
class UMotorButton : public UUserWidget
{
    GENERATED_BODY()

public:
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Button", meta = (ExposeOnSpawn = "true"))
    FText ButtonText;

    UPROPERTY(BlueprintAssignable, Category = "Button")
    FMotorButtonClicked OnButtonClicked;

    UFUNCTION(BlueprintCallable, Category = "Button")
    void SetButtonText(const FText& NewText);

protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativePreConstruct() override;

    UPROPERTY(BlueprintReadOnly, Category = "Controls", meta = (BindWidget))
    TObjectPtr<UButton> ClickButton;

    UPROPERTY(BlueprintReadOnly, Category = "Controls", meta = (BindWidget))
    TObjectPtr<UTextBlock> LabelText;

private:
    UFUNCTION()
    void HandleClick();
};
