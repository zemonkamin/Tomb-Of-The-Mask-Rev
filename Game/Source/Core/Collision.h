#pragma once
#include <algorithm>
#include <cmath>
namespace Tomb { namespace Collision {
inline float PointSegmentDistance2(float ax,float ay,float bx,float by,float px,float py) {
    const float dx=bx-ax,dy=by-ay,length=dx*dx+dy*dy;
    const float t=length>0?std::max(0.0f,std::min(1.0f,((px-ax)*dx+(py-ay)*dy)/length)):0;
    const float x=ax+t*dx-px,y=ay+t*dy-py;return x*x+y*y;
}
inline float PointBoxDistance2(float x,float y,float cx,float cy,float half) {
    const float dx=std::max(0.0f,std::abs(x-cx)-half),dy=std::max(0.0f,std::abs(y-cy)-half);
    return dx*dx+dy*dy;
}
inline float SegmentBoxDistance2(float ax,float ay,float bx,float by,float cx,float cy,float half) {
    float enter=0,exit=1;bool intersects=true;
    const float origin[2]={ax,ay},direction[2]={bx-ax,by-ay},center[2]={cx,cy};
    for(int axis=0;axis<2;++axis) {
        if(std::abs(direction[axis])<.0000001f) {
            if(origin[axis]<center[axis]-half||origin[axis]>center[axis]+half)intersects=false;
        } else {
            float near=(center[axis]-half-origin[axis])/direction[axis];
            float far=(center[axis]+half-origin[axis])/direction[axis];
            if(near>far)std::swap(near,far);
            enter=std::max(enter,near);exit=std::min(exit,far);
        }
    }
    if(intersects&&enter<=exit)return 0;
    float result=std::min(PointBoxDistance2(ax,ay,cx,cy,half),PointBoxDistance2(bx,by,cx,cy,half));
    for(int x:{-1,1})for(int y:{-1,1})result=std::min(result,PointSegmentDistance2(ax,ay,bx,by,cx+x*half,cy+y*half));
    return result;
}
} }
