// Copyright 2025 DimAlek. All Rights Reserved.

#include "Settings/TextureChannelPackerSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "UObject/Class.h"

#define LOCTEXT_NAMESPACE "TextureChannelPackerSettings"

namespace TextureChannelPackerSettings
{
	/**
	 * @brief Builds one enabled built-in preset mapping, with an optional normalized byte constant.
	 */
	static FTextureChannelPackerPresetChannel MakeChannelPreset(const ETextureChannelPackerChannel SourceChannel, const ETextureChannelPackerChannel OutputChannel, const FString& SourcePattern, const FString& OutputSuffix, const bool bUseConstant = false, const uint8 ConstantValue = 0)
	{
		FTextureChannelPackerPresetChannel Channel;
		Channel.SourceChannel = SourceChannel;
		Channel.OutputChannel = OutputChannel;
		Channel.SourcePattern = SourcePattern;
		Channel.OutputSuffix = OutputSuffix;
		Channel.bUseConstant = bUseConstant;
		Channel.ConstantValue = ConstantValue;
		return Channel;
	}

	/**
	 * @brief Builds a linear built-in preset with the given operation, compression and channel mappings.
	 */
	static FTextureChannelPackerPreset MakePreset(const FString& Name, const ETextureChannelPackerOperation Operation, const FString& OutputSuffix, const TextureCompressionSettings CompressionSettings, TArray<FTextureChannelPackerPresetChannel> Channels)
	{
		FTextureChannelPackerPreset Preset;
		Preset.Name = Name;
		Preset.Operation = Operation;
		Preset.OutputSuffix = OutputSuffix;
		Preset.OutputSettings.SourceFormat = ETextureChannelPackerOutputFormat::Auto;
		Preset.OutputSettings.CompressionSettings = CompressionSettings;
		Preset.OutputSettings.bSRGB = false;
		Preset.Channels = MoveTemp(Channels);
		return Preset;
	}
} // namespace TextureChannelPackerSettings

UTextureChannelPackerSettings::UTextureChannelPackerSettings()
{
	CategoryName = TEXT("Plugins");
	SectionName = TEXT("TextureChannelPacker");

	if (Presets.Num() == 0)
	{
		using TextureChannelPackerSettings::MakeChannelPreset;
		using TextureChannelPackerSettings::MakePreset;

		Presets.Add(MakePreset(TEXT("Pack ORM"), ETextureChannelPackerOperation::Pack, TEXT("_ORM"), TC_Masks,
		{
			MakeChannelPreset(ETextureChannelPackerChannel::Red, ETextureChannelPackerChannel::Red, TEXT("_AO;_Occlusion;AmbientOcclusion"), TEXT("_AO")),
			MakeChannelPreset(ETextureChannelPackerChannel::Green, ETextureChannelPackerChannel::Green, TEXT("_R;_Roughness;Roughness"), TEXT("_R")),
			MakeChannelPreset(ETextureChannelPackerChannel::Blue, ETextureChannelPackerChannel::Blue, TEXT("_M;_Metallic;Metallic"), TEXT("_M")),
			MakeChannelPreset(ETextureChannelPackerChannel::Alpha, ETextureChannelPackerChannel::Alpha, TEXT(""), TEXT("_A"), true, 255)
		}));

		Presets.Add(MakePreset(TEXT("Repack ORM to RMO"), ETextureChannelPackerOperation::Repack, TEXT("_RMO"), TC_Masks,
		{
			MakeChannelPreset(ETextureChannelPackerChannel::Green, ETextureChannelPackerChannel::Red, TEXT("_ORM"), TEXT("_R")),
			MakeChannelPreset(ETextureChannelPackerChannel::Blue, ETextureChannelPackerChannel::Green, TEXT("_ORM"), TEXT("_M")),
			MakeChannelPreset(ETextureChannelPackerChannel::Red, ETextureChannelPackerChannel::Blue, TEXT("_ORM"), TEXT("_AO")),
			MakeChannelPreset(ETextureChannelPackerChannel::Alpha, ETextureChannelPackerChannel::Alpha, TEXT(""), TEXT("_A"), true, 255)
		}));

		Presets.Add(MakePreset(TEXT("Unpack ORM"), ETextureChannelPackerOperation::Unpack, TEXT(""), TC_Grayscale,
		{
			MakeChannelPreset(ETextureChannelPackerChannel::Red, ETextureChannelPackerChannel::Red, TEXT("_ORM"), TEXT("_AO")),
			MakeChannelPreset(ETextureChannelPackerChannel::Green, ETextureChannelPackerChannel::Red, TEXT("_ORM"), TEXT("_R")),
			MakeChannelPreset(ETextureChannelPackerChannel::Blue, ETextureChannelPackerChannel::Red, TEXT("_ORM"), TEXT("_M"))
		}));
	}
}

const UTextureChannelPackerSettings* UTextureChannelPackerSettings::Get()
{
	return GetDefault<UTextureChannelPackerSettings>();
}

UTextureChannelPackerSettings* UTextureChannelPackerSettings::GetMutable()
{
	return GetMutableDefault<UTextureChannelPackerSettings>();
}

#if WITH_EDITOR
FText UTextureChannelPackerSettings::GetSectionText() const
{
	return LOCTEXT("SettingsDisplayName", "Texture Channel Packer");
}
#endif

const FTextureChannelPackerPreset* UTextureChannelPackerSettings::FindPreset(const FString& PresetName) const
{
	return Presets.FindByPredicate([&PresetName](const FTextureChannelPackerPreset& Preset) 
		{
			return Preset.Name.Equals(PresetName, ESearchCase::IgnoreCase);
		}
	);
}

bool UTextureChannelPackerSettings::SavePreset(const FTextureChannelPackerPreset& Preset, const FString& SpecificFileLocation)
{
	if (Preset.Name.IsEmpty())
	{
		return false;
	}

	const TArray<FTextureChannelPackerPreset> PreviousPresets = Presets;
	if (FTextureChannelPackerPreset* ExistingPreset = Presets.FindByPredicate([&Preset](const FTextureChannelPackerPreset& Existing) {
			return Existing.Name.Equals(Preset.Name, ESearchCase::IgnoreCase);
		}))
	{
		*ExistingPreset = Preset;
	}
	else
	{
		Presets.Add(Preset);
	}

	const FString Filename = SpecificFileLocation.IsEmpty() ? GetDefaultConfigFilename() : SpecificFileLocation;
	bool bSaved = TryUpdateDefaultConfigFile(Filename, false);

	// The engine helper does not propagate all write failures; verify the serialized values on disk.
	FConfigFile WrittenConfig;
	TArray<FString> WrittenPresets;
	WrittenConfig.Read(Filename);
	WrittenConfig.GetArray(*GetClass()->GetPathName(), TEXT("Presets"), WrittenPresets);
	bSaved = bSaved && WrittenPresets.Num() == Presets.Num();
	for (int32 Index = 0; bSaved && Index < Presets.Num(); ++Index)
	{
		FTextureChannelPackerPreset WrittenPreset;

		const TCHAR* End = FTextureChannelPackerPreset::StaticStruct()->ImportText(*WrittenPresets[Index], &WrittenPreset, nullptr, PPF_None, nullptr, TEXT("SavePreset"));
		bSaved = End && FTextureChannelPackerPreset::StaticStruct()->CompareScriptStruct(&WrittenPreset, &Presets[Index], PPF_None);
	}

	if (!bSaved)
	{
		Presets = PreviousPresets;
		return false;
	}

	return true;
}

#undef LOCTEXT_NAMESPACE
