"""Collect sculpt groups before light transport. Leave source .blend files separate."""
from pathlib import Path
import os,struct,shutil,sys
root=Path(__file__).resolve().parent.parent
os.chdir(root/'Work')
target,*names=sys.argv[1:]
total=0
with open(target+'.part','wb') as out:
    out.write(struct.pack('<4sI',b'LOM1',0))
    for name in names:
        with open(name+'.raw','rb') as raw:
            magic,n=struct.unpack('<4sI',raw.read(8))
            assert magic==b'LOM1'
            total+=n
            shutil.copyfileobj(raw,out,1<<22)
    out.seek(4)
    out.write(struct.pack('<I',total))
os.replace(target+'.part',target+'.raw')
print('Joined',','.join(names),'into',target,total,'pieces')
