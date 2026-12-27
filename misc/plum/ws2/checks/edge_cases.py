#!/usr/bin/env python3
"""WS2 supplementary synthetic tests. No engine binary, Cocoa, Metal or repro invoked.
Requires the verified kit plus five source files from each B, C, B-D and C-D.
See Godot-LICENSE.txt in the WS2 kit for the source excerpts.
"""
from pathlib import Path
import ast, collections, hashlib, itertools, json, os, re, subprocess, sys, tempfile

DISPLAY = 'platform/macos/display_server_macos.mm'
VIEW = 'platform/macos/godot_progress_view.mm'
DELEGATE = 'platform/macos/godot_window_delegate.mm'
METAL = 'drivers/metal/rendering_context_driver_metal.cpp'
KNOWN_DIAG = {
    'B-D': {VIEW:'4eb3a6465f3d4cceeeb7a7f2e47601759edff457bb623ecf727d6c6bf9d77532',
            DISPLAY:'688a10b20221d769bc52dd61ca480861982d409dd75754b13b466a09727bebd4',
            METAL:'ce1c021e5f334ddd158da221dc8f9d34f9f48ccc44abec22e73b3bd745451690'},
    'C-D': {VIEW:'59797b7a61349eb524285a7e194522cf802e94c2fd1c902fd5ded7a38cbc4145',
            DISPLAY:'db52654901e960ba3be7563b3d6a3e8f638ada0c211820ea4d8ec061f64ff9eb',
            METAL:'cb9210bea5668ebbd05b5a5c32abacbbabb9d2f1e245b608b7e4ed9aaa62393a'}
}
def require(ok, label):
    if not ok: raise ValueError(label)

def checked(path, expected):
    raw = path.read_bytes()
    require(hashlib.sha256(raw).hexdigest()==expected, 'wrong digest '+path.name)
    return raw.decode('utf-8')

def span(s,a,b):
    i=s.index(a)
    return s[i:s.index(b, i+len(a))]

def ordered(s,*parts):
    i=0
    for p in parts:
        i=s.index(p,i)+len(p)

def structure(src):
    b,c=src['B'],src['C']
    pump=span(c[DISPLAY],'void DisplayServerMacOS::_process_events','void DisplayServerMacOS::force_process')
    ordered(pump, 'ERR_FAIL_COND(!Thread::is_main_thread());','_process_key_events();',
            'flush_buffered_events();', '_THREAD_SAFE_LOCK_', 'if (dock_progress && [dock_progress needsDockDisplay])',
            'dock_progress.needsDisplay = true;', '[NSApp.dockTile display];', '_THREAD_SAFE_UNLOCK_')
    require(c[DISPLAY].count('[NSApp setApplicationIconImage:')==3, 'icon count')
    for image in ['icon','nsimg','nil']:
        require(re.search(r'\[NSApp setApplicationIconImage:'+image+r'\];\s*\[dock_progress invalidateDockDisplay\];',c[DISPLAY]),image)
    require(c[VIEW].count('pr_dirty = NO;')==1,'single consume')
    require(c[VIEW].split('// Icon draw.')[1]==b[VIEW].split('// Icon draw.')[1],'icon and paint unchanged')
    ordered(c[VIEW],'setFrameSize:(NSSize)newSize','!NSEqualSizes','[super setFrameSize:newSize]','if (changed)', 'pr_dirty = YES;',
            'viewDidChangeBackingProperties','[super viewDidChangeBackingProperties]','pr_dirty = YES;',
            'viewDidChangeEffectiveAppearance','@available(macOS 10.14','[super viewDidChangeEffectiveAppearance]','pr_dirty = YES;',
            'drawRect:', 'pr_dirty = NO;', '// Icon draw.', 'applicationIconImage')
    old, new='if (layer) {','if (layer && layer.contentsScale != scale) {'
    require(c[DELEGATE].count(new)==2 and c[DELEGATE].replace(new,old)==b[DELEGATE], 'only delegate writes gated')
    ordered(c[DELEGATE],'- (void)windowDidChangeBackingProperties:', 'if (new_scale_factor != old_scale_factor)',
            'wd.size.width =', 'wd.size.height =', 'WINDOW_EVENT_DPI_CHANGE', 'CALayer *layer =', new,
            'layer.contentsScale = scale;', '[self windowDidResize:notification];',
            '- (void)windowDidResize:', 'wd.size.width =','wd.size.height =', 'CALayer *layer =', new,
            'layer.contentsScale = scale;', 'ds->window_resize(', 'wd.rect_changed_callback.call')
    start='p_desired_framebuffer_count = MIN(3U,'
    end='frame_buffers.resize(p_desired_framebuffer_count);'
    require(b[METAL].split(start)[0]==c[METAL].split(start)[0] and b[METAL].split(end,1)[1]==c[METAL].split(end,1)[1],
            'outside resize unchanged')
    ordered(c[METAL],'if (width == 0 || height == 0)', 'return ERR_SKIP;', 'CA::Transaction::begin();',
            'CGSizeEqualToSize(', 'layer->setDrawableSize(',start,'#if TARGET_OS_OSX','layer->maximumDrawableCount()',
            'layer->displaySyncEnabled()',end,'frame_buffers[i] = MDFrameBufferLayer(layer);','if (hdr_output)',
            'CA::Transaction::commit();', 'return OK;')
    for raw,diag in [('B','B-D'),('C','C-D')]:
        for n in [DISPLAY, VIEW, METAL]:
            # The two diagnostic patches must be insertion only.
            it = iter(src[diag][n].splitlines())
            require(all(line in it for line in src[raw][n].splitlines()), 'diagnostic reordered '+n)
            require('PLUM_WS2_' not in src[raw][n] and 'plum_ws2_' not in src[raw][n], 'production counter')
        ordered(src[diag][DISPLAY], 'ERR_FAIL_COND(!Thread::is_main_thread());\n\t++plum_ws2_pumps;',
                '++plum_ws2_requests;', '[NSApp.dockTile display];', '~DisplayServerMacOS()', 'PLUM_WS2_DOCK',
                '// Destroy all status indicators.')
        ordered(src[diag][METAL], '~SurfaceLayer()', 'layer->release();','layer = nullptr;', 'PLUM_WS2_SURFACE', 'Error resize(')

# Each entry specifies action, C request flag, and whether AppKit is simulated
# to draw on request. "system" directly calls draw and does not enter pump.
DOCK=[
    ('absent',0,0),('create_defer',1,0),('retry_defer',1,0),('first',1,1),('hidden_value',0,1),
    ('system',0,1),('system_change',0,1),('after_system_change',1,1),('same',0,1),
    ('value_during_draw',1,1),('after_value',1,1),('same_during_draw',1,1),('after_same',0,1),
    ('icon_during_draw',1,1),('after_icon',1,1),('pause',1,1),('pause_same',0,1),
    ('error',1,1),('error_value',1,1),('clear',1,1),('clear_same',0,1),('animate',1,1),('animate_same',1,1),
    ('animate_defer',1,0),('animate_retry',1,1),('clear_defer',1,0),('clear_retry',1,1),
    ('hidden_after_clear',0,1),('external_icon',1,1),('external_stable',0,1)
]
DOCK_CPP=r"""
#include <atomic>
#include <string>
#include <iostream>
#define YES true
#define NO false
namespace DisplayServerEnums {
enum ProgressState { PROGRESS_STATE_NOPROGRESS, PROGRESS_STATE_INDETERMINATE, PROGRESS_STATE_NORMAL, PROGRESS_STATE_ERROR, PROGRESS_STATE_PAUSED };
}
using namespace DisplayServerEnums;
@COUNTERS@
struct View {
    ProgressState pr_state;
    float pr_value=0,pr_offset=0;
    bool pr_dirty=false, needsDisplay=false;
    View() { @INIT@ }
    void state(ProgressState state) { @STATE@ }
    void value(float value) { @VALUE@ }
    void icon() { @ICON@ }
    bool needs() { @NEEDS@ }
    void draw(const std::string& key) {
        @DRAW@
        if (key=="system_change") state(PROGRESS_STATE_NORMAL);
        if (key=="value_during_draw") { value(0.5f); value(0.75f); }
        if (key=="same_during_draw") value(0.25f);
        if (key=="icon_during_draw") icon();
        @LATE@
    }
};
struct Host {
    View view;
    View *dock_progress=nullptr;
    ~Host() { @SUMMARY@ }
    void step(const std::string& key, bool accepted) {
        if (key=="create_defer") dock_progress=&view;
        if (key=="hidden_value" || key=="same" || key=="same_during_draw") view.value(0.25f);
        if (key=="value_during_draw") view.value(0.125f);
        if (key=="icon_during_draw" || key=="external_icon") view.icon();
        if (key=="pause" || key=="pause_same") view.state(PROGRESS_STATE_PAUSED);
        if (key=="error") view.state(PROGRESS_STATE_ERROR);
        if (key=="error_value") view.value(0.75f);
        if (key=="clear" || key=="clear_same" || key=="clear_defer") view.state(PROGRESS_STATE_NOPROGRESS);
        if (key=="animate" || key=="animate_same") view.state(PROGRESS_STATE_INDETERMINATE);
        if (key=="system" || key=="system_change") {
            view.draw(key);
        } else {
            @PUMP@
            @REQUEST@
        }
        std::cout<<"D "<<key<<" "<<plum_ws2_pumps<<" "<<plum_ws2_requests<<" "<<plum_ws2_dock_draws.load()<<"\n";
    }
};
"""
def dock_code(s,mutate):
    view_source=s[VIEW]
    display_source=s[DISPLAY]
    is_candidate='needsDockDisplay' in view_source
    method_body=lambda tok:span(view_source,tok,'\n}').split('{',1)[1]
    draw=span(view_source,'- (void)drawRect:', '[[NSGraphicsContext').split('{',1)[1]
    request=span(display_source,'if (dock_progress &&' if is_candidate else 'if (dock_progress) {','_THREAD_SAFE_UNLOCK_')
    counter=span(display_source,'static unsigned long long plum_ws2_pumps =','\n\n')
    counter+='\n'+span(view_source,'std::atomic<unsigned long long> plum_ws2_dock_draws','\n')
    substitutions={
        'COUNTERS':counter,'INIT':span(view_source,'pr_state = DisplayServerEnums::', 'return self;'),
        'STATE':method_body('- (void)setState:'),'VALUE':method_body('- (void)setValue:'),
        'ICON':method_body('- (void)invalidateDockDisplay') if is_candidate else '',
        'NEEDS':method_body('- (BOOL)needsDockDisplay') if is_candidate else 'return true;',
        'DRAW':draw.replace('pr_dirty = NO;','') if mutate else draw,
        'LATE':'pr_dirty = NO;' if mutate else '',
        'SUMMARY':span(display_source,'std::fprintf(stderr, "PLUM_WS2_DOCK','\n'),
        'PUMP':span(display_source,'++plum_ws2_pumps;', '\n'),
        'REQUEST':request.replace('[dock_progress needsDockDisplay]','dock_progress->needs()')
                         .replace('dock_progress.needsDisplay','dock_progress->needsDisplay')
                         .replace('[NSApp.dockTile display];','if (accepted) view.draw(key);')
    }
    code=DOCK_CPP
    for k,val in substitutions.items(): code=code.replace('@'+k+'@',val)
    return code

def dock_expected(candidate):
    pump_count=request_count=draw_count=0
    rows=[]
    for key,flag,accepted in DOCK:
        if key in ('system','system_change'):
            draw_count+=1
        else:
            pump_count+=1
            if flag or (not candidate and key!='absent'):
                request_count+=1
                draw_count+=accepted
        rows.append(f'D {key} {pump_count} {request_count} {draw_count}')
    return rows, f'PLUM_WS2_DOCK pumps={pump_count} requests={request_count} draws={draw_count}'

# U = drawable not cached yet, C = cached, F = not cached and nil.
# P and I consume via present at sync/direct. N consumes via next_drawable.
MAIN=r"""
int main() {
    {
        Host host;
        std::string key;
        int accepted;
        while (std::cin>>key && key!="END") {
            std::cin>>accepted;
            host.step(key,accepted!=0);
        }
    }
    unsigned cap;
    std::string sequence;
    while (std::cin>>cap>>sequence) {
        SurfaceLayer surface;
        surface.frame_buffers.resize(cap);
        MTL3::MDCommandBuffer cmd;
        unsigned accepted=0, next_non_nil=0;
        for (const auto op: sequence) {
            if (op=='N') { next_non_nil+=surface.next_drawable()!=nullptr; }
            else if (op=='P'||op=='I') { surface.vsync_mode=(op=='P'); surface.present(&cmd); }
            else {
                auto *buf=static_cast<MDFrameBufferLayer *>(surface.acquire_next_frame_buffer());
                if (buf) { ++accepted; buf->cached=op=='C'; buf->fail=op=='F'; }
            }
        }
        unsigned lookups=0;
        for (const auto& fb:surface.frame_buffers) lookups+=fb.lookups;
        std::cout<<"Q "<<accepted<<" "<<cmd.sync<<" "<<cmd.immediate<<" "<<next_non_nil<<" "<<lookups<<"\n";
    }
}
"""
def queues():
    yield 0,'PNCUN'
    yield 3,'IPN'
    for cap in (2,3):
        for entries in itertools.product('UCF',repeat=cap):
            for deq in range(cap+1):
                for ops in ['PPP','III','NNN','NIP']:
                    yield cap, 'PN'+ops+''.join(entries)+'U'+ops[:deq]
    for cap in (2,3):
        yield cap, 'U'*cap+'UFPCNIFPNCIFU'*20

def oracle(cap,ops):
    fifo=collections.deque()
    counts=dict.fromkeys(('acquired acquire_full present_calls present_empty present_uncached present_nil '
                          'present_encoded next_calls next_empty next_uncached next_nil pending').split(),0)
    next_good=sync=direct=lookups=0
    for op in ops:
        if op in 'UCF':
            if len(fifo)==cap: counts['acquire_full']+=1
            else:
                fifo.append(op)
                counts['acquired']+=1
            continue
        kind='next' if op=='N' else 'present'
        counts[kind+'_calls']+=1
        if not fifo:
            counts[kind+'_empty']+=1
            continue
        first=fifo.popleft()
        lookups+=1
        if first!='C': counts[kind+'_uncached']+=1
        if first=='F': counts[kind+'_nil']+=1
        elif op=='N': next_good+=1
        else:
            sync+=(op=='P')
            direct+=(op=='I')
            counts['present_encoded']+=1
    counts['pending']=len(fifo)
    require(counts['acquired']==lookups+counts['pending'],'oracle pending')
    require(counts['present_encoded']+counts['present_nil']==counts['present_calls']-counts['present_empty'],'oracle emitted')
    return f"Q {counts['acquired']} {sync} {direct} {next_good} {lookups}",'PLUM_WS2_SURFACE '+' '.join(f'{k}={v}' for k,v in counts.items())

def queue_code(src,prefix,mutate):
    surface=span(src,' SurfaceLayer final :','class API_AVAILABLE')
    body=span(surface,'\tuint32_t rear = -1;', 'public:')+span(surface,'\t~SurfaceLayer()', '\tError resize(')
    body+=span(surface,'\tRDD::FramebufferID acquire_next_frame_buffer()', '\tAPI_AVAILABLE(')
    if mutate: body=body.replace('ws2.next_nil += drawable == nullptr;', '')
    return prefix+body.replace(' override','')+'\n};\n'

def verify():
    if len(sys.argv)!=6: raise SystemExit('usage: edge_cases.py KIT B C B-D C-D')
    kit_root,*roots=map(Path,sys.argv[1:])
    infile=json.loads(checked(kit_root/'inputs.json','5f3a4fa67508740ea471af372bbf6166687f269357c705574f649108f03c0e84'))
    counter=checked(kit_root/'checks/check_counters.py','16ae9373138a5a2b16d46957404d6895dd6e0502eb37280be6b98ae114dfbc61')
    stubs=[ast.literal_eval(n.value) for n in ast.parse(counter).body if isinstance(n,ast.Assign)
           and isinstance(n.targets[0],ast.Name) and n.targets[0].id=='STUB']
    require(len(stubs)==1, 'select stub')
    src={}
    hashes={}
    for tag,root in zip(['B','C','B-D','C-D'],roots):
        hashes[tag]={name:data['sha256'] for name,data in infile[tag[0]].items()}
        hashes[tag].update(KNOWN_DIAG.get(tag,{}))
        src[tag]={n:checked(root/n,h) for n,h in hashes[tag].items()}
    structure(src)
    tests=list(queues())
    require(len(set(tests))==len(tests)==544, 'distinct queue test count')
    oracle_rows=[oracle(*case) for case in tests]
    raw=''.join(f'{key} {accepted}\n' for key,_,accepted in DOCK)+'END\n'
    raw+=''.join(f'{cap} {ops}\n' for cap,ops in tests)
    outputs={'kind':'SYNTHETIC','engine_started':False,'hashes':hashes,'structure':'PASS','results':[]}
    base=Path(os.environ['TMPDIR']).resolve(strict=True)
    require(base.is_dir() and os.access(base,os.W_OK), 'explicit scratch directory required')
    for tag,osx,mutation in [('B-D',1,''),('C-D',1,''),('B-D',0,''),('C-D',0,''),
                            ('C-D',1,'late-clear'),('C-D',1,'omit-next-nil')]:
        source=dock_code(src[tag],mutation=='late-clear')+queue_code(src[tag][METAL],stubs[0],mutation=='omit-next-nil')+MAIN
        flags=['-std=c++17','-Wall','-Wextra','-Wformat=2','-Werror','-UNDEBUG','-UTARGET_OS_OSX',f'-DTARGET_OS_OSX={osx}']
        with tempfile.TemporaryDirectory(dir=base) as tmp:
            scratch_path=Path(tmp)
            (scratch_path/'callbacks.cpp').write_text(source)
            subprocess.run(['c++',*flags,'callbacks.cpp','-o','callbacks'],cwd=scratch_path,check=True,timeout=90)
            result=subprocess.run(['./callbacks'],cwd=scratch_path,check=True,input=raw,text=True,capture_output=True,timeout=10)
        out=result.stdout.splitlines()
        err=result.stderr.splitlines()
        expected_dock_rows,expected_dock_summary=dock_expected(tag=='C-D')
        require(len(out)==len(expected_dock_rows)+len(tests) and len(err)==1+osx*len(tests), 'missing or extra records')
        queue_rows=out[len(expected_dock_rows):]
        dock_rows=out[:len(expected_dock_rows)]
        require(queue_rows==[pair[0] for pair in oracle_rows], 'queue behavior')
        queue_summaries=err[1:]
        dock_diff=[dict(want=a,got=b) for a,b in zip(expected_dock_rows+[expected_dock_summary],dock_rows+[err[0]]) if a!=b]
        queue_diff=[dict(case=tests[i],want=oracle_rows[i][1],got=line) for i,line in enumerate(queue_summaries) if oracle_rows[i][1]!=line]
        if mutation=='late-clear':
            require(dock_diff and dock_diff[0]['want'].startswith('D after_system_change ') and not queue_diff,'late-clear not detected')
        elif mutation=='omit-next-nil':
            require(queue_diff and 'next_nil=0 ' in queue_diff[0]['got'] and not dock_diff, 'counter fault not detected')
        else:
            require(not dock_diff and not queue_diff, ('trace mismatches',dock_diff[:1],queue_diff[:1]))
        record={'tree':tag, 'osx':osx, 'mode':mutation or 'actual_excerpts','verdict':'DETECTED' if mutation else 'PASS',
                'source_excerpt_stub_sha256':hashlib.sha256(source.encode()).hexdigest(),
                'flags':flags,'dock_differences':len(dock_diff),'queue_differences':len(queue_diff),
                'first_difference':(dock_diff+queue_diff or [None])[0],
                'queue_behavior_checked':len(tests),'surface_counter_lines':len(queue_summaries),'dock_actions':len(expected_dock_rows),
                'dock_aggregate':{'want':expected_dock_summary,'got':err[0]},
                'synthetic_output_sha256':hashlib.sha256((result.stdout+'\0'+result.stderr).encode()).hexdigest()}
        if not mutation and osx:
            record['dock_trace']=[dict(want=a,got=b) for a,b in zip(expected_dock_rows,dock_rows)]
            # Per-case results are represented by an exact digest over length-delimited lines.
            for which,expected,actual in [('behavior',[x[0] for x in oracle_rows],queue_rows),('summary',[x[1] for x in oracle_rows],queue_summaries)]:
                record[which+'_trace']={name:hashlib.sha256(('\n'.join(seq)+'\n').encode()).hexdigest()
                                        for name,seq in [('want',expected),('got',actual)]}
        if not mutation:
            record['case_key']='capacity,ops,q_want,q_got,summary_want,summary_got'
            record['queue_trace']=[
                [cap,ops,oracle_rows[i][0],queue_rows[i],oracle_rows[i][1] if osx else '',queue_summaries[i] if osx else '']
                for i,(cap,ops) in enumerate(tests)]
        outputs['results'].append(record)
    print(json.dumps(outputs,sort_keys=True,indent=2))

if __name__=='__main__': verify()
