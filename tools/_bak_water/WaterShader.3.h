#pragma once
#include "DXF.h"
using namespace DirectX;

struct WaterSettings
{
	float level = 0.075f;      // water surface in height map units (river bed 0.055, plateau 0.10)
	float riverEndZ = 10.5f;   // the river water stops here (world z); the waterfall is placed separately
	float maxDepth = 0.005f;   // water is discarded where the terrain is lower than level - maxDepth
	float amplitude = 0.2f, frequency = 0.3f, speed = 1.01f;
	float opacity = 0.5f, tiling = 20.0f;
	float fallX = 128.57f, fallZ = 5.43f, fallWidth = 12.17f, fallHeight = 30.2f;   // waterfall quad
};

class WaterShader : public BaseShader
{
public:
	struct WaterParams
	{
		XMFLOAT4 wave;    // x time, y amplitude, z frequency, w speed
		XMFLOAT4 look;    // x opacity, y tiling, z mode (0 river, 1 waterfall, 2 mist), w unused
		XMFLOAT4 river;   // x level, y maxDepth, zw unused
		XMFLOAT4 sunDir;  // xyz direction the sun shines in, w specular power
		XMFLOAT4 camPos; 
	};
	WaterShader(ID3D11Device* device, HWND hwnd);
	~WaterShader();
	void setShaderParameters(ID3D11DeviceContext* ctx, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection,
		ID3D11ShaderResourceView* waterTex, ID3D11ShaderResourceView* heightMap, const WaterParams& p);
private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

	struct MatrixBufferType { XMMATRIX world; XMMATRIX view; XMMATRIX projection; };
	ID3D11Buffer* waterBuffer = nullptr;
};
