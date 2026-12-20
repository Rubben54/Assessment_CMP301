// Application.h
#ifndef _APP1_H
#define _APP1_H

// Includes
#include "DXF.h"	// include dxframework
#include "DepthShader.h"
#include "LightShader.h"
#include "TextureShader.h"
#include "TerrainShader.h"
#include "SceneShader.h"
#include "TerrainDepthShader.h"
#include "VerticalBlurShader.h"
#include "HorizontalBlurShader.h"
#include "PostShader.h"
#include "TerrainPatchMesh.h"
#include "TerrainTess.h"
#include "WaterShader.h"

#include <vector>
#include <string>
#include <memory>

#include "Internal/GameObject.h"
#include "Rendering/MeshRenderer.h"
#include "Rendering/ExampleMaterials.h"

// Terrain mesh resolution: number of cells per side (1 world unit per cell)
static const int TERRAIN_RES = 256;
// Tessellated terrain: PATCHES x PATCHES quad patches, each (TERRAIN_RES / PATCHES) units wide
static const int TERRAIN_PATCHES = 32;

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
	void brightPass();
	void verticalBlur();
	void horizontalBlur();
	void finalPass();
	void gui();

	void depthPass();
	void updateLights();
	void updateWater();

	// --- scene set-up, called once from init() ---
	void loadTextures();
	void createMeshes(int screenWidth, int screenHeight);
	void createShaders(HWND hwnd);
	void createRenderTargets(int screenWidth, int screenHeight);
	void createLights();
	void createMaterials();
	void createTerrain();
	void createProps();
	void createWater();

	// --- UI, one function per section (called from gui()) ---
	void guiGeneral();
	void guiLights();
	void guiPost();
	void guiTerrain();
	void guiWater();
	void debugShadowViews(const XMMATRIX& worldMatrix, const XMMATRIX& orthoViewMatrix, const XMMATRIX& orthoMatrix);   // shadow map previews

	// --- scene props (trees, lamps) ---
	// One AModel per material of a model (bark, leaves, ...), each drawn with its own texture
	struct ModelParts
	{
		std::vector<AModel*> meshes;
		std::vector<Material*> materials;
	};
	struct Prop { GameObject* obj; float x, z, lift; };   // placed on the terrain at (x, z), lift = extra height

	ModelParts loadModelParts(const std::string& file, const std::vector<std::pair<const char*, const wchar_t*>>& partTextures);
	GameObject* addModelInstance(const std::string& name, const ModelParts& parts);
	float terrainHeight01(float x, float z) const;   // height map value (0..1) at a world position, read on the CPU
	void updateProps();                               // keeps props on the terrain and the lamp lights on their lamps

private:
	PlaneMesh* planeMesh;
	TerrainPatchMesh* terrainMesh;   // 4-control-point patches drawn by the terrain's hull / domain shaders
	WaterShader* waterShader;
	OrthoMesh* orthoMesh;
	OrthoMesh* debugMesh;
	DepthShader* depthShader;
	TextureShader* textureShader;
	TerrainShader* terrainShader;
	SceneShader* sceneShader;
	TerrainDepthShader* terrainDepthShader;
	ShadowMap* shadowMap;


	OrthoMesh* debugMesh2;
	OrthoMesh* debugMesh3;

	// Post processing: scene (full size) -> bright pass -> H blur -> V blur (all three HALF size) -> composite on the back buffer
	RenderTexture* renderTexture;
	RenderTexture* brightTexture;
	RenderTexture* horizontalBlurTexture;
	RenderTexture* verticalBlurTexture;
	OrthoMesh* smallOrthoMesh;      // half size quad for the passes that draw into the half size textures
	PostShader* brightShader;
	PostShader* compositeShader;
	PostShader* emissiveShader;
	std::vector<std::unique_ptr<EmissiveMaterial>> lampWaxMaterials;
	ModelParts lampPartsPerLamp[2];   // same meshes as lampParts, but the wax glows in the colour of that lamp's light
	int screenW = 0, screenH = 0;
	VerticalBlurShader* verticalBlurShader;
	HorizontalBlurShader* horizontalBlurShader;
	
	Light* light;

	Light* spotLights[2];
	ShadowMap* spotShadowMaps[2];

	WaterSettings water;

	GameObject root{ "root" };                
	GameObject* terrainObject = nullptr;
	GameObject* waterObj = nullptr;

	std::unique_ptr<TerrainMaterial> terrainMaterial;
	std::unique_ptr<TerrainDepthMaterial> terrainDepthMaterial;
	std::unique_ptr<DepthMaterial> depthMaterial;
	std::unique_ptr<WaterMaterial> waterMaterial;

	TerrainTessSettings tess;        // UI: dynamic tessellation parameters (read by the terrain materials every frame)
	float heightScale = 60.0f;
	float uvStep = 1.0f / TERRAIN_RES;
	float cellSize = uvStep * TERRAIN_RES;
	bool debugNormals = false;
	bool debugView = false;
	float cameraSpeed = 10.0f;
	float shadowBias = 0.005f;

	float waterTime = 0.0f;

	std::vector<unsigned char> heightCpu;                  
	ModelParts pineParts[4];
	ModelParts lampParts;
	ModelParts cabinParts;
	ModelParts bridgeParts;
	GameObject* bridgeObj = nullptr;
	std::vector<std::unique_ptr<SceneMaterial>> propMaterials;
	std::vector<Prop> props;
	GameObject* lampObjects[2] = { nullptr, nullptr };

	// Lights as the terrain shader sees them: 0 = sun, 1..2 = spot lights
	Light* lights[3];
	ID3D11ShaderResourceView* shadowSRVs[3];
	float spotAngle = 40.0f;
	bool lightOn[3] = { true, true, true };
	float lightColour[3][3] = { {1.0f, 1.0f, 1.0f}, {1.0f, 0.75f, 0.4f}, {0.4f, 0.7f, 1.0f} };
	float lightIntensity[3] = { 1.0f, 2.0f, 2.0f };

	// Post processing settings (UI)
	bool bloomOn = true;
	float bloomThreshold = 0.8f;    // luminance above which a pixel starts to glow
	float bloomKnee = 0.2f;         // width of the soft transition above the threshold
	float bloomIntensity = 1.0f;    // how much of the blurred glow is added back
	bool vignetteOn = true;
	float vignetteStrength = 0.5f;  // 0 = none, 1 = black corners
	float vignetteRadius = 0.5f;    // distance from the centre where the darkening starts
	float lampGlow = 2.5f;          // emissive boost of the lamp wax (lamp light intensity * this)
	int postView = 0;               // 0 = final image, 1 = bright pass, 2 = blurred bloom (for screenshots)
};

#endif