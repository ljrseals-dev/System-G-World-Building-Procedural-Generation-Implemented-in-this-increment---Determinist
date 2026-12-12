// Unrealistic Engine — post-process compute shader
// HDR input (RGBA16F) -> bloom (external) -> exposure -> ACES -> grading -> gamma
// Bindings assumed: t0 = HDRInput, u0 = Output, constants in cb0

Texture2D<float4> HDRInput : register(t0);
RWTexture2D<float4> Output : register(u0);

cbuffer PostProcessCB : register(b0) {
    float gExposureEV100;
    float gExposureCompensation;
    float gSaturation;
    float gContrast;
    float gGain;
    float gGamma;
    float2 _pad;
};

float3 TonemapACES(float3 x) {
    const float a = 2.51; const float b = 0.03;
    const float c = 2.43; const float d = 0.59;
    const float e = 0.14;
    return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}

float3 ACESInput(float3 c) {
    const float3x3 M = {
        0.59719, 0.35458, 0.04823,
        0.07600, 0.90834, 0.01566,
        0.02840, 0.13383, 0.83777
    };
    return mul(M, c);
}

float3 ACESOutput(float3 c) {
    const float3x3 M = {
         1.60475, -0.53108, -0.07367,
        -0.10208,  1.10813, -0.00605,
        -0.00327, -0.07276,  1.07602
    };
    return mul(M, c);
}

[numthreads(8,8,1)]
void CSMain(uint3 id : SV_DispatchThreadID) {
    float4 hdr = HDRInput[id.xy];

    // Exposure (EV100)
    float exposure = exp2(gExposureEV100 + gExposureCompensation);
    hdr.rgb *= exposure;

    // ACES
    hdr.rgb = ACESInput(hdr.rgb);
    hdr.rgb = TonemapACES(hdr.rgb);
    hdr.rgb = ACESOutput(hdr.rgb);

    // Grading (saturation / contrast / gain / gamma)
    float lum = dot(hdr.rgb, float3(0.2126, 0.7152, 0.0722));
    hdr.rgb = lerp(lum.xxx, hdr.rgb, gSaturation);
    hdr.rgb = (hdr.rgb - 0.5) * gContrast + 0.5;
    hdr.rgb *= gGain;
    hdr.rgb = pow(saturate(hdr.rgb), 1.0 / max(gGamma, 0.001));

    Output[id.xy] = float4(hdr.rgb, 1.0);
}
