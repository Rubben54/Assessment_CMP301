#include "TerrainDepthShader.h"

TerrainDepthShader::TerrainDepthShader(ID3D11Device* device, HWND hwnd) : BaseShader(device, hwnd)
{
	initShader(L"terrain_vs.cso", nullptr);
}

TerrainDepthShader::~TerrainDepthShader()
{
	// Release the matrix buffer.
	if (depthBuffer)
	{
		depthBuffer->Release();
		depthBuffer = 0;
	}
	if (terrainBuffer)
	{
		terrainBuffer->Release();
		terrainBuffer = 0;
	}
	if (tessBuffer)
	{
		tessBuffer->Release();
		tessBuffer = 0;
	}
	// Release base shader components
	BaseShader::~BaseShader();
}

void TerrainDepthShader::initShader(const wchar_t* vs, const wchar_t* ps)
{
	// Load (+ compile) shader files
	loadVertexShader(vs);                        // same pass-through vertex and hull shaders as the main pass
	loadHullShader(L"terrain_hs.cso");
	loadDomainShader(L"terrain_depth_ds.cso");   // no pixel shader: depth only

	// Setup the description of the dynamic matrix constant buffer that is in the vertex shader.
	D3D11_BUFFER_DESC depthBufferDesc{};
	depthBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	depthBufferDesc.ByteWidth = sizeof(DepthBufferType);
	depthBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	depthBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	depthBufferDesc.MiscFlags = 0;
	depthBufferDesc.StructureByteStride = 0;

	// Create the constant buffer pointer so we can access the vertex shader constant buffer from within this class.
	renderer->CreateBuffer(&depthBufferDesc, NULL, &depthBuffer);
	D3D11_BUFFER_DESC terrainBufferDesc{};
	terrainBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	terrainBufferDesc.ByteWidth = sizeof(TerrainBufferType);
	terrainBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	terrainBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	terrainBufferDesc.MiscFlags = 0;
	terrainBufferDesc.StructureByteStride = 0;

	D3D11_SAMPLER_DESC samplerDesc;
	samplerDesc.Filter = D3D11_FILTER_ANISOTROPIC;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.MinLOD = 0.0f;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
	renderer->CreateSamplerState(&samplerDesc, &sampleState);

	// Create the constant buffer pointer so we can access the vertex shader constant buffer from within this class.
	renderer->CreateBuffer(&terrainBufferDesc, NULL, &terrainBuffer);

	D3D11_BUFFER_DESC tessBufferDesc{};
	tessBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	tessBufferDesc.ByteWidth = sizeof(TerrainTessBuffer);
	tessBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	tessBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	renderer->CreateBuffer(&tessBufferDesc, NULL, &tessBuffer);
}

void TerrainDepthShader::setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection, ID3D11ShaderResourceView* heightMap, float heightScale,
	const XMFLOAT3& cameraPos, const TerrainTessSettings& tess)
{
	HRESULT result;
	D3D11_MAPPED_SUBRESOURCE mappedResource;
	DepthBufferType* dataPtr;
	unsigned int bufferNumber;
	// Transpose the matrices to prepare them for the shader.
	XMMATRIX tworld = XMMatrixTranspose(world);
	XMMATRIX tview = XMMatrixTranspose(view);
	XMMATRIX tproj = XMMatrixTranspose(projection);
	// Lock the constant buffer so it can be written to.
	result = deviceContext->Map(depthBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	dataPtr = (DepthBufferType*)mappedResource.pData;
	dataPtr->world = tworld;	// Copy the matrices into the constant buffer.
	dataPtr->view = tview;
	dataPtr->projection = tproj;
	deviceContext->Unmap(depthBuffer, 0);	// Unlock the constant buffer.
	bufferNumber = 0;	// Set the position of the constant buffer in the vertex shader.
	deviceContext->DSSetConstantBuffers(bufferNumber, 1, &depthBuffer);
	TerrainBufferType* terrainPtr;
	deviceContext->Map(terrainBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	terrainPtr = (TerrainBufferType*)mappedResource.pData;
	terrainPtr->heightScale = heightScale;
	terrainPtr->padding = XMFLOAT3(0.f, 0.f, 0.f);
	deviceContext->Unmap(terrainBuffer, 0);
	bufferNumber = 1;	// Set the position of the constant buffer in the vertex shader.
	deviceContext->DSSetConstantBuffers(bufferNumber, 1, &terrainBuffer);

	// Hull shader constants (the world matrix passed here is the one of the terrain object)
	deviceContext->Map(tessBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	FillTerrainTessBuffer((TerrainTessBuffer*)mappedResource.pData, world, cameraPos, tess, heightScale);
	deviceContext->Unmap(tessBuffer, 0);
	deviceContext->HSSetConstantBuffers(0, 1, &tessBuffer);
	deviceContext->HSSetShaderResources(0, 1, &heightMap);
	deviceContext->HSSetSamplers(0, 1, &sampleState);

	deviceContext->DSSetShaderResources(0, 1, &heightMap);
	deviceContext->DSSetSamplers(0, 1, &sampleState);
}