#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "Component.h"
#include "Transform.h"

class GameObject
{
public:
	explicit GameObject(const std::string& name = "GameObject");

	GameObject(const GameObject&) = delete;
	GameObject& operator=(const GameObject&) = delete;

	bool operator==(const GameObject& other) const { return name == other.name; }
	bool operator!=(const GameObject& other) const { return !(*this == other); }

	// --- hierarchy ---
	GameObject* AddChild(std::unique_ptr<GameObject> child);		
	std::unique_ptr<GameObject> RemoveChild(GameObject* child);		
	std::vector<std::unique_ptr<GameObject>>& GetChildren() { return children; }
	void Find(const std::string& name, std::vector<GameObject*>& results);

	// --- components ---
	Component* AddComponent(std::unique_ptr<Component> component);

	template<typename T, typename... Args>
	T* AddComponent(Args&&... args)
	{
		std::unique_ptr<T> component = std::make_unique<T>(std::forward<Args>(args)...);
		T* raw = component.get();
		AddComponent(std::unique_ptr<Component>(std::move(component)));
		return raw;
	}

	template<typename T>
	T* GetComponent()
	{
		for (const auto& component : components)
		{
			if (T* casted = dynamic_cast<T*>(component.get()))
			{
				return casted;
			}
		}
		return nullptr;
	}

	void RemoveComponent(Component* component);

	// --- per frame ---
	void Update(float deltaTime);
	void Render(const RenderContext& rc);

	void SetActive(bool value) { active = value; }
	bool IsActive() const { return active; }

	void SetDirty();

public:
	std::string name;
	Transform transform;
	GameObject* parent = nullptr;

private:
	bool active = true;

	std::vector<std::unique_ptr<GameObject>> children;
	std::vector<std::unique_ptr<Component>> components;
};
