#include "Services/TextureChannelPackerTextureService.h"

#if WITH_DEV_AUTOMATION_TESTS
	#include "Engine/Texture2D.h"
	#include "Math/Float16.h"
	#include "Misc/AutomationTest.h"
	#include "Processing/TextureChannelPackerChannelDataOps.h"
	#include "Processing/TextureChannelPackerProcessingGuard.h"
	#include "Processing/TextureChannelPackerTextureSourceCodec.h"
	#include "Misc/ScopeExit.h"

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FTexturePackerSourceFormatsTest, "TextureChannelPacker.SourceFormats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/**
 * @brief Enumerates all eight source formats as independent automation cases.
 */
void FTexturePackerSourceFormatsTest::GetTests(TArray<FString>& Names, TArray<FString>& Parameters) const
{
	for (const TCHAR* Format : { TEXT("G8"), TEXT("G16"), TEXT("R16F"), TEXT("R32F"), TEXT("BGRA8"), TEXT("RGBA16"), TEXT("RGBA16F"), TEXT("RGBA32F") })
	{
		Names.Add(Format);
		Parameters.Add(Format);
	}
}

/**
 * @brief Validates every source component against known pixels through the public preview API.
 */
bool FTexturePackerSourceFormatsTest::RunTest(const FString& Parameter)
{
	UTexture2D* Texture = NewObject<UTexture2D>();
	const uint8 Bytes[] = { 192, 128, 64, 32 };
	const uint16 Words[] = { 16384, 32768, 49152, 8192 };
	const FFloat16 Halves[] = { FFloat16(.25f), FFloat16(.5f), FFloat16(.75f), FFloat16(.125f) };
	const float Floats[] = { .25f, .5f, .75f, .125f };
	ETextureSourceFormat Format = TSF_Invalid;
	const uint8* Data = nullptr;
	bool bGray = false;
	if (Parameter == TEXT("G8"))
	{
		Format = TSF_G8;
		Data = &Bytes[2];
		bGray = true;
	}
	else if (Parameter == TEXT("G16"))
	{
		Format = TSF_G16;
		Data = reinterpret_cast<const uint8*>(Words);
		bGray = true;
	}
	else if (Parameter == TEXT("R16F"))
	{
		Format = TSF_R16F;
		Data = reinterpret_cast<const uint8*>(Halves);
		bGray = true;
	}
	else if (Parameter == TEXT("R32F"))
	{
		Format = TSF_R32F;
		Data = reinterpret_cast<const uint8*>(Floats);
		bGray = true;
	}
	else if (Parameter == TEXT("BGRA8"))
	{
		Format = TSF_BGRA8;
		Data = Bytes;
	}
	else if (Parameter == TEXT("RGBA16"))
	{
		Format = TSF_RGBA16;
		Data = reinterpret_cast<const uint8*>(Words);
	}
	else if (Parameter == TEXT("RGBA16F"))
	{
		Format = TSF_RGBA16F;
		Data = reinterpret_cast<const uint8*>(Halves);
	}
	else if (Parameter == TEXT("RGBA32F"))
	{
		Format = TSF_RGBA32F;
		Data = reinterpret_cast<const uint8*>(Floats);
	}
	if (!TestNotNull(TEXT("Source format is recognized"), Data))
	{
		return false;
	}
	Texture->Source.Init(1, 1, 1, 1, Format, Data);
	const uint8 Expected[] = { 64, 128, static_cast<uint8>(Format == TSF_BGRA8 ? 192 : 191), 32 };
	for (int32 Component = 0; Component < 4; ++Component)
	{
		FTextureChannelPackerRequest Request;
		Request.OutputSettings.SourceFormat = ETextureChannelPackerOutputFormat::R32F;
		FTextureChannelPackerMapping Mapping;
		Mapping.Source.Texture = Texture;
		Mapping.Source.Channel = static_cast<ETextureChannelPackerChannel>(Component);
		Request.Mappings.Add(Mapping);
		const auto Result = FTextureChannelPackerTextureService::BuildPreview(Request, ETextureChannelPackerPreviewMode::Composite);
		if (!TestTrue(TEXT("Source channel preview succeeds"), Result.bSuccess))
		{
			continue;
		}
		FTexture2DMipMap& Mip = Result.PreviewTexture->GetPlatformData()->Mips[0];
		const uint8* Pixels = static_cast<const uint8*>(Mip.BulkData.LockReadOnly());
		if (TestNotNull(TEXT("Preview pixels exist"), Pixels))
		{
			TestEqual(TEXT("Extracted component matches known source"), Pixels[2], bGray ? static_cast<uint8>(Component == 3 ? 255 : 64) : Expected[Component]);
		}
		Mip.BulkData.Unlock();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTexturePackerResizeTest, "TextureChannelPacker.Processing.NearestResize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/**
 * @brief Checks nearest sampling of a rectangular input into a manual square output.
 */
bool FTexturePackerResizeTest::RunTest(const FString&)
{
	UTexture2D* Texture = NewObject<UTexture2D>();
	const uint8 Data[] = { 10, 50, 150, 250 };
	Texture->Source.Init(4, 1, 1, 1, TSF_G8, Data);
	FTextureChannelPackerRequest Request;
	Request.OutputSettings.bUseFirstInputResolution = false;
	Request.OutputSettings.Resolution = 2;
	FTextureChannelPackerMapping Mapping;
	Mapping.Source.Texture = Texture;
	Request.Mappings.Add(Mapping);
	const auto Result = FTextureChannelPackerTextureService::BuildPreview(Request, ETextureChannelPackerPreviewMode::Red);
	if (TestTrue(TEXT("Resize succeeds"), Result.bSuccess))
	{
		TestEqual(TEXT("Manual dimensions applied"), Result.PreviewSize, FIntPoint(2, 2));
		auto& Mip = Result.PreviewTexture->GetPlatformData()->Mips[0];
		const uint8* Pixels = static_cast<const uint8*>(Mip.BulkData.LockReadOnly());
		if (TestNotNull(TEXT("Resized pixels exist"), Pixels))
		{
			TestEqual(TEXT("First source sample"), Pixels[2], static_cast<uint8>(10));
			TestEqual(TEXT("Nearest sample skips to index two"), Pixels[6], static_cast<uint8>(150));
			TestEqual(TEXT("Single source row repeats vertically"), Pixels[10], static_cast<uint8>(10));
		}
		Mip.BulkData.Unlock();
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTexturePackerInvalidInputTest, "TextureChannelPacker.Processing.InvalidInputs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/**
 * @brief Checks empty requests, the alpha-only constant boundary and disabled Unpack outputs.
 */
bool FTexturePackerInvalidInputTest::RunTest(const FString&)
{
	FTextureChannelPackerRequest Request;
	auto Result = FTextureChannelPackerTextureService::BuildPreview(Request, ETextureChannelPackerPreviewMode::Composite);
	TestFalse(TEXT("Empty mappings fail"), Result.bSuccess);
	TestTrue(TEXT("Failure has a message"), !Result.Message.IsEmpty());
	FTextureChannelPackerMapping Alpha;
	Alpha.OutputChannel = ETextureChannelPackerChannel::Alpha;
	Alpha.Source.bUseConstant = true;
	Alpha.Source.ConstantValue = 255;
	Request.Mappings.Add(Alpha);
	Request.OutputSettings.bUseFirstInputResolution = false;
	Request.OutputSettings.Resolution = 1;
	Result = FTextureChannelPackerTextureService::BuildPreview(Request, ETextureChannelPackerPreviewMode::Alpha);
	TestFalse(TEXT("Default opaque alpha alone is treated as empty input"), Result.bSuccess);
	Request.Mappings[0].Source.ConstantValue = 128;
	Result = FTextureChannelPackerTextureService::BuildPreview(Request, ETextureChannelPackerPreviewMode::Alpha);
	TestTrue(TEXT("Changed alpha constant is a valid input"), Result.bSuccess);
	Request.Operation = ETextureChannelPackerOperation::Unpack;
	Result = FTextureChannelPackerTextureService::BuildPreview(Request, ETextureChannelPackerPreviewMode::Composite);
	TestFalse(TEXT("Missing Unpack source fails"), Result.bSuccess);
	UTexture2D* Source = NewObject<UTexture2D>();
	const uint8 Value = 128;
	Source->Source.Init(1, 1, 1, 1, TSF_G8, &Value);
	Request.UnpackSourceTexture = Source;
	Request.UnpackOutputs = { { ETextureChannelPackerChannel::Red, TEXT("_R"), false } };
	Result = FTextureChannelPackerTextureService::BuildPreview(Request, ETextureChannelPackerPreviewMode::Composite);
	TestFalse(TEXT("All disabled outputs fail"), Result.bSuccess);
	FText Error;
	TestFalse(TEXT("Null texture is rejected"), FTextureChannelPackerTextureService::CanReadTexture(nullptr, Error));
	TestFalse(TEXT("Texture without source is rejected"), FTextureChannelPackerTextureService::CanReadTexture(NewObject<UTexture2D>(), Error));
	TestEqual(TEXT("Null source has zero size"), FTextureChannelPackerTextureService::GetTextureSourceSize(nullptr), FIntPoint::ZeroValue);
	TestEqual(TEXT("Valid source dimensions are returned"), FTextureChannelPackerTextureService::GetTextureSourceSize(Source), FIntPoint(1, 1));
	return true;
}

IMPLEMENT_COMPLEX_AUTOMATION_TEST(FTexturePackerCodecWriteFormatsTest, "TextureChannelPacker.Codec.WriteFormats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/**
 * @brief Enumerates the eight output layouts independently of the asset save pipeline.
 */
void FTexturePackerCodecWriteFormatsTest::GetTests(TArray<FString>& Names, TArray<FString>& Parameters) const
{
	const TCHAR* Formats[] = { TEXT("G8"), TEXT("G16"), TEXT("R16F"), TEXT("R32F"), TEXT("BGRA8"), TEXT("RGBA16"), TEXT("RGBA16F"), TEXT("RGBA32F") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Formats); ++Index)
	{
		Names.Add(Formats[Index]);
		Parameters.Add(FString::FromInt(Index));
	}
}

/**
 * @brief Verifies exact raw component bytes for different pixels, including HDR and negative inputs.
 */
bool FTexturePackerCodecWriteFormatsTest::RunTest(const FString& Parameter)
{
	using namespace TextureChannelPackerTexture;

	const ETextureSourceFormat Formats[] = { TSF_G8, TSF_G16, TSF_R16F, TSF_R32F, TSF_BGRA8, TSF_RGBA16, TSF_RGBA16F, TSF_RGBA32F };
	const int32 FormatIndex = FCString::Atoi(*Parameter);
	if (!TestTrue(TEXT("Known output format"), FormatIndex >= 0 && FormatIndex < UE_ARRAY_COUNT(Formats)))
	{
		return false;
	}

	constexpr int32 Width = 3;
	constexpr int32 Height = 2;
	constexpr int32 PixelCount = Width * Height;

	const float Samples[4][PixelCount] =
	{
		{ -.25f, 0.0f, .125f, .5001220703125f, 1.0f, 1.25f },
		{ .75f, .25f, .625f, .375f, .875f, -.5f },
		{ .125f, .5f, 1.25f, 0.0f, .25f, .75f },
		{ 1.0f, .5f, 0.0f, .125f, 1.25f, .875f }
	};

	// Precomputed expectations deliberately do not call the codec's conversion helpers.
	const uint8 ExpectedUInt8[4][PixelCount] =
	{
		{ 0, 0, 32, 128, 255, 255 },
		{ 191, 64, 159, 96, 223, 0 },
		{ 32, 128, 255, 0, 64, 191 },
		{ 255, 128, 0, 32, 255, 223 }
	};
	const uint16 ExpectedUInt16[4][PixelCount] =
	{
		{ 0, 0, 8192, 32775, 65535, 65535 },
		{ 49151, 16384, 40959, 24576, 57343, 0 },
		{ 8192, 32768, 65535, 0, 16384, 49151 },
		{ 65535, 32768, 0, 8192, 65535, 57343 }
	};
	// IEEE 754 binary16 encodings; the fourth red sample rounds to 0.5 in half precision.
	const uint16 ExpectedFloat16[4][PixelCount] =
	{
		{ 0xB400, 0x0000, 0x3000, 0x3800, 0x3C00, 0x3D00 },
		{ 0x3A00, 0x3400, 0x3900, 0x3600, 0x3B00, 0xB800 },
		{ 0x3000, 0x3800, 0x3D00, 0x0000, 0x3400, 0x3A00 },
		{ 0x3C00, 0x3800, 0x0000, 0x3000, 0x3D00, 0x3B00 }
	};

	TArray<FResolvedOutputChannel> Channels;
	FText Error;
	for (int32 Component = 0; Component < 4; ++Component)
	{
		FResolvedOutputChannel& Channel = Channels.AddDefaulted_GetRef();
		Channel.OutputChannel = static_cast<ETextureChannelPackerChannel>(Component);
		Channel.bHasData = true;
		if (!TestTrue(TEXT("Initialize float input channel"), FChannelDataOps::InitializeChannel(Channel.Data, Width, Height, EChannelValueType::Float32, Error)))
		{
			return false;
		}
		for (int32 PixelIndex = 0; PixelIndex < PixelCount; ++PixelIndex)
		{
			FChannelDataOps::SetRawFloat32(Channel.Data, PixelIndex, Samples[Component][PixelIndex]);
		}
	}

	const ETextureSourceFormat Format = Formats[FormatIndex];
	UTexture2D* Texture = NewObject<UTexture2D>();
	if (!TestTrue(TEXT("WriteTextureSource succeeds"), FTextureSourceCodec::WriteTextureSource(Texture, Width, Height, Format, Channels, Error))
		|| !TestTrue(TEXT("Source format is correct"), Texture->Source.GetFormat() == Format)
		|| !TestTrue(TEXT("Rectangular dimensions preserved"), Texture->Source.GetSizeX() == Width && Texture->Source.GetSizeY() == Height))
	{
		return false;
	}

	const uint8* Data = Texture->Source.LockMipReadOnly(0);
	if (!TestNotNull(TEXT("Written mip can be locked"), Data))
	{
		return false;
	}
	ON_SCOPE_EXIT
	{
		Texture->Source.UnlockMip(0);
	};

	const int32 NumComponents = FormatIndex < 4 ? 1 : 4;
	const int32 BytesPerSample = Format == TSF_G8 || Format == TSF_BGRA8 ? 1 : Format == TSF_R32F || Format == TSF_RGBA32F ? 4 : 2;
	const int32 BgraOrder[] = { 2, 1, 0, 3 };
	for (int32 PixelIndex = 0; PixelIndex < PixelCount; ++PixelIndex)
	{
		for (int32 ComponentIndex = 0; ComponentIndex < NumComponents; ++ComponentIndex)
		{
			const int32 SourceComponent = Format == TSF_BGRA8 ? BgraOrder[ComponentIndex] : ComponentIndex;
			const void* Expected = nullptr;
			switch (Format)
			{
				case TSF_G8:
				case TSF_BGRA8:
					Expected = &ExpectedUInt8[SourceComponent][PixelIndex];
					break;
				case TSF_G16:
				case TSF_RGBA16:
					Expected = &ExpectedUInt16[SourceComponent][PixelIndex];
					break;
				case TSF_R16F:
				case TSF_RGBA16F:
					Expected = &ExpectedFloat16[SourceComponent][PixelIndex];
					break;
				case TSF_R32F:
				case TSF_RGBA32F:
					Expected = &Samples[SourceComponent][PixelIndex];
					break;
				default:
					return false;
			}

			const int32 Offset = (PixelIndex * NumComponents + ComponentIndex) * BytesPerSample;
			TestTrue(FString::Printf(TEXT("Raw sample at pixel %d, component %d"), PixelIndex, ComponentIndex), FMemory::Memcmp(Data + Offset, Expected, BytesPerSample) == 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTexturePackerCodecWriteRetryTest, "TextureChannelPacker.Codec.WriteCancellationAndRetry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

/**
 * @brief Cancels the second row, verifies mip unlock, then rewrites constants and implicit defaults.
 */
bool FTexturePackerCodecWriteRetryTest::RunTest(const FString&)
{
	using namespace TextureChannelPackerTexture;

	ON_SCOPE_EXIT
	{
		FProcessingGuard::ShouldCancelForTesting = nullptr;
	};

	UTexture2D* Texture = NewObject<UTexture2D>();
	TArray<FResolvedOutputChannel> Channels;
	FResolvedOutputChannel& Red = Channels.AddDefaulted_GetRef();
	Red.OutputChannel = ETextureChannelPackerChannel::Red;
	Red.bUseConstant = true;
	Red.ConstantValue = 255;

	constexpr int32 Width = 3;
	constexpr int32 Height = 2;
	FText Error;
	int32 Rows = 0;
	FProcessingGuard::ShouldCancelForTesting = [&Rows](FProcessingGuard::EStage Stage)
	{
		return Stage == FProcessingGuard::EStage::WriteRow && ++Rows == 2;
	};

	TestFalse(TEXT("Second-row cancellation fails"), FTextureSourceCodec::WriteTextureSource(Texture, Width, Height, TSF_RGBA32F, Channels, Error));
	TestEqual(TEXT("Cancellation reached the second row"), Rows, 2);
	TestTrue(TEXT("Cancellation message is reported"), Error.ToString().Contains(TEXT("cancelled")));
	FProcessingGuard::ShouldCancelForTesting = nullptr;

	// Locking the same mip after cancellation verifies the writer released its lock.
	const uint8* CancelledMip = Texture->Source.LockMipReadOnly(0);
	if (!TestNotNull(TEXT("Cancelled mip can be locked again"), CancelledMip))
	{
		return false;
	}
	Texture->Source.UnlockMip(0);

	if (!TestTrue(TEXT("Retry on the same texture succeeds"), FTextureSourceCodec::WriteTextureSource(Texture, Width, Height, TSF_RGBA32F, Channels, Error)))
	{
		return false;
	}

	const uint8* Data = Texture->Source.LockMipReadOnly(0);
	if (!TestNotNull(TEXT("Retried mip can be locked"), Data))
	{
		return false;
	}
	ON_SCOPE_EXIT
	{
		Texture->Source.UnlockMip(0);
	};

	const float Expected[] = { 1.0f, 0.0f, 0.0f, 1.0f };
	for (int32 PixelIndex = 0; PixelIndex < Width * Height; ++PixelIndex)
	{
		TestTrue(FString::Printf(TEXT("Retried pixel %d has constant red and default GBA"), PixelIndex),
			FMemory::Memcmp(Data + PixelIndex * sizeof(Expected), Expected, sizeof(Expected)) == 0);
	}
	return true;
}
#endif
