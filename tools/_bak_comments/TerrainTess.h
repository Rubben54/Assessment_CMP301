// Settings and constant buffer layout shared by the terrain tessellation shaders (main pass and shadow depth pass).
#pragma once

#include <DirectXMath.h>

// Edited from the UI in App1. The materials keep a pointer to this struct and read it every frame.
struct TerrainTessSettings
{
	bool dynamic = true;        // true: factor from camera distance + slope, false: one fixed factor for every edge
	float fixedFactor = 8.0f;   // used when dynamic is off (8 on an 8 x 8 unit patch = one cell per unit, like the old plane)
	float minFactor = 3.0f;     // factor at far distance
	float maxFactor = 16.0f;    // factor at near distance
	float nearDist = 40.0f;     // distance at (or below) which the maximum factor is used
	float farDist = 300.0f;     // distance at (or above) which the minimum factor is used
	float slopeWeight = 1.5f;   // how much the change of slope along an edge adds to the factor
	bool debugColour = false;   // colour the terrain by tessellation factor (green = few triangles, red = many)
};

// Hull shader constant buffer (register b0 of the hull stage). Must match cbuffer TessBuffer in terrain_hs.hlsl.
struct TerrainTessBuffer
{
	DirectX::XMMATRIX world;       // transposed, to take patch corners to world space
	DirectX::XMFLOAT4 camera;      // xyz = camera world position, w = 1 dynamic / 0 fixed
	DirectX::XMFLOAT4 distances;   // x = min factor, y = max factor, z = near distance, w = far distance
	DirectX::XMFLOAT4 extra;       // x = slope weight, y = fixed factor, z = height scale, w = unused
};

inline void FillTerrainTessBuffer(TerrainTessBuffer* b, const DirectX::XMMATRIX& world, const DirectX::XMFLOAT3& cameraPos,
	const TerrainTessSettings& t, float heightScale)
{
	b->world = DirectX::XMMatrixTranspose(world);
	b->camera = DirectX::XMFLOAT4(cameraPos.x, cameraPos.y, cameraPos.z, t.dynamic ? 1.0f : 0.0f);
	b->distances = DirectX::XMFLOAT4(t.minFactor, t.maxFactor, t.nearDist, t.farDist);
	b->extra = DirectX::XMFLOAT4(t.slopeWeight, t.fixedFactor, heightScale, 0.0f);
}
