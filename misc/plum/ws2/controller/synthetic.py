"""Synthetic records only. Run in separate interpreters via verify_ws2.py."""
import contextlib
import copy
import ctypes
import hashlib
import io
import json
import math
import os
import sys
import tempfile
import threading
import time
from contextlib import ExitStack
from pathlib import Path
from types import SimpleNamespace as NS
from unittest.mock import patch

assert __debug__ and sys.flags.isolated and sys.dont_write_bytecode
out,src=map(Path,sys.argv[1:3])
is_candidate=sys.argv[3]=='candidate'
assert src.is_absolute() and out.is_absolute() and Path(os.environ['HOME']).parent==out
trace_path=out/'cases.jsonl'
faults=[]
barriers=[]

def fence(name,args):
    if name in ('os.exec','os.fork','os.posix_spawn','os.system','os.spawn','os.kill','subprocess.Popen',
                'socket.connect','socket.bind','ctypes.dlopen'):
        barriers.append(name)
        raise AssertionError('external boundary '+name)
    if name=='open' and isinstance(args[0],(str,bytes)) and args[2]&(os.O_WRONLY|os.O_RDWR|os.O_CREAT|os.O_APPEND):
        if not Path(os.fsdecode(args[0])).resolve().is_relative_to(out):
            barriers.append('file write')
            raise AssertionError('outside fixture')
sys.addaudithook(fence)
sys.path.insert(0,str(src/'offline'))
import session20 as s
from session20 import H,G,T,B,C,S,pipes
import field21 as F
if is_candidate:
    import continuity_close as close
    import continuity
for mod in [s,H,G,T,B,C,F]+([close,continuity] if is_candidate else []):
    assert Path(mod.__file__).resolve().is_relative_to(src)
MONITOR_STEP_ERROR='monitor_step_ValueError'
UNKNOWN_BRANCH='UNKNOWN'
IDLE_SHORT_BRANCH='IDLE_SHORT'
PANELS_MISMATCH_BRANCH='PANELS_MISMATCH'
TARGET_FOCUS_BRANCH='TARGET_FOCUS'
HID_EVENT_TYPES=(1,3,5,6,10,12,22,25)
def unknown():
    return dict(available=False,branch=UNKNOWN_BRANCH)
def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def record(key,stop,branch,control,diagnostic,assertions,detail=None):
    tests=dict(assertions)
    tests['stop']=control['stop']==stop
    if is_candidate:
        tests['reason']=diagnostic.get('branch')==branch
        tests['availability']=diagnostic.get('available') is (branch!=UNKNOWN_BRANCH)
    ok=all(tests.values())
    if not ok:
        faults.append([key,[k for k,v in tests.items() if not v]])
    observed=dict(id=key,scope='SYNTHETIC',control=control,diagnostic=diagnostic,checks=tests,
                  expect=dict(stop=stop,branch=branch),detail=detail or {})
    observed['pass']=ok
    with trace_path.open('a') as f:
        print(json.dumps(observed,sort_keys=True,allow_nan=False),file=f)

def panels():
    return [dict(index=n,internal=1-n,main=1-n,active=1,asleep=0,scale=2-n,hz=60+n,
                 bounds=[n*1900,0,1600,1080],mode_pixels=[3200-n*1600,2160-n*1080]) for n in range(2)]

class VirtualTime:
    now=100*S
    def __init__(self,log):self.log=log
    def monotonic_ns(self):
        self.log.append('time')
        return self.now
    def pair(self):return self.now,pipes.EPOCH+self.now

def public(d):
    allowed=dict(UNKNOWN=set(), IDLE_SHORT={'idle_s','threshold_s'}, IDLE_INVALID={'threshold_s'},
                 PANELS_MISMATCH={'detail','before_n','after_n','fields_by_position','same_multiset_without_index'},
                 TARGET_FOCUS=set())
    keys={'branch','available','check_to_stop_ns','schema','stop_sha256'}
    return (d.get('branch') in allowed and not (set(d)-allowed[d['branch']]-keys)
            and set(d.get('fields_by_position',[]))<=set(panels()[0]))

def matrix(key,stop=None,branch=UNKNOWN_BRANCH,*,input_idle_s=80.,elapsed_ns=20*S,panel_check_age_ns=480_000_000,change=None,focus='',
           bad='',expects_display_query=True,expects_focus_query=False,field=None):
    log=[]
    clock=VirtualTime(log)
    g=G.Guard(out/'tmp'/key,ws=pipes.WS,names=('PlumRTS',),prelude=('B-tests',),now=clock.pair)
    g.child=G.Identity(800001,2*S,'/synthetic/PlumRTS')
    sensor=H.Sensor.__new__(H.Sensor)
    sensor.g=g
    sensor.enter=clock.now-elapsed_ns
    sensor.last_panel=clock.now-panel_check_age_ns
    sensor.panels=panels()
    shown=copy.deepcopy(sensor.panels)
    if change=='swap':
        shown.reverse()
        for i,panel in enumerate(shown):panel['index']=i
    if change=='missing':shown.pop()
    if change=='empty':shown.clear()
    if change=='extra':shown[0]['unexpected']='private-canary'
    if change=='hz':shown[0]['hz']=59.94
    if change=='sleep':shown[0]['asleep']=True
    if change=='screen':shown[0]['active']=False
    if change=='pixels':shown[0]['mode_pixels'][0]+=4
    if change=='scale':shown[0]['scale']=1
    if change=='bounds':shown[0]['bounds'][0]+=1
    if change=='bool':shown[0]['active']=True
    sensor.first=sensor.visible=bool(focus)
    sensor.screen=0
    sensor.complete_seen=focus=='complete'
    sensor._focus_pending=None
    def poll():
        log.append('poll')
        return 0 if focus=='exited' else None
    sensor.active=NS(pid=g.child.pid,poll=poll) if focus not in ('','none','lost_no_target') else None
    if focus in ('deadline','expired','exited','complete','lost_no_target'):
        sensor._focus_pending=(clock.now-S-int(focus=='expired'),g.child,[25,25,640,430])
    def event(source,k):
        assert source==1
        log.append('hid'+str(k))
        if bad=='HID' and k==6:raise OSError('synthetic')
        if bad=='late_nan' and k==6:return math.nan
        return input_idle_s
    sensor.event=event
    def query(op,pid=0):
        log.append(op)
        if op=='D' and bad=='query':raise ValueError('synthetic')
        if op=='D' and bad=='missing':return {}
        if op=='F' and bad=='focus_query':raise RuntimeError('synthetic')
        assert (op,pid) in [('D',0),('F',g.child.pid)]
        win=[] if focus=='invalid' else [[25,25,640,430]]
        return dict(panels=shown,front=0,ws=vars(g.ws),child=vars(g.child),win=win,
                    ac=True,console=True,lid_open=True,access=True,low_power=False,idle_s=input_idle_s)
    sensor.query=query
    if bad=='retain':
        def broken(*a):raise ArithmeticError('synthetic')
        sensor._retain_failure=broken
    if bad in ('stale','stale_copy','stale_query'):
        sensor._continuity_pending=(object(),clock.now,'idle',0,30,None,None)
        if bad in ('stale','stale_copy'):
            def old(self):
                if bad=='stale_copy':
                    self._continuity_pending=tuple(list(self._continuity_pending))
                return False
            sensor.check=old.__get__(sensor)
        else:
            def broken_query(*a):log.append('D');raise ValueError('synthetic')
            sensor.query=broken_query
    m=T.Monitor(g,continuity=sensor.check)
    sensor.m=m
    if bad=='foreign':sensor.m=None
    def paired():
        log.append('paired')
        return dict(primary_ack=1,secondary_ack=1,primary_queued=1,secondary_queued=1,cycles=1,ws_lines=1,ready=True,
                    consumers=True,ws=g.ws.pid,paired_mono=clock.now/S,heartbeat_at=clock.now/S,ws_at=clock.now/S)
    m.timer=NS(is_alive=lambda:True)
    m.streams=NS(check=lambda:log.append('lanes'),paired=paired)
    def heartbeat():
        log.append('heartbeat')
        g.health(ws=g.ws,started_ns=clock.now,index_cpu=0,background_cpu=177.1,legacy_ok=True,idle_s=100,
                 swapouts=0,swap_bytes=0,pressure_level=1,thermal_level=0,exclusive=True,screen=True,power=True,
                 thermal=True,pressure=True,isolation=True,focus=True,user_idle=True,monitor_included=True,responsive=True)
    hot=[]
    def watch(frame,event,arg):
        if event!='call':return
        if frame.f_code.co_name not in ('dumps','dump','wait','join','durable','query','open','check_output','system_machine','read','sample'):return
        p=frame.f_back
        while p:
            if p.f_code==G.Guard.halt.__code__:return
            if p.f_code==H.Sensor.check.__code__:
                if frame.f_code!=query.__code__:hot.append(frame.f_code.co_name)
                return
            p=p.f_back
    was_stopped=False
    with patch.object(H,'time',clock),patch.object(T,'time',clock):
        sys.setprofile(watch)
        try:m.step(heartbeat)
        except G.Stop:was_stopped=True
        finally:sys.setprofile(None)
    actual=json.loads(g.stop_file.read_text()) if g.stop_file.exists() else {}
    tests=dict(raises=was_stopped==(stop is not None),locked=g.stopped.is_set()==was_stopped,
               heartbeat=log.count('heartbeat')==int(stop is None),D=log.count('D')==int(expects_display_query),
               F=log.count('F')==int(expects_focus_query),hot_path=not hot)
    expected_hid=() if bad in ('stale','stale_copy') else HID_EVENT_TYPES[:4] if bad=='HID' else HID_EVENT_TYPES
    tests['HID']=[v for v in log if v.startswith('hid')]==['hid'+str(i) for i in expected_hid]
    winner=getattr(g,'_continuity_winner',None)
    observed=unknown()
    if is_candidate:
        if winner:
            token,row=winner
            tests['same_stop']=row==actual
            # Mutate the producer's arrays after the failed read. Held values must not drift.
            sensor.panels.clear()
            shown.clear()
            pending=sensor._continuity_pending
            observed=continuity.report(pending,token,row['mono_ns'])
            tests['new_token']=continuity.report(pending,object(),row['mono_ns'])==unknown()
            tests['stale_time']=continuity.report(pending,token,pending[1]-1)==unknown()
        if branch!=UNKNOWN_BRANCH:tests['same_origin']=observed.get('check_to_stop_ns')==0
        if branch==IDLE_SHORT_BRANCH:tests['bound']=observed.get('idle_s')==input_idle_s and observed.get('threshold_s')==max(30,elapsed_ns/S)
        if branch==PANELS_MISMATCH_BRANCH:
            if change in ('empty','extra'):
                tests['malformed']=observed.get('detail')=='UNAVAILABLE'
            else:
                tests['bag']=observed.get('same_multiset_without_index') is (change=='swap')
                tests['counts']=observed.get('before_n')==2 and observed.get('after_n')==(1 if change=='missing' else 2)
                if field is not None:tests['changed_fields']=observed.get('fields_by_position')==field
        tests['public']=public(observed)
    control=dict(stop=actual.get('code'),order=log,stopped=was_stopped,hot=hot,
                 timeline=[x['event'] for x in s.lines(g.root/'timeline.jsonl')])
    record('M-'+key,stop,branch,control,observed,tests)

def direct():
    for seconds in (30.,45.125):
        for dx,direction in [('below',0.),('equal',seconds),('above',math.inf)]:
            name=f'{seconds}-{dx}'
            fail=dx=='below'
            matrix(name,MONITOR_STEP_ERROR if fail else None,IDLE_SHORT_BRANCH if fail else UNKNOWN_BRANCH,input_idle_s=math.nextafter(seconds,direction),
                   elapsed_ns=12*S if seconds==30 else round(seconds*S),expects_display_query=not fail)
    matrix('sudden_idle',MONITOR_STEP_ERROR,IDLE_SHORT_BRANCH,input_idle_s=3.38,expects_display_query=False)
    matrix('negative',MONITOR_STEP_ERROR,'IDLE_INVALID',input_idle_s=-1.,expects_display_query=False)
    for name,v in [('nan',math.nan),('pos_inf',math.inf),('neg_inf',-math.inf)]:
        matrix(name,MONITOR_STEP_ERROR,input_idle_s=v,expects_display_query=False)
    matrix('late_nan',bad='late_nan')
    matrix('idle_and_screen',MONITOR_STEP_ERROR,IDLE_SHORT_BRANCH,input_idle_s=0.,change='hz',expects_display_query=False)
    matrix('under_480ms',change='sleep',panel_check_age_ns=479_999_999,expects_display_query=False)
    matrix('equal_480ms')
    for change,field in [('swap',['internal','scale','bounds','mode_pixels','hz','main']),('missing',[]),('hz',['hz']),
                         ('scale',['scale']),('sleep',['asleep']),('pixels',['mode_pixels']),('screen',['active']),
                         ('bounds',['bounds']),('empty',None),('extra',None)]:
        matrix('panel_'+change,MONITOR_STEP_ERROR,PANELS_MISMATCH_BRANCH,change=change,field=field)
    matrix('bool',change='bool')
    matrix('none',focus='none')
    matrix('brief',focus='brief',expects_focus_query=True)
    matrix('invalid_focus','focus_or_bounds',focus='invalid',expects_focus_query=True)
    matrix('focus_D_fail','monitor_step_RuntimeError',focus='brief',bad='focus_query',expects_focus_query=True)
    matrix('focus_deadline',focus='deadline',panel_check_age_ns=1,expects_display_query=False)
    for focus in ('expired','lost_no_target','complete','exited'):
        matrix('focus_'+focus,MONITOR_STEP_ERROR,TARGET_FOCUS_BRANCH,focus=focus,panel_check_age_ns=1,expects_display_query=False)
    matrix('bad_hid','monitor_step_OSError',bad='HID',expects_display_query=False)
    matrix('bad_D',MONITOR_STEP_ERROR,bad='query')
    matrix('bad_key','monitor_step_KeyError',bad='missing')
    matrix('capture_error',MONITOR_STEP_ERROR,bad='retain',input_idle_s=1.,expects_display_query=False)
    matrix('stale_callback',MONITOR_STEP_ERROR,bad='stale',expects_display_query=False)
    matrix('stale_copy',MONITOR_STEP_ERROR,bad='stale_copy',expects_display_query=False)
    matrix('stale_error',MONITOR_STEP_ERROR,bad='stale_query')
    matrix('foreign',MONITOR_STEP_ERROR,bad='foreign',input_idle_s=1.,expects_display_query=False)

def lifecycle(key,*,target=False,branch=IDLE_SHORT_BRANCH,stop=MONITOR_STEP_ERROR):
    """Drive the original Python lifecycle with only session20 fake peripherals.
    No production preconditions, consume, launcher, native helpers, OS or display access."""
    with tempfile.TemporaryDirectory(prefix='SYNTHETIC-',dir=out/'tmp') as x, ExitStack() as stack:
        s.R=Path(x)
        s.case='healthy'
        s.challenges={}
        s.initialize(stack,entry=True)
        sensor=s.host
        clock=s.clock
        calls=[]
        capture=[]
        fired=[]
        originals=[]
        closed=[]
        blocked=threading.Event()
        release=threading.Event()
        held=[]
        delivery=[]
        def bind(obj,key,value):
            stack.enter_context(patch.object(obj,key,value))
        # Prove the real 2.1 release/launcher boundary stays disconnected.
        for k in ('P','B','D','SITE','V'):bind(F,k,getattr(B,k))
        bind(F,'time',clock)
        bind(F,'signal',NS(SIGHUP=1,SIGTERM=15,signal=lambda *a:None))
        def fake_consume(payload,h):
            assert payload=={'synthetic':True,'batch':'SYNTHETIC'} and h is sensor
        bind(F,'consume',fake_consume)
        bind(F,'sha',lambda path:'SYNTHETIC-NO-LICENSE' if path.name=='request.json' else B.sha(path))
        B.D.rename(s.R/'before')
        def make_runner(h,machine):
            assert h is sensor and machine['synthetic'] is True
            h.runner=C.Runner(h,machine)
            return h.runner
        # Give the real Sensor a full host.m-shaped sample, followed by the unmodified query implementation.
        for panel in sensor.panels:
            panel.update(main=int(panel['internal']),mode_pixels=[3200,2000])
        def report_race(channel,reason):
            def competing():
                sensor.m.streams.gate.trip(channel,reason)
            worker=threading.Thread(target=competing,name='SYNTHETIC-'+channel)
            worker.start()
            worker.join(timeout=2)
            assert not worker.is_alive()
        prior_event=sensor.event
        prior_query=sensor.query
        def query(op,*a,**kw):
            calls.append(op)
            raw=prior_query(op,*a,**kw)
            if fired and op=='D' and key in ('topology','query_error'):
                if key=='query_error':raise ValueError('synthetic')
                raw=copy.deepcopy(raw)
                raw['panels'][0]['hz']=59.94
            return raw
        def event(*a):
            idle_s=prior_event(*a)
            if not a:return idle_s
            assert a[0]==1
            calls.append('H'+str(a[1]))
            g=sensor.g
            eligible=(g.phase=='running' and sensor.active and clock.t-sensor.active.start>=3*S
                      if target else g.phase=='idle' and clock.t-g.start>=10*S)
            if not eligible:return idle_s
            if not fired:
                fired.append(clock.t)
                if key in ('primary_first','secondary_first','same_code'):
                    report_race('secondary' if key=='secondary_first' else 'primary',stop)
                    originals.append(sha(g.stop_file))
            if key in ('topology','query_error'):return idle_s
            if key=='nan':return math.nan
            return 2.75
        bind(sensor,'event',event)
        bind(sensor,'query',query)
        if is_candidate and key=='capture_error':
            def fail_capture(*a):
                capture.append('failed')
                raise RuntimeError('synthetic')
            bind(sensor,'_retain_failure',fail_capture)
        old_close=T.Monitor.close
        def tracked_close(m,**kw):
            g=m.g
            originals.append(sha(g.stop_file))
            calls.append('close')
            if key in ('primary_late','secondary_late'):
                report_race(key.split('_')[0],'synthetic_secondary')
            if key=='miss_ack':
                prior_drain=m.streams.close
                def missing_ack():return dict(prior_drain(),primary=False)
                bind(m.streams,'close',missing_ack)
            if key in ('bad_review','bad_tail'):
                prior_read=m._query
                def missing_query(kind,*a,**opts):
                    if kind==('stop_review' if key=='bad_review' else 'closed_tail'):
                        calls.append('rejected-'+kind)
                        raise OSError('synthetic')
                    return prior_read(kind,*a,**opts)
                bind(m,'_query',missing_query)
            return old_close(m,**kw)
        bind(T.Monitor,'close',tracked_close)
        old_snapshot=C.snapshot_check
        def tracked_snapshot(label):
            calls.append(label)
            return old_snapshot(label)
        bind(C,'snapshot_check',tracked_snapshot)
        def collect_final(h):
            C.close_sensor(h)
            calls.append('observer-closed')
        if is_candidate:
            old_finish=F.finish_continuity
            old_report=close.report
            old_write=close._write
            def blocked_here(at):
                if key==at:
                    held.append(threading.current_thread())
                    blocked.set()
                    release.wait(3)
            def formatter(*a):
                capture.append('report')
                blocked_here('blocked_report')
                if key=='format_error':raise ValueError('synthetic')
                return old_report(*a)
            def writer(*a):
                capture.append('write')
                blocked_here('blocked_write')
                if key=='disk_error':raise OSError('synthetic')
                if key=='damaged_stage':
                    slot=old_write(*a)
                    slot[0:1]=b'!'
                    return slot
                return old_write(*a)
            bind(close,'report',formatter)
            bind(close,'_write',writer)
            def linked(*a,**kw):
                blocked_here('blocked_link')
                result=os.link(*a,**kw)
                blocked_here('blocked_postlink')
                return result
            # Replace only the optional module's I/O, never Guard's durable writes.
            class FileOps:
                def __getattr__(self,name):return getattr(os,name)
                link=staticmethod(linked)
            bind(close,'os',FileOps())
            def finish(h,p):
                timeline=s.lines(h.g.root/'timeline.jsonl')
                ack=[r['ack'] for r in timeline if r['event']=='streams_closed']
                cleaned=B.load(B.P/'cleanup21.json')
                closed.append(dict(ack=bool(ack and all(ack[-1].values())),target=cleaned['targets_closed'],
                                   observer=cleaned['observer_closed'],home=cleaned['before']==cleaned['after'],
                                   final=(p/'home/after-controller.json').is_file() and (p/'home/site-end.json').is_file(),
                                   withdrawal=(B.D/'withdraw.json').is_file(),tail=s.io.querylog[-1][1]=='closed_tail'))
                if key=='identity_mismatch' and getattr(h,'_continuity_pending',None):
                    h._continuity_pending=(object(),*h._continuity_pending[1:])
                before=time.monotonic()
                answer=old_finish(h,p)
                elapsed_s=time.monotonic()-before
                published=p/'continuity.local.json'
                before_release=B.load(published) if published.exists() else unknown()
                delivery.append((answer,elapsed_s,blocked.is_set(),published.exists(),before_release))
                release.set()
                return answer
            bind(F,'finish_continuity',finish)
        # No f.main, shell launcher, permission path or real system probe.
        with contextlib.redirect_stderr(io.StringIO()) as err,contextlib.redirect_stdout(io.StringIO()):
            rc=F.enter(lambda:{'synthetic':True,'batch':'SYNTHETIC'},lambda:sensor,
                       lambda _panels:s.machine,C.preflight,make_runner,C.execute,collect_final)
        release.set()
        for th in held:th.join(timeout=2)
        if not fired or not originals:raise AssertionError((key,err.getvalue()))
        g=sensor.g
        timeline=s.lines(g.root/'timeline.jsonl')
        ack=[r['ack'] for r in timeline if r['event']=='streams_closed'][-1]
        first=B.load(g.stop_file)
        original_sha=sha(g.stop_file)
        detail=B.P/'continuity.local.json'
        evidence=B.load(detail) if detail.exists() else unknown()
        cleaned=B.load(B.P/'cleanup21.json')
        stages=[v[1] for v in s.io.querylog]
        timeline_stops=[r['observation']['code'] for r in timeline if r['event']=='STOP']
        tests=dict(rc=rc==1,fired=bool(fired),unchanged=all(z==original_sha for z in originals),
                   ack=set(('primary','secondary','handoff'))<=set(ack) and
                     all(v is (k!='primary' or key!='miss_ack') for k,v in ack.items()),
                   no_license=not any((B.P/k).exists() for k in ['authority.json','consumed.json','request.json']),
                   no_native=not s.blocked_calls and not barriers,
                   closed=cleaned['targets_closed'] and cleaned['observer_closed'] and cleaned['before']==cleaned['after'],
                   closure=[stage for stage in stages if stage in ('stop_review','closed_tail')]==(
                      ['stop_review'] if key in ('bad_tail','miss_ack') else ['closed_tail'] if key=='bad_review' else ['stop_review','closed_tail']),
                   withdraw=(B.D/'withdraw.json').is_file(),
                   delivery=any(x.get('receipts')==40 for x in timeline),
                   stopped=timeline_stops[0]==stop and bool(g.stopped.is_set()),
                   starts=len(s.io.children)==int(target),
                   reaped=g.reaped_count==int(target) and all(c.poll() is not None for c in s.io.children+s.io.procs),
                   public=public(evidence),post_stop=clock.t-first['mono_ns']>=60*S)
        for p in s.io.procs:p.close()
        if is_candidate:
            mandatory={'ack':key!='miss_ack','tail':key not in ('bad_tail','miss_ack'),'target':True,
                       'observer':True,'final':True,'withdrawal':True,'home':True}
            tests['after_cleanup']=closed==[mandatory]
            if key in ('bad_tail','miss_ack','bad_review'):
                tests['no_optional_after_failed_cleanup']=not capture and not detail.exists()
                tests['expected_close_error']=dict(bad_review='stop_review_failed',
                   miss_ack='incomplete_drain',bad_tail='close_archive_OSError')[key] in timeline_stops
            if detail.is_file():
                tests['private_mode']=detail.stat().st_mode&0o077==0
                tests['bound']=evidence==unknown() or evidence.get('stop_sha256')==original_sha
            if branch==IDLE_SHORT_BRANCH:
                tests['actual_age']=evidence.get('idle_s')==2.75
                tests['actual_threshold']=evidence.get('threshold_s')==max(30,(fired[0]-sensor.enter)/S)
                tests['interval']=evidence.get('check_to_stop_ns')==first['mono_ns']-fired[0]
            if branch==PANELS_MISMATCH_BRANCH:tests['changed_fields']=evidence.get('fields_by_position')==['hz']
            if key.startswith('blocked_'):
                tests['reached']=len(delivery)==1 and delivery[0][2] and delivery[0][3] is (key=='blocked_postlink')
                tests['pre_release_unknown']=delivery[0][0]==delivery[0][4]==unknown()
                tests['bounded']=delivery[0][1]<1 and not any(t.is_alive() for t in held)
                tests['late']=not evidence.get('available')
            if key=='capture_error':tests['reached']='failed' in capture
            if key=='format_error':tests['reached']='report' in capture
            if key in ('disk_error','damaged_stage'):tests['reached']='write' in capture
        tests['workers_joined']=threading.enumerate()==[threading.main_thread()]
        control=dict(stop=first['code'],phase=first['phase'],status=rc,stop_ns=first['mono_ns']-g.start,
                     archive_stages=stages,ack=ack,stop_order=timeline_stops,events=[x['event'] for x in timeline],
                     calls_count=len(calls),calls_sha256=hashlib.sha256(json.dumps(calls).encode()).hexdigest(),
                     started=len(s.io.children),reaped=g.reaped_count,closed=all([cleaned['observer_closed'],cleaned['targets_closed']]))
        record('L-'+key,stop,branch,control,evidence,tests,dict(optional=capture,cleanup=closed,
               return_ms=[round(d[1]*1000,1) for d in delivery]))
        if tests['workers_joined'] is not True:raise AssertionError('unjoined worker')
def full():
    lifecycle('idle')
    lifecycle('topology',branch=PANELS_MISMATCH_BRANCH)
    lifecycle('nan',branch=UNKNOWN_BRANCH)
    lifecycle('query_error',branch=UNKNOWN_BRANCH)
    lifecycle('primary_first',branch=UNKNOWN_BRANCH,stop='synthetic_primary')
    lifecycle('secondary_first',branch=UNKNOWN_BRANCH,stop='synthetic_secondary')
    lifecycle('same_code',branch=UNKNOWN_BRANCH)
    lifecycle('primary_late')
    lifecycle('secondary_late')
    lifecycle('active',target=True)
    for key in ('bad_review','bad_tail','miss_ack','damaged_stage','blocked_postlink'):
        lifecycle(key,branch=UNKNOWN_BRANCH)
    for bad in ('capture_error','format_error','disk_error','blocked_report','blocked_write','blocked_link','identity_mismatch'):
        lifecycle(bad,target=True,branch=UNKNOWN_BRANCH)

if __name__=='__main__':
    direct()
    full()
    assert not barriers and not s.blocked_calls
    assert not faults,faults
