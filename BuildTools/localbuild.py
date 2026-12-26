"""Run the Mac actions exported by Unreal with ordinary shell file descriptors.
On this Xcode version, the pre-build shell fails to start under a UBA worker.
Use the stock compile arguments, Xcode scheme and receipt from the project.
"""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import json,subprocess as sp,shlex,sys,os
root=Path(__file__).resolve().parents[1]
engine=Path(os.environ.get('UE_ENGINE_DIR','/Users/Shared/Epic Games/UE_5.8/Engine'))
plan=root/'Work'/'LocalBuild.json'
flavor=sys.argv[1] if len(sys.argv)>1 else 'Development'
assert flavor in ['Development','Shipping']
os.umask(0o077)
sp.run([engine/'Build/BatchFiles/Mac/Build.sh','Bloom','Mac',flavor,'-Project='+str(root/'Bloom.uproject'),
        '-architecture=arm64','-skipdeploy','-remoteini='+str(root),'-WriteOutdatedActions='+str(plan)],cwd=root,check=True)
graph=json.loads(plan.read_text())
# UBT exports its inherited shell environment. It is not part of the project.
graph.pop('Environment',None)
plan.write_text(json.dumps(graph,indent=1))
actions=graph['Actions']
print('Running',len(actions),'actions for',flavor,flush=True)
def do(a):
    name=a['StatusDescription'];exe=Path(a['CommandPath']);args=shlex.split(a['CommandArguments'])
    print(a['Type'],name,flush=True)
    if a['Type']=='CreateAppBundle' and '-Mode=ApplePostBuildSync' in args:
        # Refresh UBT's generated scheme and app resources outside the UBA worker.
        # On older Xcode installs this also completes the sync on its own.
        sync=sp.run([exe,*args],cwd=a['WorkingDirectory'],stdin=sp.DEVNULL)
        if sync.returncode==0:return
        # Use ordinary file descriptors for the generated Xcode scheme.
        print("Direct Xcode post-build sync for local signing",flush=True)
        sp.run(['/usr/bin/xcodebuild','build','-workspace',root/'Intermediate/ProjectFiles/Bloom_Mac_Bloom.xcworkspace',
                '-scheme','Bloom','-configuration',flavor,'-destination','generic/platform=macOS',
                'CODE_SIGN_ALLOW_ENTITLEMENTS_MODIFICATION=YES','UE_XCODE_BUILD_MODE=PostBuildSync'],
                env={**os.environ,'UBT_NO_POST_DEPLOY':'true'},cwd=root,stdin=sp.DEVNULL,check=True)
    else:
        sp.run([exe,*args],cwd=a['WorkingDirectory'],stdin=sp.DEVNULL,check=True)
if not set(a['Type'] for a in actions)<={'Compile','Link','CreateAppBundle','WriteMetadata','GenerateDebugInfo'}:
    raise ValueError([(a['Type'],a['StatusDescription']) for a in actions])
for a in actions:
    if a['Type']=='Compile' and 'PCH.' in a['StatusDescription']:do(a)
with ThreadPoolExecutor(max_workers=8) as t:
    list(t.map(do,[a for a in actions if a['Type']=='Compile' and 'PCH.' not in a['StatusDescription']]))
for kind in ['Link','GenerateDebugInfo','CreateAppBundle','WriteMetadata']:
    for a in sorted(actions,key=lambda x:'Executing PostBuildSync' in x['StatusDescription']):
        if a['Type']==kind:do(a)
