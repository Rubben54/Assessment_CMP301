#pragma once

#include "DXF.h"

using namespace std;
using namespace DirectX;

class TerrainDepthShader : public BaseShader
{

private: 
	struct DepthBufferType {
		XMMATRIX world;
		XMMATRIX view;
		XMMATRIX projection;
	};

	struct TerrainBufferType {
		float heightScale;
		XMFLOAT3 padding;
	};

public:
	TerrainDepthShader(ID3D11Device* device, HWND hwnd);
	~TerrainDepthShader();
	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* heightMap, float heightScale);

private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

	ID3D11Buffer* depthBuffer = nullptr;
	ID3D11Buffer* terrainBuffer = nullptr;
	ID3D11SamplerState* sampleState = nullptr;
};

