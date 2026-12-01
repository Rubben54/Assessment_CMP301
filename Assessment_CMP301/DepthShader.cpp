#include "DepthShader.h"

DepthShader::DepthShader(ID3D11Device* device, HWND hwnd) : BaseShader(device, hwnd)
{
	initShader(L"depth_vs.cso", nullptr);
}

DepthShader::~DepthShader()
{
	// Release the matrix buffer.
	if (depthBuffer)
	{
		depthBuffer->Release();
		depthBuffer = 0;
	}
	// Release base shader components
	BaseShader::~BaseShader();
}

void DepthShader::initShader(const wchar_t* vs, const wchar_t* ps)
{
	// Load (+ compile) shader files
	loadVertexShader(vs);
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
}

void DepthShader::setShaderParameters(ID3D11DeviceContext* deviceContext, const XMMATRIX& world, const XMMATRIX& view, const XMMATRIX& projection)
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
	deviceContext->Unmap(depthBuffer, 0);
	bufferNumber = 0;
	deviceContext->VSSetConstantBuffers(bufferNumber, 1, &depthBuffer);
}


