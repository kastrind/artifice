#include "Engine3D.h"
#include <map>

bool Engine3D::placeCompoundModel()
{

	// pressing LCTRL + mouse wheel up/down cycles through edit options
	if (keysPressed[SupportedKeys::LEFT_CTRL] && eventController->scrollDown(keysPressed, prevKeysPressed)) {
		if (--compoundModelEditOptionIndex > compoundModelEditOptions.size() - 1) compoundModelEditOptionIndex = compoundModelEditOptions.size() - 1;
		std::cout << "editing: " << compoundModelEditOptions[compoundModelEditOptionIndex] << std::endl;

	} else if (keysPressed[SupportedKeys::LEFT_CTRL] && eventController->scrollUp(keysPressed, prevKeysPressed)) {
		if (++compoundModelEditOptionIndex > compoundModelEditOptions.size() - 1) compoundModelEditOptionIndex = 0;
		std::cout << "editing: " << compoundModelEditOptions[compoundModelEditOptionIndex] << std::endl;

	// cycles through compound models (important: must NOT be editing one already)
	} else if (compoundModelFileNames.size() > 0 && compoundModelEditOptions[compoundModelEditOptionIndex] == "model" && eventController->scrollUp(keysPressed, prevKeysPressed) && editingModel == nullptr) {
		if (++editingCompoundModelFileNameIndex > compoundModelFileNames.size() - 1) editingCompoundModelFileNameIndex = 0;
		const std::string& filename = compoundModelFileNames[editingCompoundModelFileNameIndex];
		const std::string& name = compoundModelFileNames2Names[filename];
		std::cout << "model: " << (name.empty() ? filename : name) << std::endl;
	} else if (compoundModelFileNames.size() > 0 && compoundModelEditOptions[compoundModelEditOptionIndex] == "model" && eventController->scrollDown(keysPressed, prevKeysPressed) && editingModel == nullptr) {
		if (--editingCompoundModelFileNameIndex > compoundModelFileNames.size() - 1) editingCompoundModelFileNameIndex = compoundModelFileNames.size() - 1;
		const std::string& filename = compoundModelFileNames[editingCompoundModelFileNameIndex];
		const std::string& name = compoundModelFileNames2Names[filename];
		std::cout << "model: " << (name.empty() ? filename : name) << std::endl;

	// decreases/increases scale
	} else if (compoundModelEditOptions[compoundModelEditOptionIndex] == "scale" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
		editingScale = std::max(editingScale - 0.1f, 0.1f);
		std::cout << "scale: " << editingScale << std::endl;
	} else if (compoundModelEditOptions[compoundModelEditOptionIndex] == "scale" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
		editingScale += 0.1f;
		std::cout << "scale: " << editingScale << std::endl;

	// decreases/increases X rotation
	} else if (compoundModelEditOptions[compoundModelEditOptionIndex] == "rotationX/pitch" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
		editingRotationX = std::max(editingRotationX - 0.1f, -cfg.M_PI_HALF);
		if (std::abs(editingRotationX) > 0 && std::abs(editingRotationX) < 0.1f) { editingRotationX = 0.0f; }
		std::cout << "rotationX/pitch: " << editingRotationX << std::endl;
	} else if (compoundModelEditOptions[compoundModelEditOptionIndex] == "rotationX/pitch" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
		editingRotationX = std::min(editingRotationX + 0.1f, cfg.M_PI_HALF);
		if (std::abs(editingRotationX) > 0 && std::abs(editingRotationX) < 0.1f) { editingRotationX = 0.0f; }
		std::cout << "rotationX/pitch: " << editingRotationX << std::endl;

	// decreases/increases Y rotation
	} else if (compoundModelEditOptions[compoundModelEditOptionIndex] == "rotationY/yaw" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
		editingRotationY = std::max(editingRotationY - 0.1f, -cfg.M_PI_HALF);
		if (std::abs(editingRotationY) > 0 && std::abs(editingRotationY) < 0.1f) { editingRotationY = 0.0f; }
		std::cout << "rotationY/yaw: " << editingRotationY << std::endl;
	} else if (compoundModelEditOptions[compoundModelEditOptionIndex] == "rotationY/yaw" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
		editingRotationY = std::min(editingRotationY + 0.1f, cfg.M_PI_HALF);
		if (std::abs(editingRotationY) > 0 && std::abs(editingRotationY) < 0.1f) { editingRotationY = 0.0f; }
		std::cout << "rotationY/yaw: " << editingRotationY << std::endl;

	// decreases/increases Z rotation
	} else if (compoundModelEditOptions[compoundModelEditOptionIndex] == "rotationZ/roll" && eventController->scrollDown(keysPressed, prevKeysPressed)) {
		editingRotationZ = std::max(editingRotationZ - 0.1f, -cfg.M_PI_HALF);
		if (std::abs(editingRotationZ) > 0 && std::abs(editingRotationZ) < 0.1f) { editingRotationZ = 0.0f; }
		std::cout << "rotationZ/roll: " << editingRotationZ << std::endl;
	} else if (compoundModelEditOptions[compoundModelEditOptionIndex] == "rotationZ/roll" && eventController->scrollUp(keysPressed, prevKeysPressed)) {
		editingRotationZ = std::min(editingRotationZ + 0.1f, cfg.M_PI_HALF);
		if (std::abs(editingRotationZ) > 0 && std::abs(editingRotationZ) < 0.1f) { editingRotationZ = 0.0f; }
		std::cout << "rotationZ/roll: " << editingRotationZ << std::endl;
	}

	if (editingModel == nullptr && eventController->pressPlace(keysPressed, prevKeysPressed)) {
		glm::vec3 position = gridPersonPos + (editingDepth + originalCollidingDistanceH) * gridPersonFront;
		if (copyingModel == nullptr)
		{
			Transform transform(position, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 1.0f, 1.0f));
			std::shared_ptr<CompoundModel> editingCompoundModel = CompoundModel::create(cfg.COMPOUND_MODELS_PATH + cfg.PATH_SEP + compoundModelFileNames[editingCompoundModelFileNameIndex] + ".cmdl", &transform);
			editingCompoundModel->assignLightInstanceIds();
			editingCompoundModelPartsCount = 0;
			// Add shapes first; light handles are recreated with their runtime light IDs.
			for (auto & mdl : editingCompoundModel->models) {
				if (!mdl->isSolid && mdl->modelMesh.shape == shapetype::RECTANGLE && mdl->texture == "transparent") {
					continue;
				}
				addModel(*mdl);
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
					if (sourceHandle != editingCompoundModel->models.end()) lightHandleModel->compoundModelAncestry = (*sourceHandle)->compoundModelAncestry;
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
					if (sourceHandle != editingCompoundModel->models.end()) lightHandleModel->compoundModelAncestry = (*sourceHandle)->compoundModelAncestry;
					editingCompoundModelPartsCount++;
				}

				if (editingCompoundModel->pointLights.size() > 0) {
					Utility::replaceLineInFile("shaders/lighting.glfs", 7, "#define NR_POINT_LIGHTS " + std::to_string(pointLights.size()));
				}
				if (editingCompoundModel->spotLights.size() > 0) {
					Utility::replaceLineInFile("shaders/lighting.glfs", 10, "#define NR_SPOT_LIGHTS " + std::to_string(spotLights.size()));
				}
			}
		}else
		{
			//TODO: ADD COPIED MODEL

		}
		//personSpeedFactor /= 100;
		slowDownBy(cfg.EDITOR_SLOWDOWN_PERCENTAGE);
		return true;
	}

	// if there is a spawned compound model about to be placed
	if (editingModel != nullptr) {
		glm::vec3 position = gridPersonPos + (editingDepth + originalCollidingDistanceH) * gridPersonFront;
		std::shared_ptr<model> editingCompoundModelHead = ptrModelsToRender[ptrModelsToRender.size() - editingCompoundModelPartsCount];

		CompoundModel::updatePlacementTransforms(ptrModelsToRender, editingCompoundModelPartsCount, position,
			glm::vec3(editingRotationX, editingRotationY, editingRotationZ), editingScale);

		// Keep light positions and spotlight directions in sync with their handles.
		for (size_t i = 0; i + 1 < editingCompoundModelPartsCount && i < ptrModelsToRender.size(); ++i) {
			std::shared_ptr<model> mdl = ptrModelsToRender[ptrModelsToRender.size() - 1 - i];
			if (!mdl->isSolid && mdl->modelMesh.shape == shapetype::RECTANGLE && mdl->texture == "transparent") {
				for (auto& pl : pointLights) {
					if (pl.id == mdl->id) {
						pl.position = mdl->position;
						break;
					}
				}
				for (auto& sl : spotLights) {
					if (sl.id == mdl->id) {
						sl.position = mdl->position;
						glm::mat4 handleWorldRot = editingCompoundModelHead->rotationMatrix * mdl->rotationMatrix;
						sl.direction = glm::normalize(glm::vec3(handleWorldRot * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f)));
						break;
					}
				}
			}
		}
	}

	// if the user releases the place key to finish placing the compound model
	if (editingModel != nullptr && eventController->releasePlace(keysPressed, prevKeysPressed)) {

		// glm::vec3 position = gridPersonPos + (editingDepth + originalCollidingDistanceH) * gridPersonFront;
		// std::shared_ptr<model> editingCompoundModelHead = ptrModelsToRender[ptrModelsToRender.size() - editingCompoundModelPartsCount];

		// editingCompoundModelHead->position = position;
		// editingCompoundModelHead->rotate(editingRotationX, editingRotationY, editingRotationZ);
		// // scale this way to update the triangles
		// editingCompoundModelHead->scale(editingCompoundModelHead->getLocalWidth() * editingScale, editingCompoundModelHead->getLocalHeight() * editingScale, editingCompoundModelHead->getLocalDepth() * editingScale);
		// editingCompoundModelHead->headModelScale = glm::vec3(editingScale);
		// editingCompoundModelHead->isTouched = false;

		editingModel = nullptr;
		std::cout << "finished placing compound model." << std::endl;
		//personSpeedFactor *= 100;
		resetSpeed();

		return true;
	}

	return false;

}