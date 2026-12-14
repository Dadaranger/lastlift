"""Run with UnrealEditor-Cmd -run=pythonscript -script=... to regenerate the surface."""
import unreal as u
lib = u.MaterialEditingLibrary
path = '/Game/Foundry/M_Patina'
m = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset('M_Patina','/Game/Foundry',u.Material,u.MaterialFactoryNew())
lib.delete_all_material_expressions(m)
def node(cls,x,y,**args):
    n=lib.create_material_expression(m,cls,x,y)
    for k,v in args.items():
        n.set_editor_property(k,v)
    return n
color=node(u.MaterialExpressionVectorParameter,-1100,0,parameter_name='Color',default_value=u.LinearColor(.25,.25,.25,1))
pos=node(u.MaterialExpressionWorldPosition,-1100,220)
metal=node(u.MaterialExpressionScalarParameter,-1100,420,parameter_name='Metal',default_value=.0)
norm=node(u.MaterialExpressionVertexNormalWS,-1100,620)
code="""
struct Grain {
 float hash(float2 v) {
    float3 p = frac(float3(v.xyx)*float3(.1031,.103,.0973));
    p += dot(p,p.yzx+33.33);
    return frac((p.x+p.y)*p.z);
 }
 float n(float2 v) {
    float2 i=floor(v), f=frac(v); f=f*f*(3.-2.*f);
    return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
                lerp(hash(i+float2(0,1)),hash(i+1.),f.x),f.y);
 }
};
Grain g;
float2 uv=abs(N.z)>.6 ? P.xy : float2(abs(N.x)>.6 ? P.y : P.x,P.z);
float dust=g.n(uv*.027)*.54+g.n(uv*.13)*.26+g.n(uv*.59)*.2;
float streak=g.n(uv*float2(.62,.024))*.6+g.n(uv*float2(.18,.009))*.4;
float grit=g.n(uv*2.8);
float pores=g.n(uv*1.3);
float low=1.-smoothstep(2.,63.,P.z);
float corrosion=smoothstep(.59,.76,dust*.56+pores*.18+streak*.26+.1*low);
float3 base=Tint*(.45+dust*.77+grit*.43+pores*.24-.3*streak);
base*=1.-low*.34;
base*=1.-.47*smoothstep(.73,.92,pores*.7+grit*.3);
base=lerp(base,lerp(float3(.058,.048,.038),float3(.23,.054,.012),M),corrosion*.86);
return float4(base,clamp(.83-.47*M+.35*(dust-.45)+corrosion*.3,.23,.98));
"""
inputs=[]
for name in ['Tint','P','M','N']:
    a=u.CustomInput()
    a.set_editor_property('input_name',name)
    inputs.append(a)
weather=node(u.MaterialExpressionCustom,-740,0,inputs=inputs,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT4)
for n,key in zip([color,pos,metal,norm],['Tint','P','M','N']):
    assert lib.connect_material_expressions(n,'',weather,key)
for rgb,prop in [(True,u.MaterialProperty.MP_BASE_COLOR),(False,u.MaterialProperty.MP_ROUGHNESS)]:
    mask=node(u.MaterialExpressionComponentMask,-350,0 if rgb else 200,r=rgb,g=rgb,b=rgb,a=not rgb)
    assert lib.connect_material_expressions(weather,'',mask,'')
    assert lib.connect_material_property(mask,'',prop)
assert lib.connect_material_property(metal,'',u.MaterialProperty.MP_METALLIC)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
u.log('Patina complete')
