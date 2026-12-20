#include "App1.h"
#include "SceneData.h"
#include <algorithm>
#include <fstream>

App1::App1()
{

}

void App1::init(HINSTANCE hinstance, HWND hwnd, int screenWidth, int screenHeight, Input* in, bool VSYNC, bool FULL_SCREEN)
{
	// Call super/parent init function (required!)
	BaseApplication::init(hinstance, hwnd, screenWidth, screenHeight, in, VSYNC, FULL_SCREEN);

	camera->setPosition(128.0f, 120.0f, -100.0f);
	camera->setRotation(30.0f, 0.0f, 0.0f);
	camera->setMoveSpeed(cameraSpeed);

	screenW = screenWidth;
	screenH = screenHeight;

	loadTextures();
	createMeshes(screenWidth, screenHeight);
	createShaders(hwnd);
	createRenderTargets(screenWidth, screenHeight);
	createLights();
	createMaterials();
	createTerrain();
	createProps();
	createWater();   // last: the water is transparent, so it is drawn after every opaque object
	updateLights();
}

void App1::loadTextures()
{
	textureMgr->loadTexture(TEX_HEIGHT, L"res/height.png");
	textureMgr->loadTexture(TEX_GRASS, L"res/grass.png");
	textureMgr->loadTexture(TEX_ROCK, L"res/rock.png");
	textureMgr->loadTexture(TEX_MUD, L"res/mud.png");
	textureMgr->loadTexture(TEX_WATER, L"res/water.png");	
	textureMgr->loadTexture(TEX_TREE_BARK, L"res/models/trees/textures/Tree_Bark.jpg");
	textureMgr->loadTexture(TEX_PINE_LEAVES, L"res/models/trees/textures/Pine_Leaves.png");
	textureMgr->loadTexture(TEX_LAMP_BARK, L"res/models/textures_lampPost/Bark Log.png");
	textureMgr->loadTexture(TEX_LAMP_WAX, L"res/models/textures_lampPost/Candlewax.png");
	textureMgr->loadTexture(TEX_LAMP_IRON, L"res/models/textures_lampPost/Metal Iron.png");
	textureMgr->loadTexture(TEX_LAMP_IRON_LIGHT, L"res/models/textures_lampPost/Metal Iron Light.png");
	textureMgr->loadTexture(TEX_LAMP_WOOD_END, L"res/models/textures_lampPost/Wood End.png");
	textureMgr->loadTexture(TEX_CABIN, L"res/models/LowPolyLogCabin/Texture.png");
	textureMgr->loadTexture(TEX_BRIDGE, L"res/models/bridge/textures/mat_bridge_1_Base_Color.PNG");
}

void App1::createMeshes(int screenWidth, int screenHeight)
{
	int dh = screenHeight / 3;   // size of the small shadow map previews

	orthoMesh = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), screenWidth, screenHeight);	// Full screen size
	smallOrthoMesh = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), screenWidth / 2, screenHeight / 2);	// Half size, for the bloom passes
	debugMesh = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), dh, dh,
		screenWidth / 2 - dh / 2, screenHeight / 2 - dh / 2);
	debugMesh2 = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), dh, dh,
		screenWidth / 2 - dh / 2, screenHeight / 2 - dh - dh / 2);
	debugMesh3 = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), dh, dh,
		screenWidth / 2 - dh / 2, screenHeight / 2 - 2 * dh - dh / 2);
	planeMesh = new PlaneMesh(renderer->getDevice(), renderer->getDeviceContext(), TERRAIN_RES);   // used by the water
	terrainMesh = new TerrainPatchMesh(renderer->getDevice(), renderer->getDeviceContext(), TERRAIN_PATCHES, (float)TERRAIN_RES);
}

void App1::createShaders(HWND hwnd)
{
	textureShader = new TextureShader(renderer->getDevice(), hwnd);
	horizontalBlurShader = new HorizontalBlurShader(renderer->getDevice(), hwnd);
	verticalBlurShader = new VerticalBlurShader(renderer->getDevice(), hwnd);
	brightShader = new PostShader(renderer->getDevice(), hwnd, L"bright_ps.cso");
	compositeShader = new PostShader(renderer->getDevice(), hwnd, L"composite_ps.cso");
	emissiveShader = new PostShader(renderer->getDevice(), hwnd, L"emissive_ps.cso");
	terrainShader = new TerrainShader(renderer->getDevice(), hwnd);
	sceneShader = new SceneShader(renderer->getDevice(), hwnd);
	terrainDepthShader = new TerrainDepthShader(renderer->getDevice(), hwnd);
	depthShader = new DepthShader(renderer->getDevice(), hwnd);
	waterShader = new WaterShader(renderer->getDevice(), hwnd);
}

void App1::createRenderTargets(int screenWidth, int screenHeight)
{
	renderTexture = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);
	brightTexture = new RenderTexture(renderer->getDevice(), screenWidth / 2, screenHeight / 2, SCREEN_NEAR, SCREEN_DEPTH);
	horizontalBlurTexture = new RenderTexture(renderer->getDevice(), screenWidth / 2, screenHeight / 2, SCREEN_NEAR, SCREEN_DEPTH);
	verticalBlurTexture = new RenderTexture(renderer->getDevice(), screenWidth / 2, screenHeight / 2, SCREEN_NEAR, SCREEN_DEPTH);
}

void App1::createLights()
{
	// Configure simple directional light.
	light = new Light();
	light->setPosition(-12.0f, 160.0f, -12.0f);
	light->setAmbientColour(0.2f, 0.2f, 0.25f, 1.0f);
	light->setDiffuseColour(1.0f, 1.0f, 1.0f, 1.0f);
	light->setDirection(0.7f, -0.7f, 0.7f);

	light->generateOrthoMatrix(420, 420, 1, 500);

	shadowMap = new ShadowMap(renderer->getDevice(), 2048, 2048);

	//Spot lights
	spotLights[0] = new Light();
	spotLights[0]->setPosition(60.f, 70.f, 128.0f);
	spotLights[0]->setAmbientColour(0.2f, 0.2f, 0.25f, 1.0f);
	spotLights[0]->setDiffuseColour(1.0f, 1.0f, 1.0f, 1.0f);
	spotLights[0]->setDirection(0.8f, -0.6f, 0.0f);

	spotLights[0]->generateProjectionMatrix(10.0f, 300.0f);

	spotLights[1] = new Light();
	spotLights[1]->setPosition(200.f, 70.f, 128.0f);
	spotLights[1]->setAmbientColour(0.2f, 0.2f, 0.25f, 1.0f);
	spotLights[1]->setDiffuseColour(1.0f, 1.0f, 1.0f, 1.0f);
	spotLights[1]->setDirection(-0.8f, -0.6f, 0.0f);

	spotLights[1]->generateProjectionMatrix(10.0f, 300.0f);

	spotShadowMaps[0] = new ShadowMap(renderer->getDevice(), 1024, 1024);
	spotShadowMaps[1] = new ShadowMap(renderer->getDevice(), 1024, 1024);

	lights[0] = light;
	lights[1] = spotLights[0];
	lights[2] = spotLights[1];
	shadowSRVs[0] = shadowMap->getDepthMapSRV();
	shadowSRVs[1] = spotShadowMaps[0]->getDepthMapSRV();
	shadowSRVs[2] = spotShadowMaps[1]->getDepthMapSRV();
}

void App1::createMaterials()
{
	terrainMaterial = std::make_unique<TerrainMaterial>(terrainShader, textureMgr->getTexture(TEX_GRASS), textureMgr->getTexture(TEX_ROCK), textureMgr->getTexture(TEX_MUD), textureMgr->getTexture(TEX_HEIGHT),
		lights, shadowSRVs, &heightScale, &uvStep, &cellSize, &debugNormals, &shadowBias, &spotAngle, camera, &tess);
	terrainDepthMaterial = std::make_unique<TerrainDepthMaterial>(terrainDepthShader, textureMgr->getTexture(TEX_HEIGHT), &heightScale, camera, &tess);
	depthMaterial = std::make_unique<DepthMaterial>(depthShader);
	waterMaterial = std::make_unique<WaterMaterial>(waterShader, renderer, textureMgr->getTexture(TEX_WATER), textureMgr->getTexture(TEX_HEIGHT), &water, &waterTime, light, camera, 0.0f);
}

void App1::createTerrain()
{
	terrainObject = root.AddChild(std::make_unique<GameObject>("terrain"));
	terrainObject->transform.SetPosition(0.0f, TERRAIN_Y, 0.0f);

	MeshRenderer* mr = terrainObject->AddComponent<MeshRenderer>();
	mr->SetMesh(terrainMesh);
	mr->SetTopology(D3D11_PRIMITIVE_TOPOLOGY_4_CONTROL_POINT_PATCHLIST);   // quad patches for the tessellator 
	mr->SetMaterial(terrainMaterial.get());
	mr->SetDepthMaterial(terrainDepthMaterial.get());
}

void App1::createProps()
{
	heightCpu.resize(512 * 512, 0);
	std::ifstream heightFile("res/height_cpu.bin", std::ios::binary);

	if (heightFile) 
		heightFile.read((char*)heightCpu.data(), heightCpu.size());

	const char* pineFiles[4] = { "res/models/trees/Pine_1.obj", "res/models/trees/Pine_2.obj", "res/models/trees/Pine_3.obj", "res/models/trees/Pine_5.obj" };
	
	for (int i = 0; i < 4; i++)
		pineParts[i] = loadModelParts(pineFiles[i], { {"Bark", TEX_TREE_BARK}, {"Pine_Leaves", TEX_PINE_LEAVES} });

	lampParts = loadModelParts("res/models/Lamp_Post.obj", { {"Bark_Log", TEX_LAMP_BARK}, {"Candlewax", TEX_LAMP_WAX}, {"Metal_Iron", TEX_LAMP_IRON},
		{"Metal_Iron_Light", TEX_LAMP_IRON_LIGHT}, {"Wood_End", TEX_LAMP_WOOD_END} });

	for (int i = 0; i < TREE_COUNT; i++)
	{
		GameObject* tree = addModelInstance("tree" + std::to_string(i), pineParts[(int)TREE_DATA[i][2]]);
		tree->transform.SetScale(TREE_DATA[i][3], TREE_DATA[i][3], TREE_DATA[i][3]);
		tree->transform.SetRotation(0.0f, TREE_DATA[i][4], 0.0f);
		props.push_back({ tree, TREE_DATA[i][0], TREE_DATA[i][1], -0.2f });   
	}
	for (int i = 0; i < 2; i++)
	{
		lampPartsPerLamp[i] = lampParts;
		lampWaxMaterials.push_back(std::make_unique<EmissiveMaterial>(emissiveShader, textureMgr->getTexture(TEX_LAMP_WAX),
			lightColour[i + 1], &lightIntensity[i + 1], &lightOn[i + 1], &lampGlow));
		lampPartsPerLamp[i].materials[1] = lampWaxMaterials.back().get();
		lampObjects[i] = addModelInstance("lamp" + std::to_string(i), lampPartsPerLamp[i]);
		lampObjects[i]->transform.SetScale(LAMP_SCALE, LAMP_SCALE, LAMP_SCALE);
		props.push_back({ lampObjects[i], LAMP_POS[i][0], LAMP_POS[i][1], 0.0f });
	}

	cabinParts = loadModelParts("res/models/LowPolyLogCabin/cabin.obj", { {"", TEX_CABIN} });
	GameObject* cabin = addModelInstance("cabin", cabinParts);
	cabin->transform.SetScale(CABIN_SCALE, CABIN_SCALE, CABIN_SCALE);
	cabin->transform.SetRotation(0.0f, CABIN_ROT_Y, 0.0f);
	props.push_back({ cabin, CABIN_POS[0], CABIN_POS[1], -0.4f });

	bridgeParts = loadModelParts("res/models/bridge/medieval_wood_bridge_cg_trader.obj", { {"mat_bridge_1", TEX_BRIDGE}, {"mat_bridge_2", TEX_BRIDGE} });
	bridgeObj = addModelInstance("bridge", bridgeParts);
	bridgeObj->transform.SetScale(BRIDGE_SCALE, BRIDGE_SCALE, BRIDGE_SCALE);
	bridgeObj->transform.SetRotation(0.0f, BRIDGE_ROT_Y, 0.0f);
}

void App1::createWater()
{
	waterObj = root.AddChild(std::make_unique<GameObject>("water"));
	MeshRenderer* wr = waterObj->AddComponent<MeshRenderer>();
	wr->SetMesh(planeMesh);
	wr->SetMaterial(waterMaterial.get());
	wr->SetCastShadows(false);   
}

App1::ModelParts App1::loadModelParts(const std::string& file, const std::vector<std::pair<const char*, const wchar_t*>>& partTextures)
{
	ModelParts parts;
	for (const auto& pt : partTextures)
	{
		parts.meshes.push_back(new AModel(renderer->getDevice(), file, pt.first));
		propMaterials.push_back(std::make_unique<SceneMaterial>(sceneShader, textureMgr->getTexture(pt.second), lights, shadowSRVs, &shadowBias, &spotAngle));
		parts.materials.push_back(propMaterials.back().get());
	}
	return parts;
}

GameObject* App1::addModelInstance(const std::string& name, const ModelParts& parts)
{
	GameObject* go = root.AddChild(std::make_unique<GameObject>(name));
	for (size_t i = 0; i < parts.meshes.size(); i++)
	{
		GameObject* child = go->AddChild(std::make_unique<GameObject>(name + "_part" + std::to_string(i)));
		MeshRenderer* mr = child->AddComponent<MeshRenderer>();
		mr->SetMesh(parts.meshes[i]);
		mr->SetMaterial(parts.materials[i]);
	}
	return go;
}

float App1::terrainHeight01(float x, float z) const
{
	// The plane maps x,z in [0, TERRAIN_RES] to u,v in [0, 1] (same lookup the terrain vertex shader does)
	const int N = 512;

	float fx = (std::min)((std::max)(x / TERRAIN_RES, 0.0f), 1.0f) * (N - 1);
	float fz = (std::min)((std::max)(z / TERRAIN_RES, 0.0f), 1.0f) * (N - 1);
	int x0 = (int)fx, z0 = (int)fz;
	int x1 = (std::min)(x0 + 1, N - 1), z1 = (std::min)(z0 + 1, N - 1);
	float tx = fx - x0, tz = fz - z0;
	auto h = [&](int px, int pz) { return heightCpu[pz * N + px] / 255.0f; };
	float a = h(x0, z0) * (1.0f - tx) + h(x1, z0) * tx;
	float b = h(x0, z1) * (1.0f - tx) + h(x1, z1) * tx;

	return a * (1.0f - tz) + b * tz;
}

void App1::updateProps()
{
	// Keep every prop on the terrain, also when the Height Scale slider moves
	for (const Prop& p : props)
		p.obj->transform.SetPosition(p.x, terrainHeight01(p.x, p.z) * heightScale + TERRAIN_Y + p.lift, p.z);

	// The bridge is not placed at the river bed: it rests on the higher of its two banks
	if (bridgeObj)
	{
		const float halfLen = 5.1f * BRIDGE_SCALE;
		float bank = (std::max)(terrainHeight01(BRIDGE_POS[0] - halfLen, BRIDGE_POS[1]), terrainHeight01(BRIDGE_POS[0] + halfLen, BRIDGE_POS[1]));
		bridgeObj->transform.SetPosition(BRIDGE_POS[0], bank * heightScale + TERRAIN_Y + 0.1f, BRIDGE_POS[1]);
	}

	// The two spot lights sit at the lantern of each lamp and shine down on the river bank
	for (int i = 0; i < 2; i++)
	{
		XMFLOAT3 base = lampObjects[i]->transform.GetPosition();
		spotLights[i]->setPosition(base.x + LAMP_LIGHT_LOCAL[0] * LAMP_SCALE, base.y + LAMP_LIGHT_LOCAL[1] * LAMP_SCALE, base.z + LAMP_LIGHT_LOCAL[2] * LAMP_SCALE);
		spotLights[i]->setDirection(0.05f, -1.0f, 0.05f);
	}
}

void App1::updateLights()
{
	// diffuse = colour * intensity, or black when the light is switched off
	for (int i = 0; i < 3; i++)
	{
		float k = lightOn[i] ? lightIntensity[i] : 0.0f;
		lights[i]->setDiffuseColour(lightColour[i][0] * k, lightColour[i][1] * k, lightColour[i][2] * k, 1.0f);
	}
}


App1::~App1()
{
	// Run base application deconstructor
	BaseApplication::~BaseApplication();

	// Release the Direct3D object.

}


bool App1::frame()
{
	bool result;

	result = BaseApplication::frame();

	if (!result)
	{
		return false;
	}

	waterTime += timer->getTime();
	root.Update(timer->getTime());
	cellSize = uvStep * TERRAIN_RES;
	updateProps();
	updateWater();
	updateLights();

	// Render the graphics.
	result = render();
	if (!result)
	{
		return false;
	}

	return true;
}

bool App1::render()
{

	depthPass();
	// Render scene
	firstPass();

	ID3D11ShaderResourceView* nullSRV[1] = { nullptr };
	renderer->getDeviceContext()->PSSetShaderResources(4, 1, nullSRV);
	if (bloomOn || postView != 0)
	{
		// Bloom: bright pass, then the two Gaussian passes (all half size)
		brightPass();
		horizontalBlur();
		verticalBlur();
	}
	else
	{
		// Bloom off: leave the bloom texture black so the composite shader never reads leftover or uninitialised data
		verticalBlurTexture->setRenderTarget(renderer->getDeviceContext());
		verticalBlurTexture->clearRenderTarget(renderer->getDeviceContext(), 0.0f, 0.0f, 0.0f, 1.0f);
		renderer->setBackBufferRenderTarget();
	}
	// Render final pass to frame buffer
	finalPass();


	return true;
}

void App1::firstPass()
{
	// Set the render target to be the render to texture and clear it
	renderTexture->setRenderTarget(renderer->getDeviceContext());
	renderTexture->clearRenderTarget(renderer->getDeviceContext(), 0.0f, 0.0f, 1.0f, 1.0f);

	// Get matrices
	camera->update();

	renderer->setWireframeMode(wireframeToggle);

	RenderContext rc(renderer->getDeviceContext(), camera->getViewMatrix(), renderer->getProjectionMatrix());
	root.Render(rc);

	renderer->setWireframeMode(false);

	// Unbind the shadow maps (t4..t6) so the next depth pass can write to them without a read/write hazard
	ID3D11ShaderResourceView* nullSRVs[3] = { nullptr, nullptr, nullptr };
	renderer->getDeviceContext()->PSSetShaderResources(4, 3, nullSRVs);

	// Reset the render target back to the original back buffer and not the render to texture anymore.
	renderer->setBackBufferRenderTarget();
}

void App1::brightPass()
{
	brightTexture->setRenderTarget(renderer->getDeviceContext());
	brightTexture->clearRenderTarget(renderer->getDeviceContext(), 0.0f, 0.0f, 0.0f, 1.0f);

	XMMATRIX worldMatrix = renderer->getWorldMatrix();
	XMMATRIX baseViewMatrix = camera->getOrthoViewMatrix();
	XMMATRIX orthoMatrix = brightTexture->getOrthoMatrix();   // the matrix of the HALF size target

	renderer->setZBuffer(false);
	smallOrthoMesh->sendData(renderer->getDeviceContext());
	brightShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, baseViewMatrix, orthoMatrix,
		renderTexture->getShaderResourceView(), nullptr, XMFLOAT4(bloomThreshold, bloomKnee, 0.0f, 0.0f));
	brightShader->render(renderer->getDeviceContext(), smallOrthoMesh->getIndexCount());
	renderer->setZBuffer(true);

	// Unbind the inputs, so the next pass can use them as targets
	ID3D11ShaderResourceView* nullSRVs[2] = { nullptr, nullptr };
	renderer->getDeviceContext()->PSSetShaderResources(0, 2, nullSRVs);
	renderer->setBackBufferRenderTarget();
}

void App1::horizontalBlur()
{
	XMMATRIX worldMatrix, baseViewMatrix, orthoMatrix;

	float screenSizeX = (float)horizontalBlurTexture->getTextureWidth();
	horizontalBlurTexture->setRenderTarget(renderer->getDeviceContext());
	horizontalBlurTexture->clearRenderTarget(renderer->getDeviceContext(), 1.0f, 1.0f, 0.0f, 1.0f);

	worldMatrix = renderer->getWorldMatrix();
	baseViewMatrix = camera->getOrthoViewMatrix();
	orthoMatrix = horizontalBlurTexture->getOrthoMatrix();

	// Render for Horizontal Blur
	renderer->setZBuffer(false);
	smallOrthoMesh->sendData(renderer->getDeviceContext());
	horizontalBlurShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, baseViewMatrix, orthoMatrix, brightTexture->getShaderResourceView(), screenSizeX);
	horizontalBlurShader->render(renderer->getDeviceContext(), smallOrthoMesh->getIndexCount());
	renderer->setZBuffer(true);
	ID3D11ShaderResourceView* nullSRV = nullptr;
	renderer->getDeviceContext()->PSSetShaderResources(0, 1, &nullSRV);

	// Reset the render target back to the original back buffer and not the render to texture anymore.
	renderer->setBackBufferRenderTarget();
}

void App1::verticalBlur()
{
	XMMATRIX worldMatrix, baseViewMatrix, orthoMatrix;

	float screenSizeY = (float)verticalBlurTexture->getTextureHeight();
	verticalBlurTexture->setRenderTarget(renderer->getDeviceContext());
	verticalBlurTexture->clearRenderTarget(renderer->getDeviceContext(), 0.0f, 1.0f, 1.0f, 1.0f);

	worldMatrix = renderer->getWorldMatrix();
	baseViewMatrix = camera->getOrthoViewMatrix();
	// Get the ortho matrix from the render to texture since texture has different dimensions being that it is smaller.
	orthoMatrix = verticalBlurTexture->getOrthoMatrix();

	// Render for Vertical Blur
	renderer->setZBuffer(false);
	smallOrthoMesh->sendData(renderer->getDeviceContext());
	verticalBlurShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, baseViewMatrix, orthoMatrix, horizontalBlurTexture->getShaderResourceView(), screenSizeY);
	verticalBlurShader->render(renderer->getDeviceContext(), smallOrthoMesh->getIndexCount());
	renderer->setZBuffer(true);
	ID3D11ShaderResourceView* nullSRV = nullptr;
	renderer->getDeviceContext()->PSSetShaderResources(0, 1, &nullSRV);

	// Reset the render target back to the original back buffer and not the render to texture anymore.
	renderer->setBackBufferRenderTarget();
}

void App1::finalPass()
{
	// Clear the scene. (default blue colour)
	renderer->beginScene(0.39f, 0.58f, 0.92f, 1.0f);

	// RENDER THE RENDER TEXTURE SCENE
	// Requires 2D rendering and an ortho mesh.
	renderer->setZBuffer(false);
	XMMATRIX worldMatrix = renderer->getWorldMatrix();
	XMMATRIX orthoMatrix = renderer->getOrthoMatrix();  // ortho matrix for 2D rendering
	XMMATRIX orthoViewMatrix = camera->getOrthoViewMatrix();	// Default camera position for orthographic rendering

	renderer->resetViewport();   // the passes before drew into half size textures, whose viewport is smaller

	orthoMesh->sendData(renderer->getDeviceContext());
	if (postView == 0)
	{
		// Composite: scene + bloom, then vignette (full size quad, full size ortho matrix)
		compositeShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, orthoViewMatrix, orthoMatrix,
			renderTexture->getShaderResourceView(), verticalBlurTexture->getShaderResourceView(),
			XMFLOAT4(bloomOn ? 1.0f : 0.0f, bloomIntensity, vignetteOn ? 1.0f : 0.0f, vignetteStrength),
			XMFLOAT4(vignetteRadius, (float)screenW, (float)screenH, 0.0f));
		compositeShader->render(renderer->getDeviceContext(), orthoMesh->getIndexCount());
	}
	else
	{
		// Debug views for screenshots: the bright pass, or the blurred bloom on its own
		ID3D11ShaderResourceView* srv = (postView == 1) ? brightTexture->getShaderResourceView() : verticalBlurTexture->getShaderResourceView();
		textureShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, orthoViewMatrix, orthoMatrix, srv);
		textureShader->render(renderer->getDeviceContext(), orthoMesh->getIndexCount());
	}
	renderer->setZBuffer(true);
	ID3D11ShaderResourceView* nullSRVs[2] = { nullptr, nullptr };
	renderer->getDeviceContext()->PSSetShaderResources(0, 2, nullSRVs);

	if (debugView)
		debugShadowViews(worldMatrix, orthoViewMatrix, orthoMatrix);

	// Render GUI
	gui();

	// Present the rendered scene to the screen.
	renderer->endScene();
}

void App1::debugShadowViews(const XMMATRIX& worldMatrix, const XMMATRIX& orthoViewMatrix, const XMMATRIX& orthoMatrix)
{
	// The three shadow maps (sun, spot 1, spot 2) as small previews on the screen
	renderer->setZBuffer(false);
	debugMesh->sendData(renderer->getDeviceContext());
	textureShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, orthoViewMatrix, orthoMatrix, shadowMap->getDepthMapSRV());
	textureShader->render(renderer->getDeviceContext(), debugMesh->getIndexCount());
	renderer->setZBuffer(true);

	renderer->setZBuffer(false);
	debugMesh2->sendData(renderer->getDeviceContext());
	textureShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, orthoViewMatrix, orthoMatrix, spotShadowMaps[0]->getDepthMapSRV());
	textureShader->render(renderer->getDeviceContext(), debugMesh2->getIndexCount());

	debugMesh3->sendData(renderer->getDeviceContext());
	textureShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, orthoViewMatrix, orthoMatrix, spotShadowMaps[1]->getDepthMapSRV());
	textureShader->render(renderer->getDeviceContext(), debugMesh3->getIndexCount());
	renderer->setZBuffer(true);
}

void App1::gui()
{
	// Force turn off unnecessary shader stages.
	renderer->getDeviceContext()->GSSetShader(NULL, NULL, 0);
	renderer->getDeviceContext()->HSSetShader(NULL, NULL, 0);
	renderer->getDeviceContext()->DSSetShader(NULL, NULL, 0);

	// Build UI
	guiGeneral();
	guiLights();
	guiPost();
	guiTerrain();
	guiWater();

	// Render UI
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void App1::guiGeneral()
{
	ImGui::Text("FPS: %.2f", timer->getFPS());
	ImGui::Checkbox("Wireframe mode", &wireframeToggle);
	ImGui::SliderFloat("Height Scale", &heightScale, 1.0f, 150.0f);
	ImGui::SliderFloat("UV Step", &uvStep, 0.001f, 0.1f);
	ImGui::Checkbox("Debug Normals", &debugNormals);
	ImGui::Checkbox("Debug View", &debugView);
	if (ImGui::SliderFloat("Camera Speed", &cameraSpeed, 1.0f, 100.0f))
		camera->setMoveSpeed(cameraSpeed);
	ImGui::SliderFloat("Shadow Bias", &shadowBias, 0.0001f, 0.02f, "%.4f");
}

void App1::guiLights()
{
	ImGui::Separator();
	const char* lightNames[3] = { "Sun", "Spot 1", "Spot 2" };
	for (int i = 0; i < 3; i++)
	{
		ImGui::PushID(i);
		ImGui::Text("%s", lightNames[i]);
		ImGui::Checkbox("On", &lightOn[i]);
		ImGui::ColorEdit3("Colour", lightColour[i]);
		ImGui::SliderFloat("Intensity", &lightIntensity[i], 0.0f, 5.0f);
		ImGui::PopID();
	}
	ImGui::SliderFloat("Spot Angle", &spotAngle, 5.0f, 45.0f);
}

void App1::guiPost()
{
	ImGui::Separator();
	ImGui::Text("Post processing");
	ImGui::Checkbox("Bloom", &bloomOn);
	ImGui::SliderFloat("Bloom Threshold", &bloomThreshold, 0.0f, 3.0f);
	ImGui::SliderFloat("Bloom Knee", &bloomKnee, 0.01f, 1.0f);
	ImGui::SliderFloat("Bloom Intensity", &bloomIntensity, 0.0f, 3.0f);
	ImGui::SliderFloat("Lamp Glow", &lampGlow, 0.0f, 6.0f);
	ImGui::Checkbox("Vignette", &vignetteOn);
	ImGui::SliderFloat("Vignette Strength", &vignetteStrength, 0.0f, 1.0f);
	ImGui::SliderFloat("Vignette Radius", &vignetteRadius, 0.0f, 1.0f);
	ImGui::Combo("Post View", &postView, "Final\0Bright pass\0Blurred bloom\0");
}

void App1::guiTerrain()
{
	ImGui::Separator();
	ImGui::Text("Terrain tessellation");
	ImGui::Checkbox("Dynamic tessellation", &tess.dynamic);
	ImGui::Checkbox("Debug Tess Level", &tess.debugColour);
	ImGui::SliderFloat("Fixed Factor", &tess.fixedFactor, 1.0f, 32.0f);
	ImGui::SliderFloat("Min Factor", &tess.minFactor, 1.0f, 16.0f);
	ImGui::SliderFloat("Max Factor", &tess.maxFactor, 1.0f, 32.0f);
	ImGui::SliderFloat("Near Distance", &tess.nearDist, 1.0f, 200.0f);
	ImGui::SliderFloat("Far Distance", &tess.farDist, 20.0f, 600.0f);
	ImGui::SliderFloat("Slope Weight", &tess.slopeWeight, 0.0f, 20.0f);
	ImGui::Text("Terrain triangles: %llu", terrainShader->getTriangles());
}

void App1::guiWater()
{
	ImGui::Text("Water");
	ImGui::SliderFloat("Water Level", &water.level, 0.0f, 0.15f);
	ImGui::SliderFloat("River End Z", &water.riverEndZ, 0.0f, 30.0f);
	ImGui::SliderFloat("Max Depth", &water.maxDepth, 0.001f, 0.08f);
	ImGui::SliderFloat("Wave Amplitude", &water.amplitude, 0.0f, 1.0f);
	ImGui::SliderFloat("Wave Frequency", &water.frequency, 0.05f, 1.0f);
	ImGui::SliderFloat("Wave Speed", &water.speed, 0.0f, 4.0f);
	ImGui::SliderFloat("Opacity", &water.opacity, 0.1f, 1.0f);
}

void App1::depthPass()
{
	renderer->setWireframeMode(false);

	shadowMap->BindDsvAndSetNullRenderTarget(renderer->getDeviceContext());
	light->generateViewMatrix();
	RenderContext lightRc(renderer->getDeviceContext(), light->getViewMatrix(), light->getOrthoMatrix());
	lightRc.overrideMaterial = depthMaterial.get();   // must be non-null, otherwise the pass draws normally
	root.Render(lightRc);

	for (int i = 0; i < 2; i++) {
		spotShadowMaps[i]->BindDsvAndSetNullRenderTarget(renderer->getDeviceContext());
		spotLights[i]->generateViewMatrix();
		RenderContext rc(renderer->getDeviceContext(), spotLights[i]->getViewMatrix(), spotLights[i]->getProjectionMatrix());
		rc.overrideMaterial = depthMaterial.get();
		root.Render(rc);
	}

	renderer->setBackBufferRenderTarget();
	renderer->resetViewport();
}

void App1::updateWater()
{
	float y = TERRAIN_Y + water.level * heightScale;
	waterObj->transform.SetPosition(0.0f, y, 0.0f);
}
