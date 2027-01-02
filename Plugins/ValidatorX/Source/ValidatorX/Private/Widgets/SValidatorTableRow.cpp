#include "Widgets/SValidatorTableRow.h"
#include "Library/UtilsFunctionLibrary.h"
#include "ValidatorXTypes.h"
#include "Styling/AppStyle.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Text/STextBlock.h"

void SValidatorTableRow::Construct(const FArguments& InArgs, const TSharedRef<STableViewBase>& InOwnerTable)
{
	Validator = InArgs._Validator;
	LocalFont = InArgs._Font;
	OnValidatorChanged = InArgs._OnValidatorChanged;

	SMultiColumnTableRow::Construct(
		FSuperRowType::FArguments()
		.Style(FAppStyle::Get(), "ContentBrowser.AssetListView.ColumnListTableRow"),
		InOwnerTable);
}

TSharedRef<SWidget> SValidatorTableRow::GenerateWidgetForColumn(const FName& ColumnId)
{
	if (ColumnId == ValidatorListColumns::ColumnID_Type)
	{
		return GetTypeBox();
	}
	else if (ColumnId == ValidatorListColumns::ColumnID_Name)
	{
		return GetNameBox();
	}
	else if (ColumnId == ValidatorListColumns::ColumnID_State)
	{
		return GetStateBox();
	}
	else if (ColumnId == ValidatorListColumns::ColumnID_Enabled)
	{
		return GetButtonBox();
	}

	return SNullWidget::NullWidget;
}

FReply SValidatorTableRow::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Unhandled();
}

FReply SValidatorTableRow::OnMouseButtonDoubleClick(const FGeometry& InMyGeometry, const FPointerEvent& InMouseEvent)
{
	return FReply::Unhandled();
}

FReply SValidatorTableRow::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return FReply::Unhandled();
}

FReply SValidatorTableRow::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	return FReply::Unhandled();
}

TSharedRef<SBox> SValidatorTableRow::GetTypeBox()
{
	const FString Type = Validator.IsValid() ? Validator->GetTypeValidator() : FString();
	TSharedRef<SBox> Cell = MakeTextCell(Type, ETextJustify::Left);
	Cell->SetToolTipText(FText::FromString(Type));
	Cell->SetClipping(EWidgetClipping::ClipToBounds);
	return Cell;
}

TSharedRef<SBox> SValidatorTableRow::GetNameBox()
{
	return MakeTextCell(FUtilsFunctionLibrary::GetValidatorDisplayName(Validator.Get()), ETextJustify::Left);
}

TSharedRef<SBox> SValidatorTableRow::GetStateBox()
{
	// clang-format off
	return SNew(SBox)
	.Padding(6.0f, 4.0f)
	.VAlign(VAlign_Center)
	.HAlign(HAlign_Center)
	[
		SNew(STextBlock)
		.Text(this, &SValidatorTableRow::GetStateText)
		.Font(LocalFont)
		.Justification(ETextJustify::Center)
	];
	// clang-format on
}

FText SValidatorTableRow::GetStateText() const
{
	const bool bEnabled = Validator.IsValid() && Validator->IsEnabled();
	return bEnabled ? INVTEXT("Enabled") : INVTEXT("Disabled");
}

TSharedRef<SBox> SValidatorTableRow::GetButtonBox()
{
	// clang-format off
	TSharedRef<SBox> ButtonBox = WrapBox(
		SNew(SCheckBox)
		.IsChecked(SharedThis(this), &SValidatorTableRow::GetBoxButtonState)
		.OnCheckStateChanged(SharedThis(this), &SValidatorTableRow::GetButtonCheckBoxStateChange)
	);
	// clang-format on

	return ButtonBox;
}

ECheckBoxState SValidatorTableRow::GetBoxButtonState() const
{
	if (Validator.IsValid())
	{
		return Validator->IsEnabled() ? ECheckBoxState::Checked : ECheckBoxState::Unchecked;
	}

	return ECheckBoxState::Unchecked;
}

void SValidatorTableRow::GetButtonCheckBoxStateChange(ECheckBoxState NewState)
{
	if (Validator.IsValid())
	{
		switch (NewState)
		{
			case ECheckBoxState::Unchecked:
				Validator->SetValidationEnabled(false);
				break;

			case ECheckBoxState::Checked:
				Validator->SetValidationEnabled(true);
				break;

			default:
				break;
		}

		Invalidate(EInvalidateWidgetReason::Layout);
		OnValidatorChanged.ExecuteIfBound();
	}
}

TSharedRef<SBox> SValidatorTableRow::MakeTextCell(const FString& Text, ETextJustify::Type Justification) const
{
	// clang-format off
	return SNew(SBox)
	.Padding(6.0f, 4.0f)
	.VAlign(VAlign_Center)
	.HAlign(Justification == ETextJustify::Left ? HAlign_Left : HAlign_Center)
	[
		SNew(STextBlock)
		.Text(FText::FromString(Text))
		.Font(LocalFont)
		.Justification(Justification)
	];
	// clang-format on
}
