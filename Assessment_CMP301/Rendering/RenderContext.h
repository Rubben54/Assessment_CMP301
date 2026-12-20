#pragma once

#include <d3d11.h>
#include <DirectXMath.h>

class Material;

struct RenderContext
{
	RenderContext(ID3D11DeviceContext* context, const DirectX::XMMATRIX& view, const DirectX::XMMATRIX& projection)
		: deviceContext(context)
	{
		DirectX::XMStoreFloat4x4(&viewMatrix, view);
		DirectX::XMStoreFloat4x4(&projectionMatrix, projection);
	}

	DirectX::XMMATRIX View() const { return DirectX::XMLoadFloat4x4(&viewMatrix); }
	DirectX::XMMATRIX Projection() const { return DirectX::XMLoadFloat4x4(&projectionMatrix); }

	ID3D11DeviceContext* deviceContext = nullptr;


	DirectX::XMFLOAT4X4 viewMatrix;
	DirectX::XMFLOAT4X4 projectionMatrix;


	Material* overrideMaterial = nullptr;
};
