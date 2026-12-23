#pragma once
#include "src/system/DesktopEdit.h"
#include "src/system/DeskInitials.h"
#include "src/system/ControlCenterView.h"
#include "src/system/StatusNotifications.h"
#include "src/board/ScanWindow.h"
#include "src/graphics/ListScroll.h"
#include "system_list_scroll.h"
#include "src/graphics/Scrollbar.h"
#include "bar_layout.h"
#include "apps_overview.h"
#include "storage_primary.h"
#include "src/graphics/SystemSettingsPaint.h"
#include "src/graphics/WesternFontPreviewMasks.h"
#include "src/system/ApplicationDetailsLayout.h"
#include "src/system/SettingsCatalog.h"
#include "src/system/PermissionText.h"
#include "src/system/PermissionManagerView.h"
#include "src/system/PermissionIcons.h"
#include "sdk/include/desktile/color_palette_paint.hpp"
#include "src/graphics/PopupMenu.h"

// The device owns the catalogue and layout; each launch gets a fresh SDK host.
struct PreviewShell {
 struct Item {
  fs::path root;
  std::string id,title,icon,tile;
  desktop::GridPosition preferred;
  uint8_t sizes=0;
  std::array<bool,4> tileTitleVisible{false,true,true,true};
  std::array<std::string,4> tileTitles;
  security::PermissionSet declared=0;
  bool variants=false,artwork=false,hasMask=false,hasControlMask=false;
  uint8_t mask32[1024]{},mask22[484]{},controlMask[1024]{};
  char initial='#';
 };
 Canvas& canvas_;
 explicit PreviewShell(Canvas& c):canvas_(c){}
 std::vector<Item> items;
 std::string systemLocale="en-US";
 desktop::GridModel grid;
 desktop::GridDrag drag;
 desktop::EditMotion tileMotion;
 ui::SystemListScroll desktopMotion{true};
 bool leavingEditor=false;
 fs::path layoutPath,launch;
 bool visible=false,list=false,pressed=false,slid=false,held=false,growing=true;
 int x=0,y=0,sx=0,sy=0,scroll=0,origin=0,selected=-1;
 uint32_t downAt=0,lastInput=0;
 int desktopContentWidth()const{return grid.contentWidth();}
 uint16_t desktopInk()const{return ui::theme().primaryText;}
 bool isPressed(Rect r)const{return pressed&&!slid&&r.contains(x,y)&&r.contains(sx,sy);}
 #include "shell_layout.h"
 DeskList rows;
 ui::SystemListScroll listMotion;
 ui::ScrollbarVisibility listScrollbar;
 static std::string label(cJSON* j,const std::string& lang,const std::string& fallback){
  auto names=cJSON_GetObjectItemCaseSensitive(j,"name");
  return cJSON_IsObject(names)?str(names,lang.c_str(),str(names,"en",str(names,"en-US",fallback.c_str()))):str(j,"name",fallback.c_str());
 }
 void add(const fs::path& path,const std::string& locale){
  Item a;a.root=fs::canonical(path);
  auto m=parse(loadFile(a.root/L"manifest.json"));
  a.id=str(m.get(),"id");
  if(!package::validPackageId(a.id.c_str()))throw std::runtime_error("Invalid preview package ID");
  for(auto &old:items)if(old.id==a.id){
   if(old.root==a.root)return;
   throw std::runtime_error("Duplicate preview package ID: "+a.id);
  }
  if(items.size()+1>=desktop::gridMaximumItems)throw std::runtime_error("Preview catalogue full");
  auto icons=cJSON_GetObjectItemCaseSensitive(m.get(),"icons");
  cJSON* permission=nullptr;
  cJSON_ArrayForEach(permission,cJSON_GetObjectItemCaseSensitive(m.get(),"permissions")){
   if(!cJSON_IsString(permission))continue;
   const auto* definition=security::definition(permission->valuestring);
   if(definition&&definition->userGrantable)a.declared|=security::bit(definition->permission);
  }
  auto tile=cJSON_GetObjectItemCaseSensitive(m.get(),"tile");
  auto notify=cJSON_GetObjectItemCaseSensitive(icons,"notification");
  a.icon=str(icons,"application");a.tile=str(icons,"tile",a.icon.c_str());
  Resources files;files.root=a.root;fs::path maskPath;
  auto maskFrom=[&](const char* path,uint8_t* mask,int side){
   if(!*path||!files.resolve(path,maskPath)||!fs::is_regular_file(maskPath)||fs::file_size(maskPath)>65536)return false;
   auto bytes=loadFile(maskPath);
   return status_notifications::makeMask(bytes.data(),bytes.size(),mask,side);
  };
  const char *resources[]{str(notify,"path"),a.icon.c_str(),a.tile.c_str()};
  for(auto path:resources){
   if(maskFrom(path,a.mask32,32)&&maskFrom(path,a.mask22,22)){
    a.hasMask=true;break;
   }
  }
  a.hasControlMask=maskFrom(a.icon.c_str(),a.controlMask,32)||maskFrom(a.tile.c_str(),a.controlMask,32);
  a.variants=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(icons,"tile_variants"));
  a.artwork=cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(tile,"full_image"));
  auto size=str(tile,"default_size","2x2");
  auto mask=desktop::sizeMask(size);
  a.preferred={0,0,mask==desktop::Icon?1:mask==desktop::Small?2:4,mask==desktop::Icon?1:mask==desktop::Large?4:2};
  cJSON* v=nullptr;
  cJSON_ArrayForEach(v,cJSON_GetObjectItemCaseSensitive(tile,"supported_sizes"))
   if(cJSON_IsString(v))a.sizes|=desktop::sizeMask(v->valuestring);
  if(!a.sizes)a.sizes=mask?mask:desktop::Small;
  a.title=label(m.get(),locale,a.id);items.push_back(std::move(a));
 }
 void arrangeList(const std::string& locale){
  systemLocale=locale;
  system_language::Id language=system_language::Id::English;
  system_language::parse(locale.c_str(),language);system_text::select(language);
  rows={};
  for(auto &a:items){
   if(a.root.empty())a.title=page_text::get(page_text::Key::Settings);
   else {
    auto m=parse(loadFile(a.root/L"manifest.json"));a.title=label(m.get(),locale,a.id);
    auto tile=cJSON_GetObjectItemCaseSensitive(m.get(),"tile");
    auto titles=cJSON_GetObjectItemCaseSensitive(tile,"names");
    auto visible=cJSON_GetObjectItemCaseSensitive(tile,"show_title");
    const char* sizes[]{"1x1","2x2","4x2","4x4"};
    for(int i=0;i<4;i++){
     auto value=cJSON_GetObjectItemCaseSensitive(titles,sizes[i]);
     if(cJSON_IsString(value))a.tileTitles[i]=value->valuestring;
     else{
      auto translated=cJSON_GetObjectItemCaseSensitive(value,locale.c_str());
      if(!cJSON_IsString(translated)&&locale=="en-US")translated=cJSON_GetObjectItemCaseSensitive(value,"en");
      a.tileTitles[i]=cJSON_IsString(translated)?translated->valuestring:a.title;
     }
     a.tileTitleVisible[i]=i>0&&!cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(visible,sizes[i]));
    }
   }
   auto text=wide(a.title);a.initial=initialOf(text.empty()?0:text[0]);
   rows.entries[rows.count++].index=unsigned(&a-items.data());
  }
  std::stable_sort(rows.entries,rows.entries+rows.count,[&](auto l,auto r){
   auto &a=items[l.index],&b=items[r.index];
   return a.initial==b.initial?a.title<b.title:a.initial<b.initial;
  });
  for(int i=0;i<rows.count;i++){
   rows.entries[i].initial=items[rows.entries[i].index].initial;
   if(rows.group(i))rows.content+=rows.heading;
   rows.starts[i]=rows.content;rows.content+=rows.rowHeight;
  }
  rows.content+=rows.bottomPadding;
 }
 void sync(){
  desktop::GridCatalogEntry catalog[desktop::gridMaximumItems]{};
  for(size_t i=0;i<items.size();++i)catalog[i]={items[i].id.c_str(),items[i].preferred,items[i].sizes};
  grid.automatic=config.arrange;
  if(!grid.synchronizeDesk(catalog,unsigned(items.size())))throw std::runtime_error("Desktop grid unavailable");
  scroll=std::min(scroll,desktopContentWidth()-800);
 }
 void init(const fs::path& root,const std::string& locale){
  layoutPath=root/L".desktile"/L"preview-data"/L"desktop.grid";
  add(root,locale);
  // Only projects explicitly selected by the developer may run in this session.
  if(auto paths=_wgetenv(L"DESKTILE_PREVIEW_PROJECTS_JSON")){
   auto roots=Json(cJSON_Parse(utf8(paths).c_str()),cJSON_Delete);
   if(!cJSON_IsArray(roots.get()))throw std::runtime_error("Invalid preview project list");
   cJSON* item=nullptr;
   cJSON_ArrayForEach(item,roots.get()){
    if(!cJSON_IsString(item))throw std::runtime_error("Invalid preview project path");
    add(fs::u8path(item->valuestring),locale);
   }
  }else if(auto paths=_wgetenv(L"DESKTILE_PREVIEW_PROJECTS")){
   std::wistringstream input(paths);std::wstring dir;
   while(std::getline(input,dir,L';'))if(!dir.empty())add(dir,locale);
  }
  Item settings;settings.id="hk.caner.desktile.settings";
  if(lookup(settings.id.c_str()))throw std::runtime_error("Reserved Settings package ID");
  settings.sizes=desktop::Icon|desktop::Small;
  settings.preferred={0,0,2,2};items.push_back(std::move(settings));
  arrangeList(locale);
  desktop::GridRecord state{};
  if(std::ifstream(layoutPath,std::ios::binary).read((char*)&state,sizeof state))grid.restore(state);
  sync();
 }
 void persist(){
  fs::create_directories(layoutPath.parent_path());
  auto temp=layoutPath;temp+=L".tmp";
  const auto &state=grid.committed();
  std::ofstream out(temp,std::ios::binary);out.write((const char*)&state,sizeof state);out.close();
  if(!out||!MoveFileExW(temp.c_str(),layoutPath.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
   throw std::runtime_error("Could not save preview desktop");
 }
 void finish(){
  drag.cancel();selected=-1;
  desktopMotion.stop();
  if(grid.editing()&&!leavingEditor){
   leavingEditor=true;
   tileMotion.target(grid,-1,true,GetTickCount());
  }
  scroll=std::min(scroll,desktopContentWidth()-800);
 }
 Item& forTile(int i){
  for(auto &a:items)if(a.id==grid.entry(i)->packageId)return a;
  throw std::runtime_error("Invalid tile");
 }
 void image(Item& a,Rect bounds,bool inList,int variantIndex=-1){
  Resources resources;resources.root=a.root;
  runtime::AppContext ctx;
  if(!a.root.empty()&&!ctx.configure(a.id.c_str(),runtime::Trust::Development,0,0))return;
  ui::CanvasComponentTarget target(canvas_,&resources,&ctx,false);
  target.setArtworkInk(ui::theme().onAccent);
  if(variantIndex<0)variantIndex=bounds.w==80?0:bounds.w==168?1:bounds.h==344?3:2;
  const bool iconOnly=variantIndex==0;
  const bool titled=!inList&&a.tileTitleVisible[variantIndex];
  const auto size=desktop::TileContent::position(variantIndex);
  const int proposed=sdk::tile_icon::side(size.columns,size.rows);
  const int side=inList?48:sdk::tile_icon::fittingSide(proposed,bounds.w,bounds.h,iconOnly);
  char resource[128];
  if(a.artwork&&!inList){
   target.setImageInk(ui::theme().onAccent);
   if(sdk::tile_icon::localizedVariantPath(a.tile.c_str(),proposed,systemLocale.c_str(),resource,sizeof resource)&&target.image(bounds,resource))return;
   if(sdk::tile_icon::variantPath(a.tile.c_str(),proposed,resource,sizeof resource)&&target.image(bounds,resource))return;
   target.image(bounds,a.tile.c_str());
   return;
  }
  const bool variant=a.variants&&sdk::tile_icon::variantPath(a.tile.c_str(),side,resource,sizeof resource);
  const Rect box{bounds.x+(bounds.w-side)/2,bounds.y+(bounds.h-side)/2-(titled?10:0),side,side};
  if(a.root.empty())ui::icon(canvas_,ui_icons::Id::Settings,box,ui::theme().onAccent);
  else if(!(variant&&target.image(box,resource))&&!target.image(box,a.tile.c_str())&&!target.image(box,a.icon.c_str()))
   ui::icon(canvas_,ui_icons::Id::Apps,box,ui::theme().onAccent);
  if(titled){
   const auto &name=a.tileTitles[variantIndex].empty()?a.title:a.tileTitles[variantIndex];
   ui::ellipsizedText(canvas_,{bounds.x+16,bounds.y+bounds.h-44,bounds.w-32,36},name.c_str(),ui::theme().onAccent,32);
  }
 }
 void drawList(const std::string& locale){
  auto &c=canvas_;auto &l=rows;
  desktop::tintRect(c,{0,32,800,448},DeskList::pageBrightness);
  ui::nativeIconMask(c,{28,44,48,48},desktop::icons::DeskBackward,!l.indexOpen&&l.selected<0&&isPressed(l.back)?ui::theme().accent:0xffff);
  c.setClip(l.viewport);
  for(int i=0;i<l.count;i++)if(l.group(i)){
   const auto bounds=l.groupBounds(i);
   if(!bounds.h||!c.intersects(bounds))continue;
   const char text[]{items[l.item(i).index].initial,0};
   ui::sizedText(c,bounds,text,!l.indexOpen&&l.selected<0&&isPressed(bounds)?ui::theme().accent:0xc638,32);
  }
  const int first=l.sticky()+l.heading;
  c.setClip({96,first,680,480-first});
  for(int i=0;i<l.count;i++){
   auto &a=items[l.item(i).index];auto r=l.row(i);
   if(!c.intersects(r))continue;
   Rect icon{r.x,r.y+(r.h-l.iconSide)/2,l.iconSide,l.iconSide};
   if(l.selected==i||(!l.indexOpen&&l.selected<0&&sy>=first&&isPressed(r)))highlight(c,{r.x,icon.y,r.w,icon.h});
   c.fillRect(icon.x,icon.y,icon.w,icon.h,ui::theme().accent);image(a,icon,true);
   ui::ellipsizedText(c,{icon.x+icon.w+16,r.y,592,r.h},a.title.c_str(),0xffff,22);
  }
  c.resetClip();
  if(l.indexOpen){
   desktop::tintRect(c,{0,32,800,448},l.indexBrightness);
   for(int slot=0;slot<l.indexCount();++slot){
    const auto cell=l.indexCell(slot);
    const bool enabled=l.indexTarget(slot)>=0;
    const char text[]{l.key(slot),0};
    ui::sizedText(c,cell,text,enabled?(isPressed(cell)?ui::theme().accent:0xffff):0x3186,48,true);
   }
   return;
  }
  ui::scrollbar(c,l.viewport,l.height(),l.scroll,listScrollbar.alpha(),false);
  if(l.selected>=0){
   const bool pinned=grid.index(items[l.item(l.selected).index].id.c_str())>=0;

   const char* title=page_text::get(pinned?K::DeskUnpin:K::DeskPin);
   const ui::PopupMenuItem actions[]={{title,ui_icons::Id::Pin,false,true,pinned?desktop::icons::Unpin28:nullptr}};
   ui::popupMenu(c,l.menu,nullptr,actions,1,[&](Rect r){return isPressed(r);},menuStyle);
  }
 }
 Rect tile(int i)const{return desktop::gridBounds(grid.position(i),scroll);}
 void applicationIcon(const Item& app,Rect box){
  if(app.root.empty()){
   ui::icon(canvas_,ui_icons::Id::Settings,box,ui::theme().accent);
   return;
  }
  Resources resources;resources.root=app.root;
  runtime::AppContext context;
  if(context.configure(app.id.c_str(),runtime::Trust::Development,0,0)){
   ui::CanvasComponentTarget image(canvas_,&resources,&context,false);
   image.setArtworkInk(ui::theme().accent);
   image.setImageInk(ui::theme().accent);
   if(image.image(box,app.icon.c_str()))return;
  }
  ui::icon(canvas_,ui_icons::Id::Apps,box,ui::theme().iconInk);
 }
 struct Config {
  bool arrange=true,centerSwipeSeen=false;
  bool seconds=false,period=false,date=false,icons=true,h24=true;
  int limit=3;
  uint32_t accent=0xff9900;
  controls::Values values;
  controls::Order order;
  std::map<std::string,std::pair<security::PermissionSet,security::PermissionSet>> permissions;
  std::map<std::string,int64_t> recentlyOpened;
 };
 Config config;
 struct Action {std::string package,id,name;};
 std::vector<Action> actions;
 controls::Catalog catalog;
 controls::Motion panel;
 controls::Pull pull;
 controls::Pager pager;
 controls::Scroll scroller;
 controls::Rows notices;
 controls::Removal removal;
 controls::Editor editor;
 int offset=0,startOffset=0,px=0,py=0,slot=-1;
 controls::Ramp ramp;
 bool tracking=false,sliding=false;
 uint32_t eraseToken=0,noticeRevision=0;
 std::string actionId;
 bool invoke=false;
 NotificationQueue::Item opened{};
 void catalogue(const std::string& lang){
  std::vector<Action> old;old.swap(actions);
  catalog={};
  int packages=0;
  for(auto &a:items){
   if(a.root.empty()||!security::contains(config.permissions[a.id].first,security::Permission::ControlCenter))continue;
   if(packages++==controls::maxApps)break;
   auto m=parse(loadFile(a.root/L"manifest.json"));
   auto cc=cJSON_GetObjectItemCaseSensitive(m.get(),"control_center");
   if(!cc&&actions.size()<controls::maxActions)actions.push_back({a.id,"",a.title});
   cJSON* op=nullptr;int count=0;
   cJSON_ArrayForEach(op,cc){
    if(++count>4||actions.size()==controls::maxActions)break;
    actions.push_back({a.id,str(op,"id"),label(op,lang,a.title)});
   }
  }
  for(size_t i=0;i<actions.size();i++){
   catalog.names[i]=actions[i].name.c_str();
   for(auto &a:items)if(a.id==actions[i].package&&a.hasControlMask)catalog.masks[i]=a.controlMask;
   ++catalog.total;
  }
  auto &o=config.order;
  for(int i=o.count-1;i>=0;--i){
   int j=o.items[i]-controls::Count;if(j<0)continue;
   int match=-1;
   if(j<int(old.size()))for(int k=0;k<int(actions.size());k++)
     if(actions[k].package==old[j].package&&actions[k].id==old[j].id)match=k;
   if(match<0)o.remove(i);else o.items[i]=uint8_t(controls::Count+match);
  }
  if(!o.paged())pager={};
 }
 void gather(NotificationQueue& q){
  noticeRevision=q.revision();
  notices={};
  for(unsigned i=0;i<q.retained();i++){auto v=q.entry(i);notices.append(v->token,*v->body);}
  offset=std::clamp(offset,0,notices.limit());
 }
 Item* lookup(const char* id){for(auto &a:items)if(a.id==id)return &a;return nullptr;}
 enum class PanelHit { None, Edge, Outside, Grip, Tile, Pages, Surface, Notices, Clear };
 PanelHit panelHit=PanelHit::None;
 bool brightnessDrag=false,edgeHint=false,shutterActive=false,capturePending=false;
 bool pendingAppearance=false,openAppearance=false,swallowPanelRelease=false;
 int originalHeight=0,lastPanelY=0;
 uint32_t panelDownAt=0,focusNotice=0,shutterAt=0;
 fs::path pendingPanelLaunch;
 std::vector<uint16_t> panelHeaders[2],noticeRaster,shutterRaster;
 bool headerPairReady=false;

 bool advance(NotificationQueue& q,uint32_t now){
  using namespace controls;
  bool dirty=panel.shown!=panel.target||scroller.running||pager.settling||removal.count;
  if(ramp.active){config.values.level=ramp.sample(now);dirty=true;}
  panel.tick(now);
  pager.tick(now);
  if(panelHit==PanelHit::Edge&&!sliding&&!edgeHint&&now-panelDownAt>=hintDelay){
   edgeHint=true;
   panel.settle(grip,now);
   dirty=true;
  }
  if(panelHit==PanelHit::Tile&&slot>=0&&!sliding&&
     config.order.items[slot]==Dark&&now-panelDownAt>=460){
   panelHit=PanelHit::None;tracking=false;slot=-1;config.values.pressed=-1;
   pendingAppearance=swallowPanelRelease=true;
   panel.settle(0,now);dirty=true;
  }
  if(scroller.running)offset=scroller.tick(now,notices.limit());
  if(!removal.count&&panel.shown==full&&!tracking&&!scroller.running){
   if(q.size())q.collect(now);
   if(noticeRevision!=q.revision()){gather(q);dirty=true;}
  }
  if(removal.done(now)){
   if(eraseToken)q.forget(eraseToken);
   else for(int i=0;i<notices.count;i++)q.forget(notices.tokens[i]);
   removal={};gather(q);
  }
  if(config.order.paged()&&!config.centerSwipeSeen){
   const bool steady=!tracking&&!scroller.running&&!pager.settling&&!removal.count&&!ramp.active&&
    panel.shown==panel.target&&(panel.shown==compact||panel.shown==full);
   const bool wasPlaying=pager.hint.playing();
   if(pager.page==1||pager.hint.advance(now,steady,true))config.centerSwipeSeen=true;
   dirty=dirty||wasPlaying||pager.hint.playing();
  }
  if(!panel.shown&&!panel.target&&!pendingPanelLaunch.empty()){
   launch=std::exchange(pendingPanelLaunch,{});
   dirty=true;
  }
  if(!panel.shown&&!panel.target&&pendingAppearance){
   pendingAppearance=false;openAppearance=true;dirty=true;
  }
  if(shutterActive){shutterActive=now-shutterAt<shutterDurationMs;dirty=true;}
  return dirty;
 }

 void paintNoticeBody(NotificationQueue& q){
  using namespace controls;
  auto &c=canvas_;
  noticeRaster.resize(body*800);
  Canvas::RasterScope raster(c,noticeRaster.data(),body);
  inbox(c,notices.count);
  for(int i=0;i<notices.count;i++){
   const NotificationQueue::Item *entry=nullptr;
   for(unsigned j=0;j<q.retained();j++)if(q.entry(j)->token==notices.tokens[i]){entry=q.entry(j);break;}
   if(!entry)continue;
   const int y=notices.top(i,offset),noticeSize=rowHeight(*entry->body);
   if(y+noticeSize<=noticesTop||y>=body)continue;
   char stamp[16]{};
   tm local{};
   time_t when=entry->eventTime;
   if(!localtime_s(&local,&when))strftime(stamp,sizeof stamp,"%H:%M",&local);
   auto *app=lookup(entry->owner);
   const bool custom=app&&app->hasMask;
   notice(c,y,app?app->title.c_str():entry->owner,entry->title,entry->body,stamp,
          focusNotice==entry->token&&!sliding,ui_icons::Id::Notifications,custom);
   if(custom){
    c.setClip({0,noticesTop,800,body-noticesTop});
    ui::nativeIconMask(c,{36,y+noticeSize/2-16,32,32},app->mask32,ui::theme().onAccent);
    c.resetClip();
   }
  }
 }

 template<class Capture>
 void overlay(NotificationQueue& q,int wifi,int battery,bool dark,Capture capture){
  using namespace controls;
  auto &c=canvas_;
  auto *pixels=c.pixels();
  const auto now=GetTickCount();
  if(panel.shown){
   auto &v=config.values;
   auto epoch=time(nullptr);
   tm local{};
   settings_extra::clockText(v.clock,sizeof v.clock,v.date,sizeof v.date,localtime_s(&local,&epoch)?nullptr:&local,config.h24,config.seconds,config.period);
   v.themeBoundary=v.appearance==2?(dark?7:22)*60:-1;
   v.battery=battery;v.enabled[Wifi]=wifi>0;v.signal=wifi?int(wifi_icons::signal(wifi-1)):-1;v.linked=wifi>1;
   v.enabled[Dark]=dark;
   if(v.appearance!=2)v.appearance=dark;
   const bool paging=config.order.paged()&&(panelHit==PanelHit::Pages||pager.settling||pager.hint.playing());
   auto paintHeader=[&](int page,int pressedTile){
    auto &raster=panelHeaders[page];
    raster.resize(compact*800);
    Canvas::RasterScope scope(c,raster.data(),compact);
    auto values=v;
    values.page=page;
    values.pressed=pressedTile;
    header(c,config.order,values,catalog);
   };
   if(!paging){
    headerPairReady=false;
    paintHeader(pager.page,v.pressed);
   }else if(!headerPairReady){
    paintHeader(0,-1);
    paintHeader(1,-1);
    headerPairReady=true;
   }

   const int extra=std::max(0,panel.shown-compact);
   ScanTopLayer layer{panelHeaders[paging?0:pager.page].data(),compact+extra,
                     std::min(0,panel.shown-compact),nullptr,head,extra};
   if(paging){
    layer.pagePeer=panelHeaders[1].data();
    layer.pageTop=top;
    layer.pageEnd=top+height;
    layer.pageOffset=uint16_t(pager.hint.playing()?pager.hint.shift:pager.offset);
   }
   if(extra){
    if(!paging||noticeRaster.empty())paintNoticeBody(q);
    layer.insert=noticeRaster.data();
    removal.frame(layer,now,c.frameColorForDraw(ui::theme().surface));
   }
   // The layer covers the entire requested destination span. The compositor
   // retains both endpoint rasters through the last settle frame.
   layer.copyContent(pixels,pixels,0,panel.shown*800,ScanWindow{});
  }else headerPairReady=false;
  if(capturePending&&!pager.settling&&panel.shown==panel.target){
   capturePending=false;
   if(capture(pixels,panel.shown==full)){shutterAt=GetTickCount();shutterActive=true;}
  }
  if(shutterActive){
   ScanTopLayer shutter;
   shutter.shutter=uint8_t(shutterInset(now-shutterAt));
   shutter.lightShutter=dark;
   shutterRaster.resize(800*480);
   shutter.copy(shutterRaster.data(),pixels,0,800*480,ScanWindow{});
   std::copy(shutterRaster.begin(),shutterRaster.end(),pixels);
  }
 }

 bool panelInput(int kind,int mx,int my,NotificationQueue& q,int& wifi,bool blocked){
  using namespace controls;
  const auto now=GetTickCount();
  auto &v=config.values;
  if(swallowPanelRelease){
   if(kind==2||kind==3)swallowPanelRelease=false;
   return true;
  }
  if(removal.count||pager.settling)return true;
  if(kind==0){
   if(!panel.shown&&!panel.target&&(my>=edge||blocked||pressed))return false;
   originalHeight=panel.shown;
   const bool braking=scroller.running;
   scroller.begin(offset,now);
   slot=-1;
   if(!panel.shown&&!panel.target){
    panelHit=PanelHit::Edge;offset=0;pager={};
   }else if(my>=panel.shown)panelHit=PanelHit::Outside;
   else if(my>=panel.shown-grip)panelHit=PanelHit::Grip;
   else if((slot=pager.slot(mx,my,config.order.count))>=0)panelHit=PanelHit::Tile;
   else if(my>=head+noticesTop)panelHit=PanelHit::Notices;
   else if(my>=head&&mx>=610)panelHit=PanelHit::Clear;
   else panelHit=notices.count&&panel.shown>compact?PanelHit::Surface:PanelHit::Grip;

   pager.grab=pager.hint.shift;
   pager.hint.interrupt();
   lastPanelY=py=my;px=mx;panelDownAt=now;
   tracking=true;brightnessDrag=edgeHint=false;
   sliding=braking&&panelHit==PanelHit::Notices;
   focusNotice=panelHit==PanelHit::Notices&&!sliding?notices.hit(my-head,offset):0;
   pull.begin(my,originalHeight,panel.target);
   if(panelHit==PanelHit::Edge||panelHit==PanelHit::Grip)panel.follow(originalHeight);
   startOffset=offset;
   v.pressed=slot;
   return true;
  }
  if(!tracking)return panel.shown!=0||panel.target!=0;
  const int dx=mx-px,dy=my-py;
  lastPanelY=my;
  if(abs(dx)>7||abs(dy)>7)sliding=true;
  const int id=slot<0?-1:config.order.items[slot];

  if(kind==1&&sliding){
   v.pressed=-1;
   if((panelHit==PanelHit::Tile||panelHit==PanelHit::Grip||panelHit==PanelHit::Surface)&&
      config.order.paged()&&py>=top&&py<head&&originalHeight>=compact&&
      panel.shown==panel.target&&abs(dx)>abs(dy)&&id!=Brightness)panelHit=PanelHit::Pages;
   if(panelHit==PanelHit::Pages){pager.follow(dx);return true;}
   const bool gripOnly=notices.count&&originalHeight>compact;
   if(panelHit==PanelHit::Tile){
    if(id==Brightness&&(brightnessDrag||abs(dx)>=abs(dy))){
     brightnessDrag=true;ramp.active=false;v.level=brightness(mx,slot);
    }else if(abs(dy)>abs(dx)&&(id!=Brightness||abs(dy)>15))panelHit=gripOnly?PanelHit::Surface:PanelHit::Grip;
   }
   if(panelHit==PanelHit::Outside&&dy>7&&dy>abs(dx)&&pull.stop==compact)panelHit=PanelHit::Grip;
   if(panelHit==PanelHit::Clear&&abs(dy)>abs(dx))panelHit=gripOnly?PanelHit::Surface:PanelHit::Grip;
   if(panelHit==PanelHit::Edge||panelHit==PanelHit::Grip){
    if(edgeHint){pull.base=panel.shown;edgeHint=false;}
    panel.follow(pull.follow(my));
   }
   if(panelHit==PanelHit::Notices){
    offset=scroller.drag(startOffset,dy,notices.limit(),now);focusNotice=0;
    if(!notices.count&&dy<0){
     panelHit=PanelHit::Grip;pull.begin(py,originalHeight,full);panel.follow(pull.follow(my));
    }
   }
   return true;
  }
  if(kind!=2&&kind!=3)return true;
  const auto hit=std::exchange(panelHit,PanelHit::None);
  const auto token=std::exchange(focusNotice,0u);
  tracking=false;edgeHint=false;v.pressed=-1;slot=-1;
  if(hit==PanelHit::Pages){pager.release(now,kind==3);return true;}
  if(kind==3){panel.settle(pull.stop,now);return true;}
  if(hit==PanelHit::Edge||hit==PanelHit::Grip){
   int dest=pull.release(lastPanelY);
   if(hit==PanelHit::Grip&&!sliding&&py>=originalHeight-grip)dest=pull.stop==full?compact:full;
   panel.settle(dest,now);
  }else if(hit==PanelHit::Outside)panel.settle(0,now);
  else if(hit==PanelHit::Tile&&!sliding){
   if(id>=Count){
    const auto &a=actions.at(id-Count);
    if(auto *item=lookup(a.package.c_str())){
     pendingPanelLaunch=item->root;actionId=a.id;invoke=true;panel.settle(0,now);
    }
   }else if(id==Wifi)wifi=wifi?0:5;
   else if(id==Brightness)ramp.tap(v.level,now);
   else if(id==Dark)v.appearance=(v.appearance+1)%3;
   else if(id==Screenshot){
    capturePending=true;
    if(pull.stop==compact)panel.settle(0,now);
   }else if(id==PowerSaving)v.enabled[id]=v.saver=!v.saver;
   else if(id>=0)v.enabled[id]=!v.enabled[id];
  }else if(hit==PanelHit::Notices&&sliding)scroller.release(now,offset,notices.limit());
  else if(!sliding&&hit==PanelHit::Clear&&notices.count){
   eraseToken=0;removal.begin(notices,offset,0,now);
  }else if(!sliding&&hit==PanelHit::Notices&&token){
   if(px>=720){eraseToken=token;removal.begin(notices,offset,token,now);}
   else for(unsigned i=0;i<q.retained();i++){
    const auto *item=q.entry(i);
    if(item->token!=token)continue;
    if(auto *app=lookup(item->owner)){
     opened=*item;pendingPanelLaunch=app->root;q.forget(token);panel.settle(0,now);
    }
    break;
   }
  }
  return true;
 }
 #include "preview_settings.h"
 void paint(const std::string& locale){
  if(settingsActive()){settingsPaint(locale);return;}
  if(list){drawList(locale);return;}
  const auto now=GetTickCount();
  const Rect viewport{0,32,800,448};
  canvas_.setClip(viewport);
  canvas_.textBox({24-scroll,32,656,72},"DeskTile",desktopInk(),2);paintDeskButton(scroll);
  if(drag.moving()){
   const auto cue=desktop::gridBounds(drag.candidate(),scroll);
   canvas_.drawRect(cue.x,cue.y,cue.w,cue.h,ui::theme().accent,desktop::dropBorderWidth);
  }
  auto paintTile=[&](int i,desktop::Visual visual){
   const auto r=visual.bounds;
   if(!canvas_.intersects(r))return;
   canvas_.setClip({std::max(viewport.x,r.x),std::max(viewport.y,r.y),
     std::min(viewport.x+viewport.w,r.x+r.w)-std::max(viewport.x,r.x),
     std::min(viewport.y+viewport.h,r.y+r.h)-std::max(viewport.y,r.y)});
   canvas_.fillRect(r.x,r.y,r.w,r.h,ui::theme().accent);
   const auto content=grid.editing()?tileMotion.content(i,now):desktop::TileContent::native(grid.position(i));
   image(forTile(i),visual.contentBounds(),false,int(content.dominant()));
   if(isPressed(r)&&!grid.editing())desktop::tintRect(canvas_,r,223);
   desktop::tintRect(canvas_,r,visual.brightness);
   canvas_.resetClip();canvas_.setClip(viewport);
  };
  auto visual=[&](int i){return grid.editing()?tileMotion.sample(i,now,scroll):desktop::Visual{tile(i),255};};
  for(int i=0;i<int(grid.count());i++)if(i!=selected)paintTile(i,visual(i));
  if(selected>=0){
   auto tileVisual=visual(selected);
   if(drag.moving())tileVisual.bounds=drag.floatingBounds();
   const auto r=tileVisual.bounds;
   paintTile(selected,tileVisual);
   if(!drag.moving()){
    desktop::controlIcon(canvas_,desktop::cornerControl(r,true),-1);
    auto step=desktop::nextSize(grid.position(selected),grid.supported(selected),growing);
    if(step.available)desktop::controlIcon(canvas_,desktop::cornerControl(r,false),step.degrees);
   }
  }
  if(grid.editing())tileMotion.painted(now);
  canvas_.resetClip();
 }
 void back(){
  if(panel.shown||panel.target){
   if(tracking){
    if(panelHit==PanelHit::Pages)pager.release(GetTickCount(),true);
    tracking=false;panelHit=PanelHit::None;config.values.pressed=-1;
   }
   panel.settle(0,GetTickCount());return;
  }
  if(settingsActive()){settingsBack();return;}
  if(rows.indexOpen)rows.indexOpen=false;
  else if(rows.selected>=0)rows.selected=-1;
  else if(list)list=false;
  else finish();
  listMotion.stop();listScrollbar.reset();
  pressed=false;
 }
 bool update(uint32_t now){
  if(settingsActive()){
   return updateSettings(now);
  }
  bool repaint=false;
  if(list){
   const bool rolling=listMotion.update(now);
   if(rolling)rows.scroll=listMotion.offset();
   repaint=listScrollbar.update(now,rolling||listMotion.dragging())||rolling;
  }else if(!drag.active()&&desktopMotion.update(now)){
   scroll=desktopMotion.offset();repaint=true;
  }
  if(grid.editing()){
   repaint=tileMotion.needsFrame()||repaint;
   if(leavingEditor&&!tileMotion.needsFrame()){
    grid.finish();persist();
    tileMotion.reset();leavingEditor=false;repaint=true;
   }
  }
  if(!pressed){
   if(grid.editing()&&!leavingEditor&&now-lastInput>=desktop::editIdleMs){finish();return true;}
   return repaint;
  }
  if(drag.active())return drag.update(grid,x,y,scroll,now)||repaint;
  if(held||slid||leavingEditor||now-downAt<(grid.editing()?420:500))return repaint;
  held=true;
  if(list){
   if(rows.selected>=0||rows.indexOpen||y<rows.sticky()+rows.heading)return false;
   for(int i=0;i<rows.count;i++)if(rows.row(i).contains(x,y)){
    const auto row=rows.row(i);const int h=ui::popupMenuHeight(1,menuStyle);
    rows.menu={std::clamp(x-32,172,456),row.y-h>=rows.viewport.y?row.y-h:row.y+row.h,320,h};
    listMotion.stop();rows.selected=i;return true;
   }
  }else for(int i=0;i<int(grid.count());i++)if(tile(i).contains(x,y)){
   if(!grid.editing()){
    if(!grid.beginEdit())return false;
    tileMotion.begin(grid,now);
   }
   desktopMotion.stop();
   selected=i;growing=true;tileMotion.target(grid,i,false,now);
   drag.start(grid,i,x,y,scroll,now);return true;
  }
  return false;
 }
 void wheel(int delta){
  if(settingsActive()){
   settingsMotion.stop();setOffset(settingOffset-delta);settingsScrollbar.update(GetTickCount(),true);return;
  }
  if(list){
   listMotion.stop();rows.scroll=std::clamp(rows.scroll-delta,0,std::max(0,rows.height()-rows.viewport.h));
   listScrollbar.update(GetTickCount(),true);
  }
  else{
   desktopMotion.stop();
   scroll=std::clamp(scroll-delta,0,desktopContentWidth()-800);
  }
 }
 void pointer(int kind,int px,int py,uint32_t now){
  x=px;y=py;lastInput=now;
  if(settingsActive()){settingsInput(kind,now);return;}
  if(leavingEditor)return;
  if(kind==0){
   sx=x;sy=y;pressed=true;slid=held=false;downAt=now;origin=list?rows.scroll:scroll;
   if(list&&rows.selected<0&&!rows.indexOpen){
    listMotion.bounds(rows.viewport,rows.height());listMotion.setOffset(rows.scroll);listMotion.down(x,y,now);
   }
   if(!list){
    desktopMotion.bounds({32,0,448,800},desktopContentWidth());
    desktopMotion.setOffset(scroll);desktopMotion.down(y,x,now);
   }
   if(!list&&grid.editing()&&selected>=0&&tile(selected).contains(x,y)&&
      !desktop::cornerControl(tile(selected),true).contains(x,y)&&!desktop::cornerControl(tile(selected),false).contains(x,y))
     drag.start(grid,selected,x,y,scroll,now);
   return;
  }
  if(!pressed)return;
  if(abs(x-sx)>8||abs(y-sy)>8)slid=true;
  if(drag.active())drag.update(grid,x,y,scroll,now);
  else if(slid&&!held&&rows.selected<0&&!rows.indexOpen){
   if(list){listMotion.move(y,now);rows.scroll=listMotion.offset();}
   else{desktopMotion.move(x,now);scroll=desktopMotion.offset();}
  }
  if(kind!=2)return;
  pressed=false;
  if(list)listMotion.up(now);
  else desktopMotion.up(now);
  if(drag.active()){
   if(drag.moving()){
    const auto index=unsigned(drag.index());
    auto visual=tileMotion.sample(index,now,scroll);visual.bounds=drag.floatingBounds();
    tileMotion.anchor(index,visual,now,scroll);
    drag.drop(grid);tileMotion.target(grid,selected,false,now);
   }else drag.cancel();
   return;
  }
  if(slid||held)return;
  if(list){
   if(rows.indexOpen){
    for(int slot=0;slot<rows.indexCount();++slot)if(rows.indexCell(slot).contains(x,y)){
     const int target=rows.indexTarget(slot);
     if(target<0)return;
     rows.scroll=std::clamp(rows.starts[target]-rows.heading,0,std::max(0,rows.height()-rows.viewport.h));
     break;
    }
    rows.indexOpen=false;
   }else if(rows.selected>=0){
    auto &a=items[rows.item(rows.selected).index];rows.selected=-1;
    desktop::GridRecord next;
    if(rows.menu.contains(x,y)&&grid.changePin(next,a.id.c_str(),a.preferred,grid.index(a.id.c_str())<0)&&grid.restore(next)){sync();persist();}
   }else if(rows.back.contains(x,y))back();
   else if(rows.groupAt(x,y)>=0){rows.indexOpen=true;listMotion.stop();listScrollbar.reset();}
   else if(y>=rows.sticky()+rows.heading)
    for(int i=0;i<rows.count;i++)if(rows.row(i).contains(x,y)&&rows.viewport.contains(x,y)){open(items[rows.item(i).index]);break;}
   return;
  }
  if(selected>=0){
   const auto r=tileMotion.sample(unsigned(selected),now,scroll).bounds;
   if(desktop::cornerControl(r,true).contains(x,y)){
    if(grid.unpinDraft(selected)){
     tileMotion.erase(unsigned(selected));selected=-1;tileMotion.target(grid,-1,false,now);
     scroll=std::min(scroll,desktopContentWidth()-800);
    }
    return;
   }
   if(desktop::cornerControl(r,false).contains(x,y)){
    auto step=desktop::nextSize(grid.position(selected),grid.supported(selected),growing);
    if(step.available&&grid.arrange(selected,step.position)){
     growing=step.growing;tileMotion.target(grid,selected,false,now);
    }
    return;
   }
  }
  if(deskAppsButton(scroll).contains(x,y)&&!grid.editing()){finish();list=true;return;}
  for(int i=0;i<int(grid.count());i++)if(tile(i).contains(x,y)){
   if(grid.editing()){selected=i;growing=true;tileMotion.target(grid,i,false,now);}else open(forTile(i));
   return;
  }
  finish();
 }
 void cancelPointer(){
  pressed=held=slid=false;
  drag.cancel();
  desktopMotion.stop();listMotion.stop();settingsMotion.stop();
  if(editor.drag){config.order=editor.original;editor={};editor.scroll=settingOffset;}
 }
};
