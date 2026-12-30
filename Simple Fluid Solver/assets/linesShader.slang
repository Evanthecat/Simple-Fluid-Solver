struct VertexShaderInput
{
    float3 Pos;
};

struct VertexShaderOutput
{
    float4 Pos : SV_POSITION;
    uint32_t InstanceIndex;
};

struct ShaderData
{
    float4x4 projection;
    float4x4 view;
    float4x4 rotation;

    int xMin;
    int xMax;
    int yMin;
    int yMax;
    int zMin;
    int zMax;
};

[shader("vertex")]
VertexShaderOutput main(VertexShaderInput input, uniform ShaderData *shaderData, uint instanceIndex: SV_VulkanInstanceID)
{
    VertexShaderOutput output;

    if (instanceIndex == 0)
    {
        output.Pos = float4(
            input.Pos.x * (shaderData.xMax - shaderData.xMin) + shaderData.xMin,
            input.Pos.y * (shaderData.yMax - shaderData.yMin) + shaderData.yMin, 
            input.Pos.z * (shaderData.zMax - shaderData.zMin) + shaderData.zMin, 
            1.0
        );
    }

    output.Pos = mul(shaderData->projection, mul(shaderData->view, mul(shaderData->rotation, output.Pos)));
    output.InstanceIndex = instanceIndex;

    return output;
}

[shader("fragment")]
float4 main(VertexShaderOutput input)
{
    float3 color = float3(255, 255, 255);
    return float4(color, 1.0);
}