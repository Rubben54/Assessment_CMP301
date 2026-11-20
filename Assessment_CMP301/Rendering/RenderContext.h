#pragma once

#include <d3d11.h>
#include <DirectXMath.h>

class Material;

// Everything a component needs to draw itself in the current pass.
// Build one per pass (main camera, each light's depth pass, ...) and hand it to GameObject::Render().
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

	// Stored as XMFLOAT4X4 so the struct has no alignment requirements.
	DirectX::XMFLOAT4X4 viewMatrix;
	DirectX::XMFLOAT4X4 projectionMatrix;

	// When set, every MeshRenderer that has castShadows == true draws with THIS material instead of its own,
	// and MeshRenderers with castShadows == false are skipped. This is the depth pass for shadow maps:
	// same scene walk, different shader, light's view/projection in the context.
	Material* overrideMaterial = nullptr;
};
