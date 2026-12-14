from pathlib import Path
import datetime
p=Path(__file__).with_name('harbor_level.log')
print(datetime.datetime.now())
if p.exists():
    lines=p.read_text(errors='replace').splitlines()
    for l in [l for l in lines if 'GALILEE' in l or 'Error:' in l][-5:]+lines[-2:]:print(l[42:215].encode('ascii','replace').decode())
else:print('starting')
