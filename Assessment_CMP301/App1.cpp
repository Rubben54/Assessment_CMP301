#include "App1.h"

static const wchar_t* const TEX_BRICK = L"brick";
static const wchar_t* const TEX_HEIGHT = L"heightMap";
static const wchar_t* const TEX_GRASS = L"grass";
static const wchar_t* const TEX_ROCK = L"rock";
static const wchar_t* const TEX_MUD = L"mud";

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

	int dh = screenHeight / 3;

	// Create Mesh object and shader object
	textureMgr->loadTexture(TEX_BRICK, L"res/brick1.dds");
	textureMgr->loadTexture(TEX_HEIGHT, L"res/height.png");
	textureMgr->loadTexture(TEX_GRASS, L"res/grass.png");
	textureMgr->loadTexture(TEX_ROCK, L"res/rock.png");
	textureMgr->loadTexture(TEX_MUD, L"res/mud.png");
	cubeMesh = new CubeMesh(renderer->getDevice(), renderer->getDeviceContext());
	orthoMesh = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), screenWidth, screenHeight);	// Full screen size
	debugMesh = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), dh, dh,
		screenWidth / 2 - dh / 2, screenHeight / 2 - dh / 2);
	planeMesh = new PlaneMesh(renderer->getDevice(), renderer->getDeviceContext(), TERRAIN_RES);
	shadowMap = new ShadowMap(renderer->getDevice(), 2048, 2048);

	debugMesh2 = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), dh, dh,
		screenWidth / 2 - dh / 2, screenHeight / 2 - dh - dh / 2);
	debugMesh3 = new OrthoMesh(renderer->getDevice(), renderer->getDeviceContext(), dh, dh,
		screenWidth / 2 - dh / 2, screenHeight / 2 - 2 * dh - dh / 2);


	// Initialise all the shaders required.
	lightShader = new LightShader(renderer->getDevice(), hwnd);
	textureShader = new TextureShader(renderer->getDevice(), hwnd);
	horizontalBlurShader = new HorizontalBlurShader(renderer->getDevice(), hwnd);
	verticalBlurShader = new VerticalBlurShader(renderer->getDevice(), hwnd);
	terrainShader = new TerrainShader(renderer->getDevice(), hwnd);
	terrainDepthShader = new TerrainDepthShader(renderer->getDevice(), hwnd);
	depthShader = new DepthShader(renderer->getDevice(), hwnd);


	//Initialise required render textures. We need a RT for the first pass at the scene (unblurred), one to store the horizontal blur, and one to store the combination of horiontal and vertical blur.
	renderTexture = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);
	horizontalBlurTexture = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);
	verticalBlurTexture = new RenderTexture(renderer->getDevice(), screenWidth, screenHeight, SCREEN_NEAR, SCREEN_DEPTH);

	// Configure simple directional light.
	light = new Light();
	light->setPosition(-12.0f, 160.0f, -12.0f);
	light->setAmbientColour(0.2f, 0.2f, 0.25f, 1.0f);
	light->setDiffuseColour(1.0f, 1.0f, 1.0f, 1.0f);
	light->setDirection(0.7f, -0.7f, 0.7f);

	light->generateOrthoMatrix(420, 420, 1, 500);

	terrainMaterial = std::make_unique<TerrainMaterial>(terrainShader, textureMgr->getTexture(TEX_GRASS), textureMgr->getTexture(TEX_ROCK), textureMgr->getTexture(TEX_MUD), textureMgr->getTexture(TEX_HEIGHT),
		lights, shadowSRVs, &heightScale, &uvStep, &cellSize, &debugNormals, &shadowBias, &spotAngle);

	cubeMaterial = std::make_unique<LitMaterial>(lightShader, textureMgr->getTexture(TEX_BRICK), light);

	terrainDepthMaterial = std::make_unique<TerrainDepthMaterial>(terrainDepthShader, textureMgr->getTexture(TEX_HEIGHT), &heightScale);

	depthMaterial = std::make_unique<DepthMaterial>(depthShader);

	cubeObject = root.AddChild(std::make_unique<GameObject>("cube"));
	cubeObject->transform.SetPosition(0.0f, -3.0f, 0.0f);

	testCube = root.AddChild(std::make_unique<GameObject>("testCube"));

	testCube->transform.SetPosition(128.0f, 70.0f, 128.0f);
	testCube->transform.SetScale(20.0f, 20.0f, 20.0f);
	MeshRenderer* tc = testCube->AddComponent<MeshRenderer>();
	tc->SetMesh(cubeMesh);
	tc->SetMaterial(cubeMaterial.get());


	MeshRenderer* mr = cubeObject->AddComponent<MeshRenderer>();
	mr->SetMesh(planeMesh);
	mr->SetMaterial(terrainMaterial.get());
	mr->SetDepthMaterial(terrainDepthMaterial.get());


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

	// Group the three lights and their shadow maps the way the terrain shader expects them
	lights[0] = light;
	lights[1] = spotLights[0];
	lights[2] = spotLights[1];
	shadowSRVs[0] = shadowMap->getDepthMapSRV();
	shadowSRVs[1] = spotShadowMaps[0]->getDepthMapSRV();
	shadowSRVs[2] = spotShadowMaps[1]->getDepthMapSRV();
	updateLights();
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

	root.Update(timer->getTime());
	cellSize = uvStep * TERRAIN_RES;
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
	// Apply horizontal blur stage
	horizontalBlur();
	// Apply vertical blur to the horizontal blur stage
	verticalBlur();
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
	orthoMesh->sendData(renderer->getDeviceContext());
	horizontalBlurShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, baseViewMatrix, orthoMatrix, renderTexture->getShaderResourceView(), screenSizeX);
	horizontalBlurShader->render(renderer->getDeviceContext(), orthoMesh->getIndexCount());
	renderer->setZBuffer(true);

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
	orthoMesh->sendData(renderer->getDeviceContext());
	verticalBlurShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, baseViewMatrix, orthoMatrix, horizontalBlurTexture->getShaderResourceView(), screenSizeY);
	verticalBlurShader->render(renderer->getDeviceContext(), orthoMesh->getIndexCount());
	renderer->setZBuffer(true);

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

	orthoMesh->sendData(renderer->getDeviceContext());
	textureShader->setShaderParameters(renderer->getDeviceContext(), worldMatrix, orthoViewMatrix, orthoMatrix, verticalBlurTexture->getShaderResourceView());
	textureShader->render(renderer->getDeviceContext(), orthoMesh->getIndexCount());
	renderer->setZBuffer(true);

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

	// Render GUI
	gui();

	// Present the rendered scene to the screen.
	renderer->endScene();
}

void App1::gui()
{
	// Force turn off unnecessary shader stages.
	renderer->getDeviceContext()->GSSetShader(NULL, NULL, 0);
	renderer->getDeviceContext()->HSSetShader(NULL, NULL, 0);
	renderer->getDeviceContext()->DSSetShader(NULL, NULL, 0);

	// Build UI
	ImGui::Text("FPS: %.2f", timer->getFPS());
	ImGui::Checkbox("Wireframe mode", &wireframeToggle);
	ImGui::SliderFloat("Height Scale", &heightScale, 1.0f, 150.0f);
	ImGui::SliderFloat("UV Step", &uvStep, 0.001f, 0.1f);
	ImGui::Checkbox("Debug Normals", &debugNormals);
	if (ImGui::SliderFloat("Camera Speed", &cameraSpeed, 1.0f, 100.0f))
		camera->setMoveSpeed(cameraSpeed);
	ImGui::SliderFloat("Shadow Bias", &shadowBias, 0.0001f, 0.02f, "%.4f");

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
	ImGui::SliderFloat("Spot Angle", &spotAngle, 5.0f, 70.0f);

	// Render UI
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void App1::depthPass()
{
	shadowMap->BindDsvAndSetNullRenderTarget(renderer->getDeviceContext());
	light->generateViewMatrix();
	RenderContext lightRc(renderer->getDeviceContext(), light->getViewMatrix(), light->getOrthoMatrix());
	lightRc.overrideMaterial = depthMaterial.get();   // trebuie să fie nenul, altfel pass-ul desenează normal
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

