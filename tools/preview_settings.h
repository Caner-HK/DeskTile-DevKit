// Included in PreviewShell. Routes keep the firmware's parent pages.
 enum class Page {
  None, Home, Personal, Desktop, Center, Font, System, Input, Language, Status, Limit, Clock,
  Apps, AllApps, App, AppPermissions, Permission, Privacy, Manager, PermissionApps, Storage, About
 };
 using P=Page;
 using B=settings_extra::BarLayout;
 using K=page_text::Key;
 using S=system_text::Key;
 using Glyph=ui_icons::Id;
 Page page=P::None;
 std::string language;
 int settingOffset=0;
 static constexpr Rect settingsViewport{0,104,800,376};
 ui::SystemListScroll settingsMotion;
 ui::ScrollbarVisibility settingsScrollbar;
 std::vector<std::pair<Page,int>> history;
 size_t selectedApp=0;
 security::Permission selectedPermission=security::Permission::Notifications;
 static constexpr Page settingsPages[]={P::Personal,P::Apps,P::Storage,P::Privacy,P::System,P::About};
 static constexpr int settingsEntries[]={3,4,6,7,8,9};
 static constexpr auto families=[]{
  std::array<sdk::WesternFont,sdk::westernFontCount-1> available{};
  int index=0;
  for(auto font:sdk::westernFontChoices)if(font!=sdk::WesternFont::GdsTransport)available[index++]=font;
  return available;
 }();
 static constexpr Page personalPages[]={P::Desktop,P::Center,P::Font};
 static constexpr Page systemPages[]={P::Input,P::Status,P::Clock};
 static const char *title(Page p){
  switch(p){
   case P::Personal:return system_text::get(S::Personalization);
   case P::System:return system_text::get(S::System);
   case P::Input:return system_text::get(S::LanguageInput);
   case P::Language:return system_text::get(S::Language);
   case P::Clock:return system_text::get(S::DateTime);
   case P::Desktop:return page_text::get(K::Desktop);
   case P::Center:return page_text::get(K::ControlCenter);
   case P::Font:return page_text::get(K::WesternFont);
   case P::Status:return page_text::get(K::StatusBar);
   case P::Limit:return page_text::get(K::IconCount);
   case P::Apps:return page_text::get(K::Apps);
   case P::AllApps:return page_text::get(K::ViewAllApps);
   case P::App:return page_text::get(K::AppInfo);
   case P::AppPermissions:return page_text::get(K::AppPermissions);
   case P::Privacy:return page_text::get(K::PermissionHistory);
   case P::Manager:return page_text::get(K::PermissionManager);
   case P::Storage:return page_text::get(K::Storage);
   case P::About:return page_text::get(K::About);
   default:return page_text::get(K::Settings);
  }
 }
 bool settingsActive()const{return page!=P::None;}
 B barLayout()const{return {config.h24,config.icons,settingOffset};}
 static constexpr int entriesY=228+sdk::color_palette::height(sdk::color_palette::count)+21;
 std::vector<size_t> managedApps()const{
  std::vector<size_t> apps;
  for(int i=0;i<rows.count;i++){
   const auto index=rows.entries[i].index;
   if(items[index].root.empty())continue;
   apps.push_back(index);
  }
  return apps;
 }
 std::vector<size_t> recentApps(time_t now)const{
  auto apps=managedApps();
  auto opened=[&](size_t index){
   auto found=config.recentlyOpened.find(items[index].id);
   return found==config.recentlyOpened.end()?int64_t(0):found->second;
  };
  apps.erase(std::remove_if(apps.begin(),apps.end(),[&](size_t i){return settings_extra::usageAge(now,opened(i))<0;}),apps.end());
  std::stable_sort(apps.begin(),apps.end(),[&](size_t a,size_t b){return opened(a)>opened(b);});
  if(apps.size()>5)apps.resize(5);
  return apps;
 }
 int fontContentHeight()const{
  return int(families.size())*ui::settings_page::rowHeight+
   ui::listNoteHeight(settingsViewport,page_text::get(K::FontNote))+2*ui_metrics::listNoteGap;
 }
 std::vector<security::Permission> appPermissions()const{
  std::vector<security::Permission> permissions;
  for(const auto &definition:security::permissionCatalog)
   if(definition.userGrantable&&security::contains(items[selectedApp].declared,definition.permission))
    permissions.push_back(definition.permission);
  return permissions;
 }
 permission_manager::View permissionView()const{
  permission_manager::View view;
  for(auto index:managedApps()){
   const auto &app=items[index];
   auto &entry=view.applications[view.count++];
   entry.index=uint16_t(index);
   entry.declared=app.declared;
   const auto decision=config.permissions.find(app.id);
   if(decision!=config.permissions.end()){
    entry.granted=decision->second.first;
    entry.denied=decision->second.second;
   }
  }
  return view;
 }
 const char* permissionState(const Item &item,security::Permission permission){
  const auto decisions=config.permissions[item.id];
  return page_text::get(security::contains(decisions.first,permission)?K::Allowed:
   security::contains(decisions.second,permission)?K::Denied:K::NotAsked);
 }
 int limit()const{
  if(page==P::Center)return controls::editorLimit(catalog.total,config.order.count);
  if(page==P::Status)return std::max(0,barLayout().height()-376);
  if(page==P::Font)return std::max(0,fontContentHeight()-settingsViewport.h);
  if(page==P::Apps){
   const auto now=time(nullptr);
   return std::max(0,settings_extra::AppsLayout{int(recentApps(now).size()),settingOffset,now}.height()-settingsViewport.h);
  }
  if(page==P::Home)return std::max(0,int(std::size(settingsPages))*76-376);
  if(page==P::AllApps)return std::max(0,int(managedApps().size())*76-376);
  if(page==P::PermissionApps)return std::max(0,permissionView().contentHeight(selectedPermission)-376);
  if(page==P::Manager)return std::max(0,int(permission_manager::permissionCount())*76-376);
  if(page==P::AppPermissions)return std::max(0,int(appPermissions().size())*76-376);
  return page==P::Personal?entriesY+3*76-480:0;
 }
 void setOffset(int value){editor.scroll=settingOffset=std::clamp(value,0,limit());}
 void navigate(Page dest){
  settingsMotion.stop();settingsScrollbar.reset();
  history.emplace_back(page,settingOffset);page=dest;editor={};setOffset(0);
 }
 void settingsBack(){
  settingsMotion.stop();settingsScrollbar.reset();
  if(history.empty()){page=P::None;return;}
  auto previous=history.back();history.pop_back();
  page=previous.first;editor={};setOffset(previous.second);
 }
 void open(Item &item){
  if(item.root.empty())navigate(P::Home);
  else launch=item.root;
 }
 Rect settingRow(int i)const{return {0,(page==P::Personal?entriesY:104)+76*i-settingOffset,800,76};}
 Rect swatch(int i)const{
  const auto r=sdk::color_palette::bounds(i,228-settingOffset);return {r.x,r.y,r.w,r.h};
 }
 void permissionIdentity(const Item& item,Rect row,int width=646){
  applicationIcon(item,{24,row.y+16,44,44});
  ui::ellipsizedText(canvas_,{92,row.y,width,row.h},item.title.c_str(),ui::theme().primaryText,20);
 }
 void settingsPaint(const std::string& locale){
  auto &c=canvas_;auto &t=ui::theme();
  Glyph glyph=Glyph(0xff);
  for(size_t i=0;i<std::size(settingsPages);++i)if(page==settingsPages[i])glyph=settings_catalog::home[settingsEntries[i]].icon;
  if(page==P::Home)glyph=Glyph::Settings;
  if(page==P::Manager)glyph=Glyph::PermissionShield;
  if(page==P::PermissionApps)glyph=permission_icons::get(selectedPermission);
  const char *heading=page==P::PermissionApps?permission_text::get(selectedPermission):title(page);
  char permissionHeading[96]{};
  if(page==P::Permission){
   snprintf(permissionHeading,sizeof permissionHeading,page_text::get(K::PermissionFormat),permission_text::get(selectedPermission));
   heading=permissionHeading;
  }
  const auto back=ui::settings_page::back;
  if(glyph!=Glyph(0xff)||page==P::Clock){
   ui::settings_page::header(heading,glyph==Glyph(0xff)?-1:glyph==Glyph::Wifi?2:6,t,
    [&](Rect r,uint16_t color){c.fillRect(r.x,r.y,r.w,r.h,color);},
    [&](Rect r,const char* label,uint16_t color,int size,bool){c.textBox(r,label,color,size/16);},
    [&](Rect r,int id,uint16_t color){ui::icon(c,id?glyph:page==P::Home?Glyph::Home:Glyph::Back,r,color);},isPressed(back));
  }else{
   c.fillRect(0,32,800,72,t.header);
   ui::icon(c,Glyph::Back,{28,52,32,32},ui::appBarControl(c,back,isPressed(back),true));
   c.textBox({120,32,640,72},heading,t.primaryText,2);
  }
  c.setClip(settingsViewport);
  if(page==P::Font||page==P::Desktop) c.fillRect(0,104,800,376,t.surface);
  Rect hit{};
  if(sy>=104&&y>=104)for(int i=0;i<64;i++)if(isPressed(settingRow(i)))hit=settingRow(i);
  if(page==P::Home){
   for(size_t i=0;i<std::size(settingsPages);i++){
    const int index=settingsEntries[i];
    auto r=settingRow(int(i));
    if(!c.intersects(r))continue;
    const bool held=isPressed(r);
    if(held)c.fillRect(r.x,r.y,r.w,r.h,t.accentMuted);
    ui::listDivider(c,r,int(i),int(std::size(settingsPages)),settingsViewport.h);
    auto icon=settings_catalog::home[index].icon;
    ui::icon(c,icon,{28,r.y+(icon==Glyph::Wifi?18:20),36,36},held?t.primaryText:t.accent);
    c.textBox({92,r.y,340,r.h},settings_catalog::homeTitle(index),t.primaryText,2);
    ui::settingsRightText(c,r,settings_catalog::homeDescription(index),t.secondaryText,ui::settingsValueBeforeArrow);
    ui::rowChevron(c,r);
   }
  }else if(page==P::Apps){
   const auto now=time(nullptr);const auto recent=recentApps(now);
   settings_extra::AppsLayout layout{int(recent.size()),settingOffset,now};
   layout.draw(c,unsigned(managedApps().size()),[&](int index,Rect box)->settings_extra::RecentApp{
    const auto &app=items[recent[index]];
    applicationIcon(app,box);
    return {app.title.c_str(),config.recentlyOpened.at(app.id)};
   },[&](Rect r){return isPressed(r);});
  }else if(page==P::AllApps){
   const auto apps=managedApps();
   for(size_t i=0;i<apps.size();i++){
    const auto &app=items[apps[i]];
    auto row=settingRow(int(i));
    if(!c.intersects(row))continue;
    if(isPressed(row))c.fillRect(row.x,row.y,row.w,row.h,t.accentMuted);
    permissionIdentity(app,row,400);
    ui::rowChevron(c,row);
    ui::listDivider(c,row,int(i),int(apps.size()),settingsViewport.h);
   }
  }else if(page==P::App){
   const auto &app=items[selectedApp];
   auto m=parse(loadFile(app.root/L"manifest.json"));
   applicationIcon(app,app_details::storageScrolled(app_details::storageIcon,settingOffset));
   c.textBox(app_details::storageScrolled(app_details::storageName,settingOffset),app.title.c_str(),t.primaryText,2);
   char attribution[160];
   const auto author=str(cJSON_GetObjectItemCaseSensitive(m.get(),"metadata"),"author");
   if(*author)snprintf(attribution,sizeof attribution,page_text::get(K::AuthorFormat),author);
   else snprintf(attribution,sizeof attribution,"%s",page_text::get(K::UnknownAuthor));
   ui::ellipsizedText(c,app_details::storageScrolled(app_details::storageVersion,settingOffset),attribution,t.secondaryText);
   const auto openApp=app_details::dynamicOpen(settingOffset);
   ui::settingsIconTextButton(c,openApp,page_text::get(K::Open),Glyph::OpenApp,t.accent,t.onAccent,isPressed(openApp));
   const auto permissions=app_details::permissions(settingOffset);
   c.fillRect(0,permissions.y-1,800,1,t.border);
   char count[32];
   const auto declared=appPermissions().size();
   snprintf(count,sizeof count,page_text::get(K::ItemCount),unsigned(declared));
   auto row=[&](Rect r,const char* label,const char* value,bool action,bool divider){
    if(action&&isPressed(r))c.fillRect(r.x,r.y,r.w,r.h,t.accentMuted);
    ui::settingsText(c,{24,r.y,340,r.h},label,t.primaryText);
    ui::settingsValue(c,r,value,t.secondaryText,ui::ValueAlignment::Middle,action);
    if(action)ui::rowChevron(c,r);
    if(divider)c.fillRect(0,r.y+r.h-1,800,1,t.border);
   };
   row(permissions,page_text::get(K::Permissions),declared?count:page_text::get(K::None),declared!=0,true);
   row(app_details::row(1,settingOffset),page_text::get(K::PackageName),app.id.c_str(),false,true);
   row(app_details::row(2,settingOffset),page_text::get(K::AppVersion),str(m.get(),"version"),false,false);
  }else if(page==P::Privacy){
   ui::settingsRow(c,settingRow(0),title(P::Manager),"",hit,true);
  }else if(page==P::Manager||page==P::AppPermissions){
   const bool manager=page==P::Manager;
   const auto permissions=manager?std::vector<security::Permission>{}:appPermissions();
   const auto view=manager?permissionView():permission_manager::View{};
   const int count=manager?int(permission_manager::permissionCount()):int(permissions.size());
   for(int i=0;i<count;i++){
    const auto permission=manager?permission_manager::permissionAt(i):permissions[i];
    const auto row=settingRow(i);
    if(!c.intersects(row))continue;
    const bool held=isPressed(row);
    if(held)c.fillRect(row.x,row.y,row.w,row.h,t.accentMuted);
    const auto icon=permission_icons::get(permission);
    ui::icon(c,icon,{28,row.y+(icon==Glyph::Wifi?18:20),36,36},held?t.primaryText:t.accent);
    ui::settingsText(c,{92,row.y,340,row.h},permission_text::get(permission),t.primaryText);
    char summary[128];
    if(manager)snprintf(summary,sizeof summary,page_text::get(K::PermissionGrantedSummary),
      unsigned(view.groupCount(permission,runtime::PermissionState::Granted)),unsigned(view.total(permission)));
    ui::settingsValue(c,row,manager?summary:permissionState(items[selectedApp],permission),t.secondaryText,ui::ValueAlignment::End,true);
    ui::rowChevron(c,row);
    ui::listDivider(c,row,i,count,settingsViewport.h);
   }
  }else if(page==P::PermissionApps){
   const auto view=permissionView();
   const int height=view.contentHeight(selectedPermission);
   if(!height)ui::emptyState(c,settingsViewport,permission_icons::get(selectedPermission),page_text::get(K::NoPermissionApps));
   for(int offset=0;offset<height;){
    const auto item=view.rowAt(selectedPermission,offset);
    if(!item.height)break;
    const Rect row{0,104+item.top-settingOffset,800,item.height};
    if(item.application){
     if(isPressed(row))c.fillRect(row.x,row.y,row.w,row.h,t.accentMuted);
     permissionIdentity(items[item.application->index],row);
     ui::rowChevron(c,row);
     if(ui::listDividerVisible(offset+item.height==height,height,settingsViewport.h))
      c.fillRect(0,row.y+row.h-1,800,1,t.border);
    }else{
     auto key=item.group==runtime::PermissionState::Granted?K::PermissionGrantedApps:
              item.group==runtime::PermissionState::Denied?K::Denied:K::PermissionUnaskedApps;
     ui::settingsText(c,{24,row.y,752,row.h},page_text::get(key),t.accent);
    }
    offset+=item.height;
   }
  }else if(page==P::Permission){
   auto decisions=config.permissions[items[selectedApp].id];
   const bool manager=!history.empty()&&history.back().first==P::PermissionApps;
   if(manager){
    const auto row=settingRow(0);
    permissionIdentity(items[selectedApp],row);
    c.fillRect(0,row.y+row.h-1,800,1,t.border);
   }
   const int selected=security::contains(decisions.first,selectedPermission)?0:security::contains(decisions.second,selectedPermission)?1:2;
   const K choices[]{K::Allow,K::Deny,K::AskNextTime};
   for(int i=0;i<3;i++){
    const auto r=settingRow(i+int(manager));
    const auto background=isPressed(r)?t.accentMuted:t.desktop;
    c.fillRect(r.x,r.y,r.w,r.h,background);
    ui::radio(c,{24,r.y,40,r.h},selected==i,background);
    ui::settingsText(c,{72,r.y,500,r.h},page_text::get(choices[i]),t.primaryText);
    ui::listDivider(c,r,i,3,settingsViewport.h);
   }
  }else if(page==P::Storage){
   std::error_code ec;
   auto space=fs::space(layoutPath.parent_path().parent_path().parent_path(),ec);
   storage_settings::previewPrimary(c,ec?0:space.capacity-space.available,ec?0:space.capacity);
  }else if(page==P::About){
   ui::settingsRow(c,settingRow(0),page_text::get(K::DeviceName),"DeskTile",{},false);
   ui::settingsRow(c,settingRow(1),"DeskTile SDK","1.1",{},false);
  }else if(page==P::Personal){
   ui::settingsText(c,{24,104-settingOffset,300,76},page_text::get(K::Appearance),t.primaryText);
   for(int i=0;i<3;i++){
    Rect r{280+i*168,104-settingOffset,160,76};
    auto bg=isPressed(r)?t.accentMuted:t.desktop;
    c.fillRect(r.x,r.y,r.w,r.h,bg);
    ui::radio(c,{r.x,r.y,40,r.h},config.values.appearance==i,bg);
    ui::settingsText(c,{r.x+48,r.y,r.w-48,r.h},page_text::get(i==2?K::Automatic:i?K::Dark:K::Light),t.primaryText);
   }
   c.fillRect(0,179-settingOffset,800,1,t.border);
   ui::settingsText(c,{24,188-settingOffset,600,32},page_text::get(K::AccentColor),t.primaryText);
   for(int i=0;i<sdk::color_palette::count;i++){
    auto r=swatch(i);auto color=sdk::color_palette::presets[i];
    c.fillRect(r.x,r.y,r.w,r.h,ui::schemeColor(color));
    auto ink=ui::schemeColor(sdk::contrastForeground(color));
    if(isPressed(r))c.drawRect(r.x+3,r.y+3,r.w-6,r.h-6,ink,2);
    if(color==config.accent){c.drawRect(r.x,r.y,r.w,r.h,t.primaryText,2);ui::icon(c,Glyph::Check,{r.x+22,r.y+22,36,36},ink);}
   }
   c.fillRect(0,entriesY-1-settingOffset,800,1,t.border);
   for(int i=0;i<3;i++){
    const char *summary=i==2?sdk::westernFontName(native_ui::currentWesternFont):
      page_text::get(i==0?K::DesktopSummary:K::CenterSummary);
    ui::settingsRow(c,settingRow(i),title(personalPages[i]),summary,hit,true,i!=2);
   }
  }else if(page==P::Center)controls::edit(c,config.order,editor,catalog);
  else if(page==P::Status){
   auto layout=barLayout();auto r=layout.row(B::Limit);
   layout.draw(c,config,isPressed(r)?r:Rect{});
  }else if(page==P::Limit)settings_extra::drawIconChoices(c,config.limit,hit);
  else if(page==P::Desktop){
   ui::settingsToggleRow(c,settingRow(0),page_text::get(K::DeskArrange),config.arrange,t.surface);
  }else if(page==P::Clock){
   const auto now=time(nullptr);
   struct tm local{};
   char clock[64]{};
   if(!localtime_s(&local,&now))strftime(clock,sizeof clock,config.h24?"%Y-%m-%d  %H:%M:%S":"%Y-%m-%d  %I:%M:%S %p",&local);
   const auto r=settingRow(0);
   ui::settingsRow(c,r,page_text::get(K::CurrentTime),nullptr,{},false,true,false);
   ui::settingsRightText(c,r,clock,t.primaryText,755);
   ui::settingsToggleRow(c,settingRow(1),system_text::get(S::Hour24),config.h24,t.desktop);
  }else if(page==P::Font){
   for(int i=0;i<int(families.size());i++){
    const auto font=families[i];const auto r=settingRow(i);
    const bool selected=font==native_ui::currentWesternFont;
    const auto ink=ui::selectionRow(c,r,selected,isPressed(r));
    ui::drawTextPreviewMask(c,{24,r.y,276,r.h},ui::westernFontPreview(font,true),ink.text);
    ui::drawTextPreviewMask(c,{324,r.y+12,396,52},ui::westernFontPreview(font,false),selected?t.onAccent:t.secondaryText);
    ui::listDivider(c,r,i,int(families.size()),settingsViewport.h,true);
   }
   ui::listNote(c,settingsViewport,settingsViewport.y+int(families.size())*ui::settings_page::rowHeight,page_text::get(K::FontNote),settingOffset);
  }else if(page==P::Language){
   const int count=system_language::count;
   for(int i=0;i<count;i++){
    auto r=settingRow(i);
    auto ink=ui::selectionRow(c,r,locale==system_language::tags[i],isPressed(r));
    ui::settingsText(c,{24,r.y,725,r.h},system_language::names[i],ink.text);
    ui::listDivider(c,r,i,count,376);
   }
  }else{
   system_language::Id lang{};system_language::parse(locale.c_str(),lang);
   for(int i=0;i<(page==P::Input?1:3);i++)
    ui::settingsRow(c,settingRow(i),title(page==P::Input?P::Language:systemPages[i]),i?"":system_language::name(lang),hit,true);
  }
  c.resetClip();
  ui::scrollbar(c,settingsViewport,settingsViewport.h+limit(),settingOffset,settingsScrollbar.alpha());
 }
 bool updateSettings(uint32_t now){
  bool editing=false;
  if(page==P::Center&&pressed&&!slid&&!editor.drag&&
     now-downAt>=(sx>=720?240u:420u)&&!controls::trash(sx)){
   const int index=controls::editorIndex(sy,settingOffset,config.order.count,catalog.total);
   if(index>=0&&index<config.order.count){
    editor.drag=true;editor.shifted=now;editor.index=index;editor.original=config.order;
    editor.y=y;editor.grab=sy+settingOffset-controls::editorStart-index*controls::row;
    settingsMotion.stop();editing=true;
   }
  }
  if(editor.drag){
   const int edgeLimit=std::max(0,controls::editorStart+config.order.count*controls::row-480);
   const int speed=editor.y<controls::listTop+48?-std::clamp((controls::listTop+52-editor.y)/5,2,14):
    editor.y>432&&settingOffset<edgeLimit?std::clamp((editor.y-428)/5,2,14):0;
   if(speed&&now-editor.shifted>=16&&(speed>0||settingOffset)){
    editor.shifted=now;
    setOffset(std::clamp(settingOffset+speed,0,std::max(edgeLimit,settingOffset)));
    editor.reorder(config.order,now);editing=true;
   }
  }
  const bool scrolling=settingsMotion.update(now);
  if(scrolling)setOffset(settingsMotion.offset());
  const bool scrollbar=settingsScrollbar.update(now,scrolling||settingsMotion.dragging());
  if(editor.animating){
   editor.paintAt=now;editor.animating=now-editor.motionAt<140;
   return true;
  }
  return editing||scrolling||scrollbar;
 }
 void settingsInput(int kind,uint32_t now){
  auto &order=config.order;
  if(kind==0){
   sx=x;sy=y;pressed=true;slid=false;downAt=now;origin=settingOffset;
   if(page==P::Center){
    editor.hover=controls::editorIndex(y,settingOffset,order.count,catalog.total);
   }
   settingsMotion.stop();
   if(!editor.drag){
    settingsMotion.bounds(settingsViewport,settingsViewport.h+limit());
    settingsMotion.setOffset(settingOffset);
    settingsMotion.down(x,y,now);
   }
   return;
  }
  if(!pressed)return;
  if(abs(x-sx)>8||abs(y-sy)>8)slid=true;
  if(editor.drag){
   editor.y=y;editor.reorder(order,now);
   if(kind==2){editor.drag=pressed=false;editor.index=editor.hover=-1;}
   return;
  }
  if(slid&&sy>=104){editor.hover=-1;settingsMotion.move(y,now);setOffset(settingsMotion.offset());}
  if(kind!=2)return;
  settingsMotion.up(now);
  pressed=false;editor.hover=-1;
  if(slid)return;
  if(ui::settings_page::back.contains(x,y)){settingsBack();return;}
  if(y<104)return;
  if(page==P::Status){
   switch(barLayout().hit(x,y)){
    case B::Seconds:config.seconds=!config.seconds;break;
    case B::Period:config.period=!config.period;break;
    case B::Date:config.date=!config.date;break;
    case B::Icons:config.icons=!config.icons;break;
    case B::Limit:navigate(P::Limit);return;
   }
   setOffset(settingOffset);return;
  }
  if(page==P::Center){
   int i=controls::editorIndex(y,settingOffset,order.count,catalog.total);
   if(i<0)return;
   if(i<order.count){if(controls::trash(x))order.remove(i);}
   else if(x>=720)order.add(order.available(i-order.count,catalog.total));
   pager={};setOffset(settingOffset);return;
  }
  if(page==P::Apps){
   const auto now=time(nullptr);auto recent=recentApps(now);
   settings_extra::AppsLayout layout{int(recent.size()),settingOffset,now};
   if(layout.row(0).contains(x,y))navigate(P::AllApps);
   else if(layout.linkHit().contains(x,y))navigate(P::Privacy);
   else for(size_t i=0;i<recent.size();i++)if(layout.cell(int(i)).contains(x,y)){
    selectedApp=recent[i];navigate(P::App);break;
   }
   return;
  }
  if(page==P::App){
   auto &app=items[selectedApp];
   if(app_details::dynamicOpen(settingOffset).contains(x,y))open(app);
   else if(!appPermissions().empty()&&app_details::permissions(settingOffset).contains(x,y))navigate(P::AppPermissions);
   return;
  }
  if(page==P::PermissionApps){
   const auto view=permissionView();
   const auto row=view.rowAt(selectedPermission,y-104+settingOffset);
   if(row.application){
    selectedApp=row.application->index;
    navigate(P::Permission);
   }
   return;
  }
  if(page==P::Permission){
   const bool manager=!history.empty()&&history.back().first==P::PermissionApps;
   const int option=(y-104+settingOffset)/76-int(manager);
   if(option>=0&&option<3){
    auto &decisions=config.permissions[items[selectedApp].id];
    const auto flag=security::bit(selectedPermission);
    decisions.first=(decisions.first&~flag)|(option==0?flag:0);
    decisions.second=(decisions.second&~flag)|(option==1?flag:0);
    catalogue(system_language::tag(system_text::language));
   }
   return;
  }
  if(page==P::Personal){
   for(int i=0;i<3;i++)if(Rect{280+i*168,104-settingOffset,160,76}.contains(x,y))config.values.appearance=i;
   for(int i=0;i<sdk::color_palette::count;i++)if(swatch(i).contains(x,y))config.accent=sdk::color_palette::presets[i];
  }
  for(int i=0;i<64;i++)if(settingRow(i).contains(x,y)){
   if(page==P::Home&&i<int(std::size(settingsPages)))navigate(settingsPages[i]);
   else if(page==P::Privacy&&!i)navigate(P::Manager);
   else if(page==P::AllApps){
    auto apps=managedApps();
    if(size_t(i)<apps.size()){
     selectedApp=apps[i];navigate(P::App);
    }
   }
   else if(page==P::Manager&&size_t(i)<permission_manager::permissionCount()){
    selectedPermission=permission_manager::permissionAt(i);
    navigate(P::PermissionApps);
   }
   else if(page==P::AppPermissions){
    auto permissions=appPermissions();
    if(size_t(i)<permissions.size()){
     selectedPermission=permissions[i];navigate(P::Permission);
    }
   }
   else if(page==P::Personal&&i<3)navigate(personalPages[i]);
   else if(page==P::System&&i<3)navigate(systemPages[i]);
   else if(page==P::Input&&!i)navigate(P::Language);
   else if(page==P::Language&&i<3){language=system_language::tags[i];settingsBack();}
   else if(page==P::Font&&i<int(std::size(families)))native_ui::setWesternFont(families[i]);
   else if(page==P::Limit&&i<3){config.limit=1+2*i;settingsBack();}
   else if(ui::settingsToggleBounds(settingRow(i)).contains(x,y)){
    if(page==P::Clock&&i==1)config.h24=!config.h24;
    if(page==P::Desktop&&!i)grid.automatic=config.arrange=!config.arrange;
   }
   return;
  }
 }
