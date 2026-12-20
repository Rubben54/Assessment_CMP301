#include "TerrainPatchMesh.h"

TerrainPatchMesh::TerrainPatchMesh(ID3D11Device* device, ID3D11DeviceContext* deviceContext, int patchesPerSide, float terrainSize)
{
	this->patchesPerSide = patchesPerSide;
	this->terrainSize = terrainSize;
	initBuffers(device);
}

TerrainPatchMesh::~TerrainPatchMesh()
{
	BaseMesh::~BaseMesh();
}

void TerrainPatchMesh::initBuffers(ID3D11Device* device)
{
	const int patchCount = patchesPerSide * patchesPerSide;
	vertexCount = patchCount * 4;
	indexCount = vertexCount;   

	VertexType* vertices = new VertexType[vertexCount];
	unsigned long* indices = new unsigned long[indexCount];

	const float step = terrainSize / (float)patchesPerSide;
	int index = 0;
	for (int j = 0; j < patchesPerSide; j++)
	{
		for (int i = 0; i < patchesPerSide; i++)
		{
			const float x0 = i * step;
			const float x1 = (i + 1) * step;
			const float z0 = j * step;
			const float z1 = (j + 1) * step;

			const float xs[4] = { x0, x0, x1, x1 };
			const float zs[4] = { z0, z1, z1, z0 };
			for (int k = 0; k < 4; k++)
			{
				vertices[index].position = XMFLOAT3(xs[k], 0.0f, zs[k]);
				vertices[index].texture = XMFLOAT2(xs[k] / terrainSize, zs[k] / terrainSize);
				vertices[index].normal = XMFLOAT3(0.0f, 1.0f, 0.0f);
				indices[index] = index;
				index++;
			}
		}
	}

	D3D11_BUFFER_DESC vertexBufferDesc{};
	vertexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	vertexBufferDesc.ByteWidth = sizeof(VertexType) * vertexCount;
	vertexBufferDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	D3D11_SUBRESOURCE_DATA vertexData{};
	vertexData.pSysMem = vertices;
	device->CreateBuffer(&vertexBufferDesc, &vertexData, &vertexBuffer);

	D3D11_BUFFER_DESC indexBufferDesc{};
	indexBufferDesc.Usage = D3D11_USAGE_DEFAULT;
	indexBufferDesc.ByteWidth = sizeof(unsigned long) * indexCount;
	indexBufferDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;
	D3D11_SUBRESOURCE_DATA indexData{};
	indexData.pSysMem = indices;
	device->CreateBuffer(&indexBufferDesc, &indexData, &indexBuffer);

	delete[] vertices;
	delete[] indices;
}
