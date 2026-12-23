"use strict";

const ui=DeskTile.require("ui/components.js");
const i18n=DeskTile.createI18n("locales/catalog.json");
const t=key=>i18n.t(key);
const actions=["count","reminder","controls","toast","reset"];
const NOTIFICATIONS=5, CONTROL_CENTER=18;
let shell,count=0,notice="ready",pendingPermission=0,toast=0;

function escape(text) {
  return String(text).replace(/&/g,"&amp;").replace(/"/g,"&quot;").replace(/</g,"&lt;");
}
function status(key) {
  notice=key;
  DeskTile.setText(DeskTile.byId("status"),0,t(key));
}
function updateCount(next) {
  if(DeskTile.storageWrite("count",DeskTile.utf8Encode(String(next)).buffer)!==0){
    status("failed");return false;
  }
  count=next;
  DeskTile.setText(DeskTile.byId("total"),0,String(count));
  return true;
}
function mount() {
  shell=ui.createScaffold({id:"sample",title:t("title"),items:[]});
  const rows=actions.map(id=>
    '<dt-list-row id="'+id+'" enabled="true" height="76" font-size="20" text="'+escape(t(id))+'"/>'
  ).join("");
  const body='<dt-scroll><dt-column gap="12"><dt-column padding="16,24,8,24" gap="8">'+
    '<dt-text text="'+escape(t("counter"))+'" font-size="20" foreground-role="3"/>'+
    '<dt-text id="total" text="'+count+'" font-size="32"/></dt-column>'+
    '<dt-list>'+rows+'</dt-list>'+
    '<dt-text id="status" text="'+escape(t(notice))+'" font-size="20" text-wrap="true" margin="0,24,16,24"/>'+
    '</dt-column></dt-scroll>';
  if(shell.mount(DeskTile,body)!==0)throw Error("Could not present samples");
}
function enter() {
  const saved=DeskTile.storageRead("count");
  if(saved)count=Math.max(0,Number(DeskTile.utf8Decode(saved))||0);
  mount();
}
function post() {
  const request=DeskTile.postNotification({id:"reminder",title:t("reminder"),body:t("notificationBody"),data:"reminder"});
  status(request>0?"posted":"failed");
}
function authorize(permission,key) {
  if(DeskTile.permission(permission)===1){
    if(permission===NOTIFICATIONS)post();else status("authorized");
    return;
  }
  if(pendingPermission>0)return;
  pendingPermission=DeskTile.requestPermission(permission,t(key));
  if(pendingPermission<=0)status("denied");
}
function onEvent(kind,target) {
  if(!shell)return;
  const event=shell.event(kind,target);
  if(event.action==="original"){DeskTile.requestExit();return;}
  if(event.consumed||kind!==0)return;
  if(target===DeskTile.byId("count"))updateCount(count+1);
  else if(target===DeskTile.byId("reminder"))authorize(NOTIFICATIONS,"notificationReason");
  else if(target===DeskTile.byId("controls"))authorize(CONTROL_CENTER,"centerReason");
  else if(target===DeskTile.byId("toast")) {
    toast=DeskTile.showToast(t("feedback"),{label:t("open"),leading:"info"});
    if(toast<0)status("failed");
  }
  else if(target===DeskTile.byId("reset")&&updateCount(0))status("ready");
}
function onPointer(kind,event){if(shell)shell.pointer(kind,event);}
function update(now){if(shell)shell.tick(now);}
function themeChanged(){if(shell)shell.refresh();}
function onLanguageChanged(locale){i18n.select(locale);if(shell)shell.destroy();mount();}
function onPermissionResult(request,permission,state) {
  if(request!==pendingPermission)return;
  pendingPermission=0;
  if(state!==1){status("denied");return;}
  if(permission===NOTIFICATIONS)post();
  else if(permission===CONTROL_CENTER){status("authorized");DeskTile.showToast(t("authorized"),{leading:"info"});}
}
function onRequestComplete(request,result,payload) {
  if(request!==toast||result!==0)return;
  if(DeskTile.platformResult(payload).action)status("toastOpened");
}
function onNotification(notification){if(notification.data==="reminder")status("opened");}
function onControlCenter(action) {
  if(action==="count"&&updateCount(count+1))status("counted");
  if(action==="show")status("opened");
}
function onExit(){DeskTile.exit();}
function leave(){if(shell){shell.destroy();shell=null;}}
