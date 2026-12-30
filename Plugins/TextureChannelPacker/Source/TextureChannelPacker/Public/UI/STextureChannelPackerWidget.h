// Copyright 2025 DimAlek. All Rights Reserved.
#pragma once

#include "CoreMinimal.h"
#include "Models/TextureChannelPackerTypes.h"
#include "Styling/SlateBrush.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SCompoundWidget.h"

class SImage;
class SScaleBox;
class STextBlock;
class SScrollBox;

/**
 * @class STextureChannelPackerWidget
 * @brief Main Slate widget for configuring and executing texture channel packing operations.
 *
 * Provides the user interface for creating texture packing requests, previewing
 * results, managing presets, and generating packed or unpacked textures.
 */
class TEXTURECHANNELPACKER_API STextureChannelPackerWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(STextureChannelPackerWidget) {}
	SLATE_END_ARGS()

	/**
	 * @brief Constructs the widget and initializes its UI.
	 *
	 * @param InArgs Slate construction arguments.
	 */
	void Construct(const FArguments& InArgs);

private:
	// Allows the rendered automation regression to exercise the actual private button handlers.
	friend class FTextureChannelPackerRenderedPreviewTest;

	/**
	 * @brief Initializes combo box options and default widget state.
	 */
	void InitializeOptions();

	/**
	 * @brief Applies the specified preset to the current widget state.
	 */
	void ApplyPreset(const FTextureChannelPackerPreset& Preset);

	/**
	 * @brief Refreshes the list of available presets.
	 */
	void RefreshPresetOptions();

	/**
	 * @brief Populates texture slots using the current Content Browser selection.
	 */
	void ApplySelectedContentBrowserTextures();

	/**
	 * @brief Builds the toolbar section.
	 */
	TSharedRef<SWidget> BuildToolbar();

	/**
	 * @brief Builds the action button panel.
	 */
	TSharedRef<SWidget> BuildActionPanel();

	/**
	 * @brief Builds the output settings section.
	 */
	TSharedRef<SWidget> BuildOutputSettings();

	/**
	 * @brief Builds the preview panel.
	 */
	TSharedRef<SWidget> BuildPreviewPanel();

	/**
	 * @brief Builds a preview mode selection button.
	 */
	TSharedRef<SWidget> BuildPreviewModeButton(ETextureChannelPackerPreviewMode Mode, const FText& Label);

	/**
	 * @brief Builds the channel mapping UI for pack/repack operations.
	 */
	TSharedRef<SWidget> BuildPackMappings();

	/**
	 * @brief Builds the configuration UI for unpack operations.
	 */
	TSharedRef<SWidget> BuildUnpackSettings();

	/**
	 * @brief Builds a texture picker widget.
	 */
	TSharedRef<SWidget> BuildTexturePicker(TWeakObjectPtr<UTexture>& TextureSlot);

	/**
	 * @brief Builds an inline button that clears the given source slot.
	 */
	TSharedRef<SWidget> BuildClearSourceTextureButton(TWeakObjectPtr<UTexture>& TextureSlot);

	/**
	 * @brief Updates one source slot and invalidates the preview. Pass nullptr to clear it.
	 */
	void SetSourceTexture(TWeakObjectPtr<UTexture>& TextureSlot, UTexture* Texture);

	/**
	 * @brief Builds the source channel selection widget for a mapping row.
	 */
	TSharedRef<SWidget> BuildChannelCombo(int32 RowIndex);

	/**
	 * @brief Builds a generic string-based combo box.
	 */
	TSharedRef<SWidget> BuildStringCombo(TArray<TSharedPtr<FString>>& Options, TSharedPtr<FString>& CurrentOption);

	/**
	 * @brief Releases obsolete preview data after an input, mapping or output setting changes.
	 */
	void InvalidatePreview();

	/**
	 * @brief Rebuilds UI panels affected by the current operation mode.
	 */
	void RefreshDynamicPanels();

	/**
	 * @brief Executes the selected texture channel packing operation.
	 */
	FReply OnGenerateClicked();

	/**
	 * @brief Generates a preview of the current request.
	 */
	FReply OnPreviewClicked();

	/**
	 * @brief Selects a component view and regenerates the displayed preview.
	 */
	FReply OnPreviewModeClicked(const ETextureChannelPackerPreviewMode Mode);

	/**
	 * @brief Saves the current configuration as a preset.
	 */
	FReply OnSavePresetClicked();

	/**
	 * @brief Builds a processing request from the current UI state.
	 */
	FTextureChannelPackerRequest BuildRequest() const;

	/**
	 * @brief Displays an editor notification.
	 */
	void ShowNotification(const FText& Message, bool bSuccess) const;

	/**
	 * @brief Automatically generates an output asset name.
	 */
	void AutoGenerateOutputName();

	/**
	 * @brief Returns the visibility of the packing UI.
	 */
	EVisibility GetPackVisibility() const;

	/**
	 * @brief Returns the visibility of the unpacking UI.
	 */
	EVisibility GetUnpackVisibility() const;

	/**
	 * @brief Returns the current operation name for display.
	 */
	FText GetOperationText() const;

	/**
	 * @brief Returns the currently selected preset name.
	 */
	FText GetPresetText() const;

	/**
	 * @brief Updates the active operation and refreshes its controls.
	 */
	void OnOperationSelectionChanged(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo);

	/**
	 * @brief Applies the preset associated with the selected option.
	 */
	void OnPresetSelectionChanged(TSharedPtr<FString> NewSelection, ESelectInfo::Type SelectInfo);

	/**
	 * @brief Returns the current preview status text.
	 */
	FText GetPreviewStatusText() const;

	/**
	 * @brief Returns the destination component label for a valid mapping row.
	 */
	FText GetOutputChannelText(int32 RowIndex) const;

	/**
	 * @brief Updates the row source mode and clears obsolete preview data.
	 */
	void OnUseConstantChanged(ECheckBoxState NewState, int32 RowIndex);

	/**
	 * @brief Returns the constant checkbox state for a mapping row.
	 */
	ECheckBoxState GetUseConstantState(int32 RowIndex) const;

	/**
	 * @brief Returns the visibility of the preview image.
	 */
	EVisibility GetPreviewImageVisibility() const;

	/**
	 * @brief Returns the visibility of the preview placeholder.
	 */
	EVisibility GetPreviewPlaceholderVisibility() const;

	/**
	 * @brief Returns the color of a preview mode button.
	 */
	FSlateColor GetPreviewModeButtonColor(ETextureChannelPackerPreviewMode Mode) const;

	/**
	 * @brief Regenerates the preview texture.
	 */
	void RefreshPreview();

	/** @brief Current processing operation. */
	ETextureChannelPackerOperation Operation = ETextureChannelPackerOperation::Pack;

	/** @brief Output package path. */
	FString OutputPackagePath = TEXT("/Game");

	/** @brief Output asset base name. */
	FString OutputBaseName = TEXT("T_Packed_Texture");

	/** @brief Naming rule retained independently of a manually edited asset name when saving presets. */
	FString OutputSuffix = TEXT("_Packed");

	/** @brief Output texture settings. */
	FTextureChannelPackerOutputSettings OutputSettings;

	/** @brief Indicates whether the output name was manually edited by the user. */
	bool bOutputNameManuallyEdited = false;

	/** @brief Channel mapping rows displayed in the UI. */
	TArray<FChannelRowState> ChannelRows;

	/** @brief Single source texture shared by all repack mappings. */
	TWeakObjectPtr<UTexture> RepackSourceTexture;

	/** @brief Source texture used for unpack operations. */
	TWeakObjectPtr<UTexture> UnpackSourceTexture;

	/** @brief Output definitions for unpack operations. */
	TArray<FTextureChannelPackerUnpackOutput> UnpackOutputs;

	/** @brief Container for pack mapping widgets. */
	TSharedPtr<SBox> PackMappingsPanel;

	/** @brief Container for unpack settings widgets. */
	TSharedPtr<SBox> UnpackSettingsPanel;

	/** @brief Preview texture generated from the current request. */
	TStrongObjectPtr<UTexture2D> PreviewTexture;

	/** @brief Brush used to display the preview texture. */
	FSlateBrush PreviewBrush;

	/** @brief Image widget invalidated when the mutable preview brush changes dimensions or resource. */
	TSharedPtr<SImage> PreviewImage;

	/** @brief Scale container whose prepass must be recomputed when an empty preview becomes populated. */
	TSharedPtr<SScaleBox> PreviewScaleBox;

	/** @brief Current preview status message. */
	FText PreviewStatusText;

	/** @brief Wrapped status content, independently scrollable so long errors cannot hide the preview controls. */
	TSharedPtr<STextBlock> PreviewStatusLabel;

	/** @brief Bounded viewport that keeps lengthy diagnostics accessible without scrolling the action buttons away. */
	TSharedPtr<SScrollBox> PreviewStatusScroll;

	/** @brief Active preview visualization mode. */
	ETextureChannelPackerPreviewMode PreviewMode = ETextureChannelPackerPreviewMode::Composite;

	/** @brief Available operation options. */
	TArray<TSharedPtr<FString>> OperationOptions;

	/** @brief Currently selected operation option. */
	TSharedPtr<FString> CurrentOperationOption;

	/** @brief Available channel options. */
	TArray<TSharedPtr<FString>> ChannelOptions;

	/** @brief Available preset names. */
	TArray<TSharedPtr<FString>> PresetOptions;

	/** @brief Currently selected preset. */
	TSharedPtr<FString> CurrentPresetOption;

	/** @brief Available compression settings. */
	TArray<TSharedPtr<FString>> CompressionOptions;

	/** @brief Currently selected compression setting. */
	TSharedPtr<FString> CurrentCompressionOption;

	/** @brief Available mip generation settings. */
	TArray<TSharedPtr<FString>> MipOptions;

	/** @brief Currently selected mip generation setting. */
	TSharedPtr<FString> CurrentMipOption;

	/** @brief Available texture filter settings. */
	TArray<TSharedPtr<FString>> FilterOptions;

	/** @brief Currently selected texture filter. */
	TSharedPtr<FString> CurrentFilterOption;

	/** @brief Available LOD group settings. */
	TArray<TSharedPtr<FString>> LODGroupOptions;

	/** @brief Currently selected LOD group. */
	TSharedPtr<FString> CurrentLODGroupOption;
};
