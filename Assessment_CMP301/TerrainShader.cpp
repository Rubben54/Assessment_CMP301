#include "TerrainShader.h"

TerrainShader::TerrainShader(ID3D11Device* device, HWND hwnd) : BaseShader(device, hwnd)
{
	initShader(L"terrain_vs.cso", L"terrain_ps.cso");
}

TerrainShader::~TerrainShader()
{
	// Release the matrix buffer.
	if (matrixBuffer)
	{
		matrixBuffer->Release();
		matrixBuffer = 0;
	}

	if (terrainBuffer)
	{
		terrainBuffer->Release();
		terrainBuffer = 0;
	}

	if (lightBuffer)
	{
		lightBuffer->Release();
		lightBuffer = 0;
	}

	if (shadowSamplerState) 
	{
		shadowSamplerState->Release();
		shadowSamplerState = 0;
	}

	if (tessBuffer)
	{
		tessBuffer->Release();
		tessBuffer = 0;
	}

	if (statsQuery)
	{
		statsQuery->Release();
		statsQuery = 0;
	}

	// Release base shader components
	BaseShader::~BaseShader();
}

void TerrainShader::initShader(const wchar_t* vs, const wchar_t* ps)
{
	// Load (+ compile) shader files
	loadVertexShader(vs);
	loadHullShader(L"terrain_hs.cso");
	loadDomainShader(L"terrain_ds.cso");
	loadPixelShader(ps);
	// Setup the description of the dynamic matrix constant buffer that is in the vertex shader.
	D3D11_BUFFER_DESC matrixBufferDesc{};
	matrixBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	matrixBufferDesc.ByteWidth = sizeof(MatrixBufferType);
	matrixBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	matrixBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	matrixBufferDesc.MiscFlags = 0;
	matrixBufferDesc.StructureByteStride = 0;
	// Create the constant buffer pointer so we can access the vertex shader constant buffer from within this class.
	renderer->CreateBuffer(&matrixBufferDesc, NULL, &matrixBuffer);


	D3D11_BUFFER_DESC terrainBufferDesc{};
	terrainBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	terrainBufferDesc.ByteWidth = sizeof(TerrainBufferType);
	terrainBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	terrainBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	terrainBufferDesc.MiscFlags = 0;
	terrainBufferDesc.StructureByteStride = 0;
	// Create the constant buffer pointer so we can access the vertex shader constant buffer from within this class.
	renderer->CreateBuffer(&terrainBufferDesc, NULL, &terrainBuffer);


	D3D11_BUFFER_DESC lightBufferDesc{};
	lightBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	lightBufferDesc.ByteWidth = sizeof(LightBufferType);
	lightBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	lightBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	lightBufferDesc.MiscFlags = 0;
	lightBufferDesc.StructureByteStride = 0;
	// Create the constant buffer pointer so we can access the vertex shader constant buffer from within this class.
	renderer->CreateBuffer(&lightBufferDesc, NULL, &lightBuffer);

	D3D11_BUFFER_DESC tessBufferDesc{};
	tessBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	tessBufferDesc.ByteWidth = sizeof(TerrainTessBuffer);
	tessBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	tessBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	renderer->CreateBuffer(&tessBufferDesc, NULL, &tessBuffer);

	D3D11_QUERY_DESC queryDesc{};
	queryDesc.Query = D3D11_QUERY_PIPELINE_STATISTICS;
	renderer->CreateQuery(&queryDesc, &statsQuery);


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

	D3D11_SAMPLER_DESC shadowSamplerDesc{};
	shadowSamplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
	shadowSamplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_BORDER;
	shadowSamplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_BORDER;
	shadowSamplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_BORDER;
	shadowSamplerDesc.MipLODBias = 0.0f;
	shadowSamplerDesc.MaxAnisotropy = 1;
	shadowSamplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	shadowSamplerDesc.BorderColor[0] = 1.0f;
	shadowSamplerDesc.BorderColor[1] = 1.0f;
	shadowSamplerDesc.BorderColor[2] = 1.0f;
	shadowSamplerDesc.BorderColor[3] = 1.0f;
	renderer->CreateSamplerState(&shadowSamplerDesc, &shadowSamplerState);

}

void TerrainShader::setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection,
	ID3D11ShaderResourceView* grassTexture, ID3D11ShaderResourceView* rockTexture, ID3D11ShaderResourceView* mudTexture, ID3D11ShaderResourceView* heightMap,
	Light* const* lights, ID3D11ShaderResourceView* const* shadowMaps,
	float heightScale, float uvStep, float cellSize, bool debugNormals, float shadowBias, float spotAngleDegrees,
	const XMFLOAT3& cameraPos, const TerrainTessSettings& tess)
{
	D3D11_MAPPED_SUBRESOURCE mappedResource;

	// Matrices (world, view, projection + view/projection of every light; light 0 is orthographic, 1..2 perspective)
	deviceContext->Map(matrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	MatrixBufferType* dataPtr = (MatrixBufferType*)mappedResource.pData;
	dataPtr->world = XMMatrixTranspose(world);
	dataPtr->view = XMMatrixTranspose(view);
	dataPtr->projection = XMMatrixTranspose(projection);
	for (int i = 0; i < 3; i++)
	{
		dataPtr->lightView[i] = XMMatrixTranspose(lights[i]->getViewMatrix());
		dataPtr->lightProjection[i] = XMMatrixTranspose(i == 0 ? lights[i]->getOrthoMatrix() : lights[i]->getProjectionMatrix());
	}
	deviceContext->Unmap(matrixBuffer, 0);
	deviceContext->DSSetConstantBuffers(0, 1, &matrixBuffer);   // the domain shader does what the vertex shader used to do

	// Terrain parameters
	deviceContext->Map(terrainBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	TerrainBufferType* terrainPtr = (TerrainBufferType*)mappedResource.pData;
	terrainPtr->heightScale = heightScale;
	terrainPtr->uvStep = uvStep;
	terrainPtr->cellSize = cellSize;
	terrainPtr->padding = 0.f;
	deviceContext->Unmap(terrainBuffer, 0);

	// Lights
	deviceContext->Map(lightBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	LightBufferType* lightPtr = (LightBufferType*)mappedResource.pData;
	lightPtr->ambientColour = lights[0]->getAmbientColour();
	lightPtr->params = XMFLOAT4(debugNormals ? 1.0f : 0.0f, shadowBias, shadowBias * 100.0f, tess.debugColour ? 1.0f : 0.0f);   // spot bias is in world units; w = debug tessellation colours
	float spotCos = cosf(XMConvertToRadians(spotAngleDegrees));
	for (int i = 0; i < 3; i++)
	{
		XMFLOAT4 d = lights[i]->getDiffuseColour();
		XMFLOAT3 p = lights[i]->getPosition();
		XMFLOAT3 dir = lights[i]->getDirection();
		XMVECTOR n = XMVector3Normalize(XMLoadFloat3(&dir));
		XMStoreFloat3(&dir, n);
		lightPtr->lights[i].diffuse = d;
		lightPtr->lights[i].position = XMFLOAT4(p.x, p.y, p.z, 1.0f);
		lightPtr->lights[i].direction = XMFLOAT4(dir.x, dir.y, dir.z, i == 0 ? 0.0f : spotCos);
	}
	deviceContext->Unmap(lightBuffer, 0);

	// Tessellation constants for the hull shader (camera position and factor parameters)
	deviceContext->Map(tessBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	FillTerrainTessBuffer((TerrainTessBuffer*)mappedResource.pData, world, cameraPos, tess, heightScale);
	deviceContext->Unmap(tessBuffer, 0);

	deviceContext->HSSetConstantBuffers(0, 1, &tessBuffer);
	deviceContext->HSSetShaderResources(0, 1, &heightMap);
	deviceContext->HSSetSamplers(0, 1, &sampleState);

	deviceContext->DSSetConstantBuffers(1, 1, &terrainBuffer);
	deviceContext->DSSetShaderResources(0, 1, &heightMap);
	deviceContext->DSSetSamplers(0, 1, &sampleState);

	deviceContext->PSSetConstantBuffers(0, 1, &lightBuffer);
	deviceContext->PSSetShaderResources(0, 1, &grassTexture);
	deviceContext->PSSetShaderResources(1, 1, &rockTexture);
	deviceContext->PSSetShaderResources(2, 1, &mudTexture);
	deviceContext->PSSetShaderResources(3, 1, &heightMap);
	deviceContext->PSSetShaderResources(4, 3, shadowMaps);   // t4 = sun, t5 = spot 1, t6 = spot 2
	deviceContext->PSSetSamplers(0, 1, &sampleState);
	deviceContext->PSSetSamplers(1, 1, &shadowSamplerState);
}

void TerrainShader::beginStats(ID3D11DeviceContext* deviceContext)
{
	if (!statsQuery) return;

	// Collect the result of an earlier frame if it is ready (never waits for the GPU)
	if (statsInFlight)
	{
		D3D11_QUERY_DATA_PIPELINE_STATISTICS stats;
		if (deviceContext->GetData(statsQuery, &stats, sizeof(stats), D3D11_ASYNC_GETDATA_DONOTFLUSH) == S_OK)
		{
			lastTriangles = stats.CInvocations;
			statsInFlight = false;
		}
	}

	// Only start a new measurement when the query is free
	if (!statsInFlight)
	{
		deviceContext->Begin(statsQuery);
		statsActive = true;
	}
}

void TerrainShader::endStats(ID3D11DeviceContext* deviceContext)
{
	if (statsActive)
	{
		deviceContext->End(statsQuery);
		statsActive = false;
		statsInFlight = true;
	}
}
