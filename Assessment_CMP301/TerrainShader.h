#pragma once

#include "DXF.h"

using namespace std;
using namespace DirectX;

class TerrainShader : public BaseShader
{

private:
	struct MatrixBufferType { XMMATRIX world; XMMATRIX view; XMMATRIX projection; };
	struct TerrainBufferType {
		float heightScale;
		float uvStep;
		float cellSize;
		float padding;
	};
	struct LightBufferType {
		XMFLOAT4 ambientColour;
		XMFLOAT4 diffuse; 
		XMFLOAT3 direction; 
		float debugNormals; };

public:
	TerrainShader(ID3D11Device* device, HWND hwnd);
	~TerrainShader();
	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* grassTexture, ID3D11ShaderResourceView* rockTexture, ID3D11ShaderResourceView* mudTexture, ID3D11ShaderResourceView* heightMap,
		Light* light, float heightScale, float uvStep, float cellSize, bool debugNormals);

private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

	ID3D11Buffer* terrainBuffer = nullptr;
	ID3D11Buffer* lightBuffer = nullptr;
};

