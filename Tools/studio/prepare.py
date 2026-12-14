"""Blender background entry. Preserve materials and use a separate output."""
import bpy
from pathlib import Path
import sys

source, dest = sys.argv[sys.argv.index('--')+1:]
bpy.ops.wm.read_factory_settings(use_empty=True)
if source == 'demo':
    for x in (-0.22, 0.22):
        bpy.ops.mesh.primitive_cube_add(size=1, location=(x,0,.21))
        bpy.context.object.dimensions=(.045,.1,.42)
    bpy.ops.mesh.primitive_cube_add(size=1, location=(0,0,.42))
    bpy.context.object.dimensions=(.49,.1,.05)
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    bpy.ops.object.join()
    obj=bpy.context.object
    bevel=obj.modifiers.new('Edge','BEVEL')
    bevel.width=.006
    bevel.segments=3
    bpy.ops.object.modifier_apply(modifier=bevel.name)
elif Path(source).suffix.lower()=='.glb':
    bpy.ops.import_scene.gltf(filepath=source)
elif Path(source).suffix.lower()=='.fbx':
    bpy.ops.import_scene.fbx(filepath=source)
else:
    raise ValueError('Use GLB or FBX')
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
if not meshes or not sum(len(o.data.polygons) for o in meshes):
    raise ValueError('No geometry')
print('Meshes',len(meshes),'faces',sum(len(o.data.polygons) for o in meshes))
if dest.endswith('.glb'):
    bpy.ops.export_scene.gltf(filepath=dest,export_format='GLB',export_animations=False)
else:
    bpy.ops.export_scene.fbx(filepath=dest,object_types={'MESH'},bake_anim=False,
                             path_mode='COPY',embed_textures=True)

