#pragma once
#include "../../../src/apps/common/PsramBuffer.h"
namespace todo {
template<class T,unsigned N> class Rows {
    static constexpr unsigned batch=4;
    desktile::apps::PsramBuffer<T> pages_[N/batch];
public:
    bool reserve(unsigned count){
        if(count>N)return false;
        for(unsigned i=0;i*batch<count;++i)
            if(!pages_[i].allocate(batch))return false;
        return true;
    }
    void reset(){for(auto &page:pages_)page.reset();}
    void replace(Rows &other){
        for(unsigned i=0;i<N/batch;++i)pages_[i].swap(other.pages_[i]);
        other.reset();
    }
    size_t bytes()const{size_t used=0;for(auto &page:pages_)used+=page.bytes();return used;}
    T &operator[](unsigned index){return pages_[index/batch][index%batch];}
    const T &operator[](unsigned index)const{return pages_[index/batch][index%batch];}
};
}
