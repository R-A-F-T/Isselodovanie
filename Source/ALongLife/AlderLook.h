#pragma once

// Values are linear. Keep the sky's solar input independent of the amount
// of directional shading on a surface, especially at dawn and in snow.
namespace AlderLook
{
    struct Lighting
    {
        float Lux, Bias, Fill, Diffuse, Specular;
    };

    inline Lighting Compute(bool Indie, bool Probe, float SunHeight, float Daylight, float Clarity)
    {
        const float Height=SunHeight>0.f?SunHeight:0.f;
        const float SolarLux=(.48f+Daylight*(3.52f+7.f*Height))*Clarity;
        if(!Indie)return {SolarLux,.75f-.8f*Daylight+.22f*(1.f-Clarity),.76f+.36f*Daylight,1.f,1.f};
        const float Sky=(.155f+.95f*Daylight)*(.72f+.28f*Clarity);
        return {SolarLux,-.01f-.42f*Daylight+.1f*(1.f-Clarity),Sky*(Probe?1.f:1.13f),
                .14f+.065f*(1.f-Height),.13f};
    }
}
