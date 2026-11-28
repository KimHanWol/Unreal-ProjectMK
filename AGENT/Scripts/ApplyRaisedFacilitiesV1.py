"""Install raised forestry plots, steel-braced decks and consistently scaled facilities."""
import json
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_dir())
assets = unreal.AssetToolsHelpers.get_asset_tools()

def import_sprite(name, source, folder):
    task = unreal.AssetImportTask()
    for key, value in dict(filename=str(root/source), destination_path=folder, destination_name='T_'+name, automated=True, replace_existing=True, save=True).items():
        task.set_editor_property(key, value)
    assets.import_asset_tasks([task])
    texture = unreal.load_asset(folder+'/T_'+name)
    for key, value in dict(filter=unreal.TextureFilter.TF_NEAREST, mip_gen_settings=unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS, compression_settings=unreal.TextureCompressionSettings.TC_EDITOR_ICON, lod_group=unreal.TextureGroup.TEXTUREGROUP_PIXELS2D).items():
        texture.set_editor_property(key, value)
    unreal.EditorAssetLibrary.save_loaded_asset(texture, False)
    path = folder+'/S_'+name
    sprite = unreal.load_asset(path) if unreal.EditorAssetLibrary.does_asset_exist(path) else assets.create_asset('S_'+name, folder, unreal.PaperSprite, unreal.PaperSpriteFactory())
    size = unreal.Vector2D(texture.blueprint_get_size_x(), texture.blueprint_get_size_y())
    for key, value in dict(source_texture=texture, source_uv=unreal.Vector2D(0,0), source_dimension=size, source_texture_dimension=size, pixels_per_unreal_unit=2.0, sprite_collision_domain=unreal.SpriteCollisionMode.NONE, default_material=unreal.load_asset('/Paper2D/MaskedUnlitSpriteMaterial')).items():
        sprite.set_editor_property(key, value)
    geometry = sprite.get_editor_property('render_geometry')
    geometry.set_editor_property('geometry_type', unreal.SpritePolygonMode.SOURCE_BOUNDING_BOX)
    sprite.set_editor_property('render_geometry', geometry)
    unreal.EditorAssetLibrary.save_loaded_asset(sprite, False)
    return sprite

folder = '/Game/Asset/RaisedFacilitiesV1'
names = ['FacilityDeck','FacilityDeckLeft','FacilityDeckRight','FacilityDeckSingle','TreePlanter','LumberyardEnclosure']
sprites = {name:import_sprite(name, 'Content/Asset/RaisedFacilitiesV1/Source/'+name+'.png', folder) for name in names}
table = unreal.load_asset('/Game/Data/DataTable/BlockDataTable')
rows = json.loads(unreal.DataTableFunctionLibrary.export_data_table_to_json_string(table))
support = next(row for row in rows if row['Name']=='SupportBeam')
support.update(bIsOneWayPlatform=True, PlatformHeight=16.0)
next_index = max(row['TileIndex'] for row in rows)+1
fixed_names = names[:5]+['LumberyardSupport']
for name in fixed_names:
    row = next((row for row in rows if row['Name']==name), None)
    if row is None:
        row = dict(support)
        row.update(Name=name, TileIndex=next_index)
        next_index += 1
        rows.append(row)
    is_deck = name.startswith('FacilityDeck')
    row.update(TileSprite=(sprites[name].get_path_name() if name in sprites else support['TileSprite']),
               bIsOneWayPlatform=True, PlatformHeight=16.0,
               bHasCollision=not is_deck, bIsMineable=False, bIsSupportAnchor=True,
               bIsPassableByCharacter=True, bIsExplosionProof=True,
               bTakesCollapseDamage=False, bBreakOnCollapseImpact=False,
               bFallsWhenUnmineable=False, bDropOnCollapse=False,
               RecoveryItemKey='None', SpawnableItemDataList=[], BlockDurability=10000,
               bUseTerrainEdges=False)
for row in rows:
    if row['Name']=='TreeTrunk': row['BlockDurability']=600
    if row['Name']=='Shop': row['TileSprite']='/Game/Asset/MineExpansionV1/S_Shop.S_Shop'
assert unreal.DataTableFunctionLibrary.fill_data_table_from_json_string(table, json.dumps(rows,ensure_ascii=False))
unreal.EditorAssetLibrary.save_loaded_asset(table, False)

style = unreal.load_asset('/Game/Asset/ArtV1/DA_VisualStyle')
town = {str(key):value for key,value in style.get_editor_property('town_sprites').items()}
town.update({name:unreal.load_asset('/Game/Asset/TownArtV2/S_'+name) for name in ['HouseA','HouseB','Elevator','RailFactory']})
town['Lumberyard']=unreal.load_asset('/Game/Asset/ForestryBoardV2/S_Lumberyard')
town['LumberyardEnclosure']=sprites['LumberyardEnclosure']
assert all(town[key] is not None for key in ['HouseA','HouseB','Lumberyard','Elevator','RailFactory'])
style.set_editor_property('town_sprites', town)
unreal.EditorAssetLibrary.save_loaded_asset(style, False)

settings = unreal.load_asset('/Game/Data/DataAsset/DA_GameSetting')
forestry = settings.get_editor_property('forestry')
forestry.set_editor_property('columns', [5,12,19])
forestry.set_editor_property('yard_end_column', 32)
settings.set_editor_property('forestry', forestry)
town = settings.get_editor_property('town_facilities')
for key, value in dict(house_a_column=46, house_b_column=55, village_notice_column=62, village_backdrop_columns=[42,50,58,66,74], shop_width_in_blocks=6.0).items():
    town.set_editor_property(key, value)
settings.set_editor_property('town_facilities', town)
generation = settings.get_editor_property('mineable_level_generation')
rises = generation.get_editor_property('surface_rises')
rises = [unreal.MineSurfaceRise(start_column_offset=r.start_column_offset, width_in_blocks=r.width_in_blocks, height_in_blocks=r.height_in_blocks, rock_outcrop=r.start_column_offset==88) for r in rises]
generation.set_editor_property('surface_rises', rises)
settings.set_editor_property('mineable_level_generation', generation)
unreal.EditorAssetLibrary.save_loaded_asset(settings, False)
print('Applied raised tree planters, fixed side platforms, 600 HP trunks, ground-flush steel-braced floors and native-resolution buildings.')
