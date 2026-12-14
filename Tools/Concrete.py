"""UE Python commandlet. See docs/ASSETS.md for sources and regeneration."""
from pathlib import Path
import unreal as u

source = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / 'Surfaces'
folder = '/Game/Foundry/Concrete'
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
lib = u.MaterialEditingLibrary
prop = u.MaterialProperty

def surface(asset, name, cm):
    textures = []
    for key in ('diff','nor_dx','arm'):
        stem = asset + '_' + key + '_2k'
        filename = source / (stem + '.jpg')
        task = u.AssetImportTask()
        for k,v in dict(filename=str(filename), destination_path=folder,
                        automated=True, replace_existing=True, save=True).items():
            task.set_editor_property(k,v)
        tools.import_asset_tasks([task])
        t = assets.load_asset(folder + '/' + stem)
        assert t and t.blueprint_get_size_x() == 2048, stem
        comp = u.TextureCompressionSettings
        t.set_editor_property('compression_settings',dict(
            diff=comp.TC_DEFAULT, nor_dx=comp.TC_NORMALMAP, arm=comp.TC_MASKS)[key])
        t.set_editor_property('srgb', key=='diff')
        assets.save_loaded_asset(t, False)
        textures.append(t)
    path = folder + '/' + name
    m = assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('tangent_space_normal',False)

    def node(cls,x,y,**params):
        n=lib.create_material_expression(m,cls,x,y)
        for k,v in params.items():
            n.set_editor_property(k,v)
        return n

    def custom(x,y,code,out,**nodes):
        inputs=[]
        for label in nodes:
            pin=u.CustomInput()
            pin.set_editor_property('input_name',label)
            inputs.append(pin)
        expr=node(u.MaterialExpressionCustom,x,y,inputs=inputs,code=code,output_type=out)
        for label,value in nodes.items():
            assert lib.connect_material_expressions(value,'',expr,label)
        return expr

    p=node(u.MaterialExpressionWorldPosition,-1550,0)
    n=node(u.MaterialExpressionVertexNormalWS,-1550,210)
    out=u.CustomMaterialOutputType
    basis="""
float3 U=abs(N.z)>.7 ? float3(1,0,0) : normalize(cross(float3(0,0,1),N));
float3 V=cross(U,N);
"""
    uv=custom(-1200,0,basis+'return float2(dot(P,U),dot(P,V))/'+str(cm)+'.0;',out.CMOT_FLOAT2,P=p,N=n)
    def sample(i,mode):
        s=node(u.MaterialExpressionTextureSample,-860,i*350,texture=textures[i],sampler_type=mode)
        assert lib.connect_material_expressions(uv,'',s,'UVs')
        return s
    mode=u.MaterialSamplerType
    albedo=sample(0,mode.SAMPLERTYPE_COLOR)
    normal=sample(1,mode.SAMPLERTYPE_NORMAL)
    arm=sample(2,mode.SAMPLERTYPE_MASKS)
    tint=node(u.MaterialExpressionVectorParameter,-830,-250,parameter_name='Color',default_value=u.LinearColor(1,1,1,1))
    base=custom(-400,-140,'return Albedo.rgb*Tint.rgb*(.66+.34*smoothstep(0.,54.,P.z))*(.65+.35*Packed.r);',out.CMOT_FLOAT3,Albedo=albedo,Tint=tint,P=p,Packed=arm)
    ws=custom(-400,330,basis+'return normalize(N*Bump.z+U*Bump.x+V*Bump.y);',out.CMOT_FLOAT3,N=n,Bump=normal)
    for expr,channel,slot in [(base,'',prop.MP_BASE_COLOR),(ws,'',prop.MP_NORMAL),
                              (arm,'G',prop.MP_ROUGHNESS),(arm,'R',prop.MP_AMBIENT_OCCLUSION)]:
        assert lib.connect_material_property(expr,channel,slot)
    assert assets.save_loaded_asset(m,False)
    u.log('Concrete complete '+name)

surface('concrete_floor','M_Slab',210)
surface('concrete_wall_007','M_Cast',220)
