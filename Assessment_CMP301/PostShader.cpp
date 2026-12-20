#include "PostShader.h"

PostShader::PostShader(ID3D11Device* device, HWND hwnd, const wchar_t* psFile) : BaseShader(device, hwnd)
{
	initShader(L"texture_vs.cso", psFile);
}

PostShader::~PostShader()
{
	if (sampleState) { sampleState->Release(); sampleState = 0; }
	if (matrixBuffer) { matrixBuffer->Release(); matrixBuffer = 0; }
	if (postBuffer) { postBuffer->Release(); postBuffer = 0; }
	if (layout) { layout->Release(); layout = 0; }

	//Release base shader components
	BaseShader::~BaseShader();
}

void PostShader::initShader(const wchar_t* vsFilename, const wchar_t* psFilename)
{
	loadVertexShader(vsFilename);
	loadPixelShader(psFilename);

	D3D11_BUFFER_DESC matrixBufferDesc;
	matrixBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	matrixBufferDesc.ByteWidth = sizeof(MatrixBufferType);
	matrixBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	matrixBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	matrixBufferDesc.MiscFlags = 0;
	matrixBufferDesc.StructureByteStride = 0;
	renderer->CreateBuffer(&matrixBufferDesc, NULL, &matrixBuffer);

	D3D11_BUFFER_DESC postBufferDesc;
	postBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	postBufferDesc.ByteWidth = sizeof(PostBufferType);  
	postBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	postBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	postBufferDesc.MiscFlags = 0;
	postBufferDesc.StructureByteStride = 0;
	renderer->CreateBuffer(&postBufferDesc, NULL, &postBuffer);

	D3D11_SAMPLER_DESC samplerDesc;
	samplerDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	samplerDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	samplerDesc.MipLODBias = 0.0f;
	samplerDesc.MaxAnisotropy = 1;
	samplerDesc.ComparisonFunc = D3D11_COMPARISON_ALWAYS;
	samplerDesc.BorderColor[0] = 0;
	samplerDesc.BorderColor[1] = 0;
	samplerDesc.BorderColor[2] = 0;
	samplerDesc.BorderColor[3] = 0;
	samplerDesc.MinLOD = 0;
	samplerDesc.MaxLOD = D3D11_FLOAT32_MAX;
	renderer->CreateSamplerState(&samplerDesc, &sampleState);
}

void PostShader::setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& worldMatrix, const XMMATRIX& viewMatrix, const XMMATRIX& projectionMatrix,
	ID3D11ShaderResourceView* texture0, ID3D11ShaderResourceView* texture1, const XMFLOAT4& p0, const XMFLOAT4& p1)
{
	D3D11_MAPPED_SUBRESOURCE mappedResource;

	deviceContext->Map(matrixBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	MatrixBufferType* dataPtr = (MatrixBufferType*)mappedResource.pData;
	dataPtr->world = XMMatrixTranspose(worldMatrix);
	dataPtr->view = XMMatrixTranspose(viewMatrix);
	dataPtr->projection = XMMatrixTranspose(projectionMatrix);
	deviceContext->Unmap(matrixBuffer, 0);
	deviceContext->VSSetConstantBuffers(0, 1, &matrixBuffer);

	deviceContext->Map(postBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mappedResource);
	PostBufferType* postPtr = (PostBufferType*)mappedResource.pData;
	postPtr->p0 = p0;
	postPtr->p1 = p1;
	deviceContext->Unmap(postBuffer, 0);
	deviceContext->PSSetConstantBuffers(0, 1, &postBuffer);

	ID3D11ShaderResourceView* srvs[2] = { texture0, texture1 };
	deviceContext->PSSetShaderResources(0, 2, srvs);
	deviceContext->PSSetSamplers(0, 1, &sampleState);
}
