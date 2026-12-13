#include "Engine3D.h"

void Engine3D::addModel(float editingWidth, float editingHeight, float editingDepth, float editingRotationX, float editingRotationY, float editingRotationZ, unsigned int editingCubemapNameIndex, unsigned int editingTextureNameIndex, bool editingIsSolid, shapetype editingShape, glm::vec3 position)
{
	if (editingShape == shapetype::CUBE)
	{
		cube cube(std::max(editingWidth, std::max(editingHeight, editingDepth)), editingRotationX, editingRotationY, editingRotationZ);
		cubeModel mdl(getTimeSinceEpoch(), cubePointsCnt, cubemapNames[editingCubemapNameIndex], position, cube, editingIsSolid);
		cubePointsCnt += mdl.modelMesh.tris.size() * 3;
		std::cout << "about to place model with id = " << mdl.id << std::endl;
		mtx.lock();
		ptrModelsToRender.push_back(std::make_shared<cubeModel>(mdl));
		editingModel = ptrModelsToRender.back();
		std::cout << "placed model has sn = " << editingModel->sn << std::endl;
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
		}
		modelPointsCnt += m.modelMesh.tris.size() * 3;
		std::cout << "about to place model with id = " << m.id << std::endl;
		mtx.lock();
		ptrModelsToRender.push_back(std::make_shared<model>(m));
		editingModel = ptrModelsToRender.back();
		std::cout << "placed model has sn = " << editingModel->sn << std::endl;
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
	std::cout << "about to place light handle model with id = " << m.id << std::endl;
	mtx.lock();
	ptrModelsToRender.push_back(std::make_shared<model>(m));
	editingModel = ptrModelsToRender.back();
	std::cout << "placed model has sn = " << editingModel->sn << std::endl;
	mtx.unlock();
}

void Engine3D::addModel(model& mdl)
{
	mdl.id = getTimeSinceEpoch();
	std::cout << "about to place cube model with id = " << mdl.id << std::endl;
	if (mdl.modelMesh.shape == shapetype::CUBE)
	{
		mdl.sn = cubePointsCnt;
		cubePointsCnt += mdl.modelMesh.tris.size() * 3;
		mtx.lock();
		ptrModelsToRender.push_back(std::make_shared<cubeModel>(mdl));
		editingModel = ptrModelsToRender.back();
		std::cout << "placed model has sn = " << editingModel->sn << std::endl;
		mtx.unlock();
	} else
	{
		mdl.sn = modelPointsCnt;
		modelPointsCnt += mdl.modelMesh.tris.size() * 3;
		mtx.lock();
		ptrModelsToRender.push_back(std::make_shared<model>(mdl));
		editingModel = ptrModelsToRender.back();
		std::cout << "placed model has sn = " << editingModel->sn << std::endl;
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
	std::cout << "removing model with index = " << i << " and sn = " << ptrModelsToRender[i]->sn << std::endl;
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

void Engine3D::edit(float elapsedTime)
{
	if (userMode != UserMode::EDITOR) return;

	if (updateVerticesFlag) return;

	if (eventController != nullptr)
	{
		bool isEdited = false;

		// SAVE level or model on LCTRL + S release
		if (prevKeysPressed[SupportedKeys::S] && keysPressed[SupportedKeys::S] == false && keysPressed[SupportedKeys::LEFT_CTRL])
		{
			mtx.lock();
			if (modelMode == modelmode::CREATE)
			{
				CompoundModel compoundModel(compoundModelId);
				// Save the visible parts and any lights matched to their handles.
				for (auto& mdl : ptrModelsToRender)
				{
					if (mdl->isInDOF && mdl->isInFOV)
					{
						compoundModel.models.push_back(mdl);
						if (!mdl->isSolid && mdl->modelMesh.shape == shapetype::RECTANGLE && mdl->texture == "transparent")
						{
							// light handle model - also save associated light data
							bool found = false;
							for (auto& pl : pointLights)
							{
								if (pl.id == mdl->id)
								{
									compoundModel.pointLights.push_back(pl);
									found = true;
									break;
								}
							}
							if (!found)
							{
								for (auto& sl : spotLights)
								{
									if (sl.id == mdl->id)
									{
										compoundModel.spotLights.push_back(sl);
										break;
									}
								}
							}
						}
					}
				}
				if (compoundModel.models.size() > 0 || compoundModel.pointLights.size() > 0 || compoundModel.spotLights.size() > 0)
				{
					compoundModel.save(cfg.COMPOUND_MODELS_PATH + cfg.PATH_SEP + std::to_string(compoundModelId) + ".cmdl");
					compoundModelId = getTimeSinceEpoch();
				}
				else
				{
					std::cout << "No models or lights in view to save compound model!" << std::endl;
				}

			}
			else if (modelMode == modelmode::EDIT)
			{
				if (editingCompoundModelFileNameIndex >= compoundModelFileNames.size()) {
					std::cout << "No compound model selected to edit!" << std::endl;
					mtx.unlock();
					return;
				}
				auto selectedModel = compoundModelFileNames2Ids.find(compoundModelFileNames[editingCompoundModelFileNameIndex]);
				if (selectedModel == compoundModelFileNames2Ids.end() || selectedModel->second == 0) {
					std::cout << "Invalid compound model ID!" << std::endl;
					mtx.unlock();
					return;
				}
				// Keep the selected asset's ID and name when overwriting its file.
				CompoundModel compoundModel(selectedModel->second);
				compoundModel.name = compoundModelFileNames2Names[compoundModelFileNames[editingCompoundModelFileNameIndex]];
				for (auto& mdl : ptrModelsToRender)
				{
					if (mdl->isInDOF && mdl->isInFOV)
					{
						compoundModel.models.push_back(mdl);
						if (!mdl->isSolid && mdl->modelMesh.shape == shapetype::RECTANGLE && mdl->texture == "transparent")
						{
							// light handle model - also save associated light data
							bool found = false;
							for (auto& pl : pointLights)
							{
								if (pl.id == mdl->id)
								{
									compoundModel.pointLights.push_back(pl);
									found = true;
									break;
								}
							}
							if (!found)
							{
								for (auto& sl : spotLights)
								{
									if (sl.id == mdl->id)
									{
										compoundModel.spotLights.push_back(sl);
										break;
									}
								}
							}
						}
					}
				}
				if (compoundModel.models.size() > 0 || compoundModel.pointLights.size() > 0 || compoundModel.spotLights.size() > 0)
				{
					compoundModel.save(cfg.COMPOUND_MODELS_PATH + cfg.PATH_SEP + compoundModelFileNames[editingCompoundModelFileNameIndex] + ".cmdl");
					compoundModelId = getTimeSinceEpoch();
				}
				else
				{
					std::cout << "No models or lights in view to save compound model!" << std::endl;
				}
			}
			else if (modelMode == modelmode::OFF)
			{
				if (level)
				{
					level->light = light;
					level->pointLights = pointLights;
					level->spotLights = spotLights;
					level->flashLight = flashLight;
					level->assignedFlashLight = assignedFlashLight;
					level->modelPointsCnt = modelPointsCnt;
					level->cubePointsCnt = cubePointsCnt;
					level->models = ptrModelsToRender;
					level->playerPosition = getPersonPos();
					level->playerFront = getPersonFront();
					level->save();
				}
			}
			mtx.unlock();
		}

		// switches among the available grid precisions (infinite, decimeter, centimeter)
		if (eventController->gridPrecisionToggle(keysPressed, prevKeysPressed)) {
			gridPrecision = (gridprecision)( (static_cast<int>(gridPrecision) + 1) % (static_cast<int>(gridprecision::CENTIMETER) + 1) );
			gridPrecisionValue = (gridPrecision == gridprecision::DECIMETER) ? 0.1f : (gridPrecision == gridprecision::CENTIMETER) ? 0.01f : 0;
			std::cout << "grid precision: " << gridPrecisionToString(gridPrecision) << std::endl;
		}

		// toggles model modes (off, create, edit)
		if (eventController->modelModeToggle(keysPressed, prevKeysPressed)) {
			modelMode = (modelmode) ((static_cast<int>(modelMode) + 1) % (static_cast<int>(modelmode::EDIT) + 1));
			std::cout << "model mode: " << modelModeToString(modelMode) << std::endl;
			if (modelMode == modelmode::CREATE) {
				if (compoundModelId == 0) {
					compoundModelId = getTimeSinceEpoch();
				}
			}
		}

					// switches between model and shape placement mode (important: must NOT be editing one already)
		if ((eventController->placementModeToggle(keysPressed, prevKeysPressed)) && editingModel == nullptr) {
			placementMode = (placementmode)( (static_cast<int>(placementMode) + 1) % (static_cast<int>(placementmode::LIGHT) + 1) );
			std::cout << "placement mode: " << placementModeToString(placementMode) << std::endl;
			if (placementMode == placementmode::MODEL) {
				readCompoundModelFileNames();
			}
		}

		if (placementMode == placementmode::MODEL) {
			if (modelIdToDelete == 0 && keysPressed[SupportedKeys::MOUSE_RIGHT_CLICK] && modelsInFocus.size() > 0) {
				mtx.lock();
				auto modelInFocus = *(modelsInFocus.begin());
				mtx.unlock();
				if (modelInFocus->isRootModel) {
					std::cout << "1 located compound model root with id " << modelInFocus->compoundModelId << std::endl;
					modelIdToDelete = modelInFocus->id;
				}else if (modelInFocus->isHeadModel && modelInFocus->rootModel != nullptr) {
					std::cout << "2 located compound model root with id " << modelInFocus->rootModel->compoundModelId << std::endl;
					modelIdToDelete = modelInFocus->rootModel->id;
				}else if (modelInFocus->compoundModelId > 0 && modelInFocus->headModel != nullptr && modelInFocus->headModel->rootModel != nullptr) {
					std::cout << "3 located compound model root with id " << modelInFocus->headModel->rootModel->compoundModelId << std::endl;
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
						std::cout << "shall delete model with id " << mdl->id << std::endl;
					}
				}
				std::cout << "models to delete: " << modelsToDelete.size() << std::endl;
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
			// pressing LCTRL + mouse wheel up/down cycles through lighting edit options
			if (keysPressed[SupportedKeys::LEFT_CTRL] && eventController->scrollDown(keysPressed, prevKeysPressed)) {
				if (--lightingEditOptionIndex > lightingEditOptions.size() - 1) lightingEditOptionIndex = lightingEditOptions.size() - 1;
				std::cout << "editing: " << lightingEditOptions[lightingEditOptionIndex] << std::endl;

			} else if (keysPressed[SupportedKeys::LEFT_CTRL] && eventController->scrollUp(keysPressed, prevKeysPressed)) {
				if (++lightingEditOptionIndex > lightingEditOptions.size() - 1) lightingEditOptionIndex = 0;
				std::cout << "editing: " << lightingEditOptions[lightingEditOptionIndex] << std::endl;
		

			// switches among light types
			} else if (lightingEditOptions[lightingEditOptionIndex] == "light type" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
				if (--lightingTypeOptionIndex > lightingTypeOptions.size() -1 ) { lightingTypeOptionIndex = lightingTypeOptions.size() - 1; }
				std::cout << "lighting type: " << lightingTypeOptions[lightingTypeOptionIndex] << std::endl;
			}else if (lightingEditOptions[lightingEditOptionIndex] == "light type" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
				if (++lightingTypeOptionIndex > lightingTypeOptions.size() - 1) { lightingTypeOptionIndex = 0; }
				std::cout << "lighting type: " << lightingTypeOptions[lightingTypeOptionIndex] << std::endl;

			// switches among preset lights by scrolling down and lighting type
			} else if (lightingEditOptions[lightingEditOptionIndex] == "preset light" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
				if (lightingTypeOptions[lightingTypeOptionIndex] == "directional" && preset.getDirectionalLights().size() > 0)	{
					if (--presetDirectionalLightIndex > preset.getDirectionalLights().size() - 1) presetDirectionalLightIndex = preset.getDirectionalLights().size() - 1;
					selectedLight = preset.getDirectionalLights()[presetDirectionalLightIndex];
					std::cout << "selected preset directional light: " << selectedLight.name << std::endl;
				}else if (lightingTypeOptions[lightingTypeOptionIndex] == "point" && preset.getPointLights().size() > 0) {
					if (--presetPointLightIndex > preset.getPointLights().size() - 1) presetPointLightIndex = preset.getPointLights().size() - 1;
					pointLight = preset.getPointLights()[presetPointLightIndex];
					pointLight.position = getPersonPos();
					std::cout << "selected preset point light: " << pointLight.name << std::endl;
				}else if (lightingTypeOptions[lightingTypeOptionIndex] == "spot" && preset.getSpotLights().size() > 0) {
					if (--presetSpotLightIndex > preset.getSpotLights().size() - 1) presetSpotLightIndex = preset.getSpotLights().size() - 1;
					spotLight = preset.getSpotLights()[presetSpotLightIndex];
					spotLight.position = getPersonPos();
					std::cout << "selected preset spot light: " << spotLight.name << std::endl;
				}
			// switches among preset lights by scrolling up and lighting type
			} else if (lightingEditOptions[lightingEditOptionIndex] == "preset light" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
				if (lightingTypeOptions[lightingTypeOptionIndex] == "directional" && preset.getDirectionalLights().size() > 0)	{
					if (++presetDirectionalLightIndex > preset.getDirectionalLights().size() - 1) presetDirectionalLightIndex = 0;
					selectedLight = preset.getDirectionalLights()[presetDirectionalLightIndex];
					std::cout << "selected preset directional light: " << selectedLight.name << std::endl;
				}else if (lightingTypeOptions[lightingTypeOptionIndex] == "point" && preset.getPointLights().size() > 0) {
					if (++presetPointLightIndex > preset.getPointLights().size() - 1) presetPointLightIndex = 0;
					pointLight = preset.getPointLights()[presetPointLightIndex];
					std::cout << "selected preset point light: " << pointLight.name << std::endl;
				}else if (lightingTypeOptions[lightingTypeOptionIndex] == "spot" && preset.getSpotLights().size() > 0) {
					if (++presetSpotLightIndex > preset.getSpotLights().size() - 1) presetSpotLightIndex = 0;
					spotLight = preset.getSpotLights()[presetSpotLightIndex];
					std::cout << "selected preset spot light: " << spotLight.name << std::endl;
				}
			}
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
					std::cout << "placed preset point light: " << pointLight.name << std::endl;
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
					std::cout << "placed preset spot light: " << spotLight.name << std::endl;
				}
			}
			// places a directional light in the scene
			if (keysPressed[SupportedKeys::MOUSE_LEFT_CLICK] && !prevKeysPressed[SupportedKeys::MOUSE_LEFT_CLICK]) {
				if (lightingTypeOptions[lightingTypeOptionIndex] == "directional" && preset.getDirectionalLights().size() > 0) {
					light = selectedLight;
					std::cout << "placed preset directional light: " << light.name << std::endl;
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
			auto modelInFocus = *(modelsInFocus.begin());
			deletingModel = modelInFocus;
			mtx.unlock();
		// releases right mouse click to delete the model in focus
		} else if (deletingModel != nullptr && deletingModel->removeFlag==false && keysPressed[SupportedKeys::MOUSE_RIGHT_CLICK]==false) {
			// if lighting edit mode is enabled and the deleted model is a light handle, remove point/spot light with the same id
			if (placementMode == placementmode::LIGHT && !deletingModel->isSolid && deletingModel->modelMesh.shape == shapetype::RECTANGLE && deletingModel->texture == "transparent") {
				bool found = false;
				for (auto it = pointLights.begin(); it != pointLights.end(); ++it) {
					if ( it->id == deletingModel->id ) {
						pointLights.erase(it);
						std::cout << "removed point light with id = " << deletingModel->id << std::endl;
						removeModel(deletingModel);
						deletingModel.reset();
						isEdited = true;
						std::cout << "also removed light handle model" << std::endl;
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
							std::cout << "removed spot light with id = " << deletingModel->id << std::endl;
							removeModel(deletingModel);
							deletingModel.reset();
							isEdited = true;
							std::cout << "also removed light handle model" << std::endl;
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

		// pressing LCTRL + mouse wheel up/down cycles through edit options
		if (keysPressed[SupportedKeys::LEFT_CTRL] && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			if (--editOptionIndex > editOptions.size() - 1) editOptionIndex = editOptions.size() - 1;
			std::cout << "editing: " << editOptions[editOptionIndex] << std::endl;

		} else if (keysPressed[SupportedKeys::LEFT_CTRL] && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			if (++editOptionIndex > editOptions.size() - 1) editOptionIndex = 0;
			std::cout << "editing: " << editOptions[editOptionIndex] << std::endl;

		// // switches between model and shape placement mode (important: must NOT be editing one already)
		// }else if (editOptions[editOptionIndex] == "placement mode" && eventController->scrollDown(keysPressed, prevKeysPressed) && editingModel == nullptr) {
		// 	placementMode = (placementmode)( (static_cast<int>(placementMode) + 1) % (static_cast<int>(placementmode::LIGHT) + 1) );
		// 	std::cout << "placement mode: " << placementModeToString(placementMode) << std::endl;
		// 	if (placementMode == placementmode::MODEL) {
		// 		readCompoundModelFileNames();
		// 	}
		// }else if (editOptions[editOptionIndex] == "placement mode" && eventController->scrollUp(keysPressed, prevKeysPressed) && editingModel == nullptr) {
		// 	placementMode = (placementmode)( (static_cast<int>(placementMode) + 1) % (static_cast<int>(placementmode::LIGHT) + 1) );
		// 	std::cout << "placement mode: " << placementModeToString(placementMode) << std::endl;
		// 	if (placementMode == placementmode::MODEL) {
		// 		readCompoundModelFileNames();
		// 	}

		// decreases/increases collation height
		} else if (editOptions[editOptionIndex] == "collationHeight" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			collationHeight = std::max(--collationHeight, (unsigned int)1);
			std::cout << "collation height: " << collationHeight << std::endl;
		} else if (editOptions[editOptionIndex] == "collationHeight" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			collationHeight++;
			std::cout << "collation height: " << collationHeight << std::endl;

		// decreases/increases collation width
		} else if (editOptions[editOptionIndex] == "collationWidth" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			collationWidth = std::max(--collationWidth, (unsigned int)1);
			std::cout << "collation width: " << collationWidth << std::endl;
		} else if (editOptions[editOptionIndex] == "collationWidth" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			collationWidth++;
			std::cout << "collation width: " << collationWidth << std::endl;

		// cycles through shapes (important: must NOT be editing one already)
		} else if (editOptions[editOptionIndex] == "shape" && eventController->scrollUp(keysPressed, prevKeysPressed) && editingModel == nullptr) {
			if (++edShapeInt > shapetype::CUBE) edShapeInt = 0;
			editingShape = (shapetype)edShapeInt;
			std::cout << "shape: " << shapeTypeToString(editingShape) << std::endl;
		} else if (editOptions[editOptionIndex] == "shape" && eventController->scrollDown(keysPressed, prevKeysPressed) && editingModel == nullptr) {
			if (--edShapeInt > shapetype::CUBE) edShapeInt = shapetype::CUBE;
			editingShape = (shapetype)edShapeInt;
			std::cout << "shape: " << shapeTypeToString(editingShape) << std::endl;

		// decreases/increases width
		} else if (editOptions[editOptionIndex] == "width" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			editingWidth = std::max(editingWidth - 0.1f, 0.1f);
			std::cout << "width: " << editingWidth << std::endl;
			isEdited = true;
		} else if (editOptions[editOptionIndex] == "width" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			editingWidth += 0.1f;
			std::cout << "width: " << editingWidth << std::endl;
			isEdited = true;

		// decreases/increases height
		} else if (editOptions[editOptionIndex] == "height" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			editingHeight = std::max(editingHeight - 0.1f, 0.1f);
			std::cout << "height: " << editingHeight << std::endl;
			isEdited = true;
		} else if (editOptions[editOptionIndex] == "height" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			editingHeight += 0.1f;
			std::cout << "height: " << editingHeight << std::endl;
			isEdited = true;

		// decreases/increases depth
		} else if (editOptions[editOptionIndex] == "depth" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			editingDepth = std::max(editingDepth - 0.1f, 0.1f);
			std::cout << "depth: " << editingDepth << std::endl;
			isEdited = true;
		} else if (editOptions[editOptionIndex] == "depth" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			editingDepth += 0.1f;
			std::cout << "depth: " << editingDepth << std::endl;
			isEdited = true;

		// decreases/increases X rotation
		} else if (editOptions[editOptionIndex] == "rotationX/pitch" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			editingRotationX = std::max(editingRotationX - 0.1f, -cfg.M_PI_HALF);
			if (std::abs(editingRotationX) > 0 && std::abs(editingRotationX) < 0.1f) { editingRotationX = 0.0f; }
			std::cout << "rotationX/pitch: " << editingRotationX << std::endl;
		} else if (editOptions[editOptionIndex] == "rotationX/pitch" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			editingRotationX = std::min(editingRotationX + 0.1f, cfg.M_PI_HALF);
			if (std::abs(editingRotationX) > 0 && std::abs(editingRotationX) < 0.1f) { editingRotationX = 0.0f; }
			std::cout << "rotationX/pitch: " << editingRotationX << std::endl;

		// decreases/increases Y rotation
		} else if (editOptions[editOptionIndex] == "rotationY/yaw" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			editingRotationY = std::max(editingRotationY - 0.1f, -cfg.M_PI_HALF);
			if (std::abs(editingRotationY) > 0 && std::abs(editingRotationY) < 0.1f) { editingRotationY = 0.0f; }
			std::cout << "rotationY/yaw: " << editingRotationY << std::endl;
		} else if (editOptions[editOptionIndex] == "rotationY/yaw" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			editingRotationY = std::min(editingRotationY + 0.1f, cfg.M_PI_HALF);
			if (std::abs(editingRotationY) > 0 && std::abs(editingRotationY) < 0.1f) { editingRotationY = 0.0f; }
			std::cout << "rotationY/yaw: " << editingRotationY << std::endl;

		// decreases/increases Z rotation
		} else if (editOptions[editOptionIndex] == "rotationZ/roll" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			editingRotationZ = std::max(editingRotationZ - 0.1f, -cfg.M_PI_HALF);
			if (std::abs(editingRotationZ) > 0 && std::abs(editingRotationZ) < 0.1f) { editingRotationZ = 0.0f; }
			std::cout << "rotationZ/roll: " << editingRotationZ << std::endl;
		} else if (editOptions[editOptionIndex] == "rotationZ/roll" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			editingRotationZ = std::min(editingRotationZ + 0.1f, cfg.M_PI_HALF);
			if (std::abs(editingRotationZ) > 0 && std::abs(editingRotationZ) < 0.1f) { editingRotationZ = 0.0f; }
			std::cout << "rotationZ/roll: " << editingRotationZ << std::endl;

		// cycles through textures
		} else if (editOptions[editOptionIndex] == "texture" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			if (editingShape == shapetype::CUBE)
			{
				if (++editingCubemapNameIndex > cubemapNames.size() - 1) editingCubemapNameIndex = 0;
				std::cout << "cubemap: " << cubemapNames[editingCubemapNameIndex] << std::endl;
			}else
			{
				if (++editingTextureNameIndex > textureNames.size() - 1) editingTextureNameIndex = 0;
				std::cout << "texture: " << textureNames[editingTextureNameIndex] << std::endl;
			}
		} else if (editOptions[editOptionIndex] == "texture" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			if (editingShape == shapetype::CUBE)
			{
				if (--editingCubemapNameIndex > cubemapNames.size() - 1) editingCubemapNameIndex = cubemapNames.size() - 1;
				std::cout << "cubemap: " << cubemapNames[editingCubemapNameIndex] << std::endl;
			}else
			{
				if (--editingTextureNameIndex > textureNames.size() - 1) editingTextureNameIndex = textureNames.size() - 1;
				std::cout << "texture: " << textureNames[editingTextureNameIndex] << std::endl;
			}

		// toggles isSolid
		} else if (editOptions[editOptionIndex] == "isSolid" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
			editingIsSolid = !editingIsSolid;
			std::cout << "isSolid: " << editingIsSolid << std::endl;
		} else if (editOptions[editOptionIndex] == "isSolid" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
			editingIsSolid = !editingIsSolid;
			std::cout << "isSolid: " << editingIsSolid << std::endl;

		} else if (keysPressed[SupportedKeys::C] && keysPressed[SupportedKeys::LEFT_CTRL]) {
			mtx.lock();
			auto modelInFocus = *(modelsInFocus.begin());
			copyingModel = modelInFocus;
			std::cout << "copying model: " << copyingModel->id << std::endl;
			mtx.unlock();

		}

		if (editingModel == nullptr && keysPressed[SupportedKeys::MOUSE_LEFT_CLICK]) {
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
			editingModel->isSolid = editingIsSolid;
		}

		// releasing left mouse click places a new model
		if (editingModel != nullptr && keysPressed[SupportedKeys::MOUSE_LEFT_CLICK]==false) {
			std::cout << "starting model placement" << std::endl;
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
				auto modelInFocus = *(modelsInFocus.begin());
				//std::cout << "model in focus id: " << modelInFocus->id << ", editing model id: " << editingModel->id << ", distance: " << modelInFocus->distance << ", editingDepth: " << editingDepth << ", originalCollidingDistanceH: " << originalCollidingDistanceH << std::endl;
				if (modelInFocus->id != editingModel->id && modelInFocus->distance < editingDepth + originalCollidingDistanceH) {
					std::cout << "snapping to model in focus!" << std::endl;
					m.snapTo(getCameraFront(), modelInFocus);
				}
			}
			removeModel(ptrModelsToRender.back());
			addModel(m);

			//glm::vec3 initialPos = m.position;
			glm::vec3 initialPos = editingModel->position;
			std::cout << "dir X Y Z : " << dirX << ", " << dirY << ", " << dirZ << std::endl;
			//mtx.lock();
			std::cout << "models size before: " << ptrModelsToRender.size() << std::endl;
			for (unsigned int i = 0; i < collationWidth; i++) {
				unsigned int j = i > 0 ? 0 : 1;
				for (j; j < collationHeight; j++) {
					std::cout << "into collation height loop!" << std::endl;
					if (heightAlongAxis == axis::Y) m.position.y += editingHeight;
					else if (heightAlongAxis == axis::X) m.position.x += dirX * editingWidth;
					else if (heightAlongAxis == axis::Z) m.position.z += dirZ *  editingDepth;
					addModel(m);
				}
				if (widthAlongAxis == axis::Z) m.position.z += dirZ * editingDepth;
				else if (widthAlongAxis == axis::X) m.position.x += dirX * editingWidth;
				else if (widthAlongAxis == axis::Y) m.position.y += editingHeight;
				if (heightAlongAxis == axis::Y) m.position.y = initialPos.y - editingHeight;
				else if (heightAlongAxis == axis::X) m.position.x = initialPos.x - dirX * editingWidth;
				else if (heightAlongAxis == axis::Z) m.position.z = initialPos.z - dirZ * editingDepth;
			}
			//mtx.unlock();
			std::cout << "models size after: " << ptrModelsToRender.size() << std::endl;
			editingModel = nullptr;
			isEdited = true;
			std::cout << "ended model placement" << std::endl;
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

std::string Engine3D::modelModeToString(modelmode mm)
{
	switch (mm) {
		case modelmode::OFF:
			return "off";
		case modelmode::CREATE:
			return "create";
		case modelmode::EDIT:
			return "edit";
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