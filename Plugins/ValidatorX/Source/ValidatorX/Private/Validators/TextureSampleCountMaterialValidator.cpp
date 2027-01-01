// Copyright (c) 2026 DimAlek. All Rights Reserved.

#include "Validators/TextureSampleCountMaterialValidator.h"
#include "Settings/ValidatorXProjectSettings.h"

#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Misc/DataValidation.h"
#include "Validation/BlueprintValidatorActionHelpers.h"

UTextureSampleCountMaterialValidator::UTextureSampleCountMaterialValidator()
{
}

EDataValidationResult UTextureSampleCountMaterialValidator::ValidateLoadedAsset_Implementation(const FAssetData& InAssetData, UObject* InAsset, FDataValidationContext& Context)
{
	const int32 TextureSampleLimit = FMath::Max(1, GetDefault<UValidatorXProjectSettings>()->MaxMaterialTextureSamples);
	bIsError = false;

	UMaterial* Material = Cast<UMaterial>(InAsset);
	if (!Material)
	{
		return EDataValidationResult::Valid;
	}

	TArray<const UMaterialExpressionTextureSample*> TextureSamples;
	Material->GetAllExpressionsOfType(TextureSamples);

	if (TextureSamples.Num() > TextureSampleLimit)
	{
		const FText MessageText = FText::Format(
			INVTEXT("Material '{0}' uses {1} texture samples, which exceeds the recommended limit of {2}. Consider channel packing, shared samplers, or simplifying the graph."),
			FText::FromString(Material->GetName()),
			FText::AsNumber(TextureSamples.Num()),
			FText::AsNumber(TextureSampleLimit));

		TSharedRef<FTokenizedMessage> Message = AddViolationMessage(Context, EMessageSeverity::Warning, MessageText);
		ValidatorX::Actions::AddOpenAssetAction(Message, FText::FromString("Open Material"), Material);
		bIsError = true;
	}

	return GetViolationResult();
}
