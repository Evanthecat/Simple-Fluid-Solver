struct VertexShaderInput
{
    float3 Pos;
};

struct VertexShaderOutput
{
    float4 Pos : SV_POSITION;
};

struct ShaderData
{
    float4x4 projection;
    float4x4 view;
    float4x4 rotation;
};

[shader("vertex")]
VertexShaderOutput main(VertexShaderInput input, uniform ShaderData *shaderData)
{
    VertexShaderOutput output;
    output.Pos = mul(shaderData->projection, mul(shaderData->view, mul(shaderData->rotation, float4(input.Pos.xyz, 1.0))));
    return output;
}

[shader("fragment")]
float4 main(VertexShaderOutput input)
{
    float3 color = float3(0, 0, 0);
    return float4(color, 1.0);
}