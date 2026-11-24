#pragma once

// Two ready-made materials around the shaders that already exist in this project, so the scene graph
// can be tried right away. For every new shader (shadow shader, terrain shader, depth shader, ...)
// write a class like these: keep the shader pointer and whatever it needs, forward in Draw().

#include "Material.h"
#include "../TextureShader.h"
#include "../LightShader.h"
#include "../TerrainShader.h"

class TextureMaterial : public Material
{
public:
	TextureMaterial(TextureShader* shader, ID3D11ShaderResourceView* texture)
		: shader(shader), texture(texture) {}

	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), texture);
		shader->render(rc.deviceContext, indexCount);
	}

private:
	TextureShader* shader;
	ID3D11ShaderResourceView* texture;
};

class LitMaterial : public Material
{
public:
	LitMaterial(LightShader* shader, ID3D11ShaderResourceView* texture, Light* light)
		: shader(shader), texture(texture), light(light) {}

	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), texture, light);
		shader->render(rc.deviceContext, indexCount);
	}

private:
	LightShader* shader;
	ID3D11ShaderResourceView* texture;
	Light* light;
};

class TerrainMaterial : public Material
{
public:
	TerrainMaterial(TerrainShader* shader, ID3D11ShaderResourceView* grassTexture, ID3D11ShaderResourceView* rockTexture, ID3D11ShaderResourceView* mudTexture, ID3D11ShaderResourceView* heightMap, Light* light, float *heightScale, float *uvStep, float *cellSize, bool *debugNormals)
		: shader(shader), grassTexture(grassTexture), rockTexture(rockTexture), mudTexture(mudTexture), heightMap(heightMap), light(light), heightScale(heightScale), uvStep(uvStep), cellSize(cellSize), debugNormals(debugNormals) {}

	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), grassTexture, rockTexture, mudTexture, heightMap, light, *heightScale, *uvStep, *cellSize, *debugNormals);
		shader->render(rc.deviceContext, indexCount);
	}

private:
	TerrainShader* shader;
	ID3D11ShaderResourceView* grassTexture;
	ID3D11ShaderResourceView* rockTexture;
	ID3D11ShaderResourceView* mudTexture;
	ID3D11ShaderResourceView* heightMap;
	Light* light;
	float* heightScale;
	float* uvStep;
	float* cellSize;
	bool* debugNormals = false;
};
