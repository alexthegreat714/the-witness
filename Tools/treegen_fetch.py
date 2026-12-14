"""Fetch only TreeGen's runtime modules and license. No git hooks or build scripts."""
from pathlib import Path
from urllib.request import Request,urlopen
import json,concurrent.futures,sys,time
root=Path(__file__).resolve().parents[1]/'ArtSource/TreeGen'
new='--v29' in sys.argv
sha='87a234ab98f070b2d4aa29878a75c88dbd152950' if new else 'c4a89c08a8805cad56feca5d6c3a622b771e0375'
dst=root/('Studio29' if new else 'Studio')
dst.mkdir(parents=True,exist_ok=True)
def read(url):
    for i in range(3):
        try:
            with urlopen(Request(url,headers={'User-Agent':'KinneretAssetBuilder'}),timeout=25) as reply:return reply.read()
        except Exception as e:
            if i==2:raise
            print(e,url,flush=True)
            time.sleep(2)
if __name__=='__main__':
    f=root/('version29.json' if new else 'version.json')
    if not f.exists():
        d=json.loads(read('https://api.github.com/repos/SamG-Coder/ProcThreeTree/git/trees/'+sha+'?recursive=1'))
        assert not d['truncated']
        f.write_text(json.dumps(d))
    d=json.loads(f.read_text())
    assert d['sha']==sha
    from collections import Counter
    print(d['sha'],Counter(a['path'].split('/')[0] for a in d['tree']).most_common(25))
    print([a['path'] for a in d['tree'] if 'engine-fixture' in a['path'] or (a['path'].startswith('src/') and a['path'].count('/')==1)])
    files=[a for a in d['tree'] if a['type']=='blob' and (a['path'].startswith('src/') or a['path'] in ['package.json','package-lock.json','LICENSE','scripts/engine-fixture.js','README.md'])]
    print(len(files),sum(a['size'] for a in files))
    def fetch(a):
        from hashlib import sha1
        path=dst/a['path']
        assert path.resolve().is_relative_to(dst)
        path.parent.mkdir(parents=True,exist_ok=True)
        def ok(b):return sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()==a['sha']
        if path.exists() and ok(path.read_bytes()):return
        b=read('https://raw.githubusercontent.com/SamG-Coder/ProcThreeTree/'+d['sha']+'/'+a['path'])
        assert ok(b)
        path.write_bytes(b)
    assert sum(a['size'] for a in files)<100*1024**2
    with concurrent.futures.ThreadPoolExecutor(max_workers=7) as pool:list(pool.map(fetch,files))
    print('TreeGen sources verified')
    import tarfile,io,hashlib,base64
    spec=json.loads((dst/'package-lock.json').read_text())['packages']['node_modules/three']
    assert spec['version']=='0.187.0' and spec['resolved'].startswith('https://registry.npmjs.org/three/')
    blob=read(spec['resolved'])
    assert 'sha512-'+base64.b64encode(hashlib.sha512(blob).digest()).decode()==spec['integrity']
    modules=dst/'node_modules/three'
    with tarfile.open(fileobj=io.BytesIO(blob),mode='r:gz') as tar:
        for t in tar:
            if t.isfile() and (t.name in ['package/package.json','package/LICENSE'] or t.name.startswith(('package/build/','package/examples/jsm/'))):
                out=modules/t.name[len('package/'):]
                assert out.resolve().is_relative_to(modules.resolve())
                out.parent.mkdir(exist_ok=True,parents=True)
                out.write_bytes(tar.extractfile(t).read())
    print('Three.js '+spec['version']+' verified')
