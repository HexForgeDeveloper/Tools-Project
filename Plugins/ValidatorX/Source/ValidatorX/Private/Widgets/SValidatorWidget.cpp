#include "Widgets/SValidatorWidget.h"

#include "BaseClasses/ValidatorXBase.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Library/UtilsFunctionLibrary.h"
#include "ValidatorXTypes.h"
#include "ValidatorXManager.h"
#include "Widgets/SValidatorTableRow.h"
#include "Styling/AppStyle.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSearchBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/SHeaderRow.h"
#include "Widgets/Views/SListView.h"

void SValidatorWidget::Construct(const FArguments& InArgs)
{
	AllValidators = InArgs._Validators;
	RefreshFilteredValidators();

	FontInfo = FAppStyle::GetFontStyle("NormalFont");
	FontInfo.Size = 11.0f;

	// clang-format off
	ChildSlot
	[
		SNew(SVerticalBox)

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(8.0f, 8.0f, 8.0f, 4.0f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(this, &SValidatorWidget::GetSummaryText)
				.Font(FAppStyle::GetFontStyle("NormalFontBold"))
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f)
			.VAlign(VAlign_Center)
			[
				SNew(SButton)
				.Text(FText::FromString("Enable All"))
				.ToolTipText(INVTEXT("Enable every registered validator, including hidden rows."))
				.OnClicked(this, &SValidatorWidget::EnableAllValidators)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			[
				SNew(SButton)
				.Text(FText::FromString("Disable All"))
				.ToolTipText(INVTEXT("Disable every registered validator, including hidden rows."))
				.OnClicked(this, &SValidatorWidget::DisableAllValidators)
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(8.0f, 0.0f, 8.0f, 6.0f)
		[
			SNew(SHorizontalBox)

			+ SHorizontalBox::Slot()
			.FillWidth(1.0f)
			[
				SNew(SSearchBox)
				.HintText(FText::FromString("Filter by validator or asset type"))
				.OnTextChanged(this, &SValidatorWidget::OnSearchTextChanged)
			]

			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(6.0f, 0.0f, 0.0f, 0.0f)
			[
				SNew(SComboButton)
				.ToolTipText(INVTEXT("Filter the displayed validators by category."))
				.OnGetMenuContent(this, &SValidatorWidget::BuildTypeMenu)
				.ButtonContent()
				[
					SNew(STextBlock)
					.Text(this, &SValidatorWidget::GetTypeFilterText)
				]
			]
		]

		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			SNew(SSeparator)
			.Thickness(1.0f)
		]

		+ SVerticalBox::Slot()
		.FillHeight(1.0f)
		.Padding(4.0f)
		[
			SAssignNew(ListViewWidget, SListView<TWeakObjectPtr<UValidatorXBase>>)
			.ListItemsSource(&FilteredValidators)
			.OnGenerateRow(this, &SValidatorWidget::OnGenerateRowForList)
			.SelectionMode(ESelectionMode::None)
			.HeaderRow(
				SNew(SHeaderRow)

				+ SHeaderRow::Column(ValidatorListColumns::ColumnID_Type)
				.ManualWidth(190.0f)
				.HAlignHeader(HAlign_Left)
				[
					SNew(STextBlock)
					.Text(FText::FromString("Type"))
					.Justification(ETextJustify::Left)
					.Font(FontInfo)
				]

				+ SHeaderRow::Column(ValidatorListColumns::ColumnID_Name)
				.FillWidth(1.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString("Validator"))
					.Font(FontInfo)
				]

				+ SHeaderRow::Column(ValidatorListColumns::ColumnID_State)
				.FixedWidth(90.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString("State"))
					.Justification(ETextJustify::Center)
					.Font(FontInfo)
				]

				+ SHeaderRow::Column(ValidatorListColumns::ColumnID_Enabled)
				.FixedWidth(72.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString("Enabled"))
					.Justification(ETextJustify::Center)
					.Font(FontInfo)
				]
			)
		]
	];
	// clang-format on
}

void SValidatorWidget::RefreshFilteredValidators()
{
	FilteredValidators.Reset();

	const FString Search = SearchText.ToString().TrimStartAndEnd();
	for (const TWeakObjectPtr<UValidatorXBase>& Validator : AllValidators)
	{
		if (FUtilsFunctionLibrary::MatchesValidatorFilter(Validator.Get(), SelectedType, Search))
		{
			FilteredValidators.Add(Validator);
		}
	}
}

void SValidatorWidget::RefreshList()
{
	AllValidators = FValidatorXManager::Get().GetValidators();
	if (!SelectedType.IsEmpty() && !FUtilsFunctionLibrary::GetValidatorTypes(AllValidators).Contains(SelectedType))
	{
		SelectedType.Reset();
	}
	RefreshFilteredValidators();

	if (ListViewWidget.IsValid())
	{
		ListViewWidget->RequestListRefresh();
		ListViewWidget->Invalidate(EInvalidateWidgetReason::Paint);
	}
}

void SValidatorWidget::OnSearchTextChanged(const FText& NewSearchText)
{
	SearchText = NewSearchText;
	RefreshList();
}

TSharedRef<SWidget> SValidatorWidget::BuildTypeMenu()
{
	FMenuBuilder MenuBuilder(true, nullptr);
	TArray<FString> Types = FUtilsFunctionLibrary::GetValidatorTypes(AllValidators);
	Types.Insert(FString(), 0);

	for (const FString& Type : Types)
	{
		MenuBuilder.AddMenuEntry(
			Type.IsEmpty() ? INVTEXT("All") : FText::FromString(Type),
			FText::GetEmpty(),
			FSlateIcon(),
			FUIAction(
				FExecuteAction::CreateSP(this, &SValidatorWidget::SelectType, Type),
				FCanExecuteAction(),
				FIsActionChecked::CreateSP(this, &SValidatorWidget::IsTypeSelected, Type)),
			NAME_None,
			EUserInterfaceActionType::RadioButton);
	}

	return MenuBuilder.MakeWidget();
}

void SValidatorWidget::SelectType(FString Type)
{
	SelectedType = MoveTemp(Type);
	RefreshList();
}

bool SValidatorWidget::IsTypeSelected(FString Type) const
{
	return SelectedType == Type;
}

FText SValidatorWidget::GetTypeFilterText() const
{
	return FText::Format(INVTEXT("Type: {0}"), SelectedType.IsEmpty() ? INVTEXT("All") : FText::FromString(SelectedType));
}

FReply SValidatorWidget::EnableAllValidators()
{
	FValidatorXManager::Get().SetAllValidatorsEnabled(true);
	RefreshList();
	return FReply::Handled();
}

FReply SValidatorWidget::DisableAllValidators()
{
	FValidatorXManager::Get().SetAllValidatorsEnabled(false);
	RefreshList();
	return FReply::Handled();
}

FText SValidatorWidget::GetSummaryText() const
{
	int32 EnabledCount = 0;
	for (const TWeakObjectPtr<UValidatorXBase>& Validator : AllValidators)
	{
		if (Validator.IsValid() && Validator->IsEnabled())
		{
			++EnabledCount;
		}
	}

	return FText::Format(
		INVTEXT("ValidatorX: {0} enabled / {1} total ({2} shown)"),
		FText::AsNumber(EnabledCount),
		FText::AsNumber(AllValidators.Num()),
		FText::AsNumber(FilteredValidators.Num()));
}

TSharedRef<ITableRow> SValidatorWidget::OnGenerateRowForList(TWeakObjectPtr<UValidatorXBase> InItem, const TSharedRef<STableViewBase>& OwnerTable)
{
	return SNew(SValidatorTableRow, OwnerTable)
		.Validator(InItem)
		.Font(FontInfo)
		.OnValidatorChanged(FSimpleDelegate::CreateSP(this, &SValidatorWidget::RefreshList));
}
