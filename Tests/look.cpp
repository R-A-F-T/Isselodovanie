#include "AlderLook.h"
#include <cassert>
#include <cmath>
#include <initializer_list>

int main()
{
    for(bool probe : {false,true}){
        for(int weather=37;weather<=100;++weather){
            const float clarity=weather*.01f;
            float last=0.f;
            for(int t=0;t<=100;++t){
                const float day=t*.01f;
                const float height=2.f*day-1.f;
                const auto indie=AlderLook::Compute(true,probe,height,day,clarity);
                const auto original=AlderLook::Compute(false,probe,height,day,clarity);
                assert(indie.Lux==original.Lux);
                assert(indie.Diffuse>0.f && indie.Diffuse<.22f && indie.Specular<.2f);
                assert(indie.Fill>last && indie.Fill<1.3f && indie.Fill>.10f);
                assert(std::isfinite(indie.Bias) && std::abs(indie.Bias)<.5f);
                assert(original.Diffuse==1.f && original.Specular==1.f);
                last=indie.Fill;
            }
        }
    }
}
