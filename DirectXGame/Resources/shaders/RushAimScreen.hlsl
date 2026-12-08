// 旧RushAimの8個のルート定数を使い、見切り成功の演出を描く。
cbuffer InsightParameters : register(b0)
{
    float2 centerUv;
    float strength;
    float elapsedSeconds;
    float2 screenSize;
    float2 padding;
};

struct ScreenVertex
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

ScreenVertex VSMain(uint vertexId : SV_VertexID)
{
    ScreenVertex output;
    // 頂点バッファを使わず、画面を覆う三角形を生成する。
    output.uv = float2((vertexId << 1) & 2, vertexId & 2);
    output.position = float4(output.uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    return output;
}

float4 PSMain(ScreenVertex input) : SV_TARGET
{
    float2 offset = input.uv - centerUv;
    offset.x *= screenSize.x / max(screenSize.y, 1.0);
    float distanceFromPlayer = length(offset);

    // 中央のプレイヤーと敵の攻撃予告は見やすく残し、周辺の青緑を強く出す。
    float vignette = smoothstep(0.20, 0.90, distanceFromPlayer);
    float angle = distanceFromPlayer > 0.00001 ? atan2(offset.y, offset.x) : 0.0;
    float rays = pow(saturate(cos(angle * 16.0 + elapsedSeconds * 0.12)), 32.0);
    rays *= smoothstep(0.32, 0.65, distanceFromPlayer);

    // 太めの成功の輪を0.48秒かけて見せる。1回だけ広がり、点滅は行わない。
    float ringRadius = 0.04 + saturate(elapsedSeconds / 0.42) * 0.78;
    float ringWidth = max(3.0 / max(screenSize.y, 1.0), 0.007);
    float ring = 1.0 - smoothstep(ringWidth, ringWidth * 3.0, abs(distanceFromPlayer - ringRadius));
    ring *= 1.0 - smoothstep(0.20, 0.48, elapsedSeconds);

    float edgeGlow = smoothstep(0.45, 0.90, distanceFromPlayer) * 0.35;
    float accent = saturate(rays * 0.70 + ring + edgeGlow);
    float3 color = lerp(float3(0.015, 0.065, 0.085), float3(0.45, 1.0, 0.90), accent);
    float alpha = strength * saturate(0.38 * vignette + 0.22 * rays + 0.55 * ring);
    return float4(color, alpha);
}
