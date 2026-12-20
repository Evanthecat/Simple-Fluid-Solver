struct VertexShaderInput {
    float3 Pos;
};

struct VertexShaderOutput {
    float4 Pos : SV_POSITION;
    float3 ViewVector;
    uint32_t InstanceIndex;
};

struct ShaderData
{
    float4x4 projection;
    float4x4 view;
};

[shader("vertex")]
