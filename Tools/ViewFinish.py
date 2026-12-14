"""Build UV-locked worn enamel, fabric and light materials with UE Python."""
import unreal as u
lib=u.MaterialEditingLibrary
assets=u.EditorAssetLibrary
prop=u.MaterialProperty

def build(name,metal,rough,glow):
    path='/Game/Foundry/'+name
    m=assets.load_asset(path) if assets.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game/Foundry',u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    def node(cls,x,y,**args):
        expr=lib.create_material_expression(m,cls,x,y)
        for k,v in args.items():
            expr.set_editor_property(k,v)
        return expr
    color=node(u.MaterialExpressionVectorParameter,-980,20,parameter_name='Color',default_value=u.LinearColor(.13,.14,.15,1))
    if glow:
        assert lib.connect_material_property(color,'',prop.MP_EMISSIVE_COLOR)
    else:
        uv=node(u.MaterialExpressionTextureCoordinate,-980,270)
        pins=[]
        for key in ('Tint','Coord'):
            p=u.CustomInput()
            p.set_editor_property('input_name',key)
            pins.append(p)
        code="""
float2 t=Coord.xy;
float2 dist=min(frac(t),1-frac(t));
float2 cell=floor(t*float2(314.,178.));
float3 r=frac(cell.xyx*float3(.1031,.103,.0973));
r+=dot(r,r.yzx+33.33);
float grit=frac((r.x+r.y)*r.z);
float fade=1.-smoothstep(.002,.012,min(dist.x,dist.y));
float grain=.84+.31*grit;
float score=pow(abs(sin(133.*t.x+13.*t.y)),80.)*smoothstep(.86,.97,grit);
"""
        code+=('return Tint*grain+float3(.44,.46,.47)*(fade*(.1+.45*grit)+score*.63);' if metal else
               'return Tint*grain*(.92+.08*sin(180.*t.y)*cos(241.*t.x));')
        out=node(u.MaterialExpressionCustom,-580,20,inputs=pins,code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        assert lib.connect_material_expressions(color,'',out,'Tint')
        assert lib.connect_material_expressions(uv,'',out,'Coord')
        assert lib.connect_material_property(out,'',prop.MP_BASE_COLOR)
        for idx,(value,slot) in enumerate([(metal,prop.MP_METALLIC),(rough,prop.MP_ROUGHNESS)]):
            n=node(u.MaterialExpressionConstant,-300,250+idx*160,r=value)
            assert lib.connect_material_property(n,'',slot)
    if name=='M_Weave':
        lib.set_material_usage(m,u.MaterialUsage.MATUSAGE_SKELETAL_MESH)
    assert assets.save_loaded_asset(m,False)
    u.log('Finish complete '+name)

build('M_Enamel',.52,.36,False)
build('M_Weave',0.,.78,False)
build('M_Indicator',0.,0.,True)
