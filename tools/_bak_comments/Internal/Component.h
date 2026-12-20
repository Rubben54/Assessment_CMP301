#pragma once

#include "../Rendering/RenderContext.h"

class GameObject;
class Transform;

class Component
{
public:
	virtual ~Component() = default;

	virtual void Update(float /*deltaTime*/) {}
	virtual void Render(const RenderContext& /*rc*/) {}

	Transform* GetTransform() const;	// defined in GameObject.cpp

	GameObject* ownerGO = nullptr;		// set by GameObject::AddComponent
};
