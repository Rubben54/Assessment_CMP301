#pragma once

#include <DirectXMath.h>
#include "Component.h"

class Transform : public Component
{
public:
	Transform();
	Transform(const DirectX::XMFLOAT3& position, const DirectX::XMFLOAT3& rotationDegrees, const DirectX::XMFLOAT3& scale);

	Transform(const Transform&) = delete;
	Transform& operator=(const Transform&) = delete;

	const DirectX::XMFLOAT3& GetPosition() const { return position; }
	const DirectX::XMFLOAT3& GetRotation() const { return rotation; }	
	const DirectX::XMFLOAT3& GetScale() const { return scale; }

	void SetPosition(const DirectX::XMFLOAT3& p);
	void SetRotation(const DirectX::XMFLOAT3& rotationDegrees);
	void SetScale(const DirectX::XMFLOAT3& s);
	void SetPosition(float x, float y, float z) { SetPosition(DirectX::XMFLOAT3(x, y, z)); }
	void SetRotation(float x, float y, float z) { SetRotation(DirectX::XMFLOAT3(x, y, z)); }
	void SetScale(float x, float y, float z) { SetScale(DirectX::XMFLOAT3(x, y, z)); }

	void Translate(const DirectX::XMFLOAT3& translation);
	void Translate(const DirectX::XMFLOAT3& axis, float distance);

	DirectX::XMMATRIX GetLocalMatrix() const;
	DirectX::XMMATRIX GetWorldMatrix() const;

	DirectX::XMFLOAT3 GetWorldPosition() const;
	DirectX::XMFLOAT3 GetForward() const;
	DirectX::XMFLOAT3 GetRight() const;
	DirectX::XMFLOAT3 GetUp() const;

	void MakeDirty() { worldDirty = true; }

private:
	DirectX::XMFLOAT3 position;
	DirectX::XMFLOAT3 rotation;
	DirectX::XMFLOAT3 scale;

	mutable DirectX::XMFLOAT4X4 worldMatrix;
	mutable bool worldDirty = true;
};
