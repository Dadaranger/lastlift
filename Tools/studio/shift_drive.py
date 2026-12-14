"""Run in Blender background with -- <output directory>."""
import bpy
from pathlib import Path
import sys

bpy.ops.wm.read_factory_settings(use_empty=True)
def plate(location, dimensions, radius):
    bpy.ops.mesh.primitive_cube_add(size=1, location=location)
    part=bpy.context.object
    part.dimensions=dimensions
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    mod=part.modifiers.new('Rolled edge','BEVEL')
    mod.width=radius
    mod.segments=3
    bpy.ops.object.modifier_apply(modifier=mod.name)

# Rugged storage cassette, centred on the mounting rail. Units are metres.
plate((0,0,0),(.30,.12,.245),.017)
plate((0,-.064,0),(.268,.022,.207),.012)
for side in (-1,1):
    plate((side*.14,0,0),(.035,.15,.27),.009)
    for z in (-.094,.094):
        plate((side*.14,-.08,z),(.019,.015,.026),.004)
for i in range(9):
    plate(((i-4)*.025,-.078,-.057),(.012,.016,.052),.003)
bpy.ops.object.select_all(action='SELECT')
bpy.context.view_layer.objects.active=bpy.context.scene.objects[0]
bpy.ops.object.join()
bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
bpy.context.object.name="SM_Cipher"
bpy.ops.export_scene.fbx(filepath=str(Path(sys.argv[-1])/"SM_Cipher.fbx"),bake_anim=False)
