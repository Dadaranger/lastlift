"""Generate independent, pivot-aligned meshes from Poly Haven Metal Toolbox."""
import unreal as u
import hashlib
from pathlib import Path
import struct

root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir()))/'PropArt'
source=root/'metal_toolbox_4k.fbx'
data=source.read_bytes()
# This export stores the lid's rest angle as one double. Set its rest pose
# to closed for import so the component rotates from the same frame as the base.
if hashlib.md5(data).hexdigest()!='cd7100f58161e440b08abe2914046b96':
    raise ValueError('Check Metal Toolbox FBX export version')
angle=struct.pack('<d',-146.5008641113869)
assert data.count(angle)==1
temp=root/'LLCase.fbx'
temp.write_bytes(data.replace(angle,struct.pack('<d',-90.)))
o=u.FbxImportUI()
for k,v in dict(automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,
                import_as_skeletal=False,import_materials=False,import_textures=False,import_animations=False,import_mesh=True).items():
    o.set_editor_property(k,v)
for k,v in dict(combine_meshes=False,auto_generate_collision=True,convert_scene=True,convert_scene_unit=True,transform_vertex_to_absolute=True).items():
    o.get_editor_property('static_mesh_import_data').set_editor_property(k,v)
task=u.AssetImportTask()
for k,v in dict(filename=str(temp),destination_path='/Game/Foundry/Depot/Case',automated=True,save=True,replace_existing=True,options=o).items():
    task.set_editor_property(k,v)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
m=u.load_asset('/Game/Foundry/Depot/M_metal_toolbox')
for obj in task.get_objects():
    if not isinstance(obj,u.StaticMesh):
        continue
    for i in range(len(obj.get_editor_property('static_materials'))):
        obj.set_material(i,m)
    u.EditorAssetLibrary.save_loaded_asset(obj,False)
    u.log('Bounds '+obj.get_name()+' '+str(obj.get_bounds()))
