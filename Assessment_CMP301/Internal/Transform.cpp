#include "Transform.h"
#include "GameObject.h"

using namespace DirectX;

Transform::Transform()
	: position(0.0f, 0.0f, 0.0f), rotation(0.0f, 0.0f, 0.0f), scale(1.0f, 1.0f, 1.0f)
{
	XMStoreFloat4x4(&worldMatrix, XMMatrixIdentity());
}

Transform::Transform(const XMFLOAT3& position, const XMFLOAT3& rotationDegrees, const XMFLOAT3& scale)
	: position(position), rotation(rotationDegrees), scale(scale)
{
	XMStoreFloat4x4(&worldMatrix, XMMatrixIdentity());
}

void Transform::SetPosition(const XMFLOAT3& p)
{
	position = p;
	if (ownerGO) ownerGO->SetDirty(); else MakeDirty();
}

void Transform::SetRotation(const XMFLOAT3& rotationDegrees)
{
	rotation = rotationDegrees;
	if (ownerGO) ownerGO->SetDirty(); else MakeDirty();
}

void Transform::SetScale(const XMFLOAT3& s)
{
	scale = s;
	if (ownerGO) ownerGO->SetDirty(); else MakeDirty();
}

void Transform::Translate(const XMFLOAT3& translation)
{
	SetPosition(XMFLOAT3(position.x + translation.x, position.y + translation.y, position.z + translation.z));
}

void Transform::Translate(const XMFLOAT3& axis, float distance)
{
	SetPosition(XMFLOAT3(position.x + axis.x * distance, position.y + axis.y * distance, position.z + axis.z * distance));
}

XMMATRIX Transform::GetLocalMatrix() const
{
	XMMATRIX scaleMatrix = XMMatrixScaling(scale.x, scale.y, scale.z);
	XMMATRIX rotationXMatrix = XMMatrixRotationX(XMConvertToRadians(rotation.x));
	XMMATRIX rotationYMatrix = XMMatrixRotationY(XMConvertToRadians(rotation.y));
	XMMATRIX rotationZMatrix = XMMatrixRotationZ(XMConvertToRadians(rotation.z));
	XMMATRIX translationMatrix = XMMatrixTranslation(position.x, position.y, position.z);

	XMMATRIX transformMatrix = XMMatrixMultiply(scaleMatrix, rotationZMatrix);
	transformMatrix = XMMatrixMultiply(transformMatrix, rotationYMatrix);
	transformMatrix = XMMatrixMultiply(transformMatrix, rotationXMatrix);
	transformMatrix = XMMatrixMultiply(transformMatrix, translationMatrix);
	return transformMatrix;
}

XMMATRIX Transform::GetWorldMatrix() const
{
	if (worldDirty)
	{
		XMMATRIX transformMatrix = GetLocalMatrix();
		if (ownerGO && ownerGO->parent)
		{
			transformMatrix = XMMatrixMultiply(transformMatrix, ownerGO->parent->transform.GetWorldMatrix());
		}
		XMStoreFloat4x4(&worldMatrix, transformMatrix);
		worldDirty = false;
	}
	return XMLoadFloat4x4(&worldMatrix);
}

XMFLOAT3 Transform::GetWorldPosition() const
{
	XMFLOAT3 position;
	XMStoreFloat3(&position, GetWorldMatrix().r[3]);
	return position;
}

XMFLOAT3 Transform::GetForward() const
{
	XMFLOAT3 forwardV;
	XMStoreFloat3(&forwardV, XMVector3Normalize(GetWorldMatrix().r[2]));
	return forwardV;
}

XMFLOAT3 Transform::GetRight() const
{
	XMFLOAT3 rightV;
	XMStoreFloat3(&rightV, XMVector3Normalize(GetWorldMatrix().r[0]));
	return rightV;
}

XMFLOAT3 Transform::GetUp() const
{
	XMFLOAT3 upV;
	XMStoreFloat3(&upV, XMVector3Normalize(GetWorldMatrix().r[1]));
	return upV;
}
