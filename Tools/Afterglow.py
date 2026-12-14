"""UE Python commandlet. Original layered sunset for the elevated freight line."""
import unreal as u

folder = '/Game/Foundry/NightShift'
lib = u.MaterialEditingLibrary
assets = u.EditorAssetLibrary
name = 'M_Afterglow'
path = folder + '/' + name
m = assets.load_asset(path) if assets.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, u.Material, u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
m.set_editor_property('shading_model', u.MaterialShadingModel.MSM_UNLIT)
inputs = []
for key in ['Ray', 'Seconds']:
    pin = u.CustomInput()
    pin.set_editor_property('input_name', key)
    inputs.append(pin)
code = """
float3 v = -normalize(Ray);
float h = v.z;
float2 p = float2(v.x,h);
float d = length(v-normalize(float3(.29,-1,.19)));
float3 sky = lerp(float3(1.55,.38,.11),float3(.025,.09,.22),smoothstep(-.09,.49,h));
float2 uv = p*float2(4.,11.)+float2(Seconds*.012,0);
float n=0.,amp=.55;
[unroll] for(int i=0;i<5;i++){
    float2 j=floor(uv);
    float2 t=frac(uv);
    t=t*t*(3.-2.*t);
    float4 a=dot(j,float2(17.,113.))+float4(0.,17.,113.,130.);
    float4 b=frac(sin(a)*12476.84);
    n+=amp*lerp(lerp(b.x,b.y,t.x),lerp(b.z,b.w,t.x),t.y);
    uv=uv*2.14+5.03;
    amp*=.51;
}
float cloud=smoothstep(.38,.74,n);
sky=lerp(sky,float3(.09,.105,.19),cloud*.87);
sky+=float3(1.,.51,.2)*exp(-5.*d)*1.6*(1.-cloud);
sky+=float3(8.,4.,1.4)*(1.-smoothstep(.072,.074,d))*(1.-.93*cloud);
return sky;
"""
node = lib.create_material_expression(m, u.MaterialExpressionCustom, -350, 0)
node.set_editor_property('inputs', inputs)
node.set_editor_property('code', code)
node.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3)
for i, (cls, key) in enumerate([(u.MaterialExpressionCameraVectorWS, 'Ray'), (u.MaterialExpressionTime, 'Seconds')]):
    part = lib.create_material_expression(m, cls, -750, 200*i)
    assert lib.connect_material_expressions(part, '', node, key)
assert lib.connect_material_property(node, '', u.MaterialProperty.MP_EMISSIVE_COLOR)
assert assets.save_loaded_asset(m, False)
u.log('Afterglow complete')
