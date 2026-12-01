// Application.h
#ifndef _APP1_H
#define _APP1_H

// Includes
#include "DXF.h"	// include dxframework
#include "DepthShader.h"
#include "LightShader.h"
#include "TextureShader.h"
#include "TerrainShader.h"
#include "TerrainDepthShader.h"
#include "VerticalBlurShader.h"
#include "HorizontalBlurShader.h"

#include "Internal/GameObject.h"
#include "Rendering/MeshRenderer.h"
#include "Rendering/ExampleMaterials.h"

// Terrain mesh resolution: number of cells per side (1 world unit per cell)
static const int TERRAIN_RES = 256;

class App1 : public BaseApplication
{
public:

	App1();
	~App1();
	void init(HINSTANCE hinstance, HWND hwnd, int screenWidth, int screenHeight, Input* in, bool VSYNC, bool FULL_SCREEN);

	bool frame();

protected:
	bool render();
	void firstPass();
	void verticalBlur();
	void horizontalBlur();
	void finalPass();
	void gui();

	void depthPass();
	void updateLights();

private:
	CubeMesh* cubeMesh;
	PlaneMesh* planeMesh;
	OrthoMesh* orthoMesh;
	OrthoMesh* debugMesh;
	DepthShader* depthShader;
	LightShader* lightShader;
	TextureShader* textureShader;
	TerrainShader* terrainShader;
	TerrainDepthShader* terrainDepthShader;
	ShadowMap* shadowMap;


	OrthoMesh* debugMesh2;
	OrthoMesh* debugMesh3;

	RenderTexture* renderTexture;
	RenderTexture* horizontalBlurTexture;
	RenderTexture* verticalBlurTexture;
	VerticalBlurShader* verticalBlurShader;
	HorizontalBlurShader* horizontalBlurShader;
	
	Light* light;

	Light* spotLights[2];
	ShadowMap* spotShadowMaps[2];


	GameObject root{ "root" };                
	GameObject* cubeObject = nullptr; 
	GameObject* testCube = nullptr;

	std::unique_ptr<LitMaterial> cubeMaterial;
	std::unique_ptr<TerrainMaterial> terrainMaterial;
	std::unique_ptr<TerrainDepthMaterial> terrainDepthMaterial;
	std::unique_ptr<DepthMaterial> depthMaterial;

	float heightScale = 60.0f;
	float uvStep = 1.0f / TERRAIN_RES;
	float cellSize = uvStep * TERRAIN_RES;
	bool debugNormals = false;
	float cameraSpeed = 10.0f;
	float shadowBias = 0.005f;

	// Lights as the terrain shader sees them: 0 = sun, 1..2 = spot lights
	Light* lights[3];
	ID3D11ShaderResourceView* shadowSRVs[3];
	float spotAngle = 35.0f;
	bool lightOn[3] = { true, true, true };
	float lightColour[3][3] = { {1.0f, 1.0f, 1.0f}, {1.0f, 0.75f, 0.4f}, {0.4f, 0.7f, 1.0f} };
	float lightIntensity[3] = { 1.0f, 2.0f, 2.0f };
};

#endif