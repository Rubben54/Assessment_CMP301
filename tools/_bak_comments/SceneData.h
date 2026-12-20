// Names of the textures and the hand placed data of the scene (trees, lamps, cabin, bridge).
// Kept apart from App1.cpp so that file only has logic. Positions come from tools/.
#pragma once

static const wchar_t* const TEX_HEIGHT = L"heightMap";
static const wchar_t* const TEX_GRASS = L"grass";
static const wchar_t* const TEX_ROCK = L"rock";
static const wchar_t* const TEX_MUD = L"mud";
static const wchar_t* const TEX_TREE_BARK = L"treeBark";
static const wchar_t* const TEX_PINE_LEAVES = L"pineLeaves";
static const wchar_t* const TEX_LAMP_BARK = L"lampBark";
static const wchar_t* const TEX_LAMP_WAX = L"lampWax";
static const wchar_t* const TEX_LAMP_IRON = L"lampIron";
static const wchar_t* const TEX_LAMP_IRON_LIGHT = L"lampIronLight";
static const wchar_t* const TEX_LAMP_WOOD_END = L"lampWoodEnd";
static const wchar_t* const TEX_CABIN = L"cabin";
static const wchar_t* const TEX_BRIDGE = L"bridge";
static const wchar_t* const TEX_WATER = L"water";

// Terrain object sits at y = TERRAIN_Y; props use the same height map as the terrain vertex shader
static const float TERRAIN_Y = -3.0f;

// Trees: x, z, model type (0..3 = Pine_1, 2, 3, 5), scale, rotation around Y (degrees)
// Positions come from tools/ (meadow only, away from the river, cliffs and each other)
static const float TREE_DATA[][5] = {
	{86.4f, 34.1f, 0.0f, 1.46f, 274.0f},
	{32.2f, 103.2f, 1.0f, 1.43f, 222.0f},
	{158.8f, 103.3f, 0.0f, 1.86f, 203.0f},
	{33.0f, 123.9f, 0.0f, 1.9f, 254.0f},
	{170.6f, 78.4f, 2.0f, 1.77f, 232.0f},
	{95.3f, 49.7f, 1.0f, 1.96f, 124.0f},
	{27.3f, 91.9f, 1.0f, 2.01f, 77.0f},
	{203.1f, 64.4f, 2.0f, 1.88f, 296.0f},
	{182.6f, 59.5f, 3.0f, 1.63f, 197.0f},
	{154.2f, 89.0f, 1.0f, 2.01f, 66.0f},
	{184.3f, 73.7f, 3.0f, 1.46f, 229.0f},
	{42.3f, 78.9f, 2.0f, 1.97f, 183.0f},
	{45.7f, 115.4f, 0.0f, 1.79f, 301.0f},
	{53.0f, 55.1f, 1.0f, 1.74f, 189.0f},
	{153.9f, 61.0f, 1.0f, 1.95f, 263.0f},
	{234.3f, 114.8f, 0.0f, 1.77f, 348.0f},
	{104.2f, 26.6f, 3.0f, 1.45f, 34.0f},
	{59.1f, 70.2f, 2.0f, 2.16f, 308.0f},
	{71.6f, 68.7f, 1.0f, 1.68f, 114.0f},
	{71.2f, 120.8f, 2.0f, 1.76f, 178.0f},
	{62.0f, 46.3f, 1.0f, 1.67f, 247.0f},
	{164.1f, 137.9f, 0.0f, 2.07f, 61.0f},
	{224.7f, 135.2f, 1.0f, 1.78f, 91.0f},
	{180.4f, 84.1f, 0.0f, 1.98f, 87.0f},
	{86.9f, 97.1f, 1.0f, 1.45f, 181.0f},
	{221.9f, 116.0f, 3.0f, 2.06f, 256.0f},
	{75.4f, 91.3f, 3.0f, 1.81f, 126.0f},
	{165.8f, 32.9f, 1.0f, 2.17f, 112.0f},
	{167.6f, 45.8f, 3.0f, 2.2f, 206.0f},
	{85.2f, 125.5f, 0.0f, 1.67f, 234.0f},
	{88.2f, 109.8f, 0.0f, 1.49f, 117.0f},
	{193.8f, 53.3f, 1.0f, 2.06f, 346.0f}
};
static const int TREE_COUNT = (int)(sizeof(TREE_DATA) / sizeof(TREE_DATA[0]));

// Two lamp posts on the river banks; each one carries a spot light at its lantern
static const float LAMP_POS[2][2] = { {132.5f, 77.0f}, {121.2f, 128.0f} };
static const float LAMP_SCALE = 5.0f;
static const float LAMP_LIGHT_LOCAL[3] = { -0.5f, 1.75f, 0.0f };   // lantern position in model space

// Log cabin on the east side of the river, where two trees used to stand (model is centred, base at y = 0, about 6.3 x 3.9 x 3.7 units)
static const float CABIN_POS[2] = { 194.0f, 118.0f };
static const float CABIN_SCALE = 3.5f;
static const float CABIN_ROT_Y = 0.0f;      // degrees: turn this to change which side the door faces

// Wooden bridge over the river (model is centred, about 10.2 long along X, 2.5 high, 2.4 wide); it rests on the two banks
static const float BRIDGE_POS[2] = { 123.0f, 104.0f };
static const float BRIDGE_SCALE = 2.75f;
static const float BRIDGE_ROT_Y = 0.0f;
