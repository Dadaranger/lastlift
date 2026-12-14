"""UE commandlet import, always into a new folder."""
import os
from pathlib import Path
import unreal as ue

src = Path(os.environ['LASTLIFT_INPUT'])
folder = os.environ['LASTLIFT_DEST']
lib = ue.EditorAssetLibrary
if not folder.startswith('/Game/StudioInbox/') or lib.does_directory_exist(folder):
    raise RuntimeError('Expected new inbox folder')
task = ue.AssetImportTask()
for key,value in dict(filename=str(src), destination_path=folder, automated=True,
                      save=True, replace_existing=False).items():
    task.set_editor_property(key,value)
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
paths = lib.list_assets(folder, recursive=True)
expected = {'.wav':ue.SoundWave,'.fbx':ue.StaticMesh,'.glb':ue.StaticMesh}.get(src.suffix.lower(),ue.Texture2D)
found = [path for path in paths if isinstance(lib.load_asset(path),expected)]
if not found:
    raise RuntimeError('No expected asset: '+str(paths))
ue.log('STUDIO_IMPORT_OK '+str(found))

