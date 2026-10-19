#include "Particle.hlsli"

StructuredBuffer<ParticleForGPU> gParticleForGPUs : register(t1);

cbuffer ParticleStart : register(b1) {
    uint gParticleStart;
};

struct VertexShaderInput {
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};


VertexShaderOutput main(VertexShaderInput input, uint instanceId : SV_InstanceID) {
    VertexShaderOutput output;
    ParticleForGPU particle = gParticleForGPUs[gParticleStart + instanceId];
    output.position = mul(input.position, particle.WVP);
    output.texcoord = input.texcoord;
    output.color = particle.color;
    
    return output;
}



