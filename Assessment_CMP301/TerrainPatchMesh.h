#pragma once

#include "DXF.h"

class TerrainPatchMesh : public BaseMesh
{
public:
	TerrainPatchMesh(ID3D11Device* device, ID3D11DeviceContext* deviceContext, int patchesPerSide, float terrainSize);
	~TerrainPatchMesh();

protected:
	void initBuffers(ID3D11Device* device) override;

private:
	int patchesPerSide;
	float terrainSize;
};
