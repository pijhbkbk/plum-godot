"""WS2 independent SYNTHETIC replay. See ../README.md. No launch or native inputs."""
import csv
import hashlib
import json
import os
import subprocess
import sys
from pathlib import Path

BASE = "b80d63a1df01ab44eeee29322ade822793928241c33c599c651e313f326d3e82"
SENSOR = "10d8b77720b06a4297b054d0688366ba4a8a1c4a86eb449c9adbdbf44d5a729a"
FORMATTER = "2913dc9f12e447625ba07d8b372bf5f8c7f3f30522358e7fed2a18c550f28380"
CRITERIA = "3c6e27c64714d0d273d05bf0a936f60bbd77e721f90525c6b259921bf0959273"
HERE = Path(__file__).resolve().parent

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def identity(root):
    files = {str(p.relative_to(root)):sha(p) for d in ['candidate/review','offline']
             for p in (root/d).rglob('*') if p.is_file()}
    return dict(count=len(files), fingerprint=hashlib.sha256(json.dumps(files,sort_keys=True).encode()).hexdigest())

def save(path,obj):
    with path.open('x', encoding='utf-8') as f:
        json.dump(obj,f,indent=2,sort_keys=True,ensure_ascii=False,allow_nan=False)
        f.write('\n')

def main():
    assert __debug__ and sys.flags.isolated and sys.dont_write_bytecode
    os.umask(0o077)
    original,candidate,prior,out=map(lambda x:Path(x).resolve(),sys.argv[1:])
    out.mkdir(mode=0o700)
    assert sha(HERE/'CRITERIA.md')==CRITERIA
    ids={'original':identity(original),'candidate':identity(candidate)}
    assert ids['original']==dict(count=112,fingerprint=BASE)
    assert ids['candidate']==dict(count=114,fingerprint='bed65ed19e068f9f51f76f1281eb0d378feeb340f97d332c0b1a8f7f5e6bf2c0')
    assert sha(original/'candidate/review/tools/sitehost.py')==SENSOR
    assert sha(candidate/'candidate/review/guard/continuity.py')==FORMATTER
    assert (prior/'prior/history/integration/G0-SYNTHETIC.json').is_file()
    save(out/'input.json',dict(**ids,criteria=CRITERIA,runner=sha(Path(__file__)),
                               checks=sha(HERE/'synthetic.py')))
    for key,src in [('original',original),('candidate',candidate)]:
        d=out/key
        d.mkdir()
        for p in ['home','tmp']:
            (d/p).mkdir()
        env=dict(PATH=os.environ['PATH'],HOME=str(d/'home'),CFFIXED_USER_HOME=str(d/'home'),
                 TZ='UTC',TMPDIR=str(d/'tmp'),ROOT=str(prior))
        with (d/'private.log').open('xb') as log:
            p=subprocess.run([sys.executable,'-IB',str(HERE/'synthetic.py'),str(d),str(src),key],
                             cwd=d,env=env,stdout=log,stderr=subprocess.STDOUT,timeout=300)
        (d/'exit.txt').write_text(str(p.returncode)+'\n')
        if p.returncode:
            print(key,'FAIL',p.returncode,flush=True)
        else:
            print(key,'completed',flush=True)
    assert ids=={'original':identity(original),'candidate':identity(candidate)},'identity changed'
    rows=[]
    for key in ids:
        data=(out/key/'cases.jsonl').read_text().splitlines()
        rows.append({r['id']:r for r in map(json.loads,data)})
        assert len(data)==len(rows[-1])
    baseline,revised=rows
    assert baseline.keys()==revised.keys()
    changes=[]
    for k,x in baseline.items():
        y=revised[k]
        for part in ['expect','control']:
            if x[part]!=y[part]:changes.append([k,part])
    save(out/'diff.json',changes)
    with (out/'comparison.csv').open('x',encoding='utf8',newline='') as f:
        w=csv.writer(f)
        w.writerow(('scope','id','expected_stop','original_stop','candidate_stop','expected_reason','actual_reason','queries_control_equal','assertions'))
        for k,x in baseline.items():
            y=revised[k]
            w.writerow(('SYNTHETIC',k,x['expect']['stop'],x['control']['stop'],y['control']['stop'],
                        y['expect']['branch'],y['diagnostic']['branch'],x['control']==y['control'],
                        'PASS' if x['pass'] and y['pass'] else 'FAIL'))
    errors=[k for row in rows for k,x in row.items() if not x['pass']]
    assert not changes and not errors,(changes,errors)
    for key in ids:
        assert int((out/key/'exit.txt').read_text())==0
    assert len(baseline)==65
    result=dict(scope='SYNTHETIC',paired=len(baseline),matrix=sum(k.startswith('M') for k in baseline),
                lifecycle=sum(k.startswith('L') for k in baseline),failures=errors,control_diff=changes,**ids)
    save(out/'summary.json',result)
    print(json.dumps(result))

if __name__=='__main__':main()
