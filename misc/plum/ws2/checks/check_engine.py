"""Use run_offline.py to stage the three review patches. Read five pinned files from the specified unmodified Plum R4 tree.
Apply patches only to temporary copies. Run extracted decisions against fake APIs."""
from pathlib import Path
import hashlib
import itertools
import json
import re
import shutil
import subprocess
import sys
import tempfile

KIT = Path(__file__).resolve().parents[1]
SOURCE_MANIFEST = json.loads((KIT / 'inputs.json').read_text())
ENGINE_PATCHES = sorted((KIT / 'patches').glob('*.patch'))
DOCK_COUNTER_PATCH = KIT / 'diagnostics/B/dock-counters.patch'
METAL_COUNTER_PATCH = KIT / 'diagnostics/B/metal-counters.patch'
METAL_SOURCE = 'drivers/metal/rendering_context_driver_metal.cpp'
MACOS_DIRECTORY = 'platform/macos/'


def require(ok, msg):
    if not ok:
        raise ValueError(msg)


def run(cwd, *args):
    return subprocess.run(args, cwd=cwd, check=True, stdout=subprocess.PIPE, text=True).stdout


def verify(root, label):
    for relative_path, metadata in SOURCE_MANIFEST[label].items():
        source_path = root / relative_path
        require(source_path.is_file() and not source_path.is_symlink() and
                hashlib.sha256(source_path.read_bytes()).hexdigest() == metadata['sha256'], f'{label} mismatch {relative_path}')


def patch(tmp, patch_path, reverse=False, *, arm="B"):
    if arm == "C":
        patch_path = KIT / "diagnostics" / arm / patch_path.name
    args = ['git', 'apply', '--whitespace=error']
    if patch_path.parent.name in ('B', 'C'):
        args.append('--unidiff-zero')
    if reverse:
        args.append('--reverse')
    run(tmp, *args, '--check', str(patch_path))
    run(tmp, *args, str(patch_path))


def extract(source, start_marker, end_marker):
    start = source.index(start_marker)
    return source[start:source.index(end_marker, start + len(start_marker))]


def decisions(tmp, candidate):
    def read(n):
        return (tmp / MACOS_DIRECTORY / n).read_text()
    view = read('godot_progress_view.mm')
    decl = read('godot_progress_view.h')
    display = read('display_server_macos.mm')
    delegate = read('godot_window_delegate.mm')
    resize = (tmp / METAL_SOURCE).read_text()
    init = extract(view, 'pr_state = DisplayServerEnums::', 'return self;')
    def method(t):
        return extract(view, t, '\n}').split('{', 1)[1]
    state, value = method('- (void)setState:'), method('- (void)setValue:')
    if candidate:
        require('BOOL pr_dirty;' in decl, 'dirty storage')
        needed = method('- (BOOL)needsDockDisplay')
        icon = method('- (void)invalidateDockDisplay')
        require(display.count('[dock_progress invalidateDockDisplay];') == 3, 'all icon paths')
        require('if (dock_progress && [dock_progress needsDockDisplay]) {' in display, 'pump')
        for code in ['- (void)viewDidChangeBackingProperties', '- (void)viewDidChangeEffectiveAppearance',
                     '- (void)setFrameSize:']:
            require('pr_dirty = YES;' in method(code), code)
        clear = extract(view, '- (void)drawRect:', '// Icon draw.').split('{', 1)[1]
    else:
        require('if (dock_progress) {' in display, 'old pump')
        needed, icon, clear = 'return true;', '', ''
    require(display.count('[NSApp.dockTile display];') == 1, 'single display site')
    pattern = r'if \((layer(?: && layer\.contentsScale != scale)?)\) \{\s+layer.contentsScale = scale;'
    cond = re.findall(pattern, delegate)
    require(len(cond) == 2 and cond[0] == cond[1], 'both scale branches')
    frag = extract(resize, 'p_desired_framebuffer_count = MIN(3U,', 'frame_buffers.resize(')
    return '''
namespace DisplayServerEnums {
enum ProgressState {PROGRESS_STATE_NOPROGRESS, PROGRESS_STATE_NORMAL, PROGRESS_STATE_INDETERMINATE, PROGRESS_STATE_PAUSED, PROGRESS_STATE_ERROR};
enum V {VSYNC_MAILBOX, VSYNC_ADAPTIVE, VSYNC_ENABLED, VSYNC_DISABLED};
}
using namespace DisplayServerEnums;
#define YES true
#define NO false
#define MIN(a,b) std::min((a),(b))
struct View {
    ProgressState pr_state; float pr_value = 0, pr_offset = 0; bool pr_dirty = false;
    View() { %s }
    void setState(ProgressState state) { %s }
    void setValue(float value) { %s }
    bool needs() { %s }
    void icon() { %s }
    void draw() { %s }
    int pump(int n) {
        int requests=0;
        for(int i=0; i<n; ++i) if(needs()) { ++requests; draw(); }
        return requests;
    }
};
struct Layer {
    bool sync; unsigned n; int nw=0, sw=0;
    unsigned maximumDrawableCount() const { return n; }
    void setMaximumDrawableCount(unsigned x) { ++nw; n=x; }
    bool displaySyncEnabled() const { return sync; }
    void setDisplaySyncEnabled(bool v) { ++sw; sync=v; }
};
void resize(Layer *layer, unsigned p_desired_framebuffer_count, V vsync_mode) {
    (void)vsync_mode;
%s
}
struct Backing {bool exists; double contentsScale; explicit operator bool() const {return exists;}};
bool change(Backing layer, float scale) {(void)scale; return static_cast<bool>(%s);}
''' % (init, state, value, needed, icon, clear, frag, cond[0])


CORE = r"""
int main() {
    View v;
    assert(v.needs() && v.needs()); // missed draw must retry
    v.draw();
    int hidden = v.pump(600);
    assert(hidden == (CANDIDATE ? 0 : 600));
    v.setValue(0.25f);
    assert(v.pr_value == 0.25f && v.pump(1) == (CANDIDATE ? 0 : 1));
    v.setState(PROGRESS_STATE_NORMAL);
    assert(v.pump(1)==1);
    int repeated=0;
    for(int i=0; i<600; ++i) {
        v.setValue(0.25f); v.setState(PROGRESS_STATE_NORMAL);
        repeated+=v.pump(1);
    }
    assert(repeated==(CANDIDATE ? 0 : 600));
    v.setValue(0.45f); v.setValue(0.5f);
    assert(v.pump(1)==1 && v.pr_value==0.5f);
    v.draw(); v.setValue(0.9f); // change after start of draw
    assert(v.needs());
    v.draw();
    for (auto s: {PROGRESS_STATE_PAUSED,PROGRESS_STATE_ERROR}) {
        v.setState(s); assert(v.pump(4)==(CANDIDATE ? 1 : 4));
        v.setValue(0.2f); assert(v.pump(1)==1);
        v.setValue(0.9f); assert(v.pump(1)==1);
    }
    v.setState(PROGRESS_STATE_INDETERMINATE);
    int moving=v.pump(600);
    assert(moving==600);
    v.setValue(0.625f);
    v.setState(PROGRESS_STATE_NORMAL);
    assert(v.pump(1)==1 && v.pr_value==0.625f);
    v.setState(PROGRESS_STATE_NOPROGRESS);
    int cleared=v.pump(600);
    assert(cleared==(CANDIDATE ? 1 : 600));
    v.icon();
    assert(v.pump(2)==(CANDIDATE ? 1 : 2));
    assert(!change({false,1.0},2.f) && change({true,1.0},2.f));
    assert(change({true,2.0},2.f)==!CANDIDATE);
    int scaleWrites=0;
    double current=1.0;
    for (int i=0;i<600;++i) if(change({true,current},2.f)) {current=2.0; ++scaleWrites;}
    assert(scaleWrites==(CANDIDATE ? 1 : 600));
    int cases=0;
    for(auto mode:{VSYNC_MAILBOX,VSYNC_ADAPTIVE,VSYNC_ENABLED,VSYNC_DISABLED})
    for(bool old:{false,true}) for(unsigned count:{2u,3u}) for(unsigned request:{2u,3u,4u}) {
        Layer l{old,count};
        resize(&l,request,mode);
        const bool desired=TARGET_OS_OSX ? mode!=VSYNC_DISABLED : old;
        const unsigned slots=std::min(3u,request);
        assert(l.sync==desired && l.n==slots);
        assert(l.nw==((CANDIDATE && TARGET_OS_OSX) ? int(count!=slots) : 1));
        assert(l.sw==(TARGET_OS_OSX ? (CANDIDATE ? int(old!=desired) : 1) : 0));
        ++cases;
    }
    Layer l{true,3u};
    for (int i=0;i<600;++i) resize(&l,3u,VSYNC_ENABLED);
    std::cout<<(CANDIDATE?"C":"B")<<" OSX="<<TARGET_OS_OSX<<" Dock(hidden,static,animated,clear)="
        <<hidden<<","<<repeated<<","<<moving<<","<<cleared<<" scaleWrites="<<scaleWrites
        <<" MetalCases="<<cases<<" sameCountWrites="<<l.nw<<" sameSyncWrites="<<l.sw<<"\n";
}
"""


def compile_test(tmp, candidate):
    source = '#include <algorithm>\n#include <cassert>\n#include <iostream>\n' + decisions(tmp, candidate) + CORE
    (tmp / 'test.cpp').write_text(source)
    for osx in (1, 0):
        run(tmp, 'c++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-UNDEBUG', '-UTARGET_OS_OSX',
            f'-DTARGET_OS_OSX={osx}', f'-DCANDIDATE={int(candidate)}', 'test.cpp', '-o', 'logic')
        print(run(tmp, str(tmp / 'logic')).strip())


def main(source):
    verify(source, 'B')
    require(len(ENGINE_PATCHES)==3, 'three patches')
    with tempfile.TemporaryDirectory(prefix='ws2-check-') as path:
        tmp=Path(path).resolve()
        run(tmp,'git','init','-q')
        for k in SOURCE_MANIFEST['B']:
            (tmp/k).parent.mkdir(parents=True,exist_ok=True)
            shutil.copyfile(source/k,tmp/k)
        compile_test(tmp,False)
        for n, order in enumerate(itertools.permutations(ENGINE_PATCHES)):
            for patch_path in order:
                patch(tmp,patch_path)
            verify(tmp,'C')
            if n==0:
                compile_test(tmp,True)
                patch(tmp,DOCK_COUNTER_PATCH,arm="C")
                patch(tmp,METAL_COUNTER_PATCH,arm="C")
                print(run(tmp,sys.executable,'-IB',str(KIT/'checks/check_counters.py'),str(tmp/METAL_SOURCE)).strip())
                patch(tmp,METAL_COUNTER_PATCH,True,arm="C")
                patch(tmp,DOCK_COUNTER_PATCH,True,arm="C")
                verify(tmp,'C')
            for patch_path in reversed(order):
                patch(tmp,patch_path,True)
            verify(tmp,'B')
        for patch_path in [*ENGINE_PATCHES,DOCK_COUNTER_PATCH,METAL_COUNTER_PATCH]:
            patch(tmp,patch_path)
            if patch_path==METAL_COUNTER_PATCH:
                print(run(tmp,sys.executable,'-IB',str(KIT/'checks/check_counters.py'),str(tmp/METAL_SOURCE)).strip())
            patch(tmp,patch_path,True)
            verify(tmp,'B')
        print('PASS all 6 patch orders, isolated reversals and B/C + diagnostic round trips')
        print('Source excerpts and stubs only. No AppKit, Metal or WindowServer execution.')


if __name__ == '__main__':
    main(Path(sys.argv[1]).resolve())
