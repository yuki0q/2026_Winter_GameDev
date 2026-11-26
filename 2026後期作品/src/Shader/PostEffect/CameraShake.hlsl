//// DxLib 2D用 ピクセルシェーダー
//struct PS_INPUT
//{
//    float4 pos : SV_POSITION;
//    float4 dif : COLOR0;
//    float4 spc : COLOR1;
//    float2 uv : TEXCOORD0;
//    float2 suv : TEXCOORD1;
//};

//SamplerState smp : register(s0);
//Texture2D tex : register(t0);

//cbuffer ShakeParam : register(b0)
//{
//    float2 offset; // UV空間でのずらし量
//    float zoom; // 端の見切れ対策の拡大率(1.0以上)
//    float pad;
//};

//float4 main(PS_INPUT input) : SV_TARGET
//{
//    // 画面中心を基準に少し拡大(端のはみ出し防止)
//    float2 uv = (input.uv - 0.5f) / zoom + 0.5f;
//    uv += offset;
//    return tex.Sample(smp, uv);
//}

#include "../Common/Pixel/PixelShader2DHeader.hlsli"

// 定数バッファ
cbuffer cbParam : register(b4)
{
    float4 g_Shake;
}

// テクスチャとサンプラー
Texture2D g_Texture : register(t0);
SamplerState g_Sampler : register(s0);

float4 main(PS_INPUT input) : SV_TARGET
{
    float power = g_Shake.x;
    float time = g_Shake.y;

    // 揺れの方向を計算
    float2 offset;

    offset.x = sin(time * 80.0f) * power;
    offset.y = cos(time * 65.0f) * power;

    // UV座標をずらす
    float2 uv = input.uv + offset;

    // テクスチャを取得
    return g_Texture.Sample(g_Sampler, uv);
}