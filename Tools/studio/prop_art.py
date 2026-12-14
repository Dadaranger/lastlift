"""Decorative first-person sculpture. Game-space silhouette only, no internals."""
import bpy, sys
from pathlib import Path
from math import sin,cos,pi
bpy.ops.wm.read_factory_settings(use_empty=True)
swatches={k:bpy.data.materials.new(k) for k in ('Carbon','Oxide','Ash','Anodized','Ochre','Stencil')}
def form(profile,depth,paint,bevel,offset=0):
    # Outline from concept art, extruded as solid relief.
    n=len(profile)
    verts=[(x*.01,(offset+sign*depth/2)*.01,z*.01) for sign in (-1,1) for x,z in profile]
    faces=[tuple(range(n)),tuple(reversed(range(n,2*n)))]
    faces.extend((i,i+n,(i+1)%n+n,(i+1)%n) for i in range(n))
    mesh=bpy.data.meshes.new('Relief')
    mesh.from_pydata(verts,[],faces)
    obj=bpy.data.objects.new('Relief',mesh)
    bpy.context.collection.objects.link(obj)
    bpy.context.view_layer.objects.active=obj
    obj.select_set(True)
    obj.data.materials.append(swatches[paint])
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode='OBJECT')
    if bevel:
        m=obj.modifiers.new('Soft highlights','BEVEL')
        m.width=bevel*.01
        m.segments=5
        bpy.ops.object.modifier_apply(modifier=m.name)
    obj.select_set(False)
def tile(x,z,w,h,d,color,r,offset=0):
    form([(x-w/2,z-h/2),(x+w/2,z-h/2),(x+w/2,z+h/2),(x-w/2,z+h/2)],d,color,r,offset)

form([(-4.18,4.5),(-3.8,3.45),(-2.4,2.86),(-2.,1.65),(-2.18,.23),(-3.8,-5.8),(-3.52,-6.58),(.43,-6.86),(1.25,-6.2),(2.1,-1.),(3.15,-.35),(7.45,-.24),(8.73,.38),(9.9,2.13),(14.66,2.55),(15.85,3.47),(15.88,5.68),(-4.2,5.92)],3.75,'Carbon',.47)
form([(-4.52,5.24),(-4.76,6.61),(-4.41,7.87),(-3.32,8.32),(13.7,8.32),(15.88,7.86),(16.3,7.25),(16.26,5.73),(15.4,5.18),(-3.15,5.03)],4.36,'Oxide',.47)
form([(-4.35,5.52),(-4.58,6.62),(-4.18,7.63),(-3.68,7.87),(12.53,7.87),(14.33,7.38),(15.47,6.04),(15.12,5.53)],4.45,'Ash',.18)
form([(-4.1,-6.67),(-3.68,-5.77),(.7,-6.17),(1.05,-6.83),(.81,-7.17),(-3.68,-7.12)],4.18,'Carbon',.23)
tile(5.33,8.28,17.44,.31,2.4,'Anodized',.14)
tile(6.22,8.45,9.56,.06,1.62,'Carbon',.025)
for s in (-1,1):
    form([(-4.02,5.85),(-3.62,7.46),(.6,7.46),(.02,5.85)],.09,'Carbon',.036,s*2.23)
    for j in range(8):
        a=-3.93+j*.49
        form([(a,5.72),(a+.23,5.72),(a+.92,7.63),(a+.7,7.63)],.17,'Oxide',.064,s*2.26)
    form([(1.6,5.93),(2.,7.28),(9.92,7.28),(10.73,6.86),(10.1,5.93)],.07,'Anodized',.021,s*2.229)
    for j in range(3):
        a=2.22+j*.45
        form([(a,6.19),(a+.21,6.19),(a+.47,7.03),(a+.26,7.03)],.03,'Ochre',.01,s*2.268)
    for j in range(16):
        tile(5.7+j*.19,6.48,.05+(j%4)*.022,.36,.027,'Stencil',.005,s*2.266)
    tile(6.29,6.92,1.34,.086,.033,'Stencil',.005,s*2.269)
    form([(-3.31,3.98),(-2.1,3.08),(-1.43,1.59),(2.49,1.2),(3.6,2.16),(7.4,3.47),(8.4,4.45),(-2.97,4.59)],.16,'Oxide',.071,s*1.87)
    tile(5.21,4.87,14.53,.16,.15,'Anodized',.065,s*1.91)
    for j in range(5):
        a=11.2+j*.61
        form([(a,5.79),(a+.34,5.79),(a+1.,7.37),(a+.62,7.37)],.09,'Carbon',.041,s*2.23)
    for j in range(18):
        tile(-1.69+j*.08,-5.46+j*.32,3.8,.115,.125,'Oxide',.05,s*1.89)
    tile(-2.85,8.42,1.78,.52,.68,'Carbon',.19,s*1.48)
    tile(-3.74,8.45,.07,.15,.29,'Stencil',.027,s*1.48)
tile(-4.58,6.56,.46,1.91,2.98,'Carbon',.21)
tile(-4.82,6.52,.19,1.53,2.55,'Anodized',.087)
tile(-4.93,6.54,.06,.19,1.24,'Ochre',.021)
for j in range(8):
    tile(2.47+j*.91,8.49,.55,.066,1.54,'Oxide',.03)
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.join()
o=bpy.context.object
o.name='SM_Relief'
uv=o.data.uv_layers.new()
for f in o.data.polygons:
    axis=max(range(3),key=lambda i:abs(f.normal[i]))
    axes=[i for i in range(3) if i!=axis]
    for i in f.loop_indices:
        p=o.data.vertices[o.data.loops[i].vertex_index].co
        uv.data[i].uv=tuple(.47+p[k]*4.73 for k in axes)
bpy.ops.export_scene.fbx(filepath=str(Path(sys.argv[-1])/'SM_Relief.fbx'),bake_anim=False,mesh_smooth_type='FACE')
