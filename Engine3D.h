#pragma once

/*
#include "imgui/imgui.h"
#include "imgui/imgui_impl_sdl2.h"
#include "imgui/imgui_impl_opengl3.h"
*/

#define _USE_MATH_DEFINES
#include <cmath>

#include <GL/glew.h>
#include <SDL2/SDL_opengl.h>
#include <GL/gl.h>
#include "stb_image.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/vector_angle.hpp> // required for glm::angle

#include "ArtificeShaderProgram.h"
#include "Configuration.h"
#include "Constructs3D.h"
#include "Light.h"
#include "Level.h"
#include "CompoundModel.h"
#include "EventController.h"
#include "Preset.h"
#include "Utility.h"
#include "EditorWebServer.h"

#include <stdio.h>
#include <iostream>
#include <sstream>
#include <string>
#include <filesystem>
#include <vector>
#include <set>
#include <list>
#include <map>
#include <cstdint>
#include <thread>
#include <atomic>
#include <mutex>
#include <chrono>
#include <algorithm>
#include <memory>


enum class placementmode : unsigned int  {
	SHAPE,
	MODEL,
	LIGHT
};

enum class gridprecision {
	INFINITE,
	DECIMETER,
	CENTIMETER
};

typedef enum camerapositionmode {
	ATTACHED_TO_PERSON,
	FIXED
} camerapositionmode;

class Camera
{
	public:

		camerapositionmode positionMode = camerapositionmode::ATTACHED_TO_PERSON;
		glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f);
		glm::vec3 offset   = glm::vec3(0.0f, 0.0f, 0.0f);
		glm::vec3 front    = glm::vec3(0.0f, 0.0f, -1.0f);

		Camera(camerapositionmode positionMode, glm::vec3 position, glm::vec3 offset, glm::vec3 front)
			: positionMode(positionMode), position(position), offset(offset), front(front) {}

		Camera() {}

		virtual ~Camera() {}
};

class Engine3D
{
	public:

		std::atomic<bool> isActive;

		Engine3D(
				SDL_Window* gWindow, Camera camera,
				int width = 320, int height = 240,
				float near = 0.1f, float far = 1000.0f,
				float fov = 90.0f, float dof = 20.0f,
				float collidingDistanceH = 0.1f,
				float collidingDistanceV = 0.2f,
				float gravitationalPull = 1.0f,
				float jumpSpeedFactor = 5.0f,
				float personSpeedFactor = 1.5f,
				UserMode userMode = UserMode::PLAYER,
				EventController* eventController = nullptr
				);

		std::thread startEngine();

		bool update(float elapsedTime);

		bool stopEngine(std::thread& engineThreadToJoin);

		glm::mat4 getProjectionMatrix() const;

		void setCameraPos(glm::vec3 pos);

		glm::vec3 getCameraPos() const;

		void setCameraOffset(glm::vec3 pos);

		glm::vec3 getCameraOffset() const;

		void setCameraFront(glm::vec3 pos);

		glm::vec3 getCameraFront() const;

		void setCameraUp(glm::vec3 pos);

		glm::vec3 getCameraUp() const;

		void setCameraRight(glm::vec3 pos);

		glm::vec3 getCameraRight() const;

		void setPersonPos(glm::vec3 pos);

		glm::vec3 getPersonPos() const;

		void setPersonFront(glm::vec3 pos);

		glm::vec3 getPersonFront() const;

		void setPersonUp(glm::vec3 pos);

		glm::vec3 getPersonUp() const;

		void setPersonRight(glm::vec3 pos);

		glm::vec3 getPersonRight() const;

		glm::mat4 getViewMatrix() const;

		glm::mat4 getViewMatrixNoTranslation() const;

		void setLevel(Level* level, bool rebuildVertices = false);
		void setEditorWebServer(EditorWebServer* server);

		SDL_Window* gWindow;

		//OpenGL context
		SDL_GLContext gContext;

		//shader programs to implement a 3-step shader pipeline for deferred rendering: geometry pass, lighting pass, post-processing pass
		ArtificeShaderProgram geometryShader;
		ArtificeShaderProgram geometryCubemapShader;
		ArtificeShaderProgram geometrySkyboxShader;
		ArtificeShaderProgram lightingShader;
		ArtificeShaderProgram postProcShader;

		//textures, lightmaps, normalmaps, displacementmaps
		std::vector<std::string> texturePaths;
		std::map<std::string, GLuint> textureIdsMap;
		std::map<std::string, GLuint> lightmapIdsMap;
		std::map<std::string, GLuint> normalmapIdsMap;
		std::map<std::string, GLuint> displacementmapIdsMap;
		std::map<std::string, bool> textureTransparencyMap;
		std::vector<std::string> textureNames;

		std::vector<std::string> cubemapPaths;
		std::map<std::string, GLuint> cubemapIdsMap;
		std::map<std::string, GLuint> cubeLightmapIdsMap;
		std::map<std::string, GLuint> cubeNormalmapIdsMap;
		std::map<std::string, GLuint> cubeDisplacementmapIdsMap;
		std::vector<std::string> cubemapNames;

		//shader IDs
		GLuint gGeometryProgramID = 0;
		GLuint gGeometryCubemapProgramID = 0;
		GLuint gGeometrySkyboxProgramID = 0;
		GLuint gLightingProgramID = 0;
		GLuint gPostProcProgramID = 0;

		//buffer object IDs
		GLuint gVBO = 0;
		GLuint gIBO = 0;
		GLuint gVAO = 0;
		GLuint gCubeVBO = 0;
		GLuint gCubeIBO = 0;
		GLuint gCubeVAO = 0;

		GLuint gBOMS = 0; //G-Buffer for MSAA
		GLuint gPositionMS = 0; //position color buffer texture for MSAA
		GLuint gNormalMS = 0; //normal color buffer texture for MSAA
		GLuint gAlbedoMS = 0; //color buffer texture for MSAA
		GLuint gLightmapMS = 0; //normal map color buffer texture for MSAA
		GLuint gViewDirMS = 0; //view dir color buffer texture for MSAA
		GLuint depthRenderBOMS = 0; //depth buffer (renderbuffer) for MSAA

		GLuint gBO = 0; //G-Buffer for deferred rendering
		GLuint gPosition = 0; //position color buffer texture
		GLuint gNormal = 0; //normal color buffer texture
		GLuint gAlbedo = 0; //color buffer texture
		GLuint gLightmap = 0; //normal map color buffer texture
		GLuint gViewDir = 0; //view dir color buffer texture
		GLuint depthRenderBO = 0; //depth buffer (renderbuffer)

		GLuint lightingBO = 0; //lighting buffer for post-processing
		GLuint screenTexture = 0; //lighting buffer texture, input to the post-processing step
		GLuint scrQuadVAO = 0;
		GLuint scrQuadVBO = 0;

		std::atomic<bool> updateVerticesFlag;

		float elapsedTime;

		std::mutex mtx;

		std::vector<model> modelsToRender;

		std::vector<std::shared_ptr<model>> ptrModelsToRender;

		int width;
		int height;
		float near;
		float far;
		float fov;
		float fovH;
		float fovHalf;
		float fovHHalf;
		float dof;

		//for collide-and-slide
		float collidingDistanceH;
		float collidingDistanceV;
		bool canSlide = false;
		bool collides = false;
		bool collidesFront = false;
		bool collidesBack = false;
		bool collidesRight = false;
		bool collidesLeft = false;

		float gravitationalPull;
		float jumpSpeedFactor;
		float jumpSpeed = 0;
		glm::vec3 personFrontOnJump;

		UserMode userMode;

		EventController* eventController;

		bool hasLanded = false;

		bool shouldClimb = false;

		glm::vec3 desiredMotion;

		glm::mat4 projectionMatrix;

		float yaw = -90.0f;

		float pitch = 0;

		struct ModelDescendingDistanceComparator {
			bool operator()(const std::shared_ptr<model>& a, const std::shared_ptr<model>& b) const { return (a != b) ?  a->position != b->position && a->distance > b->distance : a.get() > b.get(); };
		};
		std::set<std::shared_ptr<model>> modelsInFocus;

		std::shared_ptr<cubeModel> finalSkyBoxToRender = nullptr;
		std::set<std::shared_ptr<model>> finalCubeModelsToRender;
		std::set<std::shared_ptr<model>> finalModelsToRender;
		std::set<std::shared_ptr<model>, ModelDescendingDistanceComparator> finalTransparentModelsToRender;

		Light light;
		Light selectedLight;

		PointLight pointLight;

		std::vector<PointLight> pointLights;

		SpotLight spotLight;

		std::vector<SpotLight> spotLights;

		SpotLight flashLight;

		bool assignedFlashLight = false;

		bool isFlashLightOn = false;

		//editor user mode specific

		//compound model edit mode specific
		std::vector<std::string> compoundModelFileNames;
		std::map<std::string, uint64_t> compoundModelFileNames2Ids;
		std::map<std::string, std::string> compoundModelFileNames2Names;
		std::map<uint64_t, std::string> compoundModelIds2FileNames;
		unsigned short compoundTransformOptionIndex = 0;
		unsigned int editingCompoundModelFileNameIndex = 0;
		float editingScale = 1.0f;
		uint64_t editingCompoundModelPartsCount = 0;
		uint64_t modelIdToDelete = 0;
		std::vector<std::shared_ptr<model>> modelsToDelete;

		//lighting edit mode specific
		Preset preset;
		std::vector<std::string> lightingTypeOptions = {};
		unsigned short lightingTypeOptionIndex = 0;
		unsigned short presetDirectionalLightIndex = 0;
		unsigned short presetPointLightIndex = 0;
		unsigned short presetSpotLightIndex = 0;

		//regular edit mode specific
		placementmode placementMode = placementmode::SHAPE;
		unsigned short shapeTransformOptionIndex = 0;
		unsigned int collationHeight = 1;
		unsigned int collationWidth = 1;
		unsigned int collationDepth = 1;
		float editingWidth = 0.1f;
		float editingHeight = 0.1f;
		float editingDepth = 0.1f;
		float editingRotationX = 0.0f;
		float editingRotationY = 0.0f;
		float editingRotationZ = 0.0f;
		unsigned int editingTextureNameIndex = 0;
		unsigned int editingCylinderFrontTextureNameIndex = 0;
		unsigned int editingCylinderBackTextureNameIndex = 0;
		unsigned int editingCubemapNameIndex = 0;
		std::array<std::string, static_cast<std::size_t>(textureface::COUNT)> editingFaceTextures;
		shapetype editingShape = shapetype::CUBE;
		unsigned short edShapeInt = 1;
		bool editingIsSolid = true;
		float originalCollidingDistanceH = 0;
		float originalCollidingDistanceV = 0;
		std::shared_ptr<model> editingModel = nullptr;
		std::weak_ptr<model> focusedEditorTarget;
		uint64_t focusedEditorToken = 0;
		// When true, holding LMB drags the focused shape or compound with the movement keys.
		bool repositionMode = false;
		bool focusRefreshPending = true;
		uint64_t editorActionRequestId = 0;
		bool editorActionSucceeded = false;
		std::string editorActionMessage;
		bool wasMouseLookEnabled = true;
		placementmode focusedEditorMode = placementmode::SHAPE;
		std::shared_ptr<model> deletingModel = nullptr;
		std::shared_ptr<model> copyingModel = nullptr;
		model modelInFocusTmp;
		uint64_t modelPointsCnt = 0;
		uint64_t cubePointsCnt = 0;

		bool keysPressed[SupportedKeys::ALL_KEYS] = {};
		bool prevKeysPressed[SupportedKeys::ALL_KEYS] = {};

		std::shared_ptr<Level> level = nullptr;
		std::shared_ptr<Level> lastLoadedLevel = nullptr;
		bool modelWorkspace = false;
		std::string currentModelPath;
		std::string currentModelName;
		uint64_t currentModelId = 0;
		std::filesystem::file_time_type currentModelWriteTime{};
		std::filesystem::file_time_type currentLevelWriteTime{};
		bool hasCurrentLevelWriteTime = false;
		std::filesystem::file_time_type lastLoadedLevelWriteTime{};
		bool hasLastLoadedLevelWriteTime = false;
		EditorWebServer* editorWebServer = nullptr;

		//person
		glm::vec3 personPos = glm::vec3(0);

		glm::vec3 personFront;

		gridprecision gridPrecision = gridprecision::DECIMETER;
		float gridPrecisionValue = 0.1f; // matches the DECIMETER default above
		glm::vec3 gridPersonPos = glm::vec3(0);
		glm::vec3 gridPersonFront;

		glm::vec3 personUp;

		glm::vec3 personRight;

		float personSpeedFactor;

		//camera
		Camera camera;

		glm::vec3 cameraPos;

		glm::vec3 cameraOffset;

		glm::vec3 cameraFront;

		glm::vec3 cameraUp;

		glm::vec3 cameraRight;

		glm::mat4 viewMatrix;

		std::map<std::string, unsigned int> cubemapFaceIndexMap;
				
		std::thread renderingThread;

		void engineLoop();

		std::thread startRendering();

		void renderingLoop();

		bool initGL();

		void loadTextures(std::map<std::string, GLuint>& textureIdsMap, std::map<std::string, GLuint>& lightmapIdsMap, std::map<std::string, GLuint>& normalmapIdsMap, std::map<std::string, GLuint>& displacementmapIdsMap);

		void loadCubemaps(std::map<std::string, GLuint> &cubemapIdsMap, std::map<std::string, GLuint> &cubeLightmapIdsMap, std::map<std::string, GLuint> &cubeNormalmapIdsMap, std::map<std::string, GLuint> &cubeDisplacementmapIdsMap);

		void readCompoundModelFileNames();

		//bool initUI();

		void render();

		void renderScreenQuad();

		void updateVertices();

		//void renderUI();

		bool isInFOV(model& m);

		void captureInput();

		void markCoveredModels();

		void move(float elapsedTime);

		void slowDownBy(unsigned int percent);

		void speedUpBy(unsigned int percent);

		void resetSpeed();

		//editor user mode specific

		void addModel(float editingWidth, float editingHeight, float editingDepth, float editingRotationX, float editingRotationY, float editingRotationZ, unsigned int editingCubemapNameIndex, unsigned int editingTextureNameIndex, bool editingIsSolid, shapetype type, glm::vec3 position);

		void addModel(model& mdl);

		void addLightHandleModel(uint64_t id, glm::vec3 position, glm::mat4 rotationMatrix = glm::mat4(1.0f));

		void removeModel(std::shared_ptr<model> m);

		void edit(float elapsedTime);
		Level captureCurrentScene();
		bool handleWorkspaceAction(const EditorAction& action, std::string& message);
		std::shared_ptr<model> closestFocusedModel() const;

		//compound model placement - returns true if a compound model was placed, false otherwise
		bool placeCompoundModel();

		int64_t getTimeSinceEpoch();

		std::string shapeTypeToString(shapetype s);

		std::string gridPrecisionToString(gridprecision gp);

		std::string placementModeToString(placementmode pm);

};