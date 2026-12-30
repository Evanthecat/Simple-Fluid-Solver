struct VertexShaderInput
{
    float3 Pos;
};

struct VertexShaderOutput
{
    float4 Pos : SV_POSITION;
    float PointSize : SV_PointSize;
};

struct FragmentShaderInput
{
    float4 Pos : SV_POSITION;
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
VertexShaderOutput main(VertexShaderInput input, uniform ShaderData *shaderData) // TODO: Removed instance index as input
{
    VertexShaderOutput output;
    output.Pos = mul(shaderData->projection, mul(shaderData->view, mul(shaderData->rotation, float4(input.Pos.xyz, 1.0))));
    output.PointSize = 10.0f;
    return output;
}

[shader("fragment")]
float4 main(FragmentShaderInput input)
{
    float3 color = float3(43, 247, 251);
    return float4(color, 1.0);
}