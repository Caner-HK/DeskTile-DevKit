#pragma once
#include "src/graphics/Toast.h"
#include <string_view>

class PreviewToast {
    desktile::Toast item;
    desktile::ToastLayout layout{};
    desktile::NotificationMotion motion;
    bool closing=false, accepted=false, captured=false, pressed=false, dirty=false;
    desktile::ToastTimer timer;
    bool paused=false;
    int offset(uint32_t now) const {
        return -motion.position(now)*layout.bounds.h/desktile::NotificationMotion::height;
    }
    void close(bool action,uint32_t now) {
        accepted=action;closing=true;pressed=false;motion.show(false,now);dirty=true;
    }
public:
    dt_result show(desktile::runtime::NativeSdkHost &host,dt_app_context owner,dt_request_id request,
                   const cJSON *root,dt_bytes input) {
        auto field=[&](const char *name){return cJSON_GetObjectItemCaseSensitive(root,name);};
        auto *msg=field("message"), *label=field("label"), *icon=field("icon"), *leading=field("leading");
        if(!cJSON_IsString(msg)||(label&&!cJSON_IsString(label))||(icon&&!cJSON_IsString(icon))||
           (leading&&!cJSON_IsString(leading))||cJSON_GetArraySize(root)!=3+!!label+!!icon+!!leading||
           std::string_view(reinterpret_cast<const char*>(input.data),input.size).find("\\u0000")!=std::string_view::npos)
            return DT_ERR_INVALID_ARGUMENT;
        desktile::Toast next;
        auto result=next.assign(msg->valuestring,label?label->valuestring:nullptr,icon?icon->valuestring:nullptr,
                                leading?leading->valuestring:nullptr,host.api(),owner);
        if(result!=DT_OK)return result;
        if(item.request){
            const char *payload=accepted?R"({"action":true})":R"({"action":false})";
            const auto status=host.completeRequest(item.owner,item.request,DT_OK,payload,strlen(payload));
            if(status!=DT_OK&&status!=DT_ERR_INVALID_ARGUMENT)return DT_ERR_BUSY;
            *this=PreviewToast{};
        }
        item=std::move(next);
        item.owner=owner;item.request=request;
        motion.show(true,uint32_t(host.api()->monotonic_ms(owner)));dirty=true;
        return DT_OK;
    }
    void cancel(dt_app_context owner,dt_request_id request) {
        if(item.owner==owner&&item.request==request){*this=PreviewToast{};dirty=true;}
    }
    bool step(desktile::runtime::NativeSdkHost &host,uint32_t now,bool blocked) {
        bool repaint=dirty;dirty=false;
        if(!item.request)return repaint;
        if(paused){
            if(!motion.moving(now)&&!blocked){
                paused=false;
                motion.show(true,now);
                if(timer.remaining)timer.start(now,motion.enterMs,false);
            }
        }else if(blocked&&!closing){
            captured=false;
            if(!item.actionable()&&(!timer.remaining||timer.pause(now))){
                paused=true;
                motion.show(false,now);
                repaint=true;
            }else close(false,now);
        }
        if(!paused&&!closing&&!captured&&timer.remaining&&!timer.left(now))
            close(false,now);
        if(closing&&!motion.moving(now)){
            const char *payload=accepted?R"({"action":true})":R"({"action":false})";
            auto result=host.completeRequest(item.owner,item.request,DT_OK,payload,strlen(payload));
            if(result==DT_OK||result==DT_ERR_INVALID_ARGUMENT)cancel(item.owner,item.request);
            return true;
        }
        dirty=motion.moving(now);
        return repaint||dirty;
    }
    void draw(desktile::Canvas &canvas,uint32_t now) {
        if(!item.request||(paused&&!motion.moving(now)))return;
        desktile::Canvas::UiFontScope font(canvas,false);
        layout=desktile::ui::toast::layout(canvas,item);
        if(!paused&&!timer.remaining)timer.start(now,motion.enterMs,item.actionable()||layout.secondStart);
        desktile::ui::toast::paint(canvas,item,layout,pressed,offset(now));
    }
    bool pointer(int kind,int x,int y,uint32_t now) {
        if(!item.request||closing||paused)return false;
        y-=offset(now);
        if(kind==0&&layout.bounds.contains(x,y)){
            captured=true;pressed=!closing&&layout.action.contains(x,y);
        }
        if(!captured)return false;
        if(!layout.action.contains(x,y))pressed=false;
        if(kind==2){captured=false;if(pressed)close(true,now);}
        return true;
    }
};
