struct VertexShaderInput
{
    float3 Pos;
};

struct VertexShaderOutput
{
    float4 Pos : SV_POSITION;
    uint32_t InstanceIndex;
    uint cellType;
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

// Uses scalar data layout for alignment with c++ vector
// TODO: Add feature to Vulkan to stop validation error
// TODO: I didn't know where to put this, so I'm putting it here: Fix bug where the broken end of the simulation leads to a crash when cells are visible
StructuredBuffer<int3, ScalarDataLayout> cellPositions;
StructuredBuffer<uint, ScalarDataLayout> cellTypes;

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
        output.cellType = 3;
    }
    else {
        output.Pos = float4(
            // TODO: Add multiplication by h later
            input.Pos.x + cellPositions[instanceIndex - 1].x,
            input.Pos.y + cellPositions[instanceIndex - 1].y,
            input.Pos.z + cellPositions[instanceIndex - 1].z,
            1.0
        );
        output.cellType = cellTypes[instanceIndex - 1];
    }

    output.Pos = mul(shaderData->projection, mul(shaderData->view, mul(shaderData->rotation, output.Pos)));
    output.InstanceIndex = instanceIndex;

    return output;
}

[shader("fragment")]
float4 main(VertexShaderOutput input)
{
    if (input.cellType == 3)
    {
        return float4(255, 255, 255, 1);
    }
    else if (input.cellType == 0)
    {
        return float4(255, 0, 0, 1);
    }
    else if (input.cellType == 1)
    {
        return float4(255, 255, 255, 1);
    }
    else
    {
        return float4(0, 255, 0, 1);
    }
}