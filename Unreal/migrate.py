"""Run from HSII with -run=pythonscript. Do not replace existing assets."""
from pathlib import Path
import re
import json
import unreal as ue

project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
saved = project / 'Saved'
tools = ue.AssetToolsHelpers.get_asset_tools()
results = []
seen = set()
def clean(s):
    return re.sub('[^A-Za-z0-9_]', '_', s)

def ingest(path, base):
    rel = path.relative_to(base)
    folder = '/Game/Archive/' + '/'.join(map(clean, rel.parent.parts))
    name = clean(path.stem)
    target = folder + '/' + name
    if target.lower() in seen:
        raise ValueError('Name collision at ' + target)
    seen.add(target.lower())
    if ue.EditorAssetLibrary.does_asset_exist(target):
        return 'existing', [target]
    task = ue.AssetImportTask()
    for key, value in dict(filename=str(path), destination_name=name,
                           destination_path=folder, automated=True,
                           replace_existing=False, save=True).items():
        task.set_editor_property(key, value)
    tools.import_asset_tasks([task])
    paths = list(map(str, task.get_editor_property('imported_object_paths')))
    ok = bool(paths) and all(ue.EditorAssetLibrary.load_asset(p) for p in paths)
    return ('loaded' if ok else 'failed'), paths

for sub in ('vroid_export', 'game/images', 'game/gui', 'game/audio', 'VRM'):
    base = project.parent if sub == 'vroid_export' else project.parent / 'LocalSources'
    directory = base / sub
    if not directory.exists():
        ue.log_warning('Unavailable: ' + str(directory))
        continue
    for path in sorted(directory.rglob('*')):
        if path.suffix.lower() not in {'.png','.ogg','.mp3','.wav','.vrm'}:
            continue
        try:
            status, objects = ingest(path, base)
        except Exception as exc:
            status, objects = 'failed', [str(exc)]
        results.append(dict(file=str(path), status=status, objects=objects))
        (saved/'AssetImport.json').write_text(json.dumps(results, indent=2), encoding='utf8')
if not results or any(item['status']=='failed' for item in results):
    raise RuntimeError('Check Saved/AssetImport.json and the Unreal log')
