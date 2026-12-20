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
#include "../WaterShader.h"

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
		Light* const* lights, ID3D11ShaderResourceView* const* shadowMaps, float *heightScale, float *uvStep, float *cellSize, bool *debugNormals, float *shadowBias, float *spotAngle,
		Camera* camera, const TerrainTessSettings* tess)
		: shader(shader), grassTexture(grassTexture), rockTexture(rockTexture), mudTexture(mudTexture), heightMap(heightMap), lights(lights), shadowMaps(shadowMaps),
		heightScale(heightScale), uvStep(uvStep), cellSize(cellSize), debugNormals(debugNormals), shadowBias(shadowBias), spotAngle(spotAngle), camera(camera), tess(tess) {}

	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), grassTexture, rockTexture, mudTexture, heightMap,
			lights, shadowMaps, *heightScale, *uvStep, *cellSize, *debugNormals, *shadowBias, *spotAngle, camera->getPosition(), *tess);
		shader->beginStats(rc.deviceContext);   // counts the triangles the tessellated terrain produces
		shader->render(rc.deviceContext, indexCount);
		shader->endStats(rc.deviceContext);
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
	Camera* camera;
	const TerrainTessSettings* tess;
};

class TerrainDepthMaterial : public Material
{
public:
	// camera / tess: the tessellation factors follow the main camera, also in the shadow depth passes
	TerrainDepthMaterial(TerrainDepthShader* shader, ID3D11ShaderResourceView* heightMap, float* heightScale, Camera* camera, const TerrainTessSettings* tess)
		: shader(shader), heightMap(heightMap), heightScale(heightScale), camera(camera), tess(tess) {
	}
	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), heightMap, *heightScale, camera->getPosition(), *tess);
		shader->render(rc.deviceContext, indexCount);
	}

private:
	ID3D11ShaderResourceView* heightMap;
	TerrainDepthShader* shader;
	float* heightScale;
	Camera* camera;
	const TerrainTessSettings* tess;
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

class WaterMaterial : public Material
{
public:
	WaterMaterial(WaterShader* shader, D3D* renderer, ID3D11ShaderResourceView* waterTex, ID3D11ShaderResourceView* heightMap,
		const WaterSettings* settings, const float* time, Light* sun, Camera* camera, float mode)
		: shader(shader), renderer(renderer), waterTex(waterTex), heightMap(heightMap), s(settings), time(time), sun(sun), camera(camera), mode(mode) {
	}

	void Draw(const RenderContext& rc, const DirectX::XMMATRIX& world, int indexCount) override
	{
		WaterShader::WaterParams p{};
		p.wave = DirectX::XMFLOAT4(*time, s->amplitude, s->frequency, s->speed);
		p.look = DirectX::XMFLOAT4(s->opacity, s->tiling, mode, 0.0f);
		p.river = DirectX::XMFLOAT4(s->level, s->maxDepth, s->fallZ, 0.0f);   // z = where the river ends (the waterfall is there)
		DirectX::XMFLOAT3 d = sun->getDirection();
		p.sunDir = DirectX::XMFLOAT4(d.x, d.y, d.z, 64.0f);
		DirectX::XMFLOAT3 c = camera->getPosition();
		p.camPos = DirectX::XMFLOAT4(c.x, c.y, c.z, 0.0f);

		renderer->setAlphaBlending(true); 
		shader->setShaderParameters(rc.deviceContext, world, rc.View(), rc.Projection(), waterTex, heightMap, p);
		shader->render(rc.deviceContext, indexCount);
		renderer->setAlphaBlending(false);
	}
private:
	WaterShader* shader; D3D* renderer;
	ID3D11ShaderResourceView* waterTex; ID3D11ShaderResourceView* heightMap;
	const WaterSettings* s; const float* time; Light* sun; Camera* camera; float mode;
};
