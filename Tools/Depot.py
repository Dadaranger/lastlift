"""Import the CC0 downloads in Saved/PropArt via UE Python. See docs/ASSETS.md."""
import unreal as u
from pathlib import Path
import hashlib
import json

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'PropArt'
folder='/Game/Foundry/Depot'
lib=u.MaterialEditingLibrary
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
prop=u.MaterialProperty

def configure(obj,**values):
    for k,v in values.items():
        obj.set_editor_property(k,v)
    return obj

def load(asset,filename,options=None):
    path=folder+'/'+asset
    if not assets.does_asset_exist(path):
        task=configure(u.AssetImportTask(),filename=str(filename),destination_path=folder,destination_name=asset,
                       automated=True,replace_existing=False,save=True)
        if options:
            task.set_editor_property('options',options)
        tools.import_asset_tasks([task])
    result=assets.load_asset(path)
    assert result, path
    return result

def make(name,size):
    info=json.loads((root/(name+'.json')).read_text())
    is_model='fbx' in info
    paths=[]
    for key in ['Diffuse','nor_dx','arm']+(['fbx'] if is_model else []):
        entry=info[key][size]['fbx' if key=='fbx' else 'jpg']
        p=root/entry['url'].split('/')[-1]
        if not p.exists() or hashlib.md5(p.read_bytes()).hexdigest()!=entry['md5']:
            u.log_warning('Pending '+str(p))
            return
        paths.append(p)
    comp=u.TextureCompressionSettings
    textures=[]
    for i,p in enumerate(paths[:3]):
        texture=load(p.stem,p)
        configure(texture,compression_settings=[comp.TC_DEFAULT,comp.TC_NORMALMAP,comp.TC_MASKS][i],srgb=i==0)
        assets.save_loaded_asset(texture,False)
        textures.append(texture)
    path=folder+'/M_'+name
    m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset('M_'+name,folder,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    def node(cls,x,y,**props):
        return configure(lib.create_material_expression(m,cls,x,y),**props)
    sampler=u.MaterialSamplerType
    maps=[]
    texcoord=node(u.MaterialExpressionTextureCoordinate,-1400,120,u_tiling=1.,v_tiling=1.)
    for i,mode in enumerate([sampler.SAMPLERTYPE_COLOR,sampler.SAMPLERTYPE_NORMAL,sampler.SAMPLERTYPE_MASKS]):
        tex=node(u.MaterialExpressionTextureSample,-1050,i*310,texture=textures[i],sampler_type=mode)
        assert lib.connect_material_expressions(texcoord,'',tex,'UVs')
        maps.append(tex)
    color=node(u.MaterialExpressionVectorParameter,-1000,-230,parameter_name='Color',default_value=u.LinearColor(1,1,1,1))
    mul=node(u.MaterialExpressionMultiply,-500,0)
    assert lib.connect_material_expressions(color,'',mul,'A')
    assert lib.connect_material_expressions(maps[0],'',mul,'B')
    for n,out,slot in [(mul,'',prop.MP_BASE_COLOR),(maps[1],'',prop.MP_NORMAL),
                       (maps[2],'R',prop.MP_AMBIENT_OCCLUSION),(maps[2],'G',prop.MP_ROUGHNESS),(maps[2],'B',prop.MP_METALLIC)]:
        assert lib.connect_material_property(n,out,slot)
    if not is_model:
        lib.set_material_usage(m,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    assert assets.save_loaded_asset(m,False)
    if is_model:
        options=configure(u.FbxImportUI(),automated_import_should_detect_type=False,
            mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_as_skeletal=False,
            import_materials=False,import_textures=False,import_animations=False,import_mesh=True)
        configure(options.get_editor_property('static_mesh_import_data'),combine_meshes=True,
                  auto_generate_collision=True,convert_scene=True,convert_scene_unit=True)
        obj=load('SM_'+name,paths[3],options)
        for idx in range(len(obj.get_editor_property('static_materials'))):
            obj.set_material(idx,m)
        assets.save_loaded_asset(obj,False)
        bounds=obj.get_bounds()
        u.log('Bounds '+name+' '+str(bounds.origin)+' '+str(bounds.box_extent))
    u.log('Depot ready '+name)

for item in ['barrel_03','old_military_crate','wooden_crate_02','industrial_storage_cart','cement_bag','trashbag']:
    if not assets.does_asset_exist(folder+'/SM_'+item):
        make(item,'1k')

for item in ['metal_toolbox','metal_office_desk','fabric_leather_01','denim_fabric_04','metal_plate_02',
             'worn_metal_rack','cardboard_box_01','power_box_01','old_military_compressor',
             'metal_jerrycan_green','medical_box','metal_tool_chest','metal_stool_01']:
    size='4k' if item=='metal_toolbox' else '1k' if item in ('medical_box','metal_stool_01','metal_jerrycan_green','cardboard_box_01') else '2k'
    if not assets.does_asset_exist(folder+('/SM_' if 'fbx' in json.loads((root/(item+'.json')).read_text()) else '/M_')+item):
        make(item,size)
