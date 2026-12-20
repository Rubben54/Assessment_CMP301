#pragma once

// Two ready-made materials around the shaders that already exist in this project, so the scene graph
// can be tried right away. For every new shader (shadow shader, terrain shader, depth shader, ...)
// write a class like these: keep the shader pointer and whatever it needs, forward in Draw().

#include "Material.h"
#include "../TextureShader.h"
#include "../LightShader.h"
#include "../TerrainShader.h"
#include "../TerrainDepthShader.h"
#include "../DepthShader.h"
#include "../SceneShader.h"
#include "../PostShader.h"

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
	// lights / shadowMaps point at arrays of 3 owned by App1 (0 = sun, 1..2 = spot lights); they only need to be filled before the first Draw.
	TerrainMaterial(TerrainShader* shader, ID3D11ShaderResourceView* grassTexture, ID3D11ShaderResourceView* rockTexture, ID3D11ShaderResourceView* mudTexture, ID3D11ShaderResourceView* heightMap,
		Light* const* lights, ID3D11ShaderResourceView* const* shadowMaps, float *heightScale, float *uvStep, float *cellSize, bool *debugNormals, float *shadowBias, float *spotAngle)
		: shader(shader), grassTexture(grassTexture), rockTexture(rockTexture), mudTexture(mudTexture), heightMap(heightMap), lights(lights), shadowMaps(shadowMaps),
		heightScale(heightScale), uvStep(uvStep), cellSize(cellSize), debugNormals(debugNormals), shadowBias(shadowBias), spotAngle(spotAngle) {}

	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), grassTexture, rockTexture, mudTexture, heightMap,
			lights, shadowMaps, *heightScale, *uvStep, *cellSize, *debugNormals, *shadowBias, *spotAngle);
		shader->render(rc.deviceContext, indexCount);
	}

private:
	TerrainShader* shader;
	ID3D11ShaderResourceView* grassTexture;
	ID3D11ShaderResourceView* rockTexture;
	ID3D11ShaderResourceView* mudTexture;
	ID3D11ShaderResourceView* heightMap;
	Light* const* lights;
	ID3D11ShaderResourceView* const* shadowMaps;
	float* heightScale;
	float* uvStep;
	float* cellSize;
	float* shadowBias;
	float* spotAngle;
	bool* debugNormals;
};

class TerrainDepthMaterial : public Material
{
public:
	TerrainDepthMaterial(TerrainDepthShader* shader, ID3D11ShaderResourceView* heightMap, float* heightScale)
		: shader(shader), heightMap(heightMap), heightScale(heightScale) {
	}
	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), heightMap, *heightScale);
		shader->render(rc.deviceContext, indexCount);
	}

private:
	ID3D11ShaderResourceView* heightMap;
	TerrainDepthShader* shader;
	float* heightScale;
};

class DepthMaterial : public Material
{
public:
	DepthMaterial(DepthShader* shader)
		: shader(shader) {
	}
	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection());
		shader->render(rc.deviceContext, indexCount);
	}
private:
	DepthShader* shader;
};

class SceneMaterial : public Material
{
public:
	// lights / shadowMaps point at arrays of 3 owned by App1 (0 = sun, 1..2 = spot lights)
	SceneMaterial(SceneShader* shader, ID3D11ShaderResourceView* texture, Light* const* lights, ID3D11ShaderResourceView* const* shadowMaps, float* shadowBias, float* spotAngle)
		: shader(shader), texture(texture), lights(lights), shadowMaps(shadowMaps), shadowBias(shadowBias), spotAngle(spotAngle) {}

	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), texture, lights, shadowMaps, *shadowBias, *spotAngle);
		shader->render(rc.deviceContext, indexCount);
	}

private:
	SceneShader* shader;
	ID3D11ShaderResourceView* texture;
	Light* const* lights;
	ID3D11ShaderResourceView* const* shadowMaps;
	float* shadowBias;
	float* spotAngle;
};


// Unlit, glowing surface (lamp wax). The colour and intensity come from a light's UI values, so the lamp glows in the colour of its spot light.
class EmissiveMaterial : public Material
{
public:
	EmissiveMaterial(PostShader* shader, ID3D11ShaderResourceView* texture, const float* colour, const float* intensity, const bool* on, const float* boost)
		: shader(shader), texture(texture), colour(colour), intensity(intensity), on(on), boost(boost) {}

	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		float k = (*on) ? (*intensity) * (*boost) : 0.1f;   // a switched-off lamp stays dim, not black
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), texture, texture,
			DirectX::XMFLOAT4(colour[0], colour[1], colour[2], k));
		shader->render(rc.deviceContext, indexCount);
	}

private:
	PostShader* shader;
	ID3D11ShaderResourceView* texture;
	const float* colour;
	const float* intensity;
	const bool* on;
	const float* boost;
};
