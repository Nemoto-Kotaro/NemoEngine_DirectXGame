#include "Particle.hlsli"

StructuredBuffer<ParticleForGPU> gParticleForGPUs : register(t1);

cbuffer ParticleStart : register(b1) {
    uint gParticleStart;
};

VertexShaderOutput main(float4 position : POSITION0, uint instanceId : SV_InstanceID) {
    ParticleForGPU particle = gParticleForGPUs[gParticleStart + instanceId];
    VertexShaderOutput output;
    output.position = mul(position, particle.WVP);
    output.texcoord = float2(0.5, 0.5);
    output.color = particle.color;
    return output;
}
