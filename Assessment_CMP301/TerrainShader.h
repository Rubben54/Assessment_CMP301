#pragma once

#include "DXF.h"
#include "TerrainTess.h"

using namespace std;
using namespace DirectX;

class TerrainShader : public BaseShader
{

private:
	struct MatrixBufferType { 
		XMMATRIX world; 
		XMMATRIX view; 
		XMMATRIX projection;
		XMMATRIX lightView[3];         // 0 = sun, 1..2 = spot lights
		XMMATRIX lightProjection[3];
	};
	struct TerrainBufferType {
		float heightScale;
		float uvStep;
		float cellSize;
		float padding;
	};
	struct LightData {
		XMFLOAT4 diffuse;
		XMFLOAT4 position;
		XMFLOAT4 direction;   // w = cos(cone half angle)
	};
	struct LightBufferType {
		XMFLOAT4 ambientColour;
		XMFLOAT4 params;      // x = debugNormals, y = sun bias, z = spot bias, w = unused
		LightData lights[3];
	};

public:
	TerrainShader(ID3D11Device* device, HWND hwnd);
	~TerrainShader();
	// lights[0] = sun (orthographic), lights[1..2] = spot lights (perspective); shadowMaps likewise.
	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection,
		ID3D11ShaderResourceView* grassTexture, ID3D11ShaderResourceView* rockTexture, ID3D11ShaderResourceView* mudTexture, ID3D11ShaderResourceView* heightMap,
		Light* const* lights, ID3D11ShaderResourceView* const* shadowMaps,
		float heightScale, float uvStep, float cellSize, bool debugNormals, float shadowBias, float spotAngleDegrees,
		const XMFLOAT3& cameraPos, const TerrainTessSettings& tess);

	// Number of triangles the terrain draw sent to the rasteriser (pipeline statistics query, result of an earlier frame).
	// Call beginStats() just before and endStats() just after render().
	void beginStats(ID3D11DeviceContext* deviceContext);
	void endStats(ID3D11DeviceContext* deviceContext);
	unsigned long long getTriangles() const { return lastTriangles; }

private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

	ID3D11Buffer* terrainBuffer = nullptr;
	ID3D11Buffer* lightBuffer = nullptr;
	ID3D11SamplerState* shadowSamplerState = nullptr;
	ID3D11Buffer* tessBuffer = nullptr;       // hull shader constants (camera, factor parameters)
	ID3D11Query* statsQuery = nullptr;
	bool statsActive = false;                 // Begin() was called for this frame
	bool statsInFlight = false;               // a finished query is waiting for GetData()
	unsigned long long lastTriangles = 0;

};

