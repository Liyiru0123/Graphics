#pragma once
#include <cmath>
#include <cstdint>

// Shared channel for terrain, water mesh and plant clearance.
namespace river {
inline float centre(float x,std::uint32_t seed){
    float phase=(seed&255u)*.02454369f;
    float bend=2.3f+((seed>>8)&255u)*.008f;
    return -22.f+bend*std::sin(x*.104f+phase)
        +1.35f*std::sin(x*.205f+2.4f*phase);
}
inline float width(float x,std::uint32_t seed){
    return 2.75f+.65f*std::sin(.18f*x+((seed>>16)&255u)*.02454369f);
}
}
