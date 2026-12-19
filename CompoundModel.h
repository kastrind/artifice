#pragma once

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <map>
#include <set>
#include <stdexcept>
#include <cstdint>
#include "Constructs3D.h"
#include "Configuration.h"
#include "Level.h"

class Level;

class CompoundModel
{
	public:

		static const unsigned int NUM_ATTRIBUTES = 18;

		CompoundModel(uint64_t id=0): id(id) {}

		CompoundModel(uint64_t modelPointsCntOffset, uint64_t cubePointsCntOffset, uint64_t id=0)
		: modelPointsCnt(modelPointsCntOffset), cubePointsCnt(cubePointsCntOffset), id(id) {}

		std::vector<std::shared_ptr<model>> models;

		std::string modelPath;

		std::string name;

		uint64_t id = 0;

		uint64_t modelPointsCnt = 0;

		uint64_t cubePointsCnt = 0;

		std::vector<PointLight> pointLights;

		std::vector<SpotLight> spotLights;
		bool preserveReferenceScale = false;

		void load(std::string modelPath, Transform* transform);

		static std::shared_ptr<CompoundModel> create(std::string modelPath, Transform* transform, uint64_t modelPointsCntOffset = 0.0f, uint64_t cubePointsCntOffset = 0.0f, uint64_t id=0);

		bool save(std::string modelPath = "");

		void assignLightInstanceIds(uint64_t rootModelId = 0);
		bool makeEditingScene(Level& scene, std::string& error);
		static bool updateReferenceTransform(std::vector<std::shared_ptr<model>>& models, std::vector<PointLight>& pointLights, std::vector<SpotLight>& spotLights, const std::shared_ptr<model>& reference, glm::vec3 position, glm::vec3 rotation, glm::vec3 scale);
		static bool updateInstanceTransform(std::vector<std::shared_ptr<model>>& models, std::vector<PointLight>& pointLights, std::vector<SpotLight>& spotLights, const std::shared_ptr<model>& root, glm::vec3 position, glm::vec3 rotation, glm::vec3 scale);

		static void updatePlacementTransforms(std::vector<std::shared_ptr<model>>& models, size_t partsCount, std::vector<PointLight>& pointLights, std::vector<SpotLight>& spotLights, glm::vec3 position, glm::vec3 rotation, float scale);
		static void relinkCopiedParts(const std::map<const model*, std::shared_ptr<model>>& copies);

	private:

		// keeps track of loaded compound models to protect from circular dependencies
		static std::set<uint64_t> loadedIds;

		// registers loading compound models to protect from circular dependencies
		static bool registerLoadedId(uint64_t id);

		// un-registers loaded compound models to protect from circular dependencies
		static void unregisterLoadedId(uint64_t id);

		static uint64_t creationIndex;

};