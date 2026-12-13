#include "CompoundModel.h"

std::set<uint64_t> CompoundModel::loadedIds;
uint64_t CompoundModel::creationIndex = 0;

void CompoundModel::updatePlacementTransforms(std::vector<std::shared_ptr<model>>& models, size_t partsCount, glm::vec3 position, glm::vec3 rotation, float scale)
{
	if (partsCount == 0 || partsCount > models.size()) return;
	// The placed parts are at the end of the list, with their head first.
	auto head = models[models.size() - partsCount];
	head->position = position;
	head->rotate(rotation.x, rotation.y, rotation.z);
	head->modelMatrix = glm::translate(glm::mat4(1.0f), position) * head->rotationMatrix;
	head->modelMatrix = glm::scale(head->modelMatrix, glm::vec3(scale));
	head->headModelScale = glm::vec3(scale);
	for (size_t index = 1; index < partsCount; ++index)
	{
		auto part = models[models.size() - partsCount + index];
		part->modelMatrix = head->modelMatrix * glm::translate(glm::mat4(1.0f), part->localOffset) * part->rotationMatrix;
		part->position = part->modelMatrix[3];
	}
}

void CompoundModel::assignLightInstanceIds(uint64_t rootModelId)
{
	// Give each light and its handle the same ID, distinct from other instances.
	for (PointLight& pointLight : pointLights)
	{
		uint64_t instanceId = Utility::nextTimestampId();
		for (const auto& model : models)
		{
			if (model->id == pointLight.id && !model->isSolid && model->modelMesh.shape == shapetype::RECTANGLE && model->texture == "transparent")
			{
				if (rootModelId != 0 && model == models[0]) instanceId = rootModelId;
				model->id = instanceId;
				break;
			}
		}
		pointLight.id = instanceId;
	}
	for (SpotLight& spotLight : spotLights)
	{
		uint64_t instanceId = Utility::nextTimestampId();
		for (const auto& model : models)
		{
			if (model->id == spotLight.id && !model->isSolid && model->modelMesh.shape == shapetype::RECTANGLE && model->texture == "transparent")
			{
				if (rootModelId != 0 && model == models[0]) instanceId = rootModelId;
				model->id = instanceId;
				break;
			}
		}
		spotLight.id = instanceId;
	}
}

void CompoundModel::save(std::string modelPath)
{
	if (modelPath.empty()) {
		modelPath = this->modelPath;
	}
	printf( "Saving compound model %s\n",  modelPath.c_str() );

	std::ofstream f(modelPath);
	if (!f.is_open())
	{
		printf( "Failed to save model!\n" );
		return;
	}
	else
	{
		f << "# metadata compoundModelId" << std::endl;
		f << "metadata," << id << std::endl;
		f << "model_name," << name << std::endl;
		f << "# for compound model heads:" << std::endl;
		f << "# id compoundModel scaleX scaleY scaleZ rotationX rotationY rotationZ positionX positionY positionZ compoundModelId" << std::endl;
		f << "# for primitive models (shapes):" << std::endl;
		f << "# id shape texture width height depth isSolid rotationX rotationY rotationZ positionX positionY positionZ" << std::endl;

		bool is_first = true;
		glm::vec3 first_position(0.0f);

		for (auto &ptrModel : models) // to avoid confusion, models can be rectangles, cuboids or cubes, and are parts of the whole compound model
		{
			model& m = *ptrModel;

			// Save each nested model once, using its head as the reference.
			uint64_t referencedModelId = 0;
			if (!m.compoundModelAncestry.empty())
			{
				// Skip the outer entry when it is the model being saved.
				size_t index = m.compoundModelAncestry[0].first == id ? 1 : 0;
				if (index < m.compoundModelAncestry.size())
				{
					// Only the nested model's head writes a reference to its file.
					if (!m.compoundModelAncestry[index].second) continue;
					referencedModelId = m.compoundModelAncestry[index].first;
				}
			}
			else if (m.compoundModelId > 0 && m.compoundModelId != id)
			{
				if (!m.isHeadModel) continue;
				referencedModelId = m.compoundModelId;
			}
			if (referencedModelId > 0)
			{
				float thetaRotX = atan2(-m.rotationMatrix[2][1], m.rotationMatrix[2][2]);
				float thetaRotY = atan2(m.rotationMatrix[2][0], sqrt(m.rotationMatrix[2][1] * m.rotationMatrix[2][1] + m.rotationMatrix[2][2] * m.rotationMatrix[2][2]));
				float thetaRotZ = atan2(-m.rotationMatrix[1][0], m.rotationMatrix[0][0]);
				f << m.id << ",compoundModel," << "1,1,1," << thetaRotX << "," << thetaRotY << "," << thetaRotZ;
				if (is_first) { // first model position is always 0, 0, 0
					first_position = m.position;
					f << ",0,0,0," << referencedModelId << std::endl;
					is_first = false;
				}else { // else position is relative to first
					f << "," << m.position.x - first_position.x << "," << m.position.y - first_position.y << "," << m.position.z - first_position.z << "," << referencedModelId << std::endl;
				}
				continue;
			}

			f << m.id << ",";

			if (m.modelMesh.shape == shapetype::CUBE)
			{
				cubeModel& cm = dynamic_cast<cubeModel &>(m);
				float size = cm.modelMesh.tris[0].p[0].x - cm.modelMesh.tris[2].p[0].x;
				f << ((cm.isSkyBox) ? "skybox" : "cube") << "," << cm.texture << "," << size << "," << size << "," << size;
			}
			else if (m.modelMesh.shape == shapetype::CUBOID)
			{
				float width = m.modelMesh.tris[0].p[0].x - m.modelMesh.tris[1].p[0].x;
				float height = m.modelMesh.tris[0].p[0].y - m.modelMesh.tris[0].p[2].y;
				float depth = m.modelMesh.tris[0].p[0].z - m.modelMesh.tris[2].p[0].z;
				f << "cuboid," << m.texture << "," << width << "," << height << "," << depth;

			}
			else if (m.modelMesh.shape == shapetype::RECTANGLE)
			{
				float width = m.modelMesh.tris[0].p[1].x - m.modelMesh.tris[0].p[0].x;
				float height = m.modelMesh.tris[0].p[0].y - m.modelMesh.tris[0].p[2].y;
				f << "rectangle," << m.texture << "," << width << "," << height << "," << "0";
			}
			float thetaRotX = atan2(-m.rotationMatrix[2][1], m.rotationMatrix[2][2]);
			float thetaRotY = atan2(m.rotationMatrix[2][0], sqrt(m.rotationMatrix[2][1] * m.rotationMatrix[2][1] + m.rotationMatrix[2][2] * m.rotationMatrix[2][2]));
			float thetaRotZ = atan2(-m.rotationMatrix[1][0], m.rotationMatrix[0][0]);
			f << "," << (m.isSolid ? "true" : "false") << "," << thetaRotX << "," << thetaRotY << "," << thetaRotZ;

			if (is_first) { // first model position is always 0, 0, 0
				first_position = m.position;
				f << ",0,0,0" << std::endl;
				is_first = false;
			}else { // else position is relative to first
				f << "," << m.position.x - first_position.x << "," << m.position.y - first_position.y << "," << m.position.z - first_position.z << std::endl;
			}
		}

		f << "# id point_light positionX positionY positionZ colorR colorG colorB diffuseIntensity specularIntensity constant linear quadratic" << std::endl;
		for (PointLight& pl : pointLights)
		{
			// Skip dummy lights and lights saved by a nested model.
			if (pl.id == 0 || (pl.compoundModelId != 0 && pl.compoundModelId != id)) {
				continue;
			}
			f << pl.id << "," << "point_light," << (pl.position.x - first_position.x) << "," << (pl.position.y - first_position.y) << "," << (pl.position.z - first_position.z) << "," << pl.color.r * 255 << "," << pl.color.g * 255 << "," << pl.color.b * 255 << "," << pl.diffuseIntensity << "," << pl.specularIntensity << "," << pl.constant << "," << pl.linear << "," << pl.quadratic << std::endl;
		}
		f << "# id spot_light positionX positionY positionZ colorR colorG colorB diffuseIntensity specularIntensity constant linear quadratic dirX dirY dirZ cutoff outerCutoff" << std::endl;
		for (SpotLight& sl : spotLights)
		{
			// Skip dummy lights and lights saved by a nested model.
			if (sl.id == 0 || (sl.compoundModelId != 0 && sl.compoundModelId != id)) {
				continue;
			}
			f << sl.id << "," << "spot_light," << (sl.position.x - first_position.x) << "," << (sl.position.y - first_position.y) << "," << (sl.position.z - first_position.z) << "," << sl.color.r * 255 << "," << sl.color.g * 255 << "," << sl.color.b * 255 << "," << sl.diffuseIntensity << "," << sl.specularIntensity << "," << sl.constant << "," << sl.linear << "," << sl.quadratic << "," << sl.direction.x << "," << sl.direction.y << "," << sl.direction.z << "," << sl.cutoff << "," << sl.outerCutoff << std::endl;
		}
	}
	f.close();
}

void CompoundModel::load(std::string modelPath, Transform* transform)
{
	this->modelPath = modelPath;
	printf( "Loading compound model %s\n",  modelPath.c_str() );

	std::ifstream f(modelPath);
	if (!f.is_open())
	{
		printf( "Failed to load model!\n" );
		return;
	}
	models.clear();
	pointLights.clear();
	spotLights.clear();
	Level tempLevel;
	tempLevel.modelPointsCnt = modelPointsCnt;
	tempLevel.cubePointsCnt = cubePointsCnt;
	tempLevel.deserializeModels(f, models);
	id = tempLevel.meta.compoundModelId;
	name = tempLevel.meta.compoundModelName;
	std::cout << "loaded compoundmodelid: " << id << std::endl;
	// Prepend this model's ID and mark its first part as its head.
	for (size_t index = 0; index < models.size(); ++index)
	{
		models[index]->compoundModelAncestry.insert(models[index]->compoundModelAncestry.begin(), std::make_pair(id, index == 0));
	}

	if (models.size() > 0)
	{
		models[0]->compoundModelId = id;
		models[0]->isHeadModel = true;
		models[0]->rotate(transform->rotation.x, transform->rotation.y, transform->rotation.z);
		models[0]->modelMatrix = glm::translate(glm::mat4(1.0f), transform->position) * models[0]->rotationMatrix;
		models[0]->modelMatrix = glm::scale(models[0]->modelMatrix, transform->scale);
		models[0]->headModelScale = transform->scale;
		models[0]->position = models[0]->modelMatrix[3];
		models[0]->isTouched = true;
	}
	if (models.size() > 1)
	{
		// Apply the parent transform while retaining nested parts' ownership.
		for (size_t i = 1; i < models.size(); ++i)
		{
			// Direct parts inherit this ID; nested parts keep their own.
			if (models[i]->compoundModelAncestry.size() == 1) models[i]->compoundModelId = id;
			// Link direct parts and nested heads to this model's head.
			if (models[i]->compoundModelAncestry.size() == 1 || models[i]->compoundModelAncestry[1].second) models[i]->headModel = models[0];
			models[i]->localOffset = models[i]->position;
			models[i]->modelMatrix = models[0]->modelMatrix * glm::translate(glm::mat4(1.0f), models[i]->localOffset) * models[i]->rotationMatrix;
			models[i]->position = models[i]->modelMatrix[3];
			models[i]->isTouched = true;
		}
	}
	if (models.size() > 0)
	{
		for (PointLight pl : tempLevel.pointLights)
		{
			bool found = false;
			for (const auto& m : models)
			{
				if (m->id == pl.id)
				{
					pl.position = m->position;
					found = true;
					break;
				}
			}
			// Legacy fallback: for older .cmdl files saved without explicit light handle model records
			if (!found)
			{
				pl.position = glm::vec3(models[0]->modelMatrix * glm::vec4(pl.position, 1.0f));
			}
			if (pl.compoundModelId == 0) pl.compoundModelId = id;
			pointLights.push_back(pl);
		}
		for (SpotLight sl : tempLevel.spotLights)
		{
			bool found = false;
			for (const auto& m : models)
			{
				if (m->id == sl.id)
				{
					sl.position = m->position;
					sl.direction = glm::normalize(glm::vec3(m->modelMatrix * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f)));
					found = true;
					break;
				}
			}
			// Legacy fallback: for older .cmdl files saved without explicit light handle model records
			if (!found)
			{
				sl.position = glm::vec3(models[0]->modelMatrix * glm::vec4(sl.position, 1.0f));
				if (glm::length(sl.direction) > 0.0001f)
				{
					sl.direction = glm::normalize(glm::vec3(models[0]->rotationMatrix * glm::vec4(sl.direction, 0.0f)));
				}
			}
			if (sl.compoundModelId == 0) sl.compoundModelId = id;
			spotLights.push_back(sl);
		}
	}
	modelPointsCnt = tempLevel.modelPointsCnt;
	cubePointsCnt = tempLevel.cubePointsCnt;
}

std::shared_ptr<CompoundModel> CompoundModel::create(std::string modelPath, Transform* transform, uint64_t modelPointsCntOffset, uint64_t cubePointsCntOffset, uint64_t id)
{
	creationIndex++;
	CompoundModel compModel(modelPointsCntOffset, cubePointsCntOffset, id);
	if (!registerLoadedId(id)) { // circular dependency protection
		creationIndex = 0;
		throw std::runtime_error("Circular dependency detected while loading compoound model " + std::to_string(id) + " from path " + modelPath);
	}

	compModel.load(modelPath, transform);
	// Only the outermost creation marks the root of the loaded hierarchy.
	if (creationIndex == 1)
	{
		if (compModel.models.size() > 0)
		{
			compModel.models[0]->isRootModel = true;
		}
		if (compModel.models.size() > 1)
		{
			for (size_t i = 1; i < compModel.models.size(); ++i)
			{
				if (compModel.models[i]->isHeadModel)
				{
					compModel.models[i]->rootModel = compModel.models[0];
				}
			}
		}
	}

	unregisterLoadedId(id); // circular dependency protection pt2
	creationIndex--;
	return std::make_shared<CompoundModel>(compModel);
}

bool CompoundModel::registerLoadedId(uint64_t id) {
	if (id>0) {
		auto result = loadedIds.insert(id);
		bool inserted = result.second;
		// std::cout << "Inserted? " << std::boolalpha << inserted << ", contents: ";
		// for (const auto& value : loadedIds) {
		// 	std::cout << value << " ";
		// }
		// std::cout << std::endl;
		return inserted;
	}
	return true;
}

void CompoundModel::unregisterLoadedId(uint64_t id) {
	loadedIds.erase(id);
	// std::cout << "Erased " << id << " from set." << std::endl;
}
