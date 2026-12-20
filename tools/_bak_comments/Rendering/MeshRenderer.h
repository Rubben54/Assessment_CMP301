#pragma once

#include "BaseMesh.h"
#include "../Internal/Component.h"
#include "Material.h"

// Draws a framework mesh (CubeMesh, PlaneMesh, AModel, ...) with a Material at its owner's world matrix.
// Mesh and material are NOT owned: keep them alive somewhere else (e.g. in App1).
class MeshRenderer : public Component
{
public:
	void SetMesh(BaseMesh* m) { mesh = m; }
	void SetMaterial(Material* m) { material = m; }

	// Whether this object is drawn in passes that set RenderContext::overrideMaterial (shadow depth passes).
	void SetCastShadows(bool value) { castShadows = value; }
	bool GetCastShadows() const { return castShadows; }

	// Material used for THIS object in depth passes. Needed when the depth shader must reproduce the object's own
	// vertex deformation (the terrain). If null, the pass's RenderContext::overrideMaterial is used.
	void SetDepthMaterial(Material* m) { depthMaterial = m; }

	// Meshes drawn through a BaseMesh pointer always get the default topology argument, even if their own
	// sendData() has a different default (TessellationMesh). So the topology is passed explicitly here:
	// use D3D11_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST (or _4_) for tessellated meshes.
	void SetTopology(D3D_PRIMITIVE_TOPOLOGY t) { topology = t; }

	void Render(const RenderContext& rc) override;

private:
	BaseMesh* mesh = nullptr;
	Material* material = nullptr;
	Material* depthMaterial = nullptr;
	bool castShadows = true;
	D3D_PRIMITIVE_TOPOLOGY topology = D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
};
