"""Build the local interactive host using the firmware JS and UI engines."""
from pathlib import Path
import re, shutil, subprocess
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
REPO=ROOT.parent/'DeskTile_System'
OUT=ROOT/'build/interactive'
# Reuse the maintained framebuffer/font adapter, without running its static build.
prelude=(ROOT/'tools/renderer.py').read_text(encoding='utf-8').split('\nvs=subprocess')[0]
prelude=prelude.replace("OUT=ROOT/'build/renderer'", "OUT=ROOT/'build/interactive'")
exec(prelude, {'__file__':str(ROOT/'tools/renderer.py')})
(OUT/'adapter.h').write_text((OUT/'preview.cpp').read_text(encoding='utf-8').split('int wmain(')[0],encoding='utf-8')
shutil.copyfile(ROOT/'tools/interactive.cpp',OUT/'interactive.cpp')
for name in ('preview_shell.h','preview_settings.h'):
    shutil.copyfile(ROOT/'tools'/name,OUT/name)
# Use the device scan compositor. The desktop has no DMA cache to preload.
(OUT/'src/board').mkdir(parents=True,exist_ok=True)
shutil.copyfile(REPO/'src/board/ScanWindow.h',OUT/'src/board/ScanWindow.h')
scan=(REPO/'src/board/ScanWindow.cpp').read_text(encoding='utf-8')
scan=re.sub(r'(?:Cache_Start_DCache_Preload|__builtin_prefetch)\([^;]+\);','(void)0;',scan)
(OUT/'src/board/ScanWindow.cpp').write_text(scan,encoding='utf-8')
(OUT/'esp_attr.h').write_text('#pragma once\n#define IRAM_ATTR\n',encoding='utf-8')
(OUT/'rom').mkdir(exist_ok=True)
(OUT/'rom/cache.h').write_text('#pragma once\n',encoding='utf-8')
for part in ('system/DesktopGrid.h','system/DesktopEdit.h','system/DeskInitials.h',
             'system/ControlCenter.h','system/ControlCenterView.h','system/SettingsPaths.h',
             'system/SettingsCatalog.h','system/Navigation.h','system/ScreenCapture.h','system/PermissionDialogLayout.h','system/PermissionText.h',
             'system/SystemText.h','system/SystemPageText.h','system/StatusNotifications.h',
             'graphics/SystemSettingsPaint.h','graphics/StatusNotificationMasks.h','graphics/ControlIconMasks.h','graphics/DesktopEditIcons.h',
             'graphics/NavigationRaster.h','graphics/ListRaster.h','graphics/ListScroll.h','graphics/Scrollbar.h',
             'graphics/TextPreviewMask.h','graphics/ProgressIndicator.h','ui/Link.h',
             'system/StorageSettings.h','system/ApplicationDetailsLayout.h',
             'system/PermissionManagerView.h','system/PermissionIcons.h','package/PackageId.h'):
    (OUT/'src'/part).parent.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(REPO/'src'/part,OUT/'src'/part)
font_previews=(REPO/'src/graphics/WesternFontPreviewMasks.h').read_text(encoding='utf-8')
# Transport Sans is not part of the DevKit. Do not copy its two preview masks.
(OUT/'src/graphics/WesternFontPreviewMasks.h').write_text(
    '\n'.join(line for line in font_previews.splitlines()
              if not re.search(r'\bwesternPreview1_[01](?:Runs)?\b',line))+'\n',encoding='utf-8')
# Keep the firmware's list geometry and hint/press helpers together. The full
# controller also owns LCD DMA windows and persistent device configuration.
system=REPO/'src/system'
def between(file,start,end):
    source=(system/file).read_text(encoding='utf8')
    a=source.index(start)
    return source[a:source.index(end,a)]
scroll=(REPO/'src/graphics/ListScroll.h').read_text(encoding='utf-8')
inertia=between('DeskTileSystemApp.cpp','    const float oldVelocity =','    const int limit = scrollLimit(inertiaMode_);')
inertia=inertia[:inertia.index('    const float deceleration')]+\
    '    const float deceleration = horizontal_ ? 6000.0f : 2400.0f;\n'+inertia[inertia.index('    const float friction'):]
for source,target in {'scrollVelocity_':'velocity_','scrollPosition_':'position_',
                      'dtMs':'dt','maxValue':'std::max','minValue':'std::min'}.items():
    inertia=inertia.replace(source,target)
scroll=scroll.replace('class ListScroll','class SystemListScroll').replace('std::abs(velocity_)<20','std::abs(velocity_)<15')
scroll=scroll.replace('class SystemListScroll {','class SystemListScroll {\n    bool horizontal_;')
scroll=scroll.replace('public:\n    int offset()', 'public:\n    explicit SystemListScroll(bool horizontal=false):horizontal_(horizontal){}\n    int offset()')
scroll=scroll.replace('std::min<uint32_t>(32,now-frameAt_)','std::min<uint32_t>(horizontal_?160:40,now-frameAt_)')
scroll=scroll.replace('        const uint32_t elapsed=now-movedAt_;',
    '        if(before==offset_)return false;\n        const float limit=horizontal_?2400.0f:1800.0f;\n        const uint32_t elapsed=now-movedAt_;')
scroll=scroll.replace('std::max(-1800.0f,std::min(1800.0f,','std::max(-limit,std::min(limit,')
scroll=scroll.replace('if(tap||now-movedAt_>100)velocity_=0;',
    'if(tap||std::abs(velocity_)<40||now-movedAt_>80)velocity_=0;')
scroll=scroll.replace('position_+=velocity_*float(dt)/1000.0f;const int before=offset_;',inertia+'    const int before=offset_;')
scroll=scroll.replace('else velocity_*=std::exp(-float(dt)/240.0f);','')
scroll=scroll[scroll.index('class SystemListScroll'):]
(OUT/'system_list_scroll.h').write_text('namespace desktile::ui {\n'+scroll,encoding='utf8')
(OUT/'bar_layout.h').write_text('namespace desktile::settings_extra {\n'+between('SettingsExtras.h','using K=','inline void updateMark')+'}',encoding='utf8')
extras=(system/'SettingsExtras.h').read_text(encoding='utf8')
overview=extras[extras.index('struct RecentApp {'):extras.rindex('}')]
# DevKit installs preview projects. Keep the device layout and privacy link,
# omitting only its on-device installation row.
overview=overview.replace('sectionEnd()+2*76','sectionEnd()+76').replace('i<2;++i','i<1;++i')
(OUT/'apps_overview.h').write_text('#include "src/ui/Link.h"\nnamespace desktile::settings_extra {\n'+overview+'}',encoding='utf8')
storage=between('StorageSettings.cpp','    const Rect &primary=','    const auto storageRow=')
storage=storage.replace('configStore_.sdReady() && configStore_.sdTotalBytes()','totalBytes!=0')
storage=storage.replace('storageSdUsed_,total=configStore_.sdTotalBytes()','usedBytes,total=totalBytes')
storage=storage.replace('ui_support::kSettingsList.h','376')
storage=storage.replace('drawStorageBar(storage_settings::usageBar,used,total);',
    'ui::progressIndicator(canvas_,storage_settings::usageBar,std::max(double(used)/total,used?1.0/storage_settings::usageBar.w:0.0),ui::theme().raised,ui::theme().accent);')
(OUT/'storage_primary.h').write_text(
    '#include "src/graphics/ProgressIndicator.h"\n#include "src/system/StorageSettings.h"\n'
    'namespace desktile::storage_settings {\ninline void previewPrimary(Canvas& canvas_,uint64_t usedBytes,uint64_t totalBytes){\n'
    +storage+'}\n}',encoding='utf8')
layout=between('DeskTileSystemApp.h','    struct DeskList {','    } deskList_;')
group_bounds=between('AllApps.cpp','Rect DeskTileSystemApp::DeskList::groupBounds','int DeskTileSystemApp::DeskList::groupAt')
group_hit=between('AllApps.cpp','int DeskTileSystemApp::DeskList::groupAt','Rect DeskTileSystemApp::deskListControl')
layout=layout.replace('Rect groupBounds(int i)const;',group_bounds.replace('DeskTileSystemApp::DeskList::','').strip())
layout=layout.replace('int groupAt(int x,int y)const;',group_hit.replace('DeskTileSystemApp::DeskList::','').strip())
helpers=between('AllApps.cpp','constexpr ui::PopupMenuStyle menuStyle','\n}\n\nRect DeskTileSystemApp::deskAppsButton')
button=between('AllApps.cpp','Rect DeskTileSystemApp::deskAppsButton','void DeskTileSystemApp::recordDeskLaunch')
(OUT/'shell_layout.h').write_text(layout+'};\n'+helpers.replace("constexpr ui::PopupMenuStyle","static constexpr ui::PopupMenuStyle")+'\n'+button.replace('DeskTileSystemApp::',''),encoding='utf8')
# Expose the actual QuickJS ceiling only in the desktop adapter.
runner_header=OUT/'src/runtime/JavaScriptAppRunner.h'
runner_source=(REPO/'src/runtime/JavaScriptAppRunner.h').read_text(encoding='utf-8')
anchor='    dt_app_context contextHandle() const'
if runner_source.count(anchor)!=1:raise RuntimeError('Cannot find the JS runner preview hook')
runner_header.write_text(runner_source.replace(anchor,'    size_t previewHeapBytes() const { return memoryBudget_; }\n'+anchor),encoding='utf-8')
for name in ('preview_desktop.h','preview_files.h','preview_native.h','preview_storage.h','preview_config.h','preview_chrome.h','preview_network.h','preview_notifications.h','preview_toast.h','preview_icon_resources.h'):
    shutil.copyfile(ROOT/'tools'/name,OUT/name)
for folder in ('storage','crypto'):
    shutil.copytree(REPO/'src'/folder,OUT/'src'/folder,dirs_exist_ok=True)
for name in ('NotificationBanner.h','NotificationMotion.h','NotificationTime.h'):
    shutil.copyfile(REPO/'src/graphics'/name,OUT/'src/graphics'/name)
for name in ('AppFailureCode.h','SharedDataService.h','SharedDataService.cpp','CalendarDataService.h','CalendarAgendaService.h','CalendarAgendaIndex.h','LocaleService.h','LocaleService.cpp','SystemLanguage.h','NotificationQueue.h','FileService.h','FileService.cpp','TaskRuntime.h','Toast.h'):
    shutil.copyfile(REPO/'src/system'/name,OUT/'src/system'/name)
for name in ('KernelJsonMemory.h','KernelJsonApi.h','HttpClient.h','ExternalObject.h'):
    shutil.copyfile(REPO/'src/platform'/name,OUT/'src/platform'/name)
(OUT/'src/apps/calendar').mkdir(parents=True,exist_ok=True)
shutil.copyfile(REPO/'src/apps/calendar/CalendarSources.h',OUT/'src/apps/calendar/CalendarSources.h')
(OUT/'wear_levelling.h').write_text('#pragma once\nusing wl_handle_t=int;constexpr int WL_INVALID_HANDLE=-1;\n')
(OUT/'dirent.h').write_text('#pragma once\n#include <filesystem>\nstruct DIR{std::filesystem::directory_iterator next;};\n')
shutil.copytree(REPO/'src/input',OUT/'src/input',dirs_exist_ok=True)
for name in ('UiSupport.h','TimeSettingsLayout.h','KeyboardLayout.h','ClockPolicy.h'):
    shutil.copyfile(REPO/'src/system'/name,OUT/'src/system'/name)
(OUT/'esp_heap_caps.h').write_text('''#pragma once
#include <cstdlib>
#include <malloc.h>
#define MALLOC_CAP_SPIRAM 1
#define MALLOC_CAP_INTERNAL 2
#define MALLOC_CAP_8BIT 4
inline void *heap_caps_malloc(size_t n,int){return malloc(n);}
inline void *heap_caps_calloc(size_t a,size_t b,int){return calloc(a,b);}
inline void *heap_caps_realloc(void *p,size_t n,int){return realloc(p,n);}
inline void heap_caps_free(void *p){free(p);}
inline size_t heap_caps_get_allocated_size(void *p){return _msize(p);}
inline size_t heap_caps_get_free_size(int){return 8*1024*1024;}
''')
(OUT/'freertos').mkdir(exist_ok=True)
for n in ('FreeRTOS.h','task.h'):(OUT/'freertos'/n).write_text('#pragma once\n')
(OUT/'freertos/idf_additions.h').write_text('''#pragma once
#include <cstdint>
inline uint8_t *pxTaskGetStackStart(void *){volatile uint8_t marker=0;return reinterpret_cast<uint8_t*>(reinterpret_cast<uintptr_t>(&marker)-192*1024);}
''')
# Host time must advance for motion and pressed feedback as well as JS timers.
p=OUT/'src/platform/Runtime.h'
s=p.read_text(encoding='utf-8').replace('#include <ctime>','#include <ctime>\n#include <chrono>')
s=s.replace('inline uint32_t uptimeUs() { return 0; }','inline uint32_t uptimeUs() { return uint32_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }')
s=s.replace('inline uint32_t uptimeMs() { return 0; }','inline uint32_t uptimeMs() { return uint32_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }')
p.write_text(s,encoding='utf-8')
# PIDS assets are app resources; the host must not reach into the developer repository.
p=OUT/'src/graphics/Canvas.cpp'
p.write_text(p.read_text(encoding='utf-8').replace('#include "../../MtrPidsHostFontCache.h"',''),encoding='utf-8')
vs=subprocess.check_output(['C:/Program Files (x86)/Microsoft Visual Studio/Installer/vswhere.exe','-latest','-products','*','-property','installationPath'],text=True).strip()
for part in ('miniz.h','miniz.c'):
    shutil.copyfile(REPO/'third_party/pngle-upstream/kikuchan-pngle-b1c6819/src'/part,OUT/part)
qjs=REPO/'components/quickjs-ng/quickjs-ng'
cjson=REPO/'.tools/esp-idf-f1a1df9b/components/json/cJSON'
c='cl /nologo /utf-8 /std:c11 /O2 /MT /TC miniz.c /DQUICKJS_NG_BUILD /D_CRT_SECURE_NO_WARNINGS /I"'+str(qjs)+'" /c '+' '.join('"'+str(qjs/(n+'.c'))+'"' for n in ('quickjs','dtoa','libregexp','libunicode'))
runner=f'cl /nologo /utf-8 /std:c++17 /EHsc /O2 /MT /DESP_PLATFORM /D_CRT_SECURE_NO_WARNINGS /I. /I"{qjs}" /c src/runtime/JavaScriptAppRunner.cpp'
sources=['runtime/NativeSdkHost.cpp','runtime/NativeAppRunner.cpp','runtime/HtmlComponentDocument.cpp','ui/ComponentTree.cpp','ui/ComponentProperties.cpp','ui/ComponentRuntime.cpp','ui/ComponentRenderer.cpp','ui/CanvasComponentTarget.cpp','graphics/Canvas.cpp','runtime/data/SharedDataRepository.cpp','system/SharedDataService.cpp','crypto/Sha256.cpp']
args=' '.join('"src/'+n+'"' for n in sources)
args+=' src/system/LocaleService.cpp src/storage/PrivateAppStorage.cpp'
args+=' src/system/FileService.cpp'
args+=' src/board/ScanWindow.cpp'
# A desktop preview has no persistent system worker. FileService uses its real
# private/user storage implementation; worker-backed copy reports unsupported.
(OUT/'preview_tasks.cpp').write_text('#include "src/system/TaskRuntime.h"\nnamespace desktile { dt_result TaskRuntime::command(const runtime::AppContext &, const char *, const cJSON *, cJSON *&) { return DT_ERR_NOT_SUPPORTED; } }\n',encoding='utf-8')
args+=' preview_tasks.cpp'
Image.open(ROOT/'assets/logo.png').save(OUT/'preview.ico',sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128)])
(OUT/'preview.rc').write_text('1 ICON "preview.ico"\n',encoding='utf-8')
host=f'cl /nologo /utf-8 /std:c++17 /EHsc /O2 /MT /D_CRT_SECURE_NO_WARNINGS /I. /Isrc /I"{qjs}" /I"{cjson}" interactive.cpp {args} "{cjson}/cJSON.c" JavaScriptAppRunner.obj miniz.obj quickjs.obj dtoa.obj libregexp.obj libunicode.obj preview.res user32.lib gdi32.lib comdlg32.lib winhttp.lib uiautomationcore.lib oleaut32.lib ole32.lib /Fe:interactive.exe'
subprocess.run('cmd /d /c '+f'call "{vs}/Common7/Tools/VsDevCmd.bat" -arch=x64 -host_arch=x64 >nul && rc /nologo preview.rc && {c} && {runner} && {host}',cwd=OUT,check=True)
shutil.copyfile(OUT/'interactive.exe',ROOT/'renderer/interactive.exe')
shutil.copyfile(OUT/'ui-fonts.pack',ROOT/'renderer/ui-fonts.pack')
shutil.copyfile(OUT/'font-inventory.json',ROOT/'renderer/font-inventory.json')
print('Interactive Windows host built from the actual QuickJS runner and Canvas components')
