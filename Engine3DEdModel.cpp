#include "Engine3D.h"
#include <map>

bool Engine3D::placeCompoundModel()
{
	const std::vector<std::string> transformOptions = {"scale", "rotationX/pitch", "rotationY/yaw", "rotationZ/roll"};
	bool wheelUp = eventController->scrollUp(keysPressed, prevKeysPressed);
	bool wheelDown = eventController->scrollDown(keysPressed, prevKeysPressed);
	if (wheelUp || wheelDown) {
		if (keysPressed[SupportedKeys::LEFT_CTRL]) {
			compoundTransformOptionIndex = (compoundTransformOptionIndex + (wheelUp ? 1 : transformOptions.size() - 1)) % transformOptions.size();
			std::cout << "Editing: " << transformOptions[compoundTransformOptionIndex] << std::endl;
		} else {
			float delta = wheelUp ? 0.1f : -0.1f;
			float* values[] = {&editingScale, &editingRotationX, &editingRotationY, &editingRotationZ};
			float& value = *values[compoundTransformOptionIndex];
			value = compoundTransformOptionIndex == 0 ? std::max(value + delta, 0.1f) : std::clamp(value + delta, -cfg.M_PI_HALF, cfg.M_PI_HALF);
			if (compoundTransformOptionIndex != 0 && std::abs(value) < 0.1f) value = 0.0f;
			std::cout << transformOptions[compoundTransformOptionIndex] << ": " << value << std::endl;
		}
	}

	// With reposition checked, LMB drags the focused compound instead of placing a new one;
	// placement only proceeds when reposition is off or nothing is in focus.
	if (editingModel == nullptr && eventController->pressPlace(keysPressed, prevKeysPressed) &&
		(!repositionMode || (focusedEditorTarget.expired() && modelsInFocus.empty()))) {
		glm::vec3 position = gridPersonPos + (editingDepth + originalCollidingDistanceH) * gridPersonFront;
		if (copyingModel == nullptr)
		{
			Transform transform(position, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f));
			std::shared_ptr<CompoundModel> editingCompoundModel = CompoundModel::create(cfg.COMPOUND_MODELS_PATH + cfg.PATH_SEP + compoundModelFileNames[editingCompoundModelFileNameIndex] + ".cmdl", &transform);
			editingCompoundModel->assignLightInstanceIds();
			editingCompoundModelPartsCount = 0;
			std::map<const model*, std::shared_ptr<model>> copiedModels;
			// Add shapes first; light handles are recreated with their runtime light IDs.
			for (auto & mdl : editingCompoundModel->models) {
				if (!mdl->isSolid && mdl->modelMesh.shape == shapetype::RECTANGLE && mdl->texture == "transparent") {
					continue;
				}
				addModel(*mdl);
				copiedModels[mdl.get()] = editingModel;
				editingCompoundModelPartsCount++;
			}

			if (editingCompoundModelPartsCount > 0 || editingCompoundModel->pointLights.size() > 0 || editingCompoundModel->spotLights.size() > 0)
			{
				std::shared_ptr<model> editingCompoundModelHead = ptrModelsToRender[ptrModelsToRender.size() - std::max((size_t)1, editingCompoundModelPartsCount)];

				for (PointLight pl : editingCompoundModel->pointLights) {
					glm::vec3 localOffset = pl.position - editingCompoundModel->models[0]->position;
					auto sourceHandle = std::find_if(editingCompoundModel->models.begin(), editingCompoundModel->models.end(),
						[&](const std::shared_ptr<model>& part) { return part->id == pl.id && !part->isSolid && part->modelMesh.shape == shapetype::RECTANGLE && part->texture == "transparent"; });
					if (pointLights.size() == 1 && pointLights[0].id == 0) {
						pointLights.erase(pointLights.begin());
					}
					pointLights.push_back(pl);

					addLightHandleModel(pl.id, pl.position, glm::mat4(1.0f));
					std::shared_ptr<model> lightHandleModel = ptrModelsToRender.back();
					lightHandleModel->compoundModelId = editingCompoundModelHead->compoundModelId;
					lightHandleModel->headModel = editingCompoundModelHead;
					lightHandleModel->localOffset = localOffset;
					if (sourceHandle != editingCompoundModel->models.end()) {
						copiedModels[sourceHandle->get()] = lightHandleModel;
						lightHandleModel->compoundModelAncestry = (*sourceHandle)->compoundModelAncestry;
						lightHandleModel->compoundReferenceScales = (*sourceHandle)->compoundReferenceScales;
						lightHandleModel->compoundReferenceRotations = (*sourceHandle)->compoundReferenceRotations;
						lightHandleModel->compoundReferencePositions = (*sourceHandle)->compoundReferencePositions;
					}
					editingCompoundModelPartsCount++;
				}

				for (SpotLight sl : editingCompoundModel->spotLights) {
					glm::vec3 localOffset = sl.position - editingCompoundModel->models[0]->position;
					auto sourceHandle = std::find_if(editingCompoundModel->models.begin(), editingCompoundModel->models.end(),
						[&](const std::shared_ptr<model>& part) { return part->id == sl.id && !part->isSolid && part->modelMesh.shape == shapetype::RECTANGLE && part->texture == "transparent"; });
					glm::vec3 dir = (glm::length(sl.direction) > 0.0001f) ? glm::normalize(sl.direction) : glm::vec3(0.0f, 0.0f, -1.0f);
					if (spotLights.size() == 1 && spotLights[0].id == 0) {
						spotLights.erase(spotLights.begin());
					}
					spotLights.push_back(sl);

					// Build a handle orientation with its forward axis along the spotlight.
					glm::vec3 upTemp = (std::abs(dir.y) > 0.99f) ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
					glm::vec3 right = glm::normalize(glm::cross(dir, upTemp));
					glm::vec3 up = glm::cross(right, dir);
					glm::mat4 rotMatrix(1.0f);
					rotMatrix[0] = glm::vec4(right, 0.0f);
					rotMatrix[1] = glm::vec4(up, 0.0f);
					rotMatrix[2] = glm::vec4(-dir, 0.0f);

					addLightHandleModel(sl.id, sl.position, rotMatrix);
					std::shared_ptr<model> lightHandleModel = ptrModelsToRender.back();
					lightHandleModel->compoundModelId = editingCompoundModelHead->compoundModelId;
					lightHandleModel->headModel = editingCompoundModelHead;
					lightHandleModel->localOffset = localOffset;
					if (sourceHandle != editingCompoundModel->models.end()) {
						copiedModels[sourceHandle->get()] = lightHandleModel;
						lightHandleModel->compoundModelAncestry = (*sourceHandle)->compoundModelAncestry;
						lightHandleModel->compoundReferenceScales = (*sourceHandle)->compoundReferenceScales;
						lightHandleModel->compoundReferenceRotations = (*sourceHandle)->compoundReferenceRotations;
						lightHandleModel->compoundReferencePositions = (*sourceHandle)->compoundReferencePositions;
					}
					editingCompoundModelPartsCount++;
				}

				CompoundModel::relinkCopiedParts(copiedModels);
				if (editingCompoundModel->pointLights.size() > 0) {
					Utility::replaceLineInFile("shaders/lighting.glfs", 7, "#define NR_POINT_LIGHTS " + std::to_string(pointLights.size()));
				}
				if (editingCompoundModel->spotLights.size() > 0) {
					Utility::replaceLineInFile("shaders/lighting.glfs", 10, "#define NR_SPOT_LIGHTS " + std::to_string(spotLights.size()));
				}
			}
		}
		slowDownBy(cfg.EDITOR_SLOWDOWN_PERCENTAGE);
		return true;
	}

	// if there is a spawned compound model about to be placed
	if (editingModel != nullptr) {
		glm::vec3 position = gridPersonPos + (editingDepth + originalCollidingDistanceH) * gridPersonFront;

		CompoundModel::updatePlacementTransforms(ptrModelsToRender, editingCompoundModelPartsCount, pointLights, spotLights, position,
			glm::vec3(editingRotationX, editingRotationY, editingRotationZ), editingScale);
	}

	// if the user releases the place key to finish placing the compound model
	if (editingModel != nullptr && eventController->releasePlace(keysPressed, prevKeysPressed)) {
		editingModel = nullptr;
		//std::cout << "Finished placing compound model." << std::endl;
		resetSpeed();

		return true;
	}

	return false;

}