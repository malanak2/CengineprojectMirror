struct VSOutput {
    float4 pos : SV_Position;
    float3 color : COLOR;
    float3 normal: NORMAL;
    float2 uv    : TEXCOORD0;
};

struct Data {
  uniform float4x4 proj;
  uniform float4x4 view;
  uniform float4 u_color;
}

[vk::binding(0,0)]
ConstantBuffer<Data> data;

[vk::binding(1,0)]
uniform Sampler2D mtexture;

[vk::binding(2,0)]
StructuredBuffer<float4x4> instanceTransforms;

[shader("vertex")]
VSOutput mainVertex(float3 aPos : POSITION, float3 aNormal : NORMAL, float2 aUV : TEXCOORD0, uint instanceID : SV_InstanceID)
{
  VSOutput output;
  float4x4 modelMatrix = instanceTransforms[instanceID];
  output.pos = mul(data.proj, mul(data.view, mul(modelMatrix, float4(aPos, 1.0))));
  output.color = float3(data.u_color.r, data.u_color.g, data.u_color.b);
  output.normal = aNormal;
  output.uv = float2(aUV.x, 1-aUV.y);
  return output;
}

[shader("pixel")]
float4 mainPixel(VSOutput out) : SV_Target
{
    float alpha = mtexture.Sample(out.uv).r;
    if (alpha < 0.05f) {
      discard;
    }
    return float4(out.color, alpha);
}
