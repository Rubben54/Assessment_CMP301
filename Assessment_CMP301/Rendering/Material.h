#pragma once

#include "RenderContext.h"

class Material
{
public:
	virtual ~Material() = default;

	virtual void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) = 0;
};
