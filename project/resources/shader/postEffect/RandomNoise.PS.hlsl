#include "FullScreen.hlsli"

Texture2D<float32_t4> gTexture : register(t0);
SamplerState gSampler : register(s0);



struct PixelShaderOutPut
{
    float32_t4 color : SV_TARGET0;
};

// 整数ハッシュ (sin を使わないので、起動時間が長くなっても乱数の質が落ちない)
// 以前の frac(sin(dot(pixel * time, ...)) * 43758.5453) は、time が大きくなると
// sin の引数が巨大になって精度が失われ、画面全体が同じ値になって黒く点滅していた
uint32_t Hash(uint32_t2 pixel, uint32_t frame)
{
    uint32_t h = pixel.x * 1973u + pixel.y * 9277u + frame * 26699u;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return h;
}

// 0.0 ~ 1.0 の乱数 (下位24bitを使う。floatの仮数部に収まる範囲)
float32_t Random01(uint32_t2 pixel, uint32_t frame)
{
    return (float32_t)(Hash(pixel, frame) & 0x00FFFFFFu) / 16777216.0f;
}

PixelShaderOutPut main(VertexShaderOutPut input)
{
    uint32_t width, height;
    gTexture.GetDimensions(width, height);

    uint32_t2 pixelCoord = (uint32_t2)floor(input.texcoord * float32_t2(width, height));
    // 60fps想定のフレーム番号 (毎フレーム違う模様にするため)
    uint32_t frame = (uint32_t)(gMaterial.time * 60.0f);
    float32_t random = Random01(pixelCoord, frame);
    
    float32_t4 textureColor = gTexture.Sample(gSampler, input.texcoord);
    float32_t noise = lerp(1.0f, random, saturate(gMaterial.noiseAlpha));
    
    PixelShaderOutPut output;
    output.color = float32_t4(textureColor.rgb * noise, textureColor.a);
    return output;
}
