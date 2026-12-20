#include "MeshRenderer.h"
#include "../Internal/GameObject.h"

void MeshRenderer::Render(const RenderContext& rc)
{
	if (!mesh || !ownerGO) return;

	Material* m = material;
	if (rc.overrideMaterial)
	{
		// Depth pass (or any other pass that replaces the material): only casters take part.
		if (!castShadows) return;
		m = depthMaterial ? depthMaterial : rc.overrideMaterial;
	}
	if (!m) return;

	mesh->sendData(rc.deviceContext, topology);
	m->Draw(rc, ownerGO->transform.GetWorldMatrix(), mesh->getIndexCount());
}
