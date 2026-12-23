#include <desktile/scaffold_view.hpp>
#include <desktile/toast.hpp>
#include <cstring>
#include <new>

using namespace desktile::sdk;
namespace {
struct Labels {
    const char *title,*count,*reminder,*controls,*toast,*reset,*ready,*failed;
    const char *notificationBody,*notificationReason,*centerReason,*posted,*denied,*authorized,*feedback,*opened,*counted;
};
const Labels labels[]{
    {"DeskTile 示例","计数一次","发送提醒","添加到控制中心","显示提示","重置计数","计数会自动保存。","暂时无法完成操作。","轻触返回计数器。","允许 DeskTile 示例发送提醒。","允许从控制中心打开计数器。","提醒已发送。","尚未授权。","在「设置 → 个性化 → 控制中心」添加操作。","计数器已就绪。","已返回计数器。","已从控制中心添加计数。"},
    {"DeskTile 範例","計數一次","傳送提醒","新增至控制中心","顯示提示","重設計數","計數會自動儲存。","暫時無法完成操作。","輕觸返回計數器。","允許 DeskTile 範例傳送提醒。","允許從控制中心開啟計數器。","提醒已傳送。","尚未授權。","在「設定 → 個人化 → 控制中心」新增操作。","計數器已就緒。","已返回計數器。","已從控制中心加入計數。"},
    {"DeskTile Samples","Count once","Send a reminder","Add to Control Center","Show a message","Reset counter","Each count is saved automatically.","Couldn't complete the action.","Tap to return to the counter.","Allow reminders from DeskTile Samples.","Allow access to the counter from Control Center.","Reminder sent.","Permission wasn't granted.","Add an action in Settings → Personalization → Control center.","Your counter is ready.","You're back at the counter.","Count added from Control Center."}
};

struct Counter {
    Host host;
    ScaffoldView view;
    Component total{},status{},actions[5]{};
    uint32_t count=0;
    dt_request_id permission=0;
    const Labels *words=&labels[0];
    dt_result result=DT_OK;

    template<class T> void set(Component node,dt_property prop,T value){
        if(result==DT_OK)result=host.set(node,prop,value);
    }
    Component child(Component parent,dt_component_kind kind){
        Component node{};
        if(result==DT_OK)result=host.create(kind,node);
        if(result==DT_OK){
            result=host.append(parent,node);
            if(result!=DT_OK)host.destroy(node);
        }
        return node;
    }
    void text(Component target,const char *value){
        if(result==DT_OK)result=host.setText(target,DT_PROPERTY_TEXT,value);
    }
    dt_result show(const char *value){return host.setText(status,DT_PROPERTY_TEXT,value);}
    dt_result refreshCount(){
        char number[11]{},*cursor=number+10;
        auto value=count;
        do{*--cursor=char('0'+value%10);value/=10;}while(value);
        return host.setText(total,DT_PROPERTY_TEXT,cursor);
    }
    dt_result setCount(uint32_t value){
        if(host.storageWrite("count",{reinterpret_cast<const uint8_t*>(&value),sizeof value})!=DT_OK)
            return show(words->failed);
        count=value;
        return refreshCount();
    }
    dt_result mount(){
        dt_locale_info_v1 locale{};
        host.localeInfo(locale);
        const auto* lang=locale.application_locale;
        words=&labels[!std::strncmp(lang,"en",2)?2:!std::strcmp(lang,"zh-HK")||!std::strcmp(lang,"zh-Hant")?1:0];
        result=view.create(host,ScaffoldOptions{},words->title,nullptr,0,0);
        if(result!=DT_OK)return result;
        auto scroll=child(view.content(),DT_COMPONENT_SCROLL_VIEW);
        auto column=child(scroll,DT_COMPONENT_COLUMN);
        auto heading=child(column,DT_COMPONENT_COLUMN);
        set(heading,DT_PROPERTY_PADDING,dt_edge_insets{16,24,8,24});
        auto caption=child(heading,DT_COMPONENT_TEXT);
        text(caption,words==&labels[2]?"Counter":words==&labels[1]?"計數器":"计数器");
        set(caption,DT_PROPERTY_FOREGROUND_ROLE,uint32_t(DT_FOREGROUND_SECONDARY));
        total=child(heading,DT_COMPONENT_TEXT);
        set(total,DT_PROPERTY_FONT_SIZE,int32_t(32));
        auto list=child(column,DT_COMPONENT_LIST);
        const char* names[]{words->count,words->reminder,words->controls,words->toast,words->reset};
        for(unsigned i=0;i<5;++i){
            actions[i]=child(list,DT_COMPONENT_LIST_ROW);
            text(actions[i],names[i]);
            set(actions[i],DT_PROPERTY_ENABLED,true);
            set(actions[i],DT_PROPERTY_HEIGHT,int32_t(76));
            set(actions[i],DT_PROPERTY_FONT_SIZE,int32_t(20));
        }
        status=child(column,DT_COMPONENT_TEXT);
        set(status,DT_PROPERTY_MARGIN,dt_edge_insets{12,24,16,24});
        set(status,DT_PROPERTY_TEXT_WRAP,true);
        text(status,words->ready);
        if(result==DT_OK)result=refreshCount();
        if(result==DT_OK)result=view.present();
        if(result!=DT_OK)view.destroy();
        return result;
    }
    dt_result enter(){
        uint32_t saved=0;
        dt_mutable_bytes bytes{reinterpret_cast<uint8_t*>(&saved),sizeof saved,0};
        if(host.storageRead("count",bytes)==DT_OK&&bytes.size==sizeof saved)count=saved;
        return mount();
    }
    dt_result post(){
        char buffer[512];
        JsonWriter json(buffer,sizeof buffer);
        json.raw("{\"id\":\"reminder\",\"data\":\"reminder\",\"title\":");
        json.string(words->reminder);
        json.raw(",\"body\":");
        json.string(words->notificationBody);
        json.raw("}");
        dt_request_id request{};
        const dt_bytes payload{reinterpret_cast<const uint8_t*>(json.data()),std::strlen(json.data())};
        return show(json.ok()&&host.postNotification(payload,request)==DT_OK?words->posted:words->failed);
    }
    dt_result authorize(dt_permission value,const char* reason){
        if(host.permission(value)==DT_PERMISSION_GRANTED)
            return value==DT_PERMISSION_NOTIFICATIONS?post():show(words->authorized);
        if(permission)return DT_OK;
        if(host.requestPermission(value,reason,permission)!=DT_OK){permission=0;return show(words->denied);}
        return DT_OK;
    }
    dt_result activate(dt_handle target){
        if(target==actions[0].handle)return setCount(count+1);
        if(target==actions[1].handle)return authorize(DT_PERMISSION_NOTIFICATIONS,words->notificationReason);
        if(target==actions[2].handle)return authorize(DT_PERMISSION_CONTROL_CENTER,words->centerReason);
        if(target==actions[3].handle){dt_request_id request{};return Toast(host).show(words->feedback,request,"info");}
        if(target==actions[4].handle)return setCount(0);
        return DT_OK;
    }
    dt_result event(dt_ui_event kind,dt_bytes payload){
        if(kind==DT_EVENT_EXIT_REQUEST)return host.requestExit();
        if(kind==DT_EVENT_LANGUAGE_CHANGED){view.destroy();return mount();}
        if(kind==DT_EVENT_NOTIFICATION)return show(words->opened);
        if(kind==DT_EVENT_CONTROL_CENTER){
            if(payload.size==5&&std::memcmp(payload.data,"count",5)==0){
                const auto saved=setCount(count+1);
                return saved==DT_OK?show(words->counted):saved;
            }
            return show(words->opened);
        }
        if(kind==DT_EVENT_PERMISSION_RESULT&&payload.size==sizeof(dt_permission_result_event)){
            dt_permission_result_event event{};
            std::memcpy(&event,payload.data,sizeof event);
            if(event.request!=permission)return DT_OK;
            permission=0;
            if(event.state!=DT_PERMISSION_GRANTED)return show(words->denied);
            if(event.permission==DT_PERMISSION_NOTIFICATIONS)return post();
            dt_request_id request{};
            Toast(host).show(words->authorized,request,"info");
            return show(words->authorized);
        }
        const auto nav=view.event(kind,payload);
        if(nav.result!=DT_OK)return nav.result;
        if(nav.action==ScaffoldAction::Original)return host.requestExit();
        if(kind==DT_EVENT_ACTIVATE&&payload.size==sizeof(dt_component_event)){
            dt_component_event event{};
            std::memcpy(&event,payload.data,sizeof event);
            return activate(event.target);
        }
        return DT_OK;
    }
};
alignas(Counter) unsigned char state[sizeof(Counter)];
Counter *app=nullptr;
dt_result lifecycle(void*,dt_lifecycle_event event){
    if(event==DT_LIFECYCLE_ENTER)return app->enter();
    if(event==DT_LIFECYCLE_THEME_CHANGED)return app->view.refresh();
    if(event==DT_LIFECYCLE_LEAVE)return app->view.destroy();
    return DT_OK;
}
dt_result event(void*,uint16_t kind,dt_bytes value){return app->event(dt_ui_event(kind),value);}
void destroy(void*){
    if(app){app->view.destroy();app->~Counter();app=nullptr;}
}
}
extern "C" __attribute__((visibility("default"))) dt_result dt_app_entry(
    const dt_host_api_v1* api,dt_app_context context,dt_app_instance_v1* instance){
    if(!api||!context||!instance)return DT_ERR_INVALID_ARGUMENT;
    app=new(state)Counter;
    app->host=Host(api,context);
    instance->abi_version=DT_SDK_ABI_VERSION;
    instance->user_data=app;
    instance->lifecycle=lifecycle;
    instance->event=event;
    instance->destroy=destroy;
    return DT_OK;
}
