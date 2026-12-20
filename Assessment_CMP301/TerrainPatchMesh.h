// A square grid of quad patches (4 control points each) for the tessellated terrain.
// Control point order of every patch, seen from above with x to the right and z up:
//   0 = (x0, z0)   1 = (x0, z1)   2 = (x1, z1)   3 = (x1, z0)
// so edge 0 (u = 0) is 0-1, edge 1 (v = 0) is 0-3, edge 2 (u = 1) is 3-2, edge 3 (v = 1) is 1-2 (u along x, v along z).
// The UV of a control point is its position divided by the terrain size, the same mapping the old PlaneMesh used.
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
