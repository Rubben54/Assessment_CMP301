#pragma once

#include "BaseMesh.h"
#include "../Internal/Component.h"
#include "Material.h"


class MeshRenderer : public Component
{
public:
	void SetMesh(BaseMesh* m) { mesh = m; }
	void SetMaterial(Material* m) { material = m; }


	void SetCastShadows(bool value) { castShadows = value; }
	bool GetCastShadows() const { return castShadows; }


	void SetDepthMaterial(Material* m) { depthMaterial = m; }

	void SetTopology(D3D_PRIMITIVE_TOPOLOGY t) { topology = t; }

	void Render(const RenderContext& rc) override;

private:
	BaseMesh* mesh = nullptr;
	Material* material = nullptr;
	Material* depthMaterial = nullptr;
	bool castShadows = true;
	D3D_PRIMITIVE_TOPOLOGY topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
};
