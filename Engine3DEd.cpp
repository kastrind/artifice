#include "Engine3D.h"

void Engine3D::addModel(float editingWidth, float editingHeight, float editingDepth, float editingRotationX, float editingRotationY, float editingRotationZ, unsigned int editingCubemapNameIndex, unsigned int editingTextureNameIndex, bool editingIsSolid, shapetype editingShape, glm::vec3 position)
{
	if (editingShape == shapetype::CUBE)
	{
		cube cube(std::max(editingWidth, std::max(editingHeight, editingDepth)), editingRotationX, editingRotationY, editingRotationZ);
		cubeModel mdl(getTimeSinceEpoch(), cubePointsCnt, cubemapNames[editingCubemapNameIndex], position, cube, editingIsSolid);
		cubePointsCnt += mdl.modelMesh.tris.size() * 3;
		std::cout << "Placing cube model with id: " << mdl.id << std::endl;
		mtx.lock();
		ptrModelsToRender.push_back(std::make_shared<cubeModel>(mdl));
		editingModel = ptrModelsToRender.back();
		//std::cout << "Placed cube model has sn: " << editingModel->sn << std::endl;
		mtx.unlock();
	} else
	{
		model m;
		if (editingShape == shapetype::RECTANGLE)
		{
			rectangle rectangle(editingWidth, editingHeight, editingRotationX, editingRotationY, editingRotationZ);
			model mdl(getTimeSinceEpoch(), modelPointsCnt, textureNames[editingTextureNameIndex], position, rectangle, editingIsSolid);
			m = mdl;
		}else if (editingShape == shapetype::CUBOID)
		{
			cuboid cuboid(editingWidth, editingHeight, editingDepth, editingRotationX, editingRotationY, editingRotationZ);
			model mdl(getTimeSinceEpoch(), modelPointsCnt, textureNames[editingTextureNameIndex], position, cuboid, editingIsSolid);
			m = mdl;
		}else if (editingShape == shapetype::PYRAMID)
		{
			pyramid pyramid(editingWidth, editingHeight, editingDepth, editingRotationX, editingRotationY, editingRotationZ);
			model mdl(getTimeSinceEpoch(), modelPointsCnt, textureNames[editingTextureNameIndex], position, pyramid, editingIsSolid);
			m = mdl;
		}else if (editingShape == shapetype::ISOSCELES_TRIANGLE)
		{
			isoscelesTriangle triangle(editingWidth, editingHeight, editingRotationX, editingRotationY, editingRotationZ);
			model mdl(getTimeSinceEpoch(), modelPointsCnt, textureNames[editingTextureNameIndex], position, triangle, editingIsSolid);
			m = mdl;
		}else if (editingShape == shapetype::EQUILATERAL_TRIANGLE)
		{
			equilateralTriangle triangle(editingWidth, editingRotationX, editingRotationY, editingRotationZ);
			model mdl(getTimeSinceEpoch(), modelPointsCnt, textureNames[editingTextureNameIndex], position, triangle, editingIsSolid);
			m = mdl;
		}else if (editingShape == shapetype::TRIANGULAR_PRISM)
		{
			triangularPrism prism(editingWidth, editingHeight, editingDepth, editingRotationX, editingRotationY, editingRotationZ);
			model mdl(getTimeSinceEpoch(), modelPointsCnt, textureNames[editingTextureNameIndex], position, prism, editingIsSolid);
			m = mdl;
		}else if (editingShape == shapetype::CIRCLE)
		{
			circle circle(editingWidth * 0.5f, editingRotationX, editingRotationY, editingRotationZ);
			model mdl(getTimeSinceEpoch(), modelPointsCnt, textureNames[editingTextureNameIndex], position, circle, editingIsSolid);
			m = mdl;
		}else if (editingShape == shapetype::CYLINDER)
		{
			cylinder cylinder(editingWidth * 0.5f, editingDepth, editingRotationX, editingRotationY, editingRotationZ);
			model mdl(getTimeSinceEpoch(), modelPointsCnt, textureNames[editingTextureNameIndex], position, cylinder, editingIsSolid);
			mdl.cylinderFrontTexture = textureNames[editingCylinderFrontTextureNameIndex];
			mdl.cylinderBackTexture = textureNames[editingCylinderBackTextureNameIndex];
			m = mdl;
		}
		modelPointsCnt += m.modelMesh.tris.size() * 3;
		std::cout << "Placing model with id: " << m.id << std::endl;
		mtx.lock();
		ptrModelsToRender.push_back(std::make_shared<model>(m));
		editingModel = ptrModelsToRender.back();
		// std::cout << "Placed model has sn: " << editingModel->sn << std::endl;
		mtx.unlock();
	}
}

void Engine3D::addLightHandleModel(uint64_t id, glm::vec3 position, glm::mat4 rotationMatrix) {
	model m;
	rectangle rectangle(0.01f, 0.01f, 0.0f, 0.0f, 0.0f);
	model mdl(id, modelPointsCnt, "transparent", position, rectangle, false);
	mdl.rotationMatrix = rotationMatrix;
	m = mdl;
	modelPointsCnt += m.modelMesh.tris.size() * 3;
	std::cout << "Placing light handle model with id: " << m.id << std::endl;
	mtx.lock();
	ptrModelsToRender.push_back(std::make_shared<model>(m));
	editingModel = ptrModelsToRender.back();
	// std::cout << "Placed model has sn: " << editingModel->sn << std::endl;
	mtx.unlock();
}

void Engine3D::addModel(model& mdl)
{
	mdl.id = getTimeSinceEpoch();
	if (mdl.modelMesh.shape == shapetype::CUBE)
	{
		std::cout << "Placing cube model with id: " << mdl.id << std::endl;
		mdl.sn = cubePointsCnt;
		cubePointsCnt += mdl.modelMesh.tris.size() * 3;
		mtx.lock();
		ptrModelsToRender.push_back(std::make_shared<cubeModel>(mdl));
		editingModel = ptrModelsToRender.back();
		// std::cout << "Placed cube model has sn: " << editingModel->sn << std::endl;
		mtx.unlock();
	} else
	{
		std::cout << "Placing model with id: " << mdl.id << std::endl;
		mdl.sn = modelPointsCnt;
		modelPointsCnt += mdl.modelMesh.tris.size() * 3;
		mtx.lock();
		ptrModelsToRender.push_back(std::make_shared<model>(mdl));
		editingModel = ptrModelsToRender.back();
		// std::cout << "Placed model has sn: " << editingModel->sn << std::endl;
		mtx.unlock();
	}
}

void Engine3D::removeModel(std::shared_ptr<model> m)
{
	mtx.lock();
	m->removeFlag = true;
	uint64_t i = 0;
	for (i; i < ptrModelsToRender.size(); i++)
	{
		if (ptrModelsToRender[i]->removeFlag) break;
	}
	uint64_t removeIndex = i;
	//std::cout << "removing model with index = " << i << " and sn = " << ptrModelsToRender[i]->sn << std::endl;
	if (m->modelMesh.shape == shapetype::CUBE)
	{
		cubePointsCnt -= m->modelMesh.tris.size() * 3;
	}else 
	{
		modelPointsCnt -= m->modelMesh.tris.size() * 3;
	}
	for (i+=1; i < ptrModelsToRender.size(); i++)
	{
		if ((m->modelMesh.shape == shapetype::CUBE && ptrModelsToRender[i]->modelMesh.shape == shapetype::CUBE) ||
			(m->modelMesh.shape != shapetype::CUBE && ptrModelsToRender[i]->modelMesh.shape != shapetype::CUBE))
		{
			ptrModelsToRender[i]->sn -= m->modelMesh.tris.size() * 3;
		}
	}
	ptrModelsToRender[removeIndex].reset();
	ptrModelsToRender.erase(ptrModelsToRender.begin() + removeIndex);
	m.reset();
	modelsInFocus.clear();
	finalModelsToRender.clear();
	finalCubeModelsToRender.clear();
	mtx.unlock();
}

Level Engine3D::captureCurrentScene()
{
	std::lock_guard<std::mutex> lock(mtx);
	Level scene = level ? *level : Level();
	scene.light = light;
	scene.pointLights = pointLights;
	scene.spotLights = spotLights;
	scene.flashLight = flashLight;
	scene.assignedFlashLight = assignedFlashLight;
	scene.modelPointsCnt = modelPointsCnt;
	scene.cubePointsCnt = cubePointsCnt;
	scene.models = ptrModelsToRender;
	scene.playerPosition = getPersonPos();
	scene.playerFront = getPersonFront();
	return scene;
}

namespace {
bool validWorkspaceFilename(const std::string& value, const std::string& extension)
{
	if (value.empty() || value == "." || value == ".." || value.find('/') != std::string::npos || value.find('\\') != std::string::npos) return false;
	for (unsigned char character : value) if (character < 32 || character == 127) return false;
	return std::filesystem::path(value).extension() == extension;
}

std::string workspaceName(const std::string& value)
{
	std::size_t first = value.find_first_not_of(" \t\r\n");
	if (first == std::string::npos) return "";
	return value.substr(first, value.find_last_not_of(" \t\r\n") - first + 1);
}

template <typename Writer>
bool writeWorkspaceFile(const std::filesystem::path& path, bool replace, Writer writer, std::string& message)
{
	std::error_code error;
	std::filesystem::create_directories(path.parent_path(), error);
	if (error) { message = "Could not create the destination directory."; return false; }
	bool exists = std::filesystem::exists(path, error);
	if (error || (exists && std::filesystem::is_symlink(path, error))) { message = "The destination is unavailable or is a symbolic link."; return false; }
	if (replace && (!exists || !std::filesystem::is_regular_file(path, error))) { message = "The original document is unavailable."; return false; }
	if (!replace && exists) { message = "A document with that name already exists."; return false; }
	std::filesystem::path temporary = path.string() + ".tmp." + std::to_string(Utility::nextTimestampId());
	if (!writer(temporary.string())) {
		std::filesystem::remove(temporary, error);
		message = "Could not write the document.";
		return false;
	}
	if (replace) {
		auto permissions = std::filesystem::status(path, error).permissions();
		if (!error) std::filesystem::permissions(temporary, permissions, error);
		if (!error) std::filesystem::rename(temporary, path, error);
	} else {
		std::filesystem::create_hard_link(temporary, path, error);
		if (!error) std::filesystem::remove(temporary, error);
	}
	if (error) {
		std::error_code cleanup;
		std::filesystem::remove(temporary, cleanup);
		message = "Could not save the document; the original was not replaced.";
		return false;
	}
	return true;
}
}

bool Engine3D::handleWorkspaceAction(const EditorAction& action, std::string& message)
{
	try {
		if (action.name == "create-level") {
			Level next;
			next.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
			modelWorkspace = false;
			currentModelPath.clear();
			currentModelName.clear();
			currentModelId = 0;
			setLevel(&next, true);
			message = "New level.";
			return true;
		}
		if (action.name == "load-level") {
			if (!validWorkspaceFilename(action.value, ".lvl")) { message = "Select a valid level."; return false; }
			std::filesystem::path path = std::filesystem::path(cfg.LEVELS_PATH) / action.value;
			std::ifstream input(path);
			if (!input.is_open()) { message = "Could not open the selected level."; return false; }
			Level next;
			next.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
			next.levelPath = path.string();
			next.deserializeModels(input, next.models);
			if (input.bad()) { message = "Could not read the selected level."; return false; }
			modelWorkspace = false;
			currentModelPath.clear();
			currentModelName.clear();
			currentModelId = 0;
			setLevel(&next, true);
			message = "Loaded level " + action.value + ".";
			return true;
		}
		if (action.name == "create-model" || action.name == "load-model") {
			Level next;
			next.light = light;
			std::string nextPath;
			std::string nextName;
			uint64_t nextId = 0;
			std::filesystem::file_time_type nextWriteTime{};
			if (action.name == "load-model") {
				if (!validWorkspaceFilename(action.value, ".cmdl")) { message = "Select a valid model."; return false; }
				std::filesystem::path path = std::filesystem::path(cfg.COMPOUND_MODELS_PATH) / action.value;
				if (!std::filesystem::is_regular_file(path)) { message = "Could not open the selected model."; return false; }
				Transform identity(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
				auto model = CompoundModel::create(path.string(), &identity);
				if (model->id == 0) { message = "The selected model has no valid metadata ID."; return false; }
				if (!model->makeEditingScene(next, message)) return false;
				nextPath = path.string();
				nextName = model->name;
				nextId = model->id;
				nextWriteTime = std::filesystem::last_write_time(path);
			}
			if (!modelWorkspace && level && !level->levelPath.empty()) {
				lastLoadedLevel = std::make_shared<Level>(captureCurrentScene());
				lastLoadedLevelWriteTime = currentLevelWriteTime;
				hasLastLoadedLevelWriteTime = hasCurrentLevelWriteTime;
			}
			modelWorkspace = true;
			currentModelPath = nextPath;
			currentModelName = nextName;
			currentModelId = nextId;
			currentModelWriteTime = nextWriteTime;
			placementMode = placementmode::SHAPE;
			setLevel(&next, true);
			message = action.name == "create-model" ? "New model." : "Loaded model " + (nextName.empty() ? action.value : nextName) + ".";
			return true;
		}
		if (action.name == "save-level" || action.name == "save-level-as") {
			if (modelWorkspace) { message = "Open a level before saving a level."; return false; }
			Level scene = captureCurrentScene();
			bool saveAs = action.name == "save-level-as" || scene.levelPath.empty();
			std::filesystem::path path = scene.levelPath;
			if (saveAs) {
				std::string name = workspaceName(action.value);
				if (std::filesystem::path(name).extension().empty()) name += ".lvl";
				if (!validWorkspaceFilename(name, ".lvl") || name == ".lvl") { message = "Enter a valid level name."; return false; }
				path = std::filesystem::path(cfg.LEVELS_PATH) / name;
			} else {
				std::error_code error;
				auto modified = std::filesystem::last_write_time(path, error);
				if (error || !hasCurrentLevelWriteTime || modified != currentLevelWriteTime) { message = "The level changed on disk; reload it or use Save Level As."; return false; }
			}
			if (!writeWorkspaceFile(path, !saveAs, [&](const std::string& filename) { return scene.save(filename); }, message)) return false;
			scene.levelPath = path.string();
			level->levelPath = scene.levelPath;
			lastLoadedLevel = std::make_shared<Level>(scene);
			std::error_code error;
			currentLevelWriteTime = std::filesystem::last_write_time(path, error);
			hasCurrentLevelWriteTime = !error;
			lastLoadedLevelWriteTime = currentLevelWriteTime;
			hasLastLoadedLevelWriteTime = hasCurrentLevelWriteTime;
			message = "Saved level " + path.filename().string() + ".";
			return true;
		}
		if (action.name == "save-model" || action.name == "save-model-as") {
			if (!modelWorkspace) { message = "Create or load a model before saving a model."; return false; }
			bool saveAs = action.name == "save-model-as" || currentModelPath.empty();
			std::string name = saveAs ? workspaceName(action.value) : currentModelName;
			if (saveAs) {
				if (name.empty() || name.size() > 200) { message = "Enter a model name."; return false; }
				for (unsigned char character : name) if (character < 32 || character == 127) { message = "Enter a valid model name."; return false; }
			}
			uint64_t id = saveAs ? Utility::nextTimestampId() : currentModelId;
			std::filesystem::path path = saveAs ? std::filesystem::path(cfg.COMPOUND_MODELS_PATH) / (std::to_string(id) + ".cmdl") : std::filesystem::path(currentModelPath);
			if (!saveAs) {
				std::error_code error;
				auto modified = std::filesystem::last_write_time(path, error);
				if (error || modified != currentModelWriteTime) { message = "The model changed on disk; reload it or use Save Model As."; return false; }
			}
			Level scene = captureCurrentScene();
			if (scene.models.empty()) { message = "Add at least one shape before saving the model."; return false; }
			CompoundModel model(id);
			model.name = name;
			model.models = scene.models;
			model.pointLights = scene.pointLights;
			model.spotLights = scene.spotLights;
			model.preserveReferenceScale = true;
			if (!writeWorkspaceFile(path, !saveAs, [&](const std::string& filename) { return model.save(filename); }, message)) return false;
			currentModelPath = path.string();
			currentModelName = name;
			currentModelId = id;
			currentModelWriteTime = std::filesystem::last_write_time(path);
			message = "Saved model " + (name.empty() ? path.stem().string() : name) + ".";
			if (lastLoadedLevel) {
				auto previous = lastLoadedLevel;
				auto previousWriteTime = lastLoadedLevelWriteTime;
				bool hadWriteTime = hasLastLoadedLevelWriteTime;
				modelWorkspace = false;
				setLevel(previous.get(), true);
				currentLevelWriteTime = lastLoadedLevelWriteTime = previousWriteTime;
				hasCurrentLevelWriteTime = hasLastLoadedLevelWriteTime = hadWriteTime;
				message += " Returned to the previous level.";
			}
			return true;
		}
		if (action.name == "exit-model") {
			if (!modelWorkspace) { message = "Not editing a model."; return false; }
			if (lastLoadedLevel) {
				auto previous = lastLoadedLevel;
				auto previousWriteTime = lastLoadedLevelWriteTime;
				bool hadWriteTime = hasLastLoadedLevelWriteTime;
				modelWorkspace = false;
				currentModelPath.clear();
				currentModelName.clear();
				currentModelId = 0;
				setLevel(previous.get(), true);
				currentLevelWriteTime = lastLoadedLevelWriteTime = previousWriteTime;
				hasCurrentLevelWriteTime = hasLastLoadedLevelWriteTime = hadWriteTime;
			} else {
				Level next;
				next.light = light;
				modelWorkspace = false;
				currentModelPath.clear();
				currentModelName.clear();
				currentModelId = 0;
				setLevel(&next, true);
			}
			message = "Returned to the level.";
			return true;
		}
		message = "Unknown workspace action.";
		return false;
	} catch (const std::exception& error) {
		message = std::string("Could not load workspace: ") + error.what();
		return false;
	}
}

std::shared_ptr<model> Engine3D::closestFocusedModel() const
{
	if (modelsInFocus.empty()) return nullptr;
	return *std::min_element(modelsInFocus.begin(), modelsInFocus.end(), [](const auto& first, const auto& second) {
		return first->distance < second->distance;
	});
}

void Engine3D::edit(float elapsedTime)
{
	if (userMode != UserMode::EDITOR) return;
	if (eventController != nullptr)
	{
		bool mouseLookEnabled = eventController->isMouseLookEnabled();
		if (!mouseLookEnabled && (wasMouseLookEnabled || focusedEditorMode != placementMode || focusRefreshPending))
		{
			std::lock_guard<std::mutex> lock(mtx);
			focusRefreshPending = false;
			focusedEditorMode = placementMode;
			focusedEditorTarget.reset();
			focusedEditorToken = 0;
			if (editingModel == nullptr && !modelsInFocus.empty() && placementMode == placementmode::SHAPE)
			{
				auto target = closestFocusedModel();
				if (modelWorkspace && target->compoundModelId != 0) {
					// Focus any part of an immediate child as its single transform target.
					auto reference = target->rootModel;
					if (reference && reference->readOnlyModelReference && !reference->compoundModelAncestry.empty()) focusedEditorTarget = reference;
				} else if (target->isRootModel) {
					// A placed compound instance is edited through its root, which stores the level transform.
					focusedEditorTarget = target;
				} else if (target->rootModel && target->rootModel->isRootModel) {
					// Focusing any part of a placed instance locks that instance's root.
					focusedEditorTarget = target->rootModel;
				} else if (target->compoundModelId == 0) focusedEditorTarget = target;
			}
			if (!focusedEditorTarget.expired()) focusedEditorToken = Utility::nextTimestampId();
		}
		else if (mouseLookEnabled) { focusedEditorTarget.reset(); focusedEditorToken = 0; }
		wasMouseLookEnabled = mouseLookEnabled;
	}
	if (editorWebServer != nullptr)
	{
		EditorWheelState state;
		state.mode = placementMode == placementmode::SHAPE ? "shape" : placementMode == placementmode::MODEL ? "model" : "light";
		state.workspace = modelWorkspace ? "model" : "level";
		state.documentPath = modelWorkspace ? std::filesystem::path(currentModelPath).filename().string() : level ? std::filesystem::path(level->levelPath).filename().string() : "";
		state.documentName = modelWorkspace ? currentModelName : state.documentPath;
		state.mouseCaptured = eventController == nullptr || eventController->isMouseLookEnabled();
		if (placementMode == placementmode::MODEL && editingModel == nullptr) {
			std::lock_guard<std::mutex> lock(mtx);
			auto focused = closestFocusedModel();
			if (focused && focused->compoundModelId != 0) {
				state.focusedCompoundModelId = focused->compoundModelAncestry.empty() ? focused->compoundModelId : focused->compoundModelAncestry.back().first;
			}
		}
		auto editableTarget = focusedEditorTarget.lock();
		auto displayedTarget = editableTarget;
		if (editableTarget && (editableTarget->readOnlyModelReference || editableTarget->isRootModel)) {
			std::lock_guard<std::mutex> lock(mtx);
			auto focused = closestFocusedModel();
			if (focused && (focused == editableTarget || focused->rootModel == editableTarget)) {
				displayedTarget = focused;
				state.focusedShapeId = focused->id;
			}
		}
		if (!displayedTarget && (placementMode == placementmode::SHAPE || placementMode == placementmode::MODEL) && editingModel == nullptr) {
			std::lock_guard<std::mutex> lock(mtx);
			auto focused = closestFocusedModel();
			if (focused) {
				displayedTarget = focused;
				state.focusedShapeId = focused->id;
			}
		}
		if (auto target = focusedEditorTarget.lock()) {
			state.targetKind = target->readOnlyModelReference || target->isRootModel ? "model" : placementModeToString(focusedEditorMode);
			state.targetId = target->id;
			state.targetToken = focusedEditorToken;
		}
		state.gridPrecision = gridPrecisionToString(gridPrecision);
		state.actionRequestId = editorActionRequestId;
		state.actionSucceeded = editorActionSucceeded;
		state.actionMessage = editorActionMessage;
		state.shape = shapeTypeToString(editingShape);
		state.shapeOption = shapeTransformOptionIndex;
		state.compoundOption = compoundTransformOptionIndex;
		state.width = editingWidth;
		state.height = editingHeight;
		state.depth = editingDepth;
		state.scale = editingScale;
		state.rotationX = editingRotationX;
		state.rotationY = editingRotationY;
		state.rotationZ = editingRotationZ;
		state.shapeRotationX = editingRotationX;
		state.shapeRotationY = editingRotationY;
		state.shapeRotationZ = editingRotationZ;
		if (auto target = displayedTarget) {
			std::lock_guard<std::mutex> lock(mtx);
			state.shape = shapeTypeToString(target->modelMesh.shape);
			state.width = target->getLocalWidth();
			state.height = target->getLocalHeight();
			state.depth = target->getLocalDepth();
			const glm::mat4& rotation = target->rotationMatrix;
			state.shapeRotationX = atan2(-rotation[2][1], rotation[2][2]);
			state.shapeRotationY = atan2(rotation[2][0], sqrt(rotation[2][1] * rotation[2][1] + rotation[2][2] * rotation[2][2]));
			state.shapeRotationZ = atan2(-rotation[1][0], rotation[0][0]);
			if (editableTarget && editableTarget->readOnlyModelReference && !editableTarget->compoundReferencePositions.empty() &&
				!editableTarget->compoundReferenceRotations.empty() && !editableTarget->compoundReferenceScales.empty()) {
				state.scale = editableTarget->compoundReferenceScales[0].x;
				state.rotationX = editableTarget->compoundReferenceRotations[0].x;
				state.rotationY = editableTarget->compoundReferenceRotations[0].y;
				state.rotationZ = editableTarget->compoundReferenceRotations[0].z;
			} else if (editableTarget && editableTarget->isRootModel) {
				// A placed instance reports the level transform stored on its root.
				state.scale = editableTarget->headModelScale.x;
				state.rotationX = state.shapeRotationX;
				state.rotationY = state.shapeRotationY;
				state.rotationZ = state.shapeRotationZ;
			} else if (placementMode == placementmode::SHAPE) {
				state.scale = target->headModelScale.x;
				state.rotationX = state.shapeRotationX;
				state.rotationY = state.shapeRotationY;
				state.rotationZ = state.shapeRotationZ;
			}
			state.solid = target->isSolid;
			state.textures = target->faceTextures;
			for (std::size_t index = 0; index < state.textures.size(); ++index) {
				if (!state.textures[index].empty()) continue;
				if (target->modelMesh.shape == shapetype::CYLINDER && index == static_cast<std::size_t>(textureface::FRONT)) state.textures[index] = target->cylinderFrontTexture;
				else if (target->modelMesh.shape == shapetype::CYLINDER && index == static_cast<std::size_t>(textureface::BACK)) state.textures[index] = target->cylinderBackTexture;
				else state.textures[index] = target->texture;
			}
		}
		editorWebServer->setWheelState(state);
	}
	if (updateVerticesFlag) return;
	EditorAction browserRequest;
	std::string browserAction;

	if (editorWebServer != nullptr)
	{
		EditorControls controls;
		if (editorWebServer->getControls(controls))
		{
			auto changed = [&](const std::string& field) { return controls.changed.count("*") || controls.changed.count(field); };
			if (changed("shapeWheelOption") && controls.shapeWheelOption < 6) shapeTransformOptionIndex = controls.shapeWheelOption;
			if (changed("compoundWheelOption") && controls.compoundWheelOption < 4) compoundTransformOptionIndex = controls.compoundWheelOption;
			if (changed("placementMode") && editingModel == nullptr)
			{
				if (controls.placementMode == "shape") placementMode = placementmode::SHAPE;
				else if (controls.placementMode == "model" && !modelWorkspace)
				{
					if (placementMode != placementmode::MODEL) readCompoundModelFileNames();
					placementMode = placementmode::MODEL;
				}
				else if (controls.placementMode == "light") placementMode = placementmode::LIGHT;
			}

			if (changed("gridPrecision")) {
				if (controls.gridPrecision == "infinite") gridPrecision = gridprecision::INFINITE;
				else if (controls.gridPrecision == "decimeter") gridPrecision = gridprecision::DECIMETER;
				else if (controls.gridPrecision == "centimeter") gridPrecision = gridprecision::CENTIMETER;
			}
			gridPrecisionValue = (gridPrecision == gridprecision::DECIMETER) ? 0.1f : (gridPrecision == gridprecision::CENTIMETER) ? 0.01f : 0;

			if (changed("reposition")) repositionMode = controls.reposition;

			if (auto target = focusedEditorTarget.lock())
			{
				if (controls.targetId == focusedEditorToken && focusedEditorMode == placementmode::SHAPE && placementMode == focusedEditorMode)
				{
					std::lock_guard<std::mutex> lock(mtx);
					if (modelWorkspace && target->readOnlyModelReference && !target->compoundModelAncestry.empty()) {
						glm::vec3 position = target->compoundReferencePositions[0];
						glm::vec3 rotation = target->compoundReferenceRotations[0];
						glm::vec3 scale = target->compoundReferenceScales[0];
						if (changed("compoundScale") && controls.compoundScale > 0.0f) scale = glm::vec3(controls.compoundScale);
						if (changed("compoundRotationX")) rotation.x = controls.compoundRotationX;
						if (changed("compoundRotationY")) rotation.y = controls.compoundRotationY;
						if (changed("compoundRotationZ")) rotation.z = controls.compoundRotationZ;
						CompoundModel::updateReferenceTransform(ptrModelsToRender, pointLights, spotLights, target, position, rotation, scale);
					} else if (target->isRootModel) {
						glm::vec3 position = target->position;
						glm::vec3 scale = target->headModelScale;
						glm::mat4 previousRotation = target->rotationMatrix;
						glm::vec3 rotation(atan2(-previousRotation[2][1], previousRotation[2][2]),
							atan2(previousRotation[2][0], sqrt(previousRotation[2][1] * previousRotation[2][1] + previousRotation[2][2] * previousRotation[2][2])),
							atan2(-previousRotation[1][0], previousRotation[0][0]));
						if (changed("compoundScale") && controls.compoundScale > 0.0f) scale = glm::vec3(controls.compoundScale);
						if (changed("compoundRotationX")) rotation.x = controls.compoundRotationX;
						if (changed("compoundRotationY")) rotation.y = controls.compoundRotationY;
						if (changed("compoundRotationZ")) rotation.z = controls.compoundRotationZ;
						CompoundModel::updateInstanceTransform(ptrModelsToRender, pointLights, spotLights, target, position, rotation, scale);
					} else if (target->compoundModelId == 0) {
					float width = target->getLocalWidth();
					float height = target->getLocalHeight();
					float depth = target->getLocalDepth();
					bool resized = false;
					if (changed("width") && controls.width > 0) { width = controls.width; resized = true; }
					if (changed("height") && controls.height > 0) { height = controls.height; resized = true; }
					if (changed("depth") && controls.depth > 0) { depth = controls.depth; resized = true; }
					if (resized) {
						if (target->modelMesh.shape == shapetype::CUBE) {
							float size = changed("width") ? width : changed("height") ? height : depth;
							width = height = depth = size;
						} else if (target->modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE && changed("height") && !changed("width")) {
							width = height * 2.0f / std::sqrt(3.0f);
						}
						target->scale(width, height, depth);
						if (renderingThread.joinable()) updateVerticesFlag = true;
					}
					if (changed("rotationX") || changed("rotationY") || changed("rotationZ")) {
						glm::mat4 previousRotation = target->rotationMatrix;
						float rotationX = changed("rotationX") ? controls.rotationX : atan2(-previousRotation[2][1], previousRotation[2][2]);
						float rotationY = changed("rotationY") ? controls.rotationY : atan2(previousRotation[2][0], sqrt(previousRotation[2][1] * previousRotation[2][1] + previousRotation[2][2] * previousRotation[2][2]));
						float rotationZ = changed("rotationZ") ? controls.rotationZ : atan2(-previousRotation[1][0], previousRotation[0][0]);
						target->rotate(rotationX, rotationY, rotationZ);
						if (target->isTouched) target->modelMatrix = target->modelMatrix * glm::inverse(previousRotation) * target->rotationMatrix;
					}
					if (changed("solid")) target->isSolid = controls.solid;
				const std::string faceNames[] = {"front", "back", "top", "bottom", "left", "right", "shaft"};
				const std::string faceValues[] = {controls.front, controls.back, controls.top, controls.bottom, controls.left, controls.right, controls.shaft};
					for (std::size_t face = 0; face < target->faceTextures.size(); ++face) {
						if (!changed(faceNames[face])) continue;
						std::string name = std::filesystem::path(faceValues[face]).stem().string();
						if (std::find(textureNames.begin(), textureNames.end(), name) != textureNames.end()) target->faceTextures[face] = name;
					}
					}
				}
			}
			else if (controls.targetId == 0)
			{
			if (changed("shape") && editingModel == nullptr) {
			if (controls.shape == "rectangle") { editingShape = shapetype::RECTANGLE; edShapeInt = 0; }
			else if (controls.shape == "cuboid") { editingShape = shapetype::CUBOID; edShapeInt = 1; }
			else if (controls.shape == "cube") { editingShape = shapetype::CUBE; edShapeInt = 2; }
			else if (controls.shape == "pyramid") { editingShape = shapetype::PYRAMID; edShapeInt = 3; }
			else if (controls.shape == "isoscelesTriangle") { editingShape = shapetype::ISOSCELES_TRIANGLE; edShapeInt = 4; }
			else if (controls.shape == "equilateralTriangle") { editingShape = shapetype::EQUILATERAL_TRIANGLE; edShapeInt = 5; }
			else if (controls.shape == "triangularPrism") { editingShape = shapetype::TRIANGULAR_PRISM; edShapeInt = 6; }
			else if (controls.shape == "circle") { editingShape = shapetype::CIRCLE; edShapeInt = 7; }
			else if (controls.shape == "cylinder") { editingShape = shapetype::CYLINDER; edShapeInt = 8; }
			}

			if (changed("width") && controls.width > 0.0f) editingWidth = controls.width;
			if (changed("height") && controls.height > 0.0f) editingHeight = controls.height;
			if (changed("depth") && controls.depth >= 0.0f) editingDepth = controls.depth;
			if (placementMode == placementmode::MODEL)
			{
				if (changed("compoundRotationX")) editingRotationX = controls.compoundRotationX;
				if (changed("compoundRotationY")) editingRotationY = controls.compoundRotationY;
				if (changed("compoundRotationZ")) editingRotationZ = controls.compoundRotationZ;
			}
			else
			{
				if (changed("rotationX")) editingRotationX = controls.rotationX;
				if (changed("rotationY")) editingRotationY = controls.rotationY;
				if (changed("rotationZ")) editingRotationZ = controls.rotationZ;
			}
			if (changed("solid")) editingIsSolid = controls.solid;
			if (changed("collationHeight") && controls.collationHeight > 0) collationHeight = controls.collationHeight;
			if (changed("collationWidth") && controls.collationWidth > 0) collationWidth = controls.collationWidth;
                        if (changed("collationDepth") && controls.collationDepth > 0) collationDepth = controls.collationDepth;
				const std::string faceNames[] = {"front", "back", "top", "bottom", "left", "right", "shaft"};
				const std::string faceValues[] = {controls.front, controls.back, controls.top, controls.bottom, controls.left, controls.right, controls.shaft};
			for (std::size_t face = 0; face < editingFaceTextures.size(); ++face)
			{
				if (!changed(faceNames[face])) continue;
				std::string name = std::filesystem::path(faceValues[face]).stem().string();
				if (std::find(textureNames.begin(), textureNames.end(), name) != textureNames.end()) editingFaceTextures[face] = name;
			}
			for (std::size_t index = 0; index < textureNames.size(); ++index)
			{
				if (changed("side") && textureNames[index] == controls.side) editingTextureNameIndex = index;
				if (changed("front") && textureNames[index] == controls.front) editingCylinderFrontTextureNameIndex = index;
				if (changed("back") && textureNames[index] == controls.back) editingCylinderBackTextureNameIndex = index;
			}
			for (std::size_t index = 0; index < cubemapNames.size(); ++index)
			{
				if (changed("cubemap") && cubemapNames[index] == controls.cubemap) editingCubemapNameIndex = index;
			}

			if (changed("compoundModel")) {
				if (std::find(compoundModelFileNames.begin(), compoundModelFileNames.end(), controls.compoundModel) == compoundModelFileNames.end()) readCompoundModelFileNames();
				for (std::size_t index = 0; index < compoundModelFileNames.size(); ++index) {
					if (compoundModelFileNames[index] == controls.compoundModel) editingCompoundModelFileNameIndex = index;
				}
			}
			if (changed("compoundScale") && controls.compoundScale > 0.0f) editingScale = controls.compoundScale;
			}
			if (changed("lightType") && (controls.lightType == "directional" || controls.lightType == "point" || controls.lightType == "spot"))
			{
				for (std::size_t index = 0; index < lightingTypeOptions.size(); ++index)
				{
					if (lightingTypeOptions[index] == controls.lightType) lightingTypeOptionIndex = index;
				}
			}
			if (changed("presetLight") && !controls.presetLight.empty() && !lightingTypeOptions.empty())
			{
				if (lightingTypeOptions[lightingTypeOptionIndex] == "directional")
				{
					for (std::size_t index = 0; index < preset.getDirectionalLights().size(); ++index)
					{
						if (preset.getDirectionalLights()[index].name == controls.presetLight)
						{
							selectedLight = preset.getDirectionalLights()[index];
							presetDirectionalLightIndex = index;
							break;
						}
					}
				}
				else if (lightingTypeOptions[lightingTypeOptionIndex] == "point")
				{
					for (std::size_t index = 0; index < preset.getPointLights().size(); ++index)
					{
						if (preset.getPointLights()[index].name == controls.presetLight)
						{
							pointLight = preset.getPointLights()[index];
							presetPointLightIndex = index;
							break;
						}
					}
				}
				else if (lightingTypeOptions[lightingTypeOptionIndex] == "spot")
				{
					for (std::size_t index = 0; index < preset.getSpotLights().size(); ++index)
					{
						if (preset.getSpotLights()[index].name == controls.presetLight)
						{
							spotLight = preset.getSpotLights()[index];
							presetSpotLightIndex = index;
							break;
						}
					}
				}
			}
		}

		if (editorWebServer->consumeAction(browserRequest)) browserAction = browserRequest.name;
	}
	if (browserAction == "create-level" || browserAction == "load-level" || browserAction == "save-level" || browserAction == "save-level-as" ||
		browserAction == "create-model" || browserAction == "load-model" || browserAction == "save-model" || browserAction == "save-model-as" ||
		browserAction == "exit-model") {
		editorActionRequestId = browserRequest.requestId;
		editorActionSucceeded = handleWorkspaceAction(browserRequest, editorActionMessage);
		std::cout << editorActionMessage << std::endl;
		return;
	}

	if (eventController != nullptr)
	{
		bool isEdited = false;

		if (prevKeysPressed[SupportedKeys::S] && !keysPressed[SupportedKeys::S] && keysPressed[SupportedKeys::LEFT_CTRL] && !modelWorkspace)
		{
			EditorAction action;
			action.name = "save-level";
			editorActionSucceeded = handleWorkspaceAction(action, editorActionMessage);
			std::cout << editorActionMessage << std::endl;
		}

		// switches among the available grid precisions (infinite, decimeter, centimeter)
		if (eventController->gridPrecisionToggle(keysPressed, prevKeysPressed)) {
			gridPrecision = (gridprecision)( (static_cast<int>(gridPrecision) + 1) % (static_cast<int>(gridprecision::CENTIMETER) + 1) );
			gridPrecisionValue = (gridPrecision == gridprecision::DECIMETER) ? 0.1f : (gridPrecision == gridprecision::CENTIMETER) ? 0.01f : 0;
			std::cout << "Grid precision: " << gridPrecisionToString(gridPrecision) << std::endl;
		}

		// With reposition checked, hold left mouse to drag the shape or compound under the crosshair.
		std::shared_ptr<model> target;
		if (repositionMode && editingModel == nullptr && placementMode != placementmode::LIGHT && keysPressed[SupportedKeys::MOUSE_LEFT_CLICK])
		{
			target = focusedEditorTarget.lock();
			if (!target && !modelsInFocus.empty())
			{
				std::lock_guard<std::mutex> lock(mtx);
				auto focused = closestFocusedModel();
				// Levels drag the top-level instance; model workspaces drag the exact immediate compound.
				if (focused && modelWorkspace) {
					if (focused->compoundModelId != 0) {
						auto reference = focused->rootModel;
						if (reference && reference->readOnlyModelReference && !reference->compoundModelAncestry.empty()) target = reference;
					} else target = focused;
				} else if (focused && focused->isRootModel) target = focused;
				else if (focused && focused->isHeadModel && focused->rootModel) target = focused->rootModel;
				else if (focused && focused->compoundModelId > 0 && focused->headModel && focused->headModel->rootModel) target = focused->headModel->rootModel;
				else if (focused && focused->compoundModelId == 0) target = focused;
			}
		}
		if (target)
		{
			{
				float dragSpeed = static_cast<float>(personSpeedFactor * elapsedTime);
				glm::vec3 flatFront = personFront; flatFront.y = 0.0f;
				if (glm::length(flatFront) > 0.0001f) flatFront = glm::normalize(flatFront);
				glm::vec3 right = glm::normalize(glm::cross(flatFront, personUp));
				glm::vec3 delta(0.0f);
				if (eventController->forward(keysPressed)) delta += flatFront;
				if (eventController->backward(keysPressed)) delta -= flatFront;
				if (eventController->left(keysPressed)) delta -= right;
				if (eventController->right(keysPressed)) delta += right;
				if (eventController->ascend(keysPressed)) delta += personUp;
				if (eventController->descend(keysPressed)) delta -= personUp;
				if (glm::length(delta) > 0.0001f)
				{
					std::lock_guard<std::mutex> lock(mtx);
					glm::vec3 offset = glm::normalize(delta) * dragSpeed;
					if (target->readOnlyModelReference && !target->compoundReferencePositions.empty() &&
						!target->compoundReferenceRotations.empty() && !target->compoundReferenceScales.empty()) {
						CompoundModel::updateReferenceTransform(ptrModelsToRender, pointLights, spotLights, target,
							target->compoundReferencePositions[0] + offset, target->compoundReferenceRotations[0], target->compoundReferenceScales[0]);
					} else if (target->isRootModel) {
						// Dragging a placed instance moves its whole subtree with the root.
						glm::mat4 translation = glm::translate(glm::mat4(1.0f), offset);
						for (const auto& part : ptrModelsToRender) {
							if (part != target && part->rootModel != target) continue;
							part->modelMatrix = translation * part->modelMatrix;
							part->position = glm::vec3(part->modelMatrix[3]);
							part->isTouched = true;
						}
						for (auto& pointLight : pointLights) {
							auto handle = std::find_if(ptrModelsToRender.begin(), ptrModelsToRender.end(),
								[&](const auto& part) { return part->rootModel == target && part->id == pointLight.id; });
							if (handle != ptrModelsToRender.end()) pointLight.position = (*handle)->position;
						}
						for (auto& spotLight : spotLights) {
							auto handle = std::find_if(ptrModelsToRender.begin(), ptrModelsToRender.end(),
								[&](const auto& part) { return part->rootModel == target && part->id == spotLight.id; });
							if (handle != ptrModelsToRender.end()) spotLight.position = (*handle)->position;
						}
					} else if (target->compoundModelId == 0) {
						target->position += offset;
						if (target->isTouched) target->modelMatrix[3] = glm::vec4(target->position, 1.0f);
					}
					// Headless runs have no render loop to consume the vertex rebuild flag.
					if (renderingThread.joinable()) updateVerticesFlag = true;
				}
		}
		}

					// switches between model and shape placement mode (important: must NOT be editing one already)
		if ((eventController->placementModeToggle(keysPressed, prevKeysPressed)) && editingModel == nullptr) {
			placementMode = (placementmode)( (static_cast<int>(placementMode) + 1) % (static_cast<int>(placementmode::LIGHT) + 1) );
			if (modelWorkspace && placementMode == placementmode::MODEL) placementMode = placementmode::LIGHT;
			std::cout << "Placement mode: " << placementModeToString(placementMode) << std::endl;
			if (placementMode == placementmode::MODEL) {
				readCompoundModelFileNames();
			}
		}

		if (placementMode == placementmode::MODEL) {
			if (modelIdToDelete == 0 && keysPressed[SupportedKeys::MOUSE_RIGHT_CLICK] && modelsInFocus.size() > 0) {
				mtx.lock();
				auto modelInFocus = closestFocusedModel();
				mtx.unlock();
				if (!modelInFocus) { modelIdToDelete = 0; }
				else if (modelInFocus->isRootModel) {
					//std::cout << "1 located compound model root with id " << modelInFocus->compoundModelId << std::endl;
					modelIdToDelete = modelInFocus->id;
				}else if (modelInFocus->isHeadModel && modelInFocus->rootModel != nullptr) {
					//std::cout << "2 located compound model root with id " << modelInFocus->rootModel->compoundModelId << std::endl;
					modelIdToDelete = modelInFocus->rootModel->id;
				}else if (modelInFocus->compoundModelId > 0 && modelInFocus->headModel != nullptr && modelInFocus->headModel->rootModel != nullptr) {
					//std::cout << "3 located compound model root with id " << modelInFocus->headModel->rootModel->compoundModelId << std::endl;
					modelIdToDelete = modelInFocus->headModel->rootModel->id;
				}
			}else if (modelIdToDelete > 0 && keysPressed[SupportedKeys::MOUSE_RIGHT_CLICK]==false) {
				for (auto& mdl : ptrModelsToRender) {
					if (mdl->compoundModelId == 0) continue;
					if ( (mdl->id == modelIdToDelete) ||
					(mdl->isHeadModel && mdl->rootModel != nullptr && mdl->rootModel->id == modelIdToDelete) ||
					(!mdl->isHeadModel && mdl->headModel != nullptr && mdl->headModel->rootModel != nullptr && mdl->headModel->rootModel->id == modelIdToDelete)
					) {
						modelsToDelete.push_back(mdl);
						//std::cout << "shall delete model with id " << mdl->id << std::endl;
					}
				}
				//std::cout << "models to delete: " << modelsToDelete.size() << std::endl;
				bool removedPointLight = false;
				bool removedSpotLight = false;
				// Remove each light along with its matching compound-model handle.
				for (auto& mdl : modelsToDelete) {
					if (!mdl->isSolid && mdl->modelMesh.shape == shapetype::RECTANGLE && mdl->texture == "transparent") {
						for (auto it = pointLights.begin(); it != pointLights.end(); ++it) {
							if (it->id == mdl->id) {
								pointLights.erase(it);
								removedPointLight = true;
								break;
							}
						}
						for (auto it = spotLights.begin(); it != spotLights.end(); ++it) {
							if (it->id == mdl->id) {
								spotLights.erase(it);
								removedSpotLight = true;
								break;
							}
						}
					}
					if (mdl->isRootModel && mdl->compoundModelId) {
						std::cout << "Removing compound model with compound model id " << mdl->compoundModelId << std::endl;
					}
					removeModel(mdl);
					isEdited = true;
				}
				if (removedPointLight) {
					if (pointLights.size() == 0) {
						PointLight pointLight(glm::vec3(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f);
						pointLights.push_back(pointLight);
					}
					Utility::replaceLineInFile("shaders/lighting.glfs", 7, "#define NR_POINT_LIGHTS " + std::to_string(pointLights.size()));
				}
				if (removedSpotLight) {
					if (spotLights.size() == 0) {
						SpotLight spotLight(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
						spotLights.push_back(spotLight);
					}
					Utility::replaceLineInFile("shaders/lighting.glfs", 10, "#define NR_SPOT_LIGHTS " + std::to_string(spotLights.size()));
				}
				modelsToDelete.clear();
				modelIdToDelete = 0;
				return;
			}
		}

		if (placementMode == placementmode::MODEL) {
			isEdited = placeCompoundModel();
			updateVerticesFlag = isEdited;
			return;
		}

		if (placementMode == placementmode::LIGHT) {
			// if lighting type is point or spot and left mouse clicked, place light handle model in the scene
			if (editingModel == nullptr && keysPressed[SupportedKeys::MOUSE_LEFT_CLICK] &&
				(lightingTypeOptions[lightingTypeOptionIndex] == "point" || lightingTypeOptions[lightingTypeOptionIndex] == "spot")) {
				glm::vec3 position = gridPersonPos+ (editingDepth + originalCollidingDistanceH) * gridPersonFront;
				uint64_t id = getTimeSinceEpoch();
				addLightHandleModel(id, position);
				updateVerticesFlag = true;
				//personSpeedFactor /= 100;
				slowDownBy(cfg.EDITOR_SLOWDOWN_PERCENTAGE);
				isEdited = true;
			}
			// if there is a spawned model about to be placed
			if (editingModel != nullptr) {
				//real-time update of position and rotation
				editingModel->position = gridPersonPos + (editingDepth + originalCollidingDistanceH) * gridPersonFront;
				editingModel->rotationMatrix[0] = glm::vec4(getCameraRight(), 0.0f);
				editingModel->rotationMatrix[1] = glm::vec4(glm::normalize(glm::cross(getCameraFront(), getCameraRight())), 0.0f);
				editingModel->rotationMatrix[2] = glm::vec4(-getCameraFront(), 0.0f);
			}
			// if left mouse released, place a point or spot light in the scene
			if (editingModel != nullptr && !keysPressed[SupportedKeys::MOUSE_LEFT_CLICK]) {
				// for point lights
				if (lightingTypeOptions[lightingTypeOptionIndex] == "point" && preset.getPointLights().size() > 0) {
					pointLight.id = editingModel->id;
					pointLight.position = editingModel->position;
					pointLights.push_back(pointLight);
					// edit the lighting shader to reflect the number of point lights
					Utility::replaceLineInFile("shaders/lighting.glfs", 7, "#define NR_POINT_LIGHTS " + std::to_string(pointLights.size()));
					removeModel(ptrModelsToRender.back());
					addLightHandleModel(editingModel->id, editingModel->position, editingModel->rotationMatrix);
					editingModel = nullptr;
					isEdited = true;
					//personSpeedFactor *= 100;
					resetSpeed();
					std::cout << "Placed preset point light: " << pointLight.name << std::endl;
				// for spot lights
				}else if (lightingTypeOptions[lightingTypeOptionIndex] == "spot" && preset.getSpotLights().size() > 0) {
					spotLight.id = editingModel->id;
					spotLight.position = editingModel->position;
					spotLight.direction = glm::normalize(personFront);
					spotLights.push_back(spotLight);
					// edit the lighting shader to reflect the number of spot lights
					Utility::replaceLineInFile("shaders/lighting.glfs", 10, "#define NR_SPOT_LIGHTS " + std::to_string(spotLights.size()));
					removeModel(ptrModelsToRender.back());
					addLightHandleModel(editingModel->id, editingModel->position, editingModel->rotationMatrix);
					editingModel = nullptr;
					isEdited = true;
					//personSpeedFactor *= 100;
					resetSpeed();
					std::cout << "Placed preset spot light: " << spotLight.name << std::endl;
				}
			}
			// places a directional light in the scene
			if (keysPressed[SupportedKeys::MOUSE_LEFT_CLICK] && !prevKeysPressed[SupportedKeys::MOUSE_LEFT_CLICK]) {
				if (lightingTypeOptions[lightingTypeOptionIndex] == "directional" && preset.getDirectionalLights().size() > 0) {
					light = selectedLight;
					std::cout << "Placed preset directional light: " << light.name << std::endl;
				}
			}

			if (eventController->flashlight(keysPressed, prevKeysPressed)) {
				if (lightingTypeOptions[lightingTypeOptionIndex] == "point") {
					if (assignedFlashLight && flashLight.name == pointLight.name) {
						assignedFlashLight = false;
						std::cout << "Flashlight unassigned" << std::endl;
					} else if (!assignedFlashLight || flashLight.name != pointLight.name) {
						flashLight = SpotLight(glm::vec3 (0,0,0), glm::vec3 (0,0,0), pointLight.constant, pointLight.linear, pointLight.quadratic, 360.0f, 360.0f);
						flashLight.name = pointLight.name;
						assignedFlashLight = true;
						std::cout << "Flashlight assigned to point light " << pointLight.name << std::endl;
					}
				} else if (lightingTypeOptions[lightingTypeOptionIndex] == "spot") {
					if (assignedFlashLight && flashLight.name == spotLight.name) {
						assignedFlashLight = false;
						std::cout << "Flashlight unassigned" << std::endl;
					} else if (!assignedFlashLight || flashLight.name != spotLight.name) {
						flashLight = spotLight;
						assignedFlashLight = true;
						std::cout << "Flashlight assigned to spot light " << spotLight.name << std::endl;
					}
				}
			}
		}

		// right mouse click to identify model in focus to be deleted
		if (deletingModel == nullptr && keysPressed[SupportedKeys::MOUSE_RIGHT_CLICK] && modelsInFocus.size() > 0) {
			mtx.lock();
			auto modelInFocus = closestFocusedModel();
			if (modelInFocus && modelInFocus->compoundModelId == 0) deletingModel = modelInFocus;
			mtx.unlock();
		// releases right mouse click to delete the model in focus
		} else if (deletingModel != nullptr && deletingModel->removeFlag==false && keysPressed[SupportedKeys::MOUSE_RIGHT_CLICK]==false) {
			// if lighting edit mode is enabled and the deleted model is a light handle, remove point/spot light with the same id
			if (placementMode == placementmode::LIGHT && !deletingModel->isSolid && deletingModel->modelMesh.shape == shapetype::RECTANGLE && deletingModel->texture == "transparent") {
				bool found = false;
				for (auto it = pointLights.begin(); it != pointLights.end(); ++it) {
					if ( it->id == deletingModel->id ) {
						pointLights.erase(it);
						std::cout << "Removed point light with id = " << deletingModel->id << std::endl;
						removeModel(deletingModel);
						deletingModel.reset();
						isEdited = true;
						std::cout << "Also removed light handle model" << std::endl;
						found = true;
						if (pointLights.size() == 0) {
							PointLight pointLight(glm::vec3(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f);
							pointLights.push_back(pointLight);
						}
						// edit the lighting shader to reflect the number of point lights
						Utility::replaceLineInFile("shaders/lighting.glfs", 7, "#define NR_POINT_LIGHTS " + std::to_string(pointLights.size()));
						break;
					}
				}
				if (!found) {
					for (auto it = spotLights.begin(); it != spotLights.end(); ++it) {
						if ( it->id == deletingModel->id ) {
							spotLights.erase(it);
							std::cout << "Removed spot light with id = " << deletingModel->id << std::endl;
							removeModel(deletingModel);
							deletingModel.reset();
							isEdited = true;
							std::cout << "Also removed light handle model" << std::endl;
							found = true;
							if (spotLights.size() == 0) {
								SpotLight spotLight(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
								spotLights.push_back(spotLight);
							}
							// edit the lighting shader to reflect the number of spot lights
							Utility::replaceLineInFile("shaders/lighting.glfs", 10, "#define NR_SPOT_LIGHTS " + std::to_string(spotLights.size()));
							break;
						}
					}
				}
			}else if (placementMode != placementmode::LIGHT) {
				if (!deletingModel->isSolid && deletingModel->modelMesh.shape == shapetype::RECTANGLE && deletingModel->texture == "transparent") {
					std::cout << "Cannot delete light handle model in shape/model placement mode." << std::endl;
				}else {
					removeModel(deletingModel);
					isEdited = true;
				}
				deletingModel.reset();
			}else {
				std::cout << "Cannot delete model that is not a light handle in lighting placement mode." << std::endl;
				deletingModel.reset();
			}
		}

		if (placementMode == placementmode::LIGHT) return;

		const std::vector<std::string> transformOptions = {"width", "height", "depth", "rotationX/pitch", "rotationY/yaw", "rotationZ/roll"};
		bool wheelUp = eventController->scrollUp(keysPressed, prevKeysPressed);
		bool wheelDown = eventController->scrollDown(keysPressed, prevKeysPressed);
		if (wheelUp || wheelDown) {
			if (keysPressed[SupportedKeys::LEFT_CTRL]) {
				shapeTransformOptionIndex = (shapeTransformOptionIndex + (wheelUp ? 1 : transformOptions.size() - 1)) % transformOptions.size();
				std::cout << "Editing: " << transformOptions[shapeTransformOptionIndex] << std::endl;
			} else {
				float delta = wheelUp ? 0.1f : -0.1f;
				float* values[] = {&editingWidth, &editingHeight, &editingDepth, &editingRotationX, &editingRotationY, &editingRotationZ};
				float& value = *values[shapeTransformOptionIndex];
				value = shapeTransformOptionIndex < 3 ? std::max(value + delta, 0.1f) : std::clamp(value + delta, -cfg.M_PI_HALF, cfg.M_PI_HALF);
				if (shapeTransformOptionIndex >= 3 && std::abs(value) < 0.1f) value = 0.0f;
				if (editingShape == shapetype::EQUILATERAL_TRIANGLE) {
					if (shapeTransformOptionIndex == 0) editingHeight = editingWidth * std::sqrt(3.0f) / 2.0f;
					else if (shapeTransformOptionIndex == 1) editingWidth = editingHeight * 2.0f / std::sqrt(3.0f);
				}
				std::cout << transformOptions[shapeTransformOptionIndex] << ": " << value << std::endl;
				if (shapeTransformOptionIndex < 3 && editingModel != nullptr) isEdited = true;
			}
		}

		if (keysPressed[SupportedKeys::C] && keysPressed[SupportedKeys::LEFT_CTRL] && !modelsInFocus.empty()) {
			mtx.lock();
			auto modelInFocus = closestFocusedModel();
			if (modelInFocus->compoundModelId == 0) {
				copyingModel = modelInFocus;
				std::cout << "Copying model: " << copyingModel->id << std::endl;
			}
			mtx.unlock();

		}

		// LMB places a new shape whenever reposition is off or nothing is in focus.
		if (editingModel == nullptr && keysPressed[SupportedKeys::MOUSE_LEFT_CLICK] &&
			(!repositionMode || (focusedEditorTarget.expired() && modelsInFocus.empty()))) {
			glm::vec3 position = gridPersonPos + (editingDepth + originalCollidingDistanceH) * gridPersonFront;
			if (copyingModel == nullptr)
			{
				addModel(editingWidth, editingHeight, editingDepth, editingRotationX, editingRotationY, editingRotationZ, editingCubemapNameIndex, editingTextureNameIndex, editingIsSolid, editingShape, position);
			}else
			{
				model m = *(copyingModel);
				m.position = position;
				addModel(m);
				copyingModel.reset();
			}
			//personSpeedFactor /= 100;
			slowDownBy(cfg.EDITOR_SLOWDOWN_PERCENTAGE);
			isEdited = true;
		}
		
		// there is a spawned model about to be placed
		if (editingModel != nullptr) {
			//real-time update of transformation, texture and isSolid
			editingModel->position = gridPersonPos + (editingDepth + originalCollidingDistanceH) * gridPersonFront;
			editingModel->rotate(editingRotationX, editingRotationY, editingRotationZ);
			editingModel->scale(editingWidth, editingHeight, editingDepth);
			editingModel->texture = editingModel->modelMesh.shape == shapetype::CUBE ? cubemapNames[editingCubemapNameIndex] : textureNames[editingTextureNameIndex];
			if (editingModel->modelMesh.shape == shapetype::CYLINDER) {
				editingModel->cylinderFrontTexture = textureNames[editingCylinderFrontTextureNameIndex];
				editingModel->cylinderBackTexture = textureNames[editingCylinderBackTextureNameIndex];
			}
			editingModel->isSolid = editingIsSolid;
			editingModel->faceTextures = editingFaceTextures;
		}

		// releasing left mouse click places a new model
		if (editingModel != nullptr && keysPressed[SupportedKeys::MOUSE_LEFT_CLICK]==false) {
			std::cout << "Starting model placement" << std::endl;
			//personSpeedFactor *= 100;
			resetSpeed();
			axis heightAlongAxis = axis::Y;
			axis widthAlongAxis = axis::X;
			short dirX = personFront.x / std::abs(personFront.x);
			short dirY = personFront.y / std::abs(personFront.y);
			short dirZ = personFront.z / std::abs(personFront.z);

			glm::vec3 pos = glm::vec3(0, 0, 0);
			if (std::abs(personFront.z) > std::abs(personFront.x)*1.2f && std::abs(personFront.z) > std::abs(personFront.y)*1.2f)
			{
				heightAlongAxis = axis::Y;
				widthAlongAxis = axis::Z;
				pos.z = dirZ;
			} else if (std::abs(personFront.x) > std::abs(personFront.y)*1.2f && std::abs(personFront.x) > std::abs(personFront.z)*1.2f)
			{
				heightAlongAxis = axis::Y;
				widthAlongAxis = axis::X;
				pos.x = dirX;
			} else if (std::abs(personFront.y) > std::abs(personFront.x)*1.2f && std::abs(personFront.y) > std::abs(personFront.z)*1.2f)
			{
				if (std::abs(personFront.x) > std::abs(personFront.z)) {
					heightAlongAxis = axis::X;
					widthAlongAxis = axis::Z;
					pos.z = dirZ;
				} else {
					heightAlongAxis = axis::Z;
					widthAlongAxis = axis::X;
					pos.x = dirX;
				}
			}

			model m = *editingModel;
			//position the model or snap it to the closest in focus
			m.position = gridPersonPos + (editingDepth + originalCollidingDistanceH) * gridPersonFront;
			if (!modelsInFocus.empty()) {
				auto modelInFocus = closestFocusedModel();
				//std::cout << "model in focus id: " << modelInFocus->id << ", editing model id: " << editingModel->id << ", distance: " << modelInFocus->distance << ", editingDepth: " << editingDepth << ", originalCollidingDistanceH: " << originalCollidingDistanceH << std::endl;
				if (modelInFocus->id != editingModel->id && modelInFocus->distance < editingDepth + originalCollidingDistanceH) {
					std::cout << "Snapping to model in focus!" << std::endl;
					m.snapTo(getCameraFront(), modelInFocus);
				}
			}
			removeModel(ptrModelsToRender.back());
			addModel(m);

			//glm::vec3 initialPos = m.position;
			glm::vec3 initialPos = editingModel->position;
			std::cout << "Dir X Y Z : " << dirX << ", " << dirY << ", " << dirZ << std::endl;
			//mtx.lock();
			std::cout << "Models size before: " << ptrModelsToRender.size() << std::endl;
			// The depth axis is the one axis not already used by height or width
			// (e.g. looking down Z: height=Y, width=Z, so depth=X).
			axis depthAlongAxis = axis::X;
			short depthDir = dirX;
			float depthSize = editingWidth;
			if ((heightAlongAxis == axis::Y && widthAlongAxis == axis::Z) || (heightAlongAxis == axis::Z && widthAlongAxis == axis::Y)) { depthAlongAxis = axis::X; depthDir = dirX; depthSize = editingWidth; }
			else if ((heightAlongAxis == axis::X && widthAlongAxis == axis::Z) || (heightAlongAxis == axis::Z && widthAlongAxis == axis::X)) { depthAlongAxis = axis::Y; depthDir = dirY; depthSize = editingHeight; }
			else { depthAlongAxis = axis::Z; depthDir = dirZ; depthSize = editingDepth; }
			glm::vec3 sheetOrigin = m.position;
			for (unsigned int d = 0; d < collationDepth; d++) {
				// Each depth layer starts from the sheet origin, offset by d along the depth axis.
				m.position = sheetOrigin;
				if (d > 0) {
					if (depthAlongAxis == axis::X) m.position.x += depthDir * depthSize * d;
					else if (depthAlongAxis == axis::Y) m.position.y += depthDir * depthSize * d;
					else m.position.z += depthDir * depthSize * d;
					// The base cell of this layer has no already-placed counterpart, so add it.
					addModel(m);
				}
				for (unsigned int i = 0; i < collationWidth; i++) {
					// The base cell of the first sheet's first column is already placed
					// by the LMB click (and deeper layers had theirs added above).
					unsigned int j = i > 0 ? 0 : 1;
					for (j; j < collationHeight; j++) {
						if (heightAlongAxis == axis::Y) m.position.y += editingHeight;
						else if (heightAlongAxis == axis::X) m.position.x += dirX * editingWidth;
						else if (heightAlongAxis == axis::Z) m.position.z += dirZ * editingDepth;
						addModel(m);
					}
					if (widthAlongAxis == axis::Z) m.position.z += dirZ * editingDepth;
					else if (widthAlongAxis == axis::X) m.position.x += dirX * editingWidth;
					else if (widthAlongAxis == axis::Y) m.position.y += editingHeight;
					if (heightAlongAxis == axis::Y) m.position.y = initialPos.y - editingHeight;
					else if (heightAlongAxis == axis::X) m.position.x = initialPos.x - dirX * editingWidth;
					else if (heightAlongAxis == axis::Z) m.position.z = initialPos.z - dirZ * editingDepth;
				}
			}
			//mtx.unlock();
			std::cout << "Models size after: " << ptrModelsToRender.size() << std::endl;
			editingModel = nullptr;
			isEdited = true;
			std::cout << "Ended model placement" << std::endl;
		}
		updateVerticesFlag = isEdited;
	}

}

int64_t Engine3D::getTimeSinceEpoch()
{
	return Utility::nextTimestampId();
}

std::string Engine3D::shapeTypeToString(shapetype s)
{
	switch (s) {
		case shapetype::RECTANGLE:
			return "rectangle";
		case shapetype::CUBOID:
			return "cuboid";
		case shapetype::CUBE:
			return "cube";
		case shapetype::PYRAMID:
			return "pyramid";
		case shapetype::ISOSCELES_TRIANGLE:
			return "isoscelesTriangle";
		case shapetype::EQUILATERAL_TRIANGLE:
			return "equilateralTriangle";
		case shapetype::TRIANGULAR_PRISM:
			return "triangularPrism";
		case shapetype::CIRCLE:
			return "circle";
		case shapetype::CYLINDER:
			return "cylinder";
		default:
			return "";
	}
}

std::string Engine3D::gridPrecisionToString(gridprecision gp)
{
	switch (gp) {
		case gridprecision::INFINITE:
			return "infinite";
		case gridprecision::DECIMETER:
			return "decimeter";
		case gridprecision::CENTIMETER:
			return "centimeter";
		default:
			return "";
	}
}

std::string Engine3D::placementModeToString(placementmode pm)
{
	switch (pm) {
		case placementmode::SHAPE:
			return "shape";
		case placementmode::MODEL:
			return "model";
		case placementmode::LIGHT:
			return "light";
		default:
			return "";
	}
}