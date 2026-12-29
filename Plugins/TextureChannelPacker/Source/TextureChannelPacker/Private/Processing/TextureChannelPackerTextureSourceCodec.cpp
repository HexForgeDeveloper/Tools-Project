// Copyright 2025 DimAlek. All Rights Reserved.

#include "Processing/TextureChannelPackerTextureSourceCodec.h"
#include "Processing/TextureChannelPackerChannelDataOps.h"
#include "Engine/Texture2D.h"
#include "Math/Float16.h"
#include "Processing/TextureChannelPackerProcessingGuard.h"
#include "Misc/ScopeExit.h"
#include "Misc/ScopedSlowTask.h"

#define LOCTEXT_NAMESPACE "TextureChannelPackerTextureService"

namespace TextureChannelPackerTexture
{
	namespace
	{
#if WITH_EDITORONLY_DATA
		/**
		 * @brief Decodes a scalar channel using format-specific sample access.
		 * @return True on complete decoding; false on allocation failure or cancellation.
		 */
		template <typename ReadSampleType, typename WriteSampleType>
		static bool DecodeChannel(const int32 Width, const int32 Height, const EChannelValueType ValueType, FChannelData& OutData, FText& OutError, ReadSampleType ReadSample, WriteSampleType WriteSample)
		{
			const int32 PixelCount = Width * Height;
			FScopedSlowTask Progress(static_cast<float>(PixelCount));
			if (!FChannelDataOps::InitializeChannel(OutData, Width, Height, ValueType, OutError))
			{
				return false;
			}

			for (int32 Index = 0; Index < PixelCount; ++Index)
			{
				if ((Index & 4095) == 0)
				{
					Progress.EnterProgressFrame(FMath::Min(4096, PixelCount - Index));
					if (FProcessingGuard::IsCancelled(OutError, FProcessingGuard::EStage::ReadBlock))
					{
						return false;
					}
				}

				WriteSample(OutData, Index, ReadSample(Index));
			}

			return true;
		}

		/**
		 * @brief Encodes mip zero using a format-specific sample conversion and component order.
		 * @return True when all rows are written; false on cancellation.
		 */
		template <typename SampleType, int32 NumChannels, bool bBGRA, typename ConvertSampleType>
		static bool EncodeTexture(uint8* DestinationData, const int32 Width, const int32 Height, const FResolvedOutputChannel* const (&ChannelByOutput)[4], FText& OutError, ConvertSampleType ConvertSample)
		{
			static_assert(NumChannels == 1 || NumChannels == 4);

			SampleType* DestinationPixels = reinterpret_cast<SampleType*>(DestinationData);
			FScopedSlowTask Progress(static_cast<float>(Height));
			for (int32 Y = 0; Y < Height; ++Y)
			{
				Progress.EnterProgressFrame(1);
				if (FProcessingGuard::IsCancelled(OutError, FProcessingGuard::EStage::WriteRow))
				{
					return false;
				}

				for (int32 X = 0; X < Width; ++X)
				{
					const int32 PixelIndex = Y * Width + X;
					const double R = FChannelDataOps::GetOutputChannelValue(ChannelByOutput[0], ETextureChannelPackerChannel::Red, X, Y, Width, Height);
					SampleType* Pixel = DestinationPixels + PixelIndex * NumChannels;

					if constexpr (NumChannels == 1)
					{
						Pixel[0] = ConvertSample(R);
					}
					else
					{
						const double G = FChannelDataOps::GetOutputChannelValue(ChannelByOutput[1], ETextureChannelPackerChannel::Green, X, Y, Width, Height);
						const double B = FChannelDataOps::GetOutputChannelValue(ChannelByOutput[2], ETextureChannelPackerChannel::Blue, X, Y, Width, Height);
						const double A = FChannelDataOps::GetOutputChannelValue(ChannelByOutput[3], ETextureChannelPackerChannel::Alpha, X, Y, Width, Height);

						Pixel[0] = ConvertSample(bBGRA ? B : R);
						Pixel[1] = ConvertSample(G);
						Pixel[2] = ConvertSample(bBGRA ? R : B);
						Pixel[3] = ConvertSample(A);
					}
				}
			}

			return true;
		}
#endif
	} // namespace

	bool FTextureSourceCodec::ReadTextureChannel(UTexture* Texture, const ETextureChannelPackerChannel Channel, FChannelData& OutData, FText& OutError)
	{
		UTexture2D* Texture2D = Cast<UTexture2D>(Texture);
		if (!Texture2D)
		{
			OutError = LOCTEXT("UnsupportedTextureClass", "Only Texture2D assets with editor source data can be processed.");
			return false;
		}

#if WITH_EDITORONLY_DATA
		const int32 Width = Texture2D->Source.GetSizeX();
		const int32 Height = Texture2D->Source.GetSizeY();
		const ETextureSourceFormat SourceFormat = Texture2D->Source.GetFormat();
		if (Width <= 0 || Height <= 0 || SourceFormat == TSF_Invalid)
		{
			OutError = FText::Format(LOCTEXT("MissingSourceData", "Texture '{0}' has no readable editor source data."), FText::FromString(Texture2D->GetName()));
			return false;
		}

		if (!FProcessingGuard::ValidateTexture(Width, Height, SourceFormat, OutError) || FProcessingGuard::IsCancelled(OutError))
		{
			return false;
		}

		const int32 ChannelIndex = FChannelDataOps::GetChannelIndex(Channel);
		uint8* SourceData = Texture2D->Source.LockMip(0);
		if (!SourceData)
		{
			OutError = FText::Format(LOCTEXT("LockMipFailed", "Could not lock source data for texture '{0}'."), FText::FromString(Texture2D->GetName()));
			return false;
		}

		ON_SCOPE_EXIT
		{
			Texture2D->Source.UnlockMip(0);
		};
		switch (SourceFormat)
		{
			case TSF_BGRA8:
			{
				const int32 SourceChannelIndex = ChannelIndex == 0 ? 2 : ChannelIndex == 1 ? 1 : ChannelIndex == 2 ? 0 : 3;
				return DecodeChannel(Width, Height, EChannelValueType::UInt8, OutData, OutError,
					[SourceData, SourceChannelIndex](const int32 Index) { return SourceData[Index * 4 + SourceChannelIndex]; },
					FChannelDataOps::SetRawUInt8);
			}
			case TSF_G8:
			{
				return DecodeChannel(Width, Height, EChannelValueType::UInt8, OutData, OutError,
					[SourceData, Channel](const int32 Index) -> uint8 { return Channel == ETextureChannelPackerChannel::Alpha ? 255 : SourceData[Index]; },
					FChannelDataOps::SetRawUInt8);
			}
			case TSF_G16:
			{
				const uint16* SourcePixels = reinterpret_cast<const uint16*>(SourceData);
				return DecodeChannel(Width, Height, EChannelValueType::UInt16, OutData, OutError,
					[SourcePixels, Channel](const int32 Index) -> uint16 { return Channel == ETextureChannelPackerChannel::Alpha ? 65535 : SourcePixels[Index]; },
					FChannelDataOps::SetRawUInt16);
			}
			case TSF_R16F:
			{
				const FFloat16* SourcePixels = reinterpret_cast<const FFloat16*>(SourceData);
				return DecodeChannel(Width, Height, EChannelValueType::Float16, OutData, OutError,
					[SourcePixels, Channel](const int32 Index) { return Channel == ETextureChannelPackerChannel::Alpha ? FFloat16(1.0f) : SourcePixels[Index]; },
					FChannelDataOps::SetRawFloat16);
			}
			case TSF_R32F:
			{
				const float* SourcePixels = reinterpret_cast<const float*>(SourceData);
				return DecodeChannel(Width, Height, EChannelValueType::Float32, OutData, OutError,
					[SourcePixels, Channel](const int32 Index) { return Channel == ETextureChannelPackerChannel::Alpha ? 1.0f : SourcePixels[Index]; },
					FChannelDataOps::SetRawFloat32);
			}
			case TSF_RGBA16:
			{
				const uint16* SourcePixels = reinterpret_cast<const uint16*>(SourceData);
				return DecodeChannel(Width, Height, EChannelValueType::UInt16, OutData, OutError,
					[SourcePixels, ChannelIndex](const int32 Index) { return SourcePixels[Index * 4 + ChannelIndex]; },
					FChannelDataOps::SetRawUInt16);
			}
			case TSF_RGBA16F:
			{
				const FFloat16* SourcePixels = reinterpret_cast<const FFloat16*>(SourceData);
				return DecodeChannel(Width, Height, EChannelValueType::Float16, OutData, OutError,
					[SourcePixels, ChannelIndex](const int32 Index) { return SourcePixels[Index * 4 + ChannelIndex]; },
					FChannelDataOps::SetRawFloat16);
			}
			case TSF_RGBA32F:
			{
				const float* SourcePixels = reinterpret_cast<const float*>(SourceData);
				return DecodeChannel(Width, Height, EChannelValueType::Float32, OutData, OutError,
					[SourcePixels, ChannelIndex](const int32 Index) { return SourcePixels[Index * 4 + ChannelIndex]; },
					FChannelDataOps::SetRawFloat32);
			}
			default:
				OutError = FText::Format(LOCTEXT("UnsupportedSourceFormat", "Texture '{0}' uses unsupported source format {1}."), FText::FromString(Texture2D->GetName()),
					FText::AsNumber(static_cast<int32>(SourceFormat)));
				return false;
		}
#else
		OutError = LOCTEXT("EditorOnlyDataRequired", "Texture channel packing requires editor-only texture source data.");
		return false;
#endif
	}

	bool FTextureSourceCodec::WriteTextureSource(UTexture2D* Texture, const int32 Width, const int32 Height, const ETextureSourceFormat OutputFormat, const TArray<FResolvedOutputChannel>& Channels, FText& OutError)
	{
#if WITH_EDITORONLY_DATA
		if (!FProcessingGuard::ValidateTexture(Width, Height, OutputFormat, OutError) || FProcessingGuard::IsCancelled(OutError))
		{
			return false;
		}
		Texture->Source.Init(Width, Height, 1, 1, OutputFormat);
		uint8* DestinationData = Texture->Source.LockMip(0);
		if (!DestinationData)
		{
			OutError = LOCTEXT("DestinationLockFailed", "Could not lock output texture source data.");
			return false;
		}

		ON_SCOPE_EXIT
		{
			Texture->Source.UnlockMip(0);
		};
		const FResolvedOutputChannel* ChannelByOutput[4] = { nullptr, nullptr, nullptr, nullptr };
		for (const FResolvedOutputChannel& Channel : Channels)
		{
			ChannelByOutput[FChannelDataOps::GetChannelIndex(Channel.OutputChannel)] = &Channel;
		}

		const auto ToUInt8 = [](const double Value)
		{
			return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(Value * 255.0), 0, 255));
		};
		const auto ToUInt16 = [](const double Value)
		{
			return static_cast<uint16>(FMath::Clamp(FMath::RoundToInt(Value * 65535.0), 0, 65535));
		};
		const auto ToFloat16 = [](const double Value)
		{
			return FFloat16(static_cast<float>(Value));
		};
		const auto ToFloat32 = [](const double Value)
		{
			return static_cast<float>(Value);
		};

		switch (OutputFormat)
		{
			case TSF_G8:
				return EncodeTexture<uint8, 1, false>(DestinationData, Width, Height, ChannelByOutput, OutError, ToUInt8);
			case TSF_G16:
				return EncodeTexture<uint16, 1, false>(DestinationData, Width, Height, ChannelByOutput, OutError, ToUInt16);
			case TSF_R16F:
				return EncodeTexture<FFloat16, 1, false>(DestinationData, Width, Height, ChannelByOutput, OutError, ToFloat16);
			case TSF_R32F:
				return EncodeTexture<float, 1, false>(DestinationData, Width, Height, ChannelByOutput, OutError, ToFloat32);
			case TSF_BGRA8:
				return EncodeTexture<uint8, 4, true>(DestinationData, Width, Height, ChannelByOutput, OutError, ToUInt8);
			case TSF_RGBA16:
				return EncodeTexture<uint16, 4, false>(DestinationData, Width, Height, ChannelByOutput, OutError, ToUInt16);
			case TSF_RGBA16F:
				return EncodeTexture<FFloat16, 4, false>(DestinationData, Width, Height, ChannelByOutput, OutError, ToFloat16);
			case TSF_RGBA32F:
				return EncodeTexture<float, 4, false>(DestinationData, Width, Height, ChannelByOutput, OutError, ToFloat32);
			default:
				OutError = LOCTEXT("UnsupportedOutputFormat", "The requested output source format is not supported.");
				return false;
		}
#else
		OutError = LOCTEXT("EditorOnlyOutputRequired", "Texture channel packing requires editor-only texture source data.");
		return false;
#endif
	}
} // namespace TextureChannelPackerTexture

#undef LOCTEXT_NAMESPACE
