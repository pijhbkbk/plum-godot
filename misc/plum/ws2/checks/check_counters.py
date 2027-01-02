#!/usr/bin/env python3
"""Run with python3 -IB check_counters.py <patched rendering_context_driver_metal.cpp>.

Compile only the verified SurfaceLayer counter and queue excerpts with C++17
stubs. This omits Metal, AppKit, resize and GPU work. See Godot-LICENSE.txt.
"""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import tempfile

# Refuse to compile arbitrary source text. These identify this file only.
KNOWN_FILES = {
    "ce1c021e5f334ddd158da221dc8f9d34f9f48ccc44abec22e73b3bd745451690": "B+diag",
    "cb9210bea5668ebbd05b5a5c32abacbbabb9d2f1e245b608b7e4ed9aaa62393a": "C+diag",
}

STUB = r"""
#include <cstdio>
#include <cstdint>
#include <vector>
#include <cassert>
using std::uint32_t;
struct Size2i { Size2i(int = 0, int = 0) {} };
namespace MTL { struct Drawable {}; }
namespace CA { using MetalDrawable = MTL::Drawable; }
namespace RDD { using FramebufferID = void *; }
namespace DisplayServerEnums { constexpr int VSYNC_DISABLED = 0; }
namespace MTL3 {
struct MDCommandBuffer {
    MDCommandBuffer *get_command_buffer() { return this; }
    void presentDrawableAfterMinimumDuration(MTL::Drawable *d, int t) {
        assert(d && t == 11);
        sync++;
    }
    void presentDrawable(MTL::Drawable *d) { assert(d); immediate++; }
    int sync = 0, immediate = 0;
};
}
struct MDFrameBufferLayer {
    Size2i size;
    MTL::Drawable draw;
    bool cached = false, fail = false;
    int lookups = 0;
    void reset() { cached = false; }
    bool has_texture(int idx) const { assert(idx == 0); return cached; }
    CA::MetalDrawable *get_drawable() {
        lookups++;
        if (fail) { return nullptr; }
        cached = true;
        return &draw;
    }
};
struct Layer { void release() {} };
struct SurfaceLayer {
    Layer stub;
    Layer *layer = &stub;
    std::vector<MDFrameBufferLayer> frame_buffers{3};
    int width = 2, height = 1, vsync_mode = 1, present_minimum_duration = 11;
"""

EXERCISE = r"""
};
int main() {
    SurfaceLayer s;
    MTL3::MDCommandBuffer cmd;
    auto acquire = [&] { return static_cast<MDFrameBufferLayer *>(s.acquire_next_frame_buffer()); };
    s.present(&cmd);
    assert(!s.next_drawable());
    assert(acquire());
    acquire()->cached = true;
    acquire()->fail = true;
    assert(!acquire());
    s.present(&cmd);
    s.vsync_mode = 0;
    s.present(&cmd);
    s.present(&cmd);
    assert(cmd.sync == 1 && cmd.immediate == 1);
    // Destruct an independent unused surface while s is still alive.
    { SurfaceLayer idle; }
    auto *a = acquire();
    auto *b = acquire();
    b->cached = true;
    acquire()->fail = true;
    assert(s.next_drawable() == &a->draw);
    assert(s.next_drawable() == &b->draw);
    assert(!s.next_drawable());
    for (const auto &fb : s.frame_buffers) {
        assert(fb.lookups == 2 && !fb.cached);
    }
    assert(acquire()); // One queued frame at destruction.
}
"""

EXPECTED = (
    b"PLUM_WS2_SURFACE acquired=0 acquire_full=0 present_calls=0 present_empty=0 "
    b"present_uncached=0 present_nil=0 present_encoded=0 next_calls=0 next_empty=0 "
    b"next_uncached=0 next_nil=0 pending=0\n"
    b"PLUM_WS2_SURFACE acquired=7 acquire_full=1 present_calls=4 present_empty=1 "
    b"present_uncached=2 present_nil=1 present_encoded=2 next_calls=4 next_empty=1 "
    b"next_uncached=2 next_nil=1 pending=1\n"
)


def extract(source):
    begin = source.index(" SurfaceLayer final :")
    members = source[source.index("\tuint32_t rear = -1;", begin):source.index("public:", begin)]
    destructor = source[source.index("\t~SurfaceLayer()", begin):source.index("\tError resize(", begin)]
    queue = source[source.index("\tRDD::FramebufferID acquire_next_frame_buffer()", begin):
                   source.index("\tAPI_AVAILABLE(", begin)]
    return STUB + members + (destructor + queue).replace(" override", "") + EXERCISE


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("patched_source", type=Path)
    args = parser.parse_args()
    data = args.patched_source.read_bytes()
    label = KNOWN_FILES.get(hashlib.sha256(data).hexdigest())
    if label is None:
        parser.error("expected the exact B+diag or C+diag source file")
    compiler = shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        parser.error("requires clang++ or g++ with C++17 support")
    with tempfile.TemporaryDirectory(prefix="ws2-counters-") as tmp:
        root = Path(tmp).resolve()
        (root / "stub.cpp").write_text(extract(data.decode("utf-8")), encoding="utf-8")
        for enabled in (1, 0):
            binary = "test" + str(enabled)
            subprocess.run([compiler, "-std=c++17", "-Wall", "-Wextra", "-Wformat=2", "-Werror", "-UTARGET_OS_OSX",
                            "-DTARGET_OS_OSX=" + str(enabled), "stub.cpp", "-o", binary],
                           cwd=root, check=True, timeout=90)
            result = subprocess.run([str(root / binary)], cwd=root, check=True,
                                    capture_output=True, timeout=10)
            if result.stdout or result.stderr != (EXPECTED if enabled else b""):
                raise SystemExit("FAIL unexpected counter output: %r" % ((result.stdout, result.stderr),))
            print(f"PASS {label} SurfaceLayer C++17 stub TARGET_OS_OSX={enabled} "
                  f"lines={len(result.stderr.splitlines())}")


if __name__ == "__main__":
    main()
