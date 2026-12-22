#pragma once
#include "sdk.hpp"

namespace desktile::sdk {
class Toast {
    Host host_;
    dt_result submit(const char *message,const char *key,const char *action,dt_request_id &id,const char *leading)const{
        id=0;
        if(!message||!*message||(key&&(!action||!*action)))return DT_ERR_INVALID_ARGUMENT;
        char buffer[768];JsonWriter json(buffer,sizeof(buffer));
        json.raw("{\"schema\":1,\"operation\":\"toast.show\",\"message\":");
        json.string(message);
        if(leading){json.raw(",\"leading\":");json.string(leading);}
        if(key){json.raw(key);json.string(action);}
        json.raw("}");
        return json.ok()?host_.platformRequest(json.data(),id):DT_ERR_BUFFER_TOO_SMALL;
    }
public:
    explicit Toast(Host host):host_(host){}
    dt_result show(const char *message,dt_request_id &id,const char *leading=nullptr)const{
        return submit(message,nullptr,nullptr,id,leading);
    }
    dt_result withLabel(const char *message,const char *label,dt_request_id &id,const char *leading=nullptr)const{
        return submit(message,",\"label\":",label,id,leading);
    }
    dt_result withIcon(const char *message,const char *icon,dt_request_id &id,const char *leading=nullptr)const{
        return submit(message,",\"icon\":",icon,id,leading);
    }
};
}
