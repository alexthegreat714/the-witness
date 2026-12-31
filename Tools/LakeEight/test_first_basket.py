"""Five separate, headless Development launches with disposable saves.
The controller drives player choices and the actual net game. Travel between
landmarks is skipped. No renderer, network services or personal slots.
"""
import argparse
import json
from pathlib import Path
import re
import subprocess
import tempfile

def check_linen(log):
    evidence=re.findall(r'LINEN pass (\w+) apron=(\d) vertices=(\d+) faces=(\d+) groups=(\d+) frames=(\d+) wet=(\d+) release=(\d+)',log)
    ordinary={'Clerk','Cook','Miriam','Salter','Widow'}
    apron={'Clerk','Cook','Miriam'}
    assert len(evidence)==8 and {(k,a) for k,a,*_ in evidence}==(
        {(k,'0') for k in ordinary}|{(k,'1') for k in apron}), evidence
    samples=0
    for k,a,*data in evidence:
        vertices,faces,groups,frames,wet,release=map(int,data)
        assert vertices>5000 and faces>9500 and groups in (1,2) and frames==12 and wet and release==6,(k,a,data)
        if a=='1':
            plain=next(row for row in evidence if row[:2]==(k,'0'))
            assert vertices>int(plain[2]) and faces>int(plain[3])
        samples+=vertices*frames
    print('PASS linen, 8 outfits, 96 paired frames,',samples,'vertex comparisons',flush=True)

def check_crew_clock(log):
    # The exact journal/sun lookup, from dusk and the three hauls to dawn.
    # Both a normal and a dawn hire must advance through the same watches.
    readings=re.findall(r'LAKE shift clock (\d+) ([^|\r\n]+) \| ([^\r\n]+)',log)
    expected=[
        ('1134','Evening','Mk 13:35'),
        ('1152','Evening','Mk 13:35'),
        ('1230','Evening','Mk 13:35'),
        ('1308','Midnight','Lk 12:38'),
        ('366','First hour','Mt 20:1'),
    ]
    assert readings==expected, ('crew clock',readings,expected)
    onboard='First basket. Set one aside for Nahum or Mother.'
    assert re.findall(r'LAKE shift note \[([^\]]*)\]',log)==[onboard]*5
    assert 'BASKET done note [First basket. Mother, or Nahum when the market opens.]' in log


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--exe',type=Path,required=True)
    ap.add_argument('--timeout',type=int,default=1800)
    ap.add_argument('--folder',type=Path)
    ap.add_argument('--only',choices=['earn','home','paid','check'])
    ap.add_argument('--quick',action='store_true',help='Start through Play First Basket and verify campaign isolation')
    ap.add_argument('--linen',action='store_true',help='Check cloth positions, bounds, materials and overlays on the first launch')
    args=ap.parse_args()
    exe=args.exe.resolve(strict=True)
    base=args.folder or Path(__file__).resolve().parents[2]/'Unreal/Saved/Lake/first-basket'
    base.mkdir(exist_ok=True,parents=True)
    root=Path(tempfile.mkdtemp(dir=base,prefix='qa-basket-')).resolve()
    print('Logs',root,flush=True)
    def run(route,source=None,early=False):
        leaf=root/('early' if early else route)
        main=leaf/'Saved/SaveGames/witness.json'
        preview=main.parent/'FirstBasket/witness.json'
        save,other=(preview,main) if args.quick else (main,preview)
        save.parent.mkdir(parents=True)
        other.parent.mkdir(parents=True,exist_ok=True)
        sentinel=b'{"test":"unrelated player checkpoint"}'
        other.write_bytes(sentinel)
        if source is not None:
            save.write_text(json.dumps(source),encoding='utf-8')
        log=leaf/'session.log'
        cmd=[str(exe),'-LakeFirstBasket='+route,'-benchmark','-fps=20','-unattended',
             '-nullrhi','-nosound','-NoSplash','-NoP4','-UserDir='+leaf.as_posix(),'-abslog='+log.as_posix()]
        if args.quick:cmd+=['-LakeTestQuick']
        elif source is None:cmd+=['-LakeMission=4']
        if early:cmd+=['-LakeStray']
        audit=args.linen and source is None
        if audit:cmd+=['-LakeLinenTest']
        with (leaf/'console.txt').open('wb') as out:
            result=subprocess.run(cmd,cwd=exe.parent,timeout=args.timeout,stdout=out,stderr=subprocess.STDOUT,
                                  creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
        text=log.read_text('utf-8-sig',errors='replace')
        tape='\n'.join(line for line in text.splitlines() if any(x in line for x in
            ['LINEN ','LAKE shift ','BASKET ','NIGHT picks','NIGHT says','TOWN chooses','NIGHT finished','Error:', 'NIGHT goes on from']))
        (leaf/'transcript.txt').write_text(tape,encoding='utf-8')
        if (result.returncode or 'BASKET complete '+route not in text or
                re.search(r'Fatal error|Assertion failed|Ensure condition failed|NIGHT kept at .*?: 0,|LogTemp: Error:',text)):
            raise RuntimeError(f'{route} failed ({result.returncode})\n{tape[-1800:]}')
        assert other.read_bytes()==sentinel, 'a separate checkpoint was overwritten'
        if audit:check_linen(text)
        if route=='earn':
            check_crew_clock(text)
            if early:
                assert 'BASKET loaded note [First basket. Ask Nebat at the harbor after dawn.]' in text
                assert 'BASKET town note [First basket. Crew for Nebat at the harbor.]' in text
        else:
            assert 'BASKET done note []' in text
            if route=='check':
                assert 'BASKET loaded note []' in text
            else:
                # Both a sunrise and an after-dark reload start with the stall closed.
                assert 'BASKET loaded note [First basket. Mother, or Nahum when the market opens.]' in text
                assert 'BASKET town note [First basket. Nahum at market or Mother.]' in text
        if args.quick:
            if source is None:
                assert 'BASKET title Play First Basket' in text
                arrival=re.search(r'BASKET arrival (\d+) cm from Nahum',text)
                assert arrival and 130<=int(arrival[1])<=290
            else:
                assert 'BASKET title Continue First Basket' in text and 'BASKET arrival ' not in text
        if source is not None:
            assert 'NIGHT goes on from 4' in text and 'NIGHT recalls' in text
        record=json.loads(save.read_text('utf-8-sig'))
        print(leaf.name,record['firstBasket'],{k:record['remembers'].get(k) for k in
            ('day','purse','fish','pot','days_worked','good_name')},record['marketTerms'],flush=True)
        return record,text

    ready,tape=run('earn')
    assert 'NIGHT over the springs' in tape and 'BASKET landed share=2' in tape
    assert 'Try me on market day.' in tape and 'TOWN chooses promise' in tape
    assert ready['firstBasket']==2 and ready['remembers']['fish']==2 and 'A Man Short' in ready['past']
    assert ready['remembers']['day']==2 and not ready['marketTerms']
    assert ready['remembers']['days_worked']==1 and ready['remembers']['purse']==5
    if args.only=='earn':return

    if args.only!='home':
        paid,tape=run('paid',ready)
        assert 'TOWN chooses sell' in tape and 'TOWN chooses deliver' in tape
        assert paid['firstBasket']==3 and paid['remembers']['purse']==5+8+10-5
        assert paid['remembers']['pot']==6 and paid['remembers']['fish']==0
        assert paid['mealDay']==2 and list(paid['marketTerms'].values())==[15]
        assert paid['journal'].count('First basket. Nahum paid in full.')==1
        if args.only=='paid':return
        check,tape=run('check',paid)
        assert check['hour']>=18.2 and 'TOWN chooses a,' not in tape
        for field in ('marketDay','marketTerms','firstBasket','journal','mealDay','health','strength'):
            assert check[field]==paid[field],(field,check[field],paid[field])
        for k in ('fish','purse','pot','good_name'):
            assert check['remembers'][k]==paid['remembers'][k]
        if args.only=='check':return
    # Reload a promise before sunrise. The driver then advances to dawn.
    # Holding the net through heavy strain earns only one basket.
    dawn=json.loads(json.dumps(ready))
    dawn.update(past=[],firstBasket=1,hour=5.3,marketDay=2,marketTerms={'-1/W3/Nahum/fishmonger':1})
    dawn['journal']=dawn['journal'][:1]
    dawn['remembers'].update(fish=0,purse=0,days_worked=0)
    empty,tape=run('earn',dawn,early=True)
    assert 'BASKET dawn hire 6.' in tape and 'BASKET landed share=1' in tape
    assert empty['remembers']['day']==3 and empty['workDay']==2
    assert empty['firstBasket']==2 and empty['remembers']['fish']==1 and not empty['marketTerms']
    # Start a copy after dark, then visit Mother during the day.
    shared,tape=run('home',dict(empty,hour=21.2))
    assert 'TOWN chooses share' in tape and 'Put another bowl out.' in tape
    assert shared['firstBasket']==4 and shared['remembers']['pot']==8 and shared['remembers']['purse']==0
    assert shared['remembers']['fish']==0 and shared['remembers']['good_name']==empty['remembers']['good_name']+1
    assert shared['mealDay']==3 and shared['health']==empty['health']+2 and shared['strength']==empty['strength']+1
    assert shared['journal'].count('First basket. Enough for all of us.')==1
    assert 'First basket. Nahum paid in full.' not in shared['journal']
    if not args.only:print('PASS First basket, two outcomes, prices, reserved stock, Continue, closing time and household.')

if __name__=='__main__':
    main()
