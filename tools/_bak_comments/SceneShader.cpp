#include "SceneShader.h"

SceneShader::SceneShader(ID3D11Device* device, HWND hwnd) : BaseShader(device, hwnd)
{
	initShader(L"scene_vs.cso", L"scene_ps.cso");
}

SceneShader::~SceneShader()
{
	// Release the matrix buffer.
	if (matrixBuffer)
	{
		matrixBuffer->Release();
		matrixBuffer = 0;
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
	// Release base shader components
	BaseShader::~BaseShader();
}

void SceneShader::initShader(const wchar_t* vs, const wchar_t* ps)
{
	// Load (+ compile) shader files
	loadVertexShader(vs);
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

	D3D11_BUFFER_DESC lightBufferDesc{};
	lightBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	lightBufferDesc.ByteWidth = sizeof(LightBufferType);
	lightBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	lightBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	lightBufferDesc.MiscFlags = 0;
	lightBufferDesc.StructureByteStride = 0;

	// Create the constant buffer pointer so we can access the vertex shader constant buffer from within this class.
	renderer->CreateBuffer(&lightBufferDesc, NULL, &lightBuffer);

	// Sampler for the object's texture (wrap, anisotropic, same as the terrain)
	D3D11_SAMPLER_DESC samplerDesc{};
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

	// Sampler for the shadow maps (point, white border so anything outside a map is lit)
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

void SceneShader::setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection,
	ID3D11ShaderResourceView* texture, Light* const* lights, ID3D11ShaderResourceView* const* shadowMaps,
	float shadowBias, float spotAngleDegrees)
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
	deviceContext->VSSetConstantBuffers(0, 1, &matrixBuffer);
	// Lights
	deviceContext->Map(lightBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	LightBufferType* lightPtr = (LightBufferType*)mappedResource.pData;
	lightPtr->ambientColour = lights[0]->getAmbientColour();
	lightPtr->params = XMFLOAT4(0.0f, shadowBias, shadowBias * 100.0f, 0.0f);   // spot bias is in world units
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

	deviceContext->PSSetConstantBuffers(0, 1, &lightBuffer);
	deviceContext->PSSetShaderResources(0, 1, &texture);
	deviceContext->PSSetShaderResources(4, 3, shadowMaps);   // t4 = sun, t5 = spot 1, t6 = spot 2
	deviceContext->PSSetSamplers(0, 1, &sampleState);
	deviceContext->PSSetSamplers(1, 1, &shadowSamplerState);
}
