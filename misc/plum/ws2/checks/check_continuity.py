"""Offline examples of a post-close sidecar. No access to user or system state."""
from pathlib import Path
import importlib.util
import json
import math

formatter_path=Path(__file__).resolve().parents[1]/'diagnostics/continuity.py'
spec=importlib.util.spec_from_file_location('ws2local',formatter_path)
formatter=importlib.util.module_from_spec(spec)
spec.loader.exec_module(formatter)
ticket=object()
internal_panel=dict(index=0,internal=True,scale=2,bounds=[0,0,100,100],mode_pixels=[200,200],
       hz=60.0,active=True,asleep=False,main=True)
external_panel=dict(internal_panel,index=1,internal=False,main=False,scale=1)
case_count=0


def case(expected, branch="idle", idle_s=20, idle_threshold_s=30, left=None, right=None, winner=ticket, checked_ns=10):
    global case_count
    data=formatter.report((ticket,checked_ns,branch,idle_s,idle_threshold_s,left,right),winner,15)
    serialized_report=json.dumps(data,allow_nan=False)
    if data.get('branch')!=expected or 'sensitive' in serialized_report or '[200, 200]' in serialized_report:
        raise ValueError(case_count)
    case_count+=1
    return data


for observed_idle_s in (float('nan'),float('inf'),float('-inf'),-1):
    case("IDLE_INVALID",idle_s=observed_idle_s)
for observed_idle_s in (0,3.38,math.nextafter(30,0)):
    case("IDLE_SHORT",idle_s=observed_idle_s)
case("IDLE_SHORT",idle_s=79.04,idle_threshold_s=80)
for observed_idle_s in (True,None,30,30.01,80):
    case("UNKNOWN",idle_s=observed_idle_s)
case("UNKNOWN",idle_threshold_s=float('nan'))
case("UNKNOWN",winner=None)
case("UNKNOWN",winner=object())
case("UNKNOWN",checked_ns=16)
case("UNKNOWN",checked_ns=-1)
case("UNKNOWN","panels",left=[internal_panel],right=[internal_panel])
case("UNKNOWN","sensitive")
case("TARGET_FOCUS","focus_lost")
for panel_field,changed_value in [('hz',59.94),('bounds',[0,0,200,100]),('scale',1),('internal',False),('active',False),
            ('asleep',True),('mode_pixels',[400,400]),('main',False)]:
    data=case("PANELS_MISMATCH","panels",left=[internal_panel],right=[dict(internal_panel,**{panel_field:changed_value})])
    if data["fields_by_position"]!=[panel_field] or data["same_multiset_without_index"]:
        raise ValueError(panel_field)
for right in ([],None,[dict(internal_panel,serial="sensitive")],[dict(internal_panel,scale=float("nan"))]):
    data=case("PANELS_MISMATCH","panels",left=[internal_panel],right=right)
    if data['detail']!='UNAVAILABLE':
        raise ValueError('invalid row')
mismatch_report=case("PANELS_MISMATCH","panels",left=[internal_panel,external_panel],right=[dict(external_panel,index=0),dict(internal_panel,index=1)])
if not mismatch_report['same_multiset_without_index']:
    raise ValueError('order')
mismatch_report=case("PANELS_MISMATCH","panels",left=[internal_panel,external_panel],right=[internal_panel])
if mismatch_report['same_multiset_without_index'] or mismatch_report['after_n']!=1:
    raise ValueError('count')
print('PASS',case_count,'synthetic post-close formatter cases. No live guard integration.')
