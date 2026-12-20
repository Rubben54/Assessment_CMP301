// Generic full-screen post-processing shader (bloom bright pass, composite, emissive materials).
// Uses texture_vs + the pixel shader given to the constructor. Two input textures (t0, t1) and
// eight floats of parameters (two float4) that the pixel shader reads from cbuffer PostBuffer : register(b0).
#pragma once

#include "DXF.h"

using namespace std;
using namespace DirectX;

class PostShader : public BaseShader
{
private:
	struct PostBufferType
	{
		XMFLOAT4 p0;
		XMFLOAT4 p1;
	};

public:
	PostShader(ID3D11Device* device, HWND hwnd, const wchar_t* psFile);
	~PostShader();

	void setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection,
		ID3D11ShaderResourceView* texture0, ID3D11ShaderResourceView* texture1,
		const XMFLOAT4& p0, const XMFLOAT4& p1 = XMFLOAT4(0.0f, 0.0f, 0.0f, 0.0f));

private:
	void initShader(const wchar_t* vs, const wchar_t* ps);

	ID3D11Buffer* matrixBuffer = nullptr;
	ID3D11Buffer* postBuffer = nullptr;
	ID3D11SamplerState* sampleState = nullptr;
};
