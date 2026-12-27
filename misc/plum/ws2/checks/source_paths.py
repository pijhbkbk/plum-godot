#!/usr/bin/env python3
"""Read-only static references in the B source, repro project and Mac SDK.
Usage: python3 -IB source_paths.py KIT B [MACOS_SDK_DIRECTORY]
"""
from pathlib import Path
import hashlib, json, sys

def collect(root, queries):
    file_evidence={}
    for path, tokens in queries.items():
        raw=(root/path).read_bytes()
        lines=raw.decode('utf-8').splitlines()
        hits={}
        for token in tokens:
            found=[n for n,line in enumerate(lines,1) if token in line]
            if not found: raise ValueError((path,token))
            hits[token]=found
        file_evidence[path]={'sha256':hashlib.sha256(raw).hexdigest(), 'lines':hits}
    return file_evidence

if len(sys.argv) not in (3,4): raise SystemExit(__doc__)
kit_root,baseline_root=map(Path,sys.argv[1:3])
report={'source_scope':'B static, no engine process','tree_reference':'2713ac9e286d450cfe4f98dbdda7b829579c2895'}
report['B']=collect(baseline_root,{
 'platform/macos/display_server_macos.mm':['void DisplayServerMacOS::window_resize','display_max_scale;', 'void DisplayServerMacOS::window_destroy', 'window_set_taskbar_progress_', 'setContentView:dock_progress','[NSApp.dockTile display]', 'setApplicationIconImage:', 'DisplayServerMacOS::~DisplayServerMacOS()'],
 'platform/macos/godot_progress_view.mm':['drawRect:', 'applicationIconImage', 'pr_offset +='],
 'platform/macos/godot_progress_view.h':['GodotProgressView : NSView'],
 'platform/macos/godot_window_delegate.mm':['windowWillClose:', 'ds->window_destroy', 'windowDidChangeBackingProperties:', 'WINDOW_EVENT_DPI_CHANGE', 'layer.contentsScale = scale', 'ds->window_resize'],
 'platform/macos/os_macos.mm':['ds_mac->_process_events(false)'],
 'platform/macos/detect.py':['-mmacosx-version-min=13.0','-fobjc-arc'],
 'editor/gui/progress_dialog.cpp':['set_taskbar_progress_'],
 'scene/main/window.cpp':['Window::set_taskbar_progress_', 'window_set_taskbar_progress_'],
 'scene/main/node.h':['#define ERR_MAIN_THREAD_GUARD ' ,'#define ERR_MAIN_THREAD_GUARD'],
 'servers/display/display_server.cpp':['window_set_taskbar_progress_state','BIND_ENUM_CONSTANT(DisplayServerEnums::PROGRESS_STATE_'],
 'servers/display/display_server_enums.h':['VSYNC_ENABLED','PROGRESS_STATE_'],
 'drivers/metal/rendering_context_driver_metal.cpp':['class API_AVAILABLE','bool has_texture','get_drawable()', 'layer->nextDrawable()', 'CA::Transaction::begin()', 'CA::Transaction::commit()', 'frame_buffers.resize', 'Error resize(', 'setMaximumDrawableCount(', 'setDisplaySyncEnabled(', 'RenderingContextDriverMetal::surface_destroy','memdelete(surface);','~SurfaceLayer()', 'RenderingContextDriverMetal::surface_set_size', 'RenderingContextDriverMetal::surface_set_vsync_mode'],
 'drivers/metal/rendering_context_driver_metal.h':['virtual ~Surface()', 'next_drawable()'],
 'drivers/metal/rendering_device_driver_metal.cpp':['surface->resize(', 'metal_surface->acquire_next_frame_buffer()'],
 'drivers/metal/rendering_device_driver_metal3.cpp':['if (!p_cmd_buffers.size() && p_swap_chains.size())','surface->present(cmd)', 'cmd->commit()', 'return p_cmd_fence ? OK : intermediate.wait()'],
 'servers/rendering/rendering_device.cpp':['_get_swap_chain_desired_count', 'return MAX(2U, uint32_t(GLOBAL_GET_CACHED','driver->swap_chain_resize','_flush_and_stall_for_all_frames()'],
 'servers/rendering/rendering_server.cpp':['D_METHOD("get_current_rendering_driver_name")','D_METHOD("get_current_rendering_method")'],
 'servers/rendering/rendering_server_default.cpp':['void RenderingServerDefault::draw(', 'command_queue.push(this, &RenderingServerDefault::_draw,','_draw(p_present, frame_step);'],
 'servers/rendering/rendering_context_driver.cpp':['void RenderingContextDriver::window_destroy', 'surface_destroy(surface)'],
 'thirdparty/metal-cpp/QuartzCore/CAMetalLayer.hpp':['_CA_PRIVATE_SEL(displaySyncEnabled)','_CA_PRIVATE_SEL(maximumDrawableCount)'],
 'thirdparty/metal-cpp/QuartzCore/CAPrivate.hpp':['"maximumDrawableCount"','"displaySyncEnabled"'],
 'core/config/project_settings.cpp':['rendering/rendering_device/vsync/swapchain_image_count'],
 'core/core_bind.cpp':['D_METHOD("get_cmdline_user_args")'],
 'core/os/os.h':['RENDER_THREAD_SAFE','RENDER_SEPARATE_THREAD'],
 'main/main.cpp':['void finalize_display()', 'finalize_display();','rendering_server->finish();','memdelete(display_server);','rendering/rendering_device/driver.macos','rendering/renderer/rendering_method','application/run/low_processor_mode','application/run/max_fps','display/window/dpi/allow_hidpi','display/window/size/viewport_','display/window/vsync/vsync_mode','rendering/driver/threads/thread_model']
})
report['kit_static_only']=collect(kit_root,{
 'repro/project.godot':['run/main_scene="res://probe.tscn"', 'run/low_processor_mode=false', 'run/max_fps=0', 'viewport_width=960','viewport_height=540','resizable=true','allow_hidpi=true','vsync_mode=1','rendering_method="mobile"', 'rendering_device/driver.macos="metal"', 'thread_model=1'],
 'repro/probe.tscn':['type="Node2D"', 'path="res://probe.gd"'],
 'repro/probe.gd':['OS.get_cmdline_user_args()', 'args.size() != 1', 'get_tree().quit(2)', 'const CASES := ["unused", "clear", "static", "repeat", "animated", "sweep"]','test_case != "unused"','set_taskbar_progress_value(', 'set_taskbar_progress_state(', 'step == 300:', 'step >= 300 and step < 3900:', 'step == 3900:', 'step == 3960:', 'get_tree().quit()']
})
if len(sys.argv)==4:
    sdk=Path(sys.argv[3])
    report['sdk']=sdk.name
    report['sdk_headers']=collect(sdk/'System/Library/Frameworks',{
        'QuartzCore.framework/Headers/CAMetalLayer.h':['@property NSUInteger maximumDrawableCount', 'API_AVAILABLE(macos(10.13.2)', '@property BOOL displaySyncEnabled','API_AVAILABLE(macos(10.13), macCatalyst','[2, 3]'],
        'AppKit.framework/Headers/NSView.h':['viewDidChangeBackingProperties','setFrameSize:', 'viewDidChangeEffectiveAppearance']
    })
else: report['sdk']='NOT_CHECKED'
print(json.dumps(report,sort_keys=True,indent=2))
