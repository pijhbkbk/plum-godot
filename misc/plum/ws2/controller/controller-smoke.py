"""SYNTHETIC. Direct Python monitor check and optional private close-only seam.
The more extensive independent replay exercises the full cleanup sequence.
"""
from pathlib import Path
from unittest.mock import patch
from types import SimpleNamespace
import os,json,math,sys,threading,time,hashlib,tempfile
from contextlib import ExitStack
assert sys.flags.isolated and sys.dont_write_bytecode and __debug__
review_root=Path(sys.argv[1]).resolve()
lab=Path(sys.argv[2]).resolve()
assert lab.is_dir() and review_root.is_dir()
sys.path[:0]=[str(review_root/'tools'),str(review_root/'guard')]
def shield(event,args):
    if event in ('subprocess.Popen','os.exec','os.fork','os.posix_spawn','os.kill','os.system','ctypes.dlopen','socket.connect','socket.bind'):
        raise AssertionError(event)
    if event=='open' and isinstance(args[0],(str,bytes)) and args[2]&(os.O_WRONLY|os.O_RDWR|os.O_CREAT|os.O_APPEND):
        assert Path(os.fsdecode(args[0])).resolve().is_relative_to(lab)
import controller,transport,sitehost,guard,continuity_close as close
sys.addaudithook(shield)
modules=controller.module_receipt()
assert len(modules)==18 and modules['continuity_close']['path']=='guard/continuity_close.py'
clock=SimpleNamespace(monotonic_ns=lambda:100*guard.S,time_ns=lambda:100*guard.S,sleep=lambda x:None)
def run(phase,expected):
    with tempfile.TemporaryDirectory(prefix='SYNTHETIC-',dir=lab) as scratch_directory,ExitStack() as stack:
        private_root=Path(scratch_directory)
        sensor=object.__new__(sitehost.Sensor)
        sensor.g=test_guard=guard.Guard(private_root/'site',ws=guard.Identity(80001,5,'/synthetic/WindowServer'),names=['Plum'],prelude=['demo'],now=lambda:(clock.monotonic_ns()+111,1800000000000000000))
        sensor.enter=60*guard.S
        sensor.last_panel=0
        sensor.first=False
        sensor.panels=[dict(index=0,internal=True,scale=2,bounds=[0,0,1280,720],mode_pixels=[2560,1440],hz=60,active=True,asleep=False,main=True)]
        panels=[dict(sensor.panels[0],bounds=[0,1,1280,720])]
        calls=[]
        def event(_,k):
            calls.append(k)
            return 100 if phase in ('stale','panel','query_exception') else (math.nan if phase=='nan' else 39)
        sensor.event=event
        def query(op):
            calls.append(op)
            if phase=='query_exception':raise ValueError('sensor error')
            return dict(panels=panels)
        sensor.query=query
        sensor.m=monitor=transport.Monitor(test_guard,continuity=sensor.check)
        monitor.timer=SimpleNamespace(is_alive=lambda:True)
        monitor.streams=SimpleNamespace(check=lambda:None,paired=lambda:dict(ready=True,consumers=True,ws=test_guard.ws.pid,paired_mono=100,primary_ack=1,primary_queued=1,cycles=1,heartbeat_at=100,secondary_ack=1,secondary_queued=1,ws_lines=1,ws_at=100))
        if phase=='stale':
            sensor._continuity_pending=(object(),1,'idle',15,30,None,None)
            def bad(owner):
                owner._continuity_pending=tuple(list(owner._continuity_pending))
                return False
            monitor.continuity=bad.__get__(sensor)
        if phase=='record_failure':stack.enter_context(patch.object(sensor,'_retain_failure',side_effect=ValueError()))
        stack.enter_context(patch.object(sitehost,'time',clock))
        stack.enter_context(patch.object(transport,'time',clock))
        try:monitor.step(None)
        except guard.Stop:pass
        else:raise AssertionError('failure not latched')
        stop=test_guard.stop_file.read_bytes()
        assert json.loads(stop)['code']=='monitor_step_ValueError'
        if phase!='stale':
            assert calls==[1,3,5,6,10,12,22,25]+(['D'] if phase in ('panel','query_exception') else [])
        if phase=='panel':
            panels[0]['bounds'][1]=0
            sensor.panels[0]['bounds'][3]=900
        if phase=='cross_batch':
            sensor._continuity_pending=(object(),1,'idle',0,30,None,None)
        if phase=='branch_mismatch':
            test_guard._continuity_winner[1]['code']='late_other'
        close_events=[]
        monitor.timer=SimpleNamespace(join=lambda timeout:None)
        monitor.streams.worker=SimpleNamespace(is_alive=lambda:phase!='no_worker')
        monitor.streams.gate=transport.Bridge(test_guard,'synthetic-bridge')
        def close_lanes():
            close_events.append('drained')
            ack=dict(primary=True,secondary=True,handoff=True)
            if phase=='missing_drain':del ack['secondary']
            if phase=='failed_drain':ack['primary']=False
            return ack
        monitor.streams.close=close_lanes
        def replay(stage,*,closing):
            assert closing is True
            close_events.append(stage)
            if phase==stage+'_error':raise OSError(stage)
            monitor.last_query_end=102*guard.S
        monitor._query=replay
        try:monitor.close()
        except guard.Stop:pass
        else:raise AssertionError('STOP cleared by close')
        assert close_events==([] if phase=='no_worker' else ['stop_review'])+['drained']+([] if phase=='failed_drain' else ['closed_tail'])
        test_guard.finish_basis()
        # Explicit close-only fixture. Full close order belongs to the independent matrix.
        sensor._continuity_site_end=phase!='missing_snapshot'
        guard.durable(private_root/'cleanup21.json',dict(observer_closed=True,targets_closed=phase!='target_alive'))
        if phase=='write_failure':stack.enter_context(patch.object(close,'_write',side_effect=OSError()))
        pause=threading.Event(); entered=threading.Event()
        if phase in ('slow_format','slow_link','slow_after_link','slow_write'):
            blocked_operation={'slow_format':close.report,'slow_write':close._write}.get(phase,os.link)
            def stall(*a,**k):
                if phase=='slow_after_link':r=blocked_operation(*a,**k)
                entered.set()
                assert pause.wait(timeout=2)
                return r if phase=='slow_after_link' else blocked_operation(*a,**k)
            stack.enter_context(patch.object(close,'report',stall) if phase=='slow_format' else
                                patch.object(close,'_write',stall) if phase=='slow_write' else
                                patch.object(close.os,'link',stall))
        close_start_s=time.monotonic()
        actual=close.finish_continuity(sensor,private_root)
        elapsed_s=time.monotonic()-close_start_s
        assert elapsed_s<0.5,elapsed_s
        path=private_root/'continuity.local.json'
        if phase.startswith('slow'):
            assert entered.is_set()
            if path.exists():assert json.loads(path.read_bytes())['branch']=='UNKNOWN'
            pause.set()
            for t in threading.enumerate():
                if t.name=='optional-continuity':
                    t.join(2)
                    assert not t.is_alive()
        stored_report=json.loads(path.read_bytes()) if path.exists() else close.NO_DETAIL
        assert actual['branch']==stored_report['branch']==expected,(phase,expected,stored_report)
        if stored_report.get('available'):
            assert stored_report['check_to_stop_ns']==111 and stored_report['stop_sha256']==hashlib.sha256(stop).hexdigest()
            assert path.stat().st_mode&0o777==0o600
            if phase=='panel':assert stored_report['fields_by_position']==['bounds'] and '1280' not in path.read_text()
        assert stop==test_guard.stop_file.read_bytes()
        print(json.dumps(dict(synthetic=True,case=phase,expected=expected,actual=stored_report['branch'],stop_unchanged=True,elapsed_ms=round(elapsed_s*1000,3))))
run('idle','IDLE_SHORT')
run('panel','PANELS_MISMATCH')
for kind in ['nan','record_failure','query_exception','stale','cross_batch','branch_mismatch','missing_snapshot','target_alive','missing_drain','failed_drain','stop_review_error','closed_tail_error','no_worker','write_failure','slow_format','slow_write','slow_link','slow_after_link']:
    run(kind,'UNKNOWN')
