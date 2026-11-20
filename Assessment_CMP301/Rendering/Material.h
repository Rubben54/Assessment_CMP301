#pragma once

#include "RenderContext.h"

// A material = "which shader, with which parameters". It replaces the old OpenGL Material::Apply().
// There is no fixed-function state in D3D11, so each concrete material wraps one of your BaseShader
// subclasses and forwards its setShaderParameters() / render() calls.
//
// MeshRenderer has already called mesh->sendData() before Draw(), so Draw() only has to set the
// shader parameters and call shader->render(deviceContext, indexCount).
//
// A material is not owned by the renderers that point to it: create it once, keep it alive for as
// long as anything uses it, and share it between objects.
class Material
{
public:
	virtual ~Material() = default;

	virtual void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) = 0;
};
