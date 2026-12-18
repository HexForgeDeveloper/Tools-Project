"""@brief Create twenty editable ToolsProject sample Data Assets without replacing existing assets.

Run inside Unreal Editor with PythonScriptPlugin enabled, for example:
    py C:/Git/Tools-Project/Source/ToolsProject/Private/Tests/CreateTestDataAssets.py
The script only writes /Game/Tests/DataAssets/DA_Test_* packages. Existing samples
are preserved; remove them explicitly before regenerating different defaults.
"""

import unreal


SAMPLE_FOLDER = "/Game/Tests/DataAssets"
SAMPLE_TYPES = (
    "InventoryItem", "Weapon", "Armor", "Ability", "CharacterStats",
    "LootTable", "Quest", "Dialogue", "Audio", "VisualEffect",
    "Movement", "Camera", "AI", "Spawn", "Weather",
    "CraftingRecipe", "Progression", "UITheme", "ObjectReferences", "InstancedObjects",
)


def create_samples():
    """@brief Create missing sample instances, connect new fixtures and verify saved packages."""
    assets = {}
    created = set()
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for index, kind in enumerate(SAMPLE_TYPES, start=1):
        asset_class = unreal.load_class(None, "/Script/ToolsProject.Tools" + kind + "DataAsset")
        if not asset_class:
            raise RuntimeError("Compile ToolsProject before creating samples: " + kind)
        asset_name = "DA_Test_{:02d}_{}".format(index, kind)
        asset_path = SAMPLE_FOLDER + "/" + asset_name
        asset = unreal.EditorAssetLibrary.load_asset(asset_path) if unreal.EditorAssetLibrary.does_asset_exist(asset_path) else None
        if asset:
            if asset.get_class() != asset_class:
                raise RuntimeError("Existing asset has an unexpected class: " + asset_path)
        else:
            factory = unreal.DataAssetFactory()
            factory.set_editor_property("data_asset_class", asset_class)
            asset = tools.create_asset(asset_name, SAMPLE_FOLDER, asset_class, factory)
            if not asset:
                raise RuntimeError("Could not create " + asset_path)
            created.add(kind)
        assets[kind] = asset

    if "ObjectReferences" in created:
        references = assets["ObjectReferences"]
        references.set_editor_property("direct_reference", assets["Weapon"])
        references.set_editor_property("soft_reference", assets["InventoryItem"])
        references.set_editor_property("reference_list", [assets["Armor"], assets["Ability"], assets["CharacterStats"]])
    if "Quest" in created:
        assets["Quest"].set_editor_property("rewards", [assets["InventoryItem"], assets["Armor"]])
    if "Dialogue" in created:
        assets["Dialogue"].set_editor_property("next_dialogue", assets["Quest"])
    if "CraftingRecipe" in created:
        assets["CraftingRecipe"].set_editor_property("result", assets["Weapon"])
    if "LootTable" in created:
        entries = []
        for item, minimum, maximum, weight in (("InventoryItem", 1, 3, 0.7), ("Armor", 1, 1, 0.3)):
            entry = unreal.ToolsTestLootEntry()
            entry.set_editor_property("item", assets[item])
            entry.set_editor_property("min_count", minimum)
            entry.set_editor_property("max_count", maximum)
            entry.set_editor_property("weight", weight)
            entries.append(entry)
        assets["LootTable"].set_editor_property("entries", entries)

    for kind in created:
        if not unreal.EditorAssetLibrary.save_loaded_asset(assets[kind], only_if_is_dirty=False):
            raise RuntimeError("Could not save sample: " + kind)
    for kind, asset in assets.items():
        if not unreal.EditorAssetLibrary.does_asset_exist(asset.get_path_name()):
            raise RuntimeError("Saved sample is missing: " + kind)
        unreal.log("TOOLS_DATA_ASSET_SAMPLE {} {}".format(kind, asset.get_path_name()))
    instances = assets["InstancedObjects"]
    primary = instances.get_editor_property("primary_modifier")
    additional = instances.get_editor_property("additional_modifiers")
    if not primary or primary.get_outer() != instances or not additional or any(item.get_outer() != instances for item in additional):
        raise RuntimeError("Instanced sample modifiers must be owned by their sample asset")
    unreal.log("TOOLS_DATA_ASSET_SAMPLES_READY total={} created={}".format(len(assets), len(created)))


create_samples()
