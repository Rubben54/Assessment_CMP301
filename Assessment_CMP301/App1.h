// Application.h
#ifndef _APP1_H
#define _APP1_H

// Includes
#include "DXF.h"	// include dxframework
#include "LightShader.h"
#include "TextureShader.h"
#include "TerrainShader.h"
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

private:
	CubeMesh* cubeMesh;
	PlaneMesh* planeMesh;
	OrthoMesh* orthoMesh;
	LightShader* lightShader;
	TextureShader* textureShader;
	TerrainShader* terrainShader;

	RenderTexture* renderTexture;
	RenderTexture* horizontalBlurTexture;
	RenderTexture* verticalBlurTexture;
	VerticalBlurShader* verticalBlurShader;
	HorizontalBlurShader* horizontalBlurShader;
	
	Light* light;


	GameObject root{ "root" };                
	GameObject* cubeObject = nullptr;    

	std::unique_ptr<LitMaterial> cubeMaterial;
	std::unique_ptr<TerrainMaterial> terrainMaterial;

	float heightScale = 60.0f;
	float uvStep = 1.0f / TERRAIN_RES;
	float cellSize = uvStep * TERRAIN_RES;
	bool debugNormals = false;
	float cameraSpeed = 10.0f;
};

#endif