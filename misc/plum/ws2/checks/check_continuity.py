"""Offline examples of a post-close sidecar. No access to user or system state."""
from pathlib import Path
import importlib.util
import json
import math

p=Path(__file__).resolve().parents[1]/'diagnostics/continuity.py'
spec=importlib.util.spec_from_file_location('ws2local',p)
m=importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)
ticket=object()
a=dict(index=0,internal=True,scale=2,bounds=[0,0,100,100],mode_pixels=[200,200],
       hz=60.0,active=True,asleep=False,main=True)
b=dict(a,index=1,internal=False,main=False,scale=1)
count=0


def case(expected, branch="idle", age=20, limit=30, left=None, right=None, winner=ticket, t=10):
    global count
    data=m.report((ticket,t,branch,age,limit,left,right),winner,15)
    wire=json.dumps(data,allow_nan=False)
    if data.get('branch')!=expected or 'sensitive' in wire or '[200, 200]' in wire:
        raise ValueError(count)
    count+=1
    return data


for age in (float('nan'),float('inf'),float('-inf'),-1):
    case("IDLE_INVALID",age=age)
for age in (0,3.38,math.nextafter(30,0)):
    case("IDLE_SHORT",age=age)
case("IDLE_SHORT",age=79.04,limit=80)
for age in (True,None,30,30.01,80):
    case("UNKNOWN",age=age)
case("UNKNOWN",limit=float('nan'))
case("UNKNOWN",winner=None)
case("UNKNOWN",winner=object())
case("UNKNOWN",t=16)
case("UNKNOWN",t=-1)
case("UNKNOWN","panels",left=[a],right=[a])
case("UNKNOWN","sensitive")
case("TARGET_FOCUS","focus_lost")
for k,v in [('hz',59.94),('bounds',[0,0,200,100]),('scale',1),('internal',False),('active',False),
            ('asleep',True),('mode_pixels',[400,400]),('main',False)]:
    data=case("PANELS_MISMATCH","panels",left=[a],right=[dict(a,**{k:v})])
    if data["fields_by_position"]!=[k] or data["same_multiset_without_index"]:
        raise ValueError(k)
for right in ([],None,[dict(a,serial="sensitive")],[dict(a,scale=float("nan"))]):
    data=case("PANELS_MISMATCH","panels",left=[a],right=right)
    if data['detail']!='UNAVAILABLE':
        raise ValueError('invalid row')
r=case("PANELS_MISMATCH","panels",left=[a,b],right=[dict(b,index=0),dict(a,index=1)])
if not r['same_multiset_without_index']:
    raise ValueError('order')
r=case("PANELS_MISMATCH","panels",left=[a,b],right=[a])
if r['same_multiset_without_index'] or r['after_n']!=1:
    raise ValueError('count')
print('PASS',count,'synthetic post-close formatter cases. No live guard integration.')
