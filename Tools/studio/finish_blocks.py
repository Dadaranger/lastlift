"""Shared rounded blanks for close-up props. Blender 4.5, -- <export folder>."""
import bpy
import sys
from pathlib import Path

root=Path(sys.argv[-1])
for name,ratio in [('Blank',(1,1,1)),('Strip',(4,1,1)),('Plate',(1,1,.16))]:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.mesh.primitive_cube_add(size=1)
    o=bpy.context.object
    o.name='SM_'+name
    o.dimensions=ratio
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    edge=o.modifiers.new('Soft arris','BEVEL')
    edge.width=.065*min(ratio) if name!='Plate' else .027
    edge.segments=5
    edge.harden_normals=True
    bpy.ops.object.modifier_apply(modifier=edge.name)
    # Box projection per polygon.
    mesh=o.data
    uv=mesh.uv_layers.active
    for face in mesh.polygons:
        axis=max(range(3),key=lambda i:abs(face.normal[i]))
        axes=[i for i in range(3) if i!=axis]
        for idx in face.loop_indices:
            p=mesh.vertices[mesh.loops[idx].vertex_index].co
            uv.data[idx].uv=tuple(.5+p[i]/ratio[i] for i in axes)
    bpy.ops.export_scene.fbx(filepath=str(root/(o.name+'.fbx')),bake_anim=False,mesh_smooth_type='FACE',
        axis_forward='-Y',axis_up='Z')
