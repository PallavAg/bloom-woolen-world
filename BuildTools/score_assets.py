"""Import the procedural sound effects as native sound waves."""
import unreal as ue
from pathlib import Path
root=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
dest='/Game/Felt/Sound'
assets=ue.AssetToolsHelpers.get_asset_tools()
ed=ue.EditorAssetLibrary
ed.make_directory(dest)
loops={'Air','Axle','Brook','Grove','Rush'}
effects=loops|{'Plip','Splosh','Wing','Land','Keyhole','Hop','Spindle'}
effects.update('Bell'+str(i) for i in range(8))
effects.update('Pad'+str(i) for i in range(5))
jobs=[]
for name in sorted(effects):
    wav=root/'Art'/'Sound'/(name+'.wav')
    assert wav.is_file(), wav
    t=ue.AssetImportTask()
    for k,v in dict(filename=str(wav),destination_path=dest,destination_name=wav.stem,automated=True,replace_existing=True,replace_existing_settings=True,save=True).items():
        t.set_editor_property(k,v)
    jobs.append(t)
assets.import_asset_tasks(jobs)
for t in jobs:
    name=Path(t.filename).stem
    sw=ed.load_asset(dest+'/'+name)
    assert isinstance(sw,ue.SoundWave),name
    loop=name in loops
    sw.set_editor_property('looping',loop)
    sw.set_editor_property('compression_quality',98)
    if hasattr(ue,'SoundWaveLoadingBehavior'):
        sw.set_editor_property('loading_behavior',ue.SoundWaveLoadingBehavior.FORCE_INLINE)
    ed.save_loaded_asset(sw,False)
    ue.log('Bloom | sound '+name+(' loop' if loop else ''))
