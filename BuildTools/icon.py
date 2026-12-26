"""Fill Apple's local asset catalogue from the 3D button rendered in Blender."""
import subprocess as sp, json
from pathlib import Path
root=Path(__file__).resolve().parents[1]
store=root/'Build/Mac/Resources/Assets.xcassets'
folder=store/'AppIcon.appiconset'
folder.mkdir(parents=True,exist_ok=True)
source=root/'Art/Button.png'
info={'author':'xcode','version':1}
(store/'Contents.json').write_text(json.dumps(dict(info=info),indent=2)+'\n')
icons=[]
for size in (16,32,128,256,512):
    for scale in (1,2):
        p=size*scale; label=f'{size}x{size}'
        name='icon_'+label+('' if scale==1 else '@2x')+'.png'
        sp.run(['sips','--resampleHeightWidth',str(p),str(p),source,'--out',folder/name],check=True,stdout=sp.DEVNULL)
        icons.append(dict(filename=name,idiom='mac',size=label,scale=f'{scale}x'))
(folder/'Contents.json').write_text(json.dumps(dict(info=info,images=icons),indent=2)+'\n')
print('Prepared',len(icons),'app icon variants')
