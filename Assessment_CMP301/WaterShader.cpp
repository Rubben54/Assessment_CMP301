#include "WaterShader.h"

WaterShader::WaterShader(ID3D11Device* device, HWND hwnd) : BaseShader(device, hwnd)
{
	initShader(L"water_vs.cso", L"water_ps.cso");
}

void WaterShader::initShader(const wchar_t* vs, const wchar_t* ps)
{
	loadVertexShader(vs);
	loadPixelShader(ps);

	D3D11_BUFFER_DESC d{};
	d.Usage = D3D11_USAGE_DYNAMIC;
	d.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	d.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	d.ByteWidth = sizeof(MatrixBufferType);
	renderer->CreateBuffer(&d, NULL, &matrixBuffer);
	d.ByteWidth = sizeof(WaterParams);
	renderer->CreateBuffer(&d, NULL, &waterBuffer);

	D3D11_SAMPLER_DESC s{};
	s.Filter = D3D11_FILTER_ANISOTROPIC;
	s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	s.MaxAnisotropy = 1;
	s.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	s.MaxLOD = D3D11_FLOAT32_MAX;
	renderer->CreateSamplerState(&s, &sampleState);
}

WaterShader::~WaterShader()
{
	if (waterBuffer) { waterBuffer->Release(); waterBuffer = 0; }
	if (matrixBuffer) { matrixBuffer->Release(); matrixBuffer = 0; }
	BaseShader::~BaseShader();
}

void WaterShader::setShaderParameters(ID3D11DeviceContext* ctx, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection,
	ID3D11ShaderResourceView* waterTex, ID3D11ShaderResourceView* heightMap, const WaterParams& p)
{
	D3D11_MAPPED_SUBRESOURCE m;
	ctx->Map(matrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
	MatrixBufferType* mb = (MatrixBufferType*)m.pData;
	mb->world = XMMatrixTranspose(world);
	mb->view = XMMatrixTranspose(view);
	mb->projection = XMMatrixTranspose(projection);
	ctx->Unmap(matrixBuffer, 0);
	ctx->VSSetConstantBuffers(0, 1, &matrixBuffer);

	ctx->Map(waterBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
	*(WaterParams*)m.pData = p;
	ctx->Unmap(waterBuffer, 0);
	ctx->VSSetConstantBuffers(1, 1, &waterBuffer);
	ctx->PSSetConstantBuffers(0, 1, &waterBuffer); 

	ctx->PSSetShaderResources(0, 1, &waterTex);      
	ctx->PSSetShaderResources(1, 1, &heightMap);    
	ctx->PSSetSamplers(0, 1, &sampleState);
}