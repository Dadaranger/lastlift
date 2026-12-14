"""Build shared close-up finishes and distant photographic environment. UE Python."""
import unreal as u
from pathlib import Path
import json
import hashlib

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'Studio/Realism'
folder='/Game/Foundry/Finish'
lib=u.MaterialEditingLibrary
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
prop=u.MaterialProperty

def setup(o,**args):
    for k,v in args.items():
        o.set_editor_property(k,v)
    return o

def load(path,options=None):
    name=folder+'/'+path.stem
    if not assets.does_asset_exist(name):
        task=setup(u.AssetImportTask(),filename=str(path),destination_path=folder,automated=True,replace_existing=False,save=True)
        if options:
            setup(task,options=options)
        tools.import_asset_tasks([task])
    result=assets.load_asset(name)
    assert result, name
    return result

for key in ['Blank','Strip','Plate','Relief']:
    options=setup(u.FbxImportUI(),automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
                  import_as_skeletal=False,import_materials=False,import_textures=False,import_animations=False,import_mesh=True)
    setup(options.get_editor_property('static_mesh_import_data'),combine_meshes=True,auto_generate_collision=False,convert_scene=True,convert_scene_unit=True)
    mesh=load(root/('SM_'+key+'.fbx'),options)
    u.log('Finish bounds '+key+' '+str(mesh.get_bounds().box_extent))
    if key=='Relief':
        for slot in mesh.get_editor_property('static_materials'):
            u.log('Art slot '+str(slot.get_editor_property('material_slot_name')))

def create(name):
    path=folder+'/'+name
    m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    return m

def node(cls,x,y,**args):
    return setup(lib.create_material_expression(m,cls,x,y),**args)

def custom(code,pins,kind,x=-620,y=0):
    inputs=[setup(u.CustomInput(),input_name=k) for k in pins]
    result=node(u.MaterialExpressionCustom,x,y,inputs=inputs,code=code,output_type=kind)
    for k,(n,out) in pins.items():
        assert lib.connect_material_expressions(n,out,result,k)
    return result

def output(n,slot,pin=''):
    assert lib.connect_material_property(n,pin,slot)

types=u.CustomMaterialOutputType
m=create('M_Burnished')
color=node(u.MaterialExpressionVectorParameter,-1360,0,parameter_name='Color',default_value=u.LinearColor(.06,.06,.06,1))
uv=node(u.MaterialExpressionTextureCoordinate,-1360,220)
plate=node(u.MaterialExpressionTextureSample,-1360,490,texture=assets.load_asset('/Game/Foundry/Depot/metal_plate_02_diff_2k'))
finish=custom("""
float2 q=Coord.xy;
float2 e=min(frac(q),1.-frac(q));
float rim=1.-smoothstep(.009,.059,min(e.x,e.y));
float3 h=frac(floor(q.xyx*float3(461.,217.,561.))*float3(.1031,.103,.0973));
h+=dot(h,h.yzx+33.33);
float grain=frac((h.x+h.y)*h.z);
float value=saturate(dot(Wear.rgb,float3(.85,1.05,.7)));
float chip=rim*saturate(1.5*value+grain*.46-.38);
float3 c=Tint.rgb*(.42+value*.74+.18*grain);
c=lerp(c,float3(.28,.254,.213),chip*.52);
return float4(c,clamp(.66-.23*value-.15*chip+grain*.09,.25,.76));
""",{'Coord':(uv,''),'Tint':(color,''),'Wear':(plate,'RGB')},types.CMOT_FLOAT4)
for rgb,slot in [(True,prop.MP_BASE_COLOR),(False,prop.MP_ROUGHNESS)]:
    n=node(u.MaterialExpressionComponentMask,-300,0 if rgb else 200,r=rgb,g=rgb,b=rgb,a=not rgb)
    assert lib.connect_material_expressions(finish,'',n,'')
    output(n,slot)
output(node(u.MaterialExpressionConstant,-300,420,r=.39),prop.MP_METALLIC)
assert assets.save_loaded_asset(m,False)

key='freight_station'
file=root/(key+'-full.jpg')
assert hashlib.md5(file.read_bytes()).hexdigest()==json.loads((root/(key+'.json')).read_text())['tonemapped']['md5']
tex=load(file)
m=create('M_Horizon')
setup(m,shading_model=u.MaterialShadingModel.MSM_UNLIT)
direction=node(u.MaterialExpressionCameraVectorWS,-1600,0)
coords=custom("""
float3 v=-normalize(Ray);
return float2(.323+atan2(v.x,-v.y)*.115,.491-asin(clamp(v.z,-1.,1.))*.23);
""",{'Ray':(direction,'')},types.CMOT_FLOAT2,-1270)
photo=node(u.MaterialExpressionTextureSample,-968,0,texture=tex)
assert lib.connect_material_expressions(coords,'',photo,'UVs')
finish=custom("""
float3 c=Sky.rgb;
float lum=dot(c,float3(.2126,.7152,.0722));
return lerp(c,lum.xxx,.36)*float3(1.04,1.09,1.13)*.69+float3(.016,.024,.032);
""",{'Sky':(photo,'RGB')},types.CMOT_FLOAT3)
output(finish,prop.MP_EMISSIVE_COLOR)
assert assets.save_loaded_asset(m,False)
u.log('Foundry finish ready')
