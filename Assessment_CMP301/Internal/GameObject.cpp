#include "GameObject.h"

#include <algorithm>

Transform* Component::GetTransform() const
{
	return ownerGO ? &ownerGO->transform : nullptr;
}

GameObject::GameObject(const std::string& objectName)
	: name(objectName)
{
	transform.ownerGO = this;
}

GameObject* GameObject::AddChild(std::unique_ptr<GameObject> child)
{
	GameObject* raw = child.get();
	raw->parent = this;
	children.push_back(std::move(child));
	raw->SetDirty();	
	return raw;
}

std::unique_ptr<GameObject> GameObject::RemoveChild(GameObject* child)
{
	auto it = std::find_if(children.begin(), children.end(),
		[child](const std::unique_ptr<GameObject>& c) { return c.get() == child; });

	if (it == children.end())
	{
		return nullptr;
	}

	std::unique_ptr<GameObject> removed = std::move(*it);
	children.erase(it);
	removed->parent = nullptr;
	removed->SetDirty();
	return removed;
}

void GameObject::Find(const std::string& searchName, std::vector<GameObject*>& results)
{
	if (name == searchName)
	{
		results.push_back(this);
	}
	for (const auto& child : children)
	{
		child->Find(searchName, results);
	}
}

Component* GameObject::AddComponent(std::unique_ptr<Component> component)
{
	Component* raw = component.get();
	raw->ownerGO = this;
	components.push_back(std::move(component));
	return raw;
}

void GameObject::RemoveComponent(Component* component)
{
	components.erase(
		std::remove_if(components.begin(), components.end(),
			[component](const std::unique_ptr<Component>& c) { return c.get() == component; }),
		components.end());
}

void GameObject::SetDirty()
{
	transform.MakeDirty();
	for (const auto& child : children)
	{
		child->SetDirty();
	}
}

void GameObject::Update(float deltaTime)
{
	if (!active) return;

	for (const auto& component : components)
	{
		component->Update(deltaTime);
	}
	for (const auto& child : children)
	{
		child->Update(deltaTime);
	}
}

void GameObject::Render(const RenderContext& rc)
{
	if (!active) return;

	for (const auto& component : components)
	{
		component->Render(rc);
	}
	for (const auto& child : children)
	{
		child->Render(rc);
	}
}
