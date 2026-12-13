import unreal as u
from pathlib import Path
root=Path('D:/UnrealProjects/HSII-backup-20261213/HS of Death II')
tools=u.AssetToolsHelpers.get_asset_tools()
for folder in ['vroid_export','game/images','game/audio']:
 for p in sorted((root/folder).rglob('*')):
  if p.suffix.lower() not in ['.png','.ogg','.mp3','.wav']: continue
  task=u.AssetImportTask()
  for k,v in dict(filename=str(p),destination_path='/Game/Archive/'+p.parent.relative_to(root).as_posix().replace(' ','_'),automated=True,replace_existing=False,save=True).items(): task.set_editor_property(k,v)
  tools.import_asset_tasks([task])
  u.log('HSII_IMPORT '+str(p)+' '+str(task.get_editor_property('imported_object_paths')))
