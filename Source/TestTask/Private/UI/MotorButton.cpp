#include "UI/MotorButton.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

TSharedRef<SWidget> UMotorButton::RebuildWidget()
{
    if (WidgetTree && !WidgetTree->RootWidget && GetClass() == StaticClass())
    {
        ClickButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), NAME_None);
        LabelText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), NAME_None);
        ClickButton->AddChild(LabelText);
        WidgetTree->RootWidget = ClickButton;
    }
    return Super::RebuildWidget();
}

void UMotorButton::NativeConstruct()
{
    Super::NativeConstruct();
    if (!ensure(ClickButton && LabelText))
    {
        return;
    }
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    ClickButton->SetVisibility(ESlateVisibility::Visible);
    ClickButton->SetIsEnabled(true);
    LabelText->SetVisibility(ESlateVisibility::HitTestInvisible);
    ClickButton->OnClicked.AddUniqueDynamic(this, &UMotorButton::HandleClick);
}

void UMotorButton::NativeDestruct()
{
    if (ClickButton)
    {
        ClickButton->OnClicked.RemoveDynamic(this, &UMotorButton::HandleClick);
    }
    Super::NativeDestruct();
}

void UMotorButton::NativePreConstruct()
{
    Super::NativePreConstruct();
    // Показываем подпись и в Designer, и во время игры.
    if (LabelText)
    {
        LabelText->SetText(ButtonText);
    }
}

void UMotorButton::SetButtonText(const FText& NewText)
{
    ButtonText = NewText;
    if (LabelText)
    {
        LabelText->SetText(ButtonText);
    }
}

void UMotorButton::HandleClick()
{
    UE_LOG(LogTemp, Verbose, TEXT("[MotorUI] Click=%s"), *GetName());
    OnButtonClicked.Broadcast(this);
}
