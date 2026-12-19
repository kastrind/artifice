#include "Level.h"
#include <fstream>
#include <sstream>

bool Level::save(std::string levelPath)
{
	if (levelPath.empty()) {
		levelPath = this->levelPath;
	}
	printf( "Saving level %s\n",  levelPath.c_str() );

	std::ofstream f(levelPath);
	if (!f.is_open())
	{
		printf( "Failed to save level!\n" );
		return false;
	}
	else
	{
		f << "# player position positionX positionY positionZ" << std::endl;
		f << "player_position," << playerPosition.x << "," << playerPosition.y << "," << playerPosition.z << std::endl;
		f << "# player front directionX directionY directionZ" << std::endl;
		f << "player_front," << playerFront.x << "," << playerFront.y << "," << playerFront.z << std::endl;
		f << "# light positionX positionY positionZ colorR colorG colorB ambientIntensity diffuseIntensity specularIntensity" << std::endl;
		f << "light," << light.direction.x << "," << light.direction.y << "," << light.direction.z << "," << light.color.r * 255 << "," << light.color.g * 255 << "," << light.color.b * 255 << "," << light.ambientIntensity << "," << light.diffuseIntensity << "," << light.specularIntensity << std::endl;
		if (assignedFlashLight) {
			f << "# id flashlight colorR colorG colorB diffuseIntensity specularIntensity constant linear quadratic cutoff outerCutoff" << std::endl;
			f <<  flashLight.id << "," << "flashlight," << flashLight.color.r * 255 << "," << flashLight.color.g * 255 << "," << flashLight.color.b * 255 << "," << flashLight.diffuseIntensity << "," << flashLight.specularIntensity << "," << flashLight.constant << "," << flashLight.linear << "," << flashLight.quadratic << "," << flashLight.cutoff << "," << flashLight.outerCutoff << std::endl;
		}
		f << "# id point_light positionX positionY positionZ colorR colorG colorB diffuseIntensity specularIntensity constant linear quadratic" << std::endl;
		for (PointLight& pl : pointLights)
		{
			// Point Lights without id are ignored, like the unlit one which is added if no point lights exist.
			// Also ignore lights that are part of compound models, because they are saved in the compound model file, not in the level file
			if (pl.id == 0 || pl.compoundModelId > 0) {
				continue;
			}
			f << pl.id << "," << "point_light," << pl.position.x << "," << pl.position.y << "," << pl.position.z << "," << pl.color.r * 255 << "," << pl.color.g * 255 << "," << pl.color.b * 255 << "," << pl.diffuseIntensity << "," << pl.specularIntensity << "," << pl.constant << "," << pl.linear << "," << pl.quadratic << std::endl;
		}
		f << "# id spot_light positionX positionY positionZ colorR colorG colorB diffuseIntensity specularIntensity constant linear quadratic dirX dirY dirZ cutoff outerCutoff" << std::endl;
		for (SpotLight& sl : spotLights)
		{
			// Spot Lights without id are ignored, like the unlit one which is added if no spot lights exist.
			// Also ignore lights that are part of compound models, because they are saved in the compound model file, not in the level file
			if (sl.id == 0 || sl.compoundModelId > 0) {
				continue;
			}
			f << sl.id << "," << "spot_light," << sl.position.x << "," << sl.position.y << "," << sl.position.z << "," << sl.color.r * 255 << "," << sl.color.g * 255 << "," << sl.color.b * 255 << "," << sl.diffuseIntensity << "," << sl.specularIntensity << "," << sl.constant << "," << sl.linear << "," << sl.quadratic << "," << sl.direction.x << "," << sl.direction.y << "," << sl.direction.z << "," << sl.cutoff << "," << sl.outerCutoff << std::endl;
		}
		f << "# for compound model heads:" << std::endl;
		f << "# id compoundModel scaleX scaleY scaleZ rotationX rotationY rotationZ positionX positionY positionZ compoundModelId" << std::endl;
		f << "# for primitive models (shapes):" << std::endl;
		f << "# id shape texture width height depth isSolid rotationX rotationY rotationZ positionX positionY positionZ" << std::endl;
		for (auto &ptrModel : models)
		{
			model& m = *ptrModel;

			// skip, because only root models of compound models need to be saved
			if (m.compoundModelId > 0 && !m.isRootModel)
			{
				continue;
			}
			// for compound models: saves root models of compound models
			else if (m.compoundModelId > 0 && m.isRootModel)
			{
				float thetaRotX = atan2(-m.rotationMatrix[2][1], m.rotationMatrix[2][2]);
				float thetaRotY = atan2(m.rotationMatrix[2][0], sqrt(m.rotationMatrix[2][1] * m.rotationMatrix[2][1] + m.rotationMatrix[2][2] * m.rotationMatrix[2][2]));
				float thetaRotZ = atan2(-m.rotationMatrix[1][0], m.rotationMatrix[0][0]);
				f << m.id << ",compoundModelRoot," << m.headModelScale.x << "," << m.headModelScale.y << "," << m.headModelScale.z << "," << thetaRotX << "," << thetaRotY << "," << thetaRotZ << "," << m.position.x << "," << m.position.y << "," << m.position.z << "," << m.compoundModelId << std::endl;
				continue;
			}

			// the rest saves primitive models

			f << m.id << ",";

			if (m.modelMesh.shape == shapetype::CUBE)
			{
				cubeModel& cm = dynamic_cast<cubeModel &>(m);
				float size = cm.getLocalWidth();
				f << ((cm.isSkyBox) ? "skybox" : "cube") << "," << cm.texture << "," << size << "," << size << "," << size;
			}
			else if (m.modelMesh.shape == shapetype::CUBOID)
			{
				float width = m.getLocalWidth();
				float height = m.getLocalHeight();
				float depth = m.getLocalDepth();
				f << "cuboid," << m.texture << "," << width << "," << height << "," << depth;

			}
			else if (m.modelMesh.shape == shapetype::RECTANGLE)
			{
				float width = m.getLocalWidth();
				float height = m.getLocalHeight();
				f << "rectangle," << m.texture << "," << width << "," << height << "," << "0";
			}
			else if (m.modelMesh.shape == shapetype::PYRAMID)
			{
				float width = m.getLocalWidth();
				float height = m.getLocalHeight();
				float depth = m.getLocalDepth();
				f << "pyramid," << m.texture << "," << width << "," << height << "," << depth;
			}
			else if (m.modelMesh.shape == shapetype::ISOSCELES_TRIANGLE)
			{
				float width = m.getLocalWidth();
				float height = m.getLocalHeight();
				f << "isoscelesTriangle," << m.texture << "," << width << "," << height << ",0";
			}
			else if (m.modelMesh.shape == shapetype::EQUILATERAL_TRIANGLE)
			{
				float side = m.getLocalWidth();
				float height = side * std::sqrt(3.0f) / 2.0f;
				f << "equilateralTriangle," << m.texture << "," << side << "," << height << ",0";
			}
			else if (m.modelMesh.shape == shapetype::TRIANGULAR_PRISM)
			{
				float width = m.getLocalWidth();
				float height = m.getLocalHeight();
				float depth = m.getLocalDepth();
				f << "triangularPrism," << m.texture << "," << width << "," << height << "," << depth;
			}
			else if (m.modelMesh.shape == shapetype::CIRCLE)
			{
				float diameter = m.getLocalWidth();
				f << "circle," << m.texture << "," << diameter << "," << diameter << ",0";
			}
			else if (m.modelMesh.shape == shapetype::CYLINDER)
			{
				float diameter = m.getLocalWidth();
				float height = m.getLocalDepth();
				f << "cylinder," << m.texture << "," << m.cylinderFrontTexture << "," << m.cylinderBackTexture << "," << diameter << "," << diameter << "," << height;
			}
			float thetaRotX = atan2(-m.rotationMatrix[2][1], m.rotationMatrix[2][2]);
			float thetaRotY = atan2(m.rotationMatrix[2][0], sqrt(m.rotationMatrix[2][1] * m.rotationMatrix[2][1] + m.rotationMatrix[2][2] * m.rotationMatrix[2][2]));
			float thetaRotZ = atan2(-m.rotationMatrix[1][0], m.rotationMatrix[0][0]);
			f << "," << (m.isSolid ? "true" : "false") << "," << thetaRotX << "," << thetaRotY << "," << thetaRotZ << "," << m.position.x << "," << m.position.y << "," << m.position.z << std::endl;
			if (m.hasFaceTextures()) {
				f << "face_textures," << m.id;
				for (const auto& faceTexture : m.faceTextures) f << "," << faceTexture;
				f << std::endl;
			}
		}
	}
	f.close();
	return !f.fail();
}

bool Level::load(std::string levelPath)
{
	this->levelPath = levelPath;
	printf( "Loading level %s\n",  levelPath.c_str() );

	std::ifstream f(levelPath);
	if (!f.is_open())
	{
		printf( "Failed to load level!\n" );
		return false;
	}

	try {
		deserializeModels(f, models);
	} catch (const std::exception& error) {
		std::cerr << "Failed to load level: " << error.what() << std::endl;
		return false;
	}

	// if no point lights,
	if (pointLights.size() == 0) {
		// add one unlit point light if none exists, so that the lighting shader compiles, as it expects at least one point light
		PointLight pointLight(glm::vec3(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f);
		pointLights.push_back(pointLight);
	}
	// edit the lighting shader to reflect the number of point lights
	Utility::replaceLineInFile("shaders/lighting.glfs", 7, "#define NR_POINT_LIGHTS " + std::to_string(pointLights.size()));

	// if no spot lights,
	if (spotLights.size() == 0) {
		// add one unlit spot light if none exists, so that the lighting shader compiles, as it expects at least one spot light
		SpotLight spotLight(glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 0.0f), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
		spotLights.push_back(spotLight);
	}
	// edit the lighting shader to reflect the number of spot lights
	Utility::replaceLineInFile("shaders/lighting.glfs", 10, "#define NR_SPOT_LIGHTS " + std::to_string(spotLights.size()));

	f.close();
	return true;
}

void Level::deserializeModels(std::ifstream& f, std::vector<std::shared_ptr<model>>& models)
{
	bool existsSkyBox = false;

	std::string line;
	while (std::getline(f, line))
	{
		std::stringstream s;
		std::string streamstring;
		
		s << line;
		s >> streamstring;

		uint64_t id;
		char* idEndPtr;

		std::string shape, texture;
		bool isSolid;
		float width, height, depth, rotationX, rotationY, rotationZ, positionX, positionY, positionZ;

		//std::cout << " line: " << line << std::endl;

		if (streamstring.c_str()[0] == '#')
		{
			//std::cout << "ignoring comment " << streamstring.c_str() << std::endl;
			continue;
		}
		else
		{
			std::string linestring(line);
			std::istringstream ss(linestring);
			std::string token;
			unsigned int i = -1;
			std::string tokens[NUM_ATTRIBUTES];
			while(std::getline(ss, token, ',')) {
				if (i == NUM_ATTRIBUTES - 1 || (i == 3 && tokens[0] == "player_position")) break;
				tokens[++i] = token;
			}

			if (tokens[0] == "shape_override" || tokens[0] == "shape_override_v2" || tokens[0] == "shape_override_textures")
			{
				throw std::runtime_error("This level contains legacy compound shape overrides and cannot be loaded without migration.");
			}
			else if (tokens[0] == "face_textures" && i >= 1)
			{
				uint64_t modelId = std::strtoull(tokens[1].c_str(), &idEndPtr, 0);
				for (auto model = models.rbegin(); model != models.rend(); ++model)
				{
					if ((*model)->id != modelId) continue;
					for (std::size_t index = 0; index < (*model)->faceTextures.size() && index + 2 <= i; ++index)
						(*model)->faceTextures[index] = tokens[index + 2];
					break;
				}
			}
			else if (i == 14 && tokens[1] == "cylinder")
			{
				id = std::strtoull(tokens[0].c_str(), &idEndPtr, 0);
				shape = tokens[1];
				std::string sideTexture = tokens[2];
				std::string frontTexture = tokens[3];
				std::string backTexture = tokens[4];
				width = std::stof(tokens[5]);
				height = std::stof(tokens[6]);
				depth = std::stof(tokens[7]);
				isSolid = tokens[8] == "true";
				rotationX = std::stof(tokens[9]);
				rotationY = std::stof(tokens[10]);
				rotationZ = std::stof(tokens[11]);
				positionX = std::stof(tokens[12]);
				positionY = std::stof(tokens[13]);
				positionZ = std::stof(tokens[14]);
				cylinder cylinder(width * 0.5f, depth, rotationX, rotationY, rotationZ);
				model m(id, modelPointsCnt, sideTexture, glm::vec3(positionX, positionY, positionZ), cylinder, isSolid);
				m.cylinderFrontTexture = frontTexture;
				m.cylinderBackTexture = backTexture;
				modelPointsCnt += m.modelMesh.tris.size() * 3;
				models.push_back(std::make_shared<model>(m));
			}
			else if (i == NUM_ATTRIBUTES - 6 && (tokens[1] == "rectangle" || tokens[1] == "cuboid" || tokens[1] == "cube" || tokens[1] == "pyramid" || tokens[1] == "isoscelesTriangle" || tokens[1] == "triangle" || tokens[1] == "equilateralTriangle" || tokens[1] == "triangularPrism" || tokens[1] == "circle" || tokens[1] == "cylinder" || tokens[1] == "skyBox" || tokens[1] == "skybox")) {
				id      = std::strtoull(tokens[0].c_str(), &idEndPtr, 0);
				shape   = tokens[1];
				texture = tokens[2];
				width   = std::stof(tokens[3]);
				height  = std::stof(tokens[4]);
				depth   = std::stof(tokens[5]);
				isSolid = tokens[6] == "true";
				rotationX = std::stof(tokens[7]);
				rotationY = std::stof(tokens[8]);
				rotationZ = std::stof(tokens[9]);
				positionX = std::stof(tokens[10]);
				positionY = std::stof(tokens[11]);
				positionZ = std::stof(tokens[12]);

				//std::cout << "shape: " << shape << ", tex: " << texture << ", w: " << width << ", h: " << height << ", d: " << depth << ", rX: " << rotationX << ", rY: " << rotationY << ", rZ: " << rotationZ << ", pX: " << positionX << ", pY: " << positionY << ", pZ: " << positionZ << std::endl;

				if (shape == "rectangle")
				{
					rectangle rectangle(width, height, rotationX, rotationY, rotationZ);
					model m(id, modelPointsCnt, texture, glm::vec3(positionX, positionY, positionZ), rectangle, isSolid);
					modelPointsCnt += m.modelMesh.tris.size() * 3;
					models.push_back(std::make_shared<model>(m));
				}
				else if (shape == "cuboid")
				{
					cuboid cuboid(width, height, depth, rotationX, rotationY, rotationZ);
					model m(id, modelPointsCnt, texture, glm::vec3(positionX, positionY, positionZ), cuboid, isSolid);
					modelPointsCnt += m.modelMesh.tris.size() * 3;
					models.push_back(std::make_shared<model>(m));
				}
				else if (shape == "pyramid")
				{
					pyramid pyramid(width, height, depth, rotationX, rotationY, rotationZ);
					model m(id, modelPointsCnt, texture, glm::vec3(positionX, positionY, positionZ), pyramid, isSolid);
					modelPointsCnt += m.modelMesh.tris.size() * 3;
					models.push_back(std::make_shared<model>(m));
				}
				else if (shape == "isoscelesTriangle" || shape == "triangle")
				{
					isoscelesTriangle triangle(width, height, rotationX, rotationY, rotationZ);
					model m(id, modelPointsCnt, texture, glm::vec3(positionX, positionY, positionZ), triangle, isSolid);
					modelPointsCnt += m.modelMesh.tris.size() * 3;
					models.push_back(std::make_shared<model>(m));
				}
				else if (shape == "equilateralTriangle")
				{
					equilateralTriangle triangle(width, rotationX, rotationY, rotationZ);
					model m(id, modelPointsCnt, texture, glm::vec3(positionX, positionY, positionZ), triangle, isSolid);
					modelPointsCnt += m.modelMesh.tris.size() * 3;
					models.push_back(std::make_shared<model>(m));
				}
				else if (shape == "triangularPrism")
				{
					triangularPrism prism(width, height, depth, rotationX, rotationY, rotationZ);
					model m(id, modelPointsCnt, texture, glm::vec3(positionX, positionY, positionZ), prism, isSolid);
					modelPointsCnt += m.modelMesh.tris.size() * 3;
					models.push_back(std::make_shared<model>(m));
				}
				else if (shape == "circle")
				{
					circle circle(width * 0.5f, rotationX, rotationY, rotationZ);
					model m(id, modelPointsCnt, texture, glm::vec3(positionX, positionY, positionZ), circle, isSolid);
					modelPointsCnt += m.modelMesh.tris.size() * 3;
					models.push_back(std::make_shared<model>(m));
				}
				else if (shape == "cylinder")
				{
					cylinder cylinder(width * 0.5f, depth, rotationX, rotationY, rotationZ);
					model m(id, modelPointsCnt, texture, glm::vec3(positionX, positionY, positionZ), cylinder, isSolid);
					modelPointsCnt += m.modelMesh.tris.size() * 3;
					models.push_back(std::make_shared<model>(m));
				}
				else if (shape == "cube" || shape == "skyBox" || shape == "skybox")
				{
					cube cube(std::max(width, std::max(height, depth)), rotationX, rotationY, rotationZ);
					cubeModel cubeMdl(id, cubePointsCnt, texture, glm::vec3(positionX, positionY, positionZ), cube, isSolid);
					cubeMdl.isSkyBox = (shape == "skyBox" || shape == "skybox") == true;
					cubeMdl.isActiveSkyBox = (!existsSkyBox && cubeMdl.isSkyBox); // only the first skyBox is active
					existsSkyBox = existsSkyBox || cubeMdl.isSkyBox;
					cubePointsCnt += cubeMdl.modelMesh.tris.size() * 3;

					models.push_back(std::make_shared<cubeModel>(cubeMdl));
				}
			}else if (tokens[0] == "player_position") {
				positionX = std::stof(tokens[1]);
				positionY = std::stof(tokens[2]);
				positionZ = std::stof(tokens[3]);
				playerPosition = glm::vec3(positionX, positionY, positionZ);
			}else if (tokens[0] == "player_front" && i == 3) {
				glm::vec3 front(std::stof(tokens[1]), std::stof(tokens[2]), std::stof(tokens[3]));
				float length = glm::length(front);
				if (std::isfinite(length) && length > 0.0001f) playerFront = front / length;
			}else if (tokens[0] == "light") {
				light.direction = glm::vec3(std::stof(tokens[1]), std::stof(tokens[2]), std::stof(tokens[3]));
				light.color = glm::vec3(std::stoi(tokens[4])/255.0f, std::stoi(tokens[5])/255.0f, std::stoi(tokens[6])/255.0f);
				light.ambientIntensity = std::stof(tokens[7]);
				light.diffuseIntensity = std::stof(tokens[8]);
				light.specularIntensity = std::stof(tokens[9]);
			}else if (tokens[1] == "point_light") {
				id = std::strtoull(tokens[0].c_str(), &idEndPtr, 0);
				glm::vec3 position = glm::vec3(std::stof(tokens[2]), std::stof(tokens[3]), std::stof(tokens[4]));
				glm::vec3 color = glm::vec3(std::stoi(tokens[5])/255.0f, std::stoi(tokens[6])/255.0f, std::stoi(tokens[7])/255.0f);
				float diffuseIntensity = std::stof(tokens[8]);
				float specularIntensity = std::stof(tokens[9]);
				float constant = std::stof(tokens[10]);
				float linear = std::stof(tokens[11]);
				float quadratic = std::stof(tokens[12]);
				PointLight pointLight(position, constant, linear, quadratic);
				pointLight.id = id;
				pointLight.color = color;
				pointLight.diffuseIntensity = diffuseIntensity;
				pointLight.specularIntensity = specularIntensity;
				pointLights.push_back(pointLight);
			}else if (tokens[1] == "spot_light") {
				id = std::strtoull(tokens[0].c_str(), &idEndPtr, 0);
				glm::vec3 position = glm::vec3(std::stof(tokens[2]), std::stof(tokens[3]), std::stof(tokens[4]));
				glm::vec3 color = glm::vec3(std::stoi(tokens[5])/255.0f, std::stoi(tokens[6])/255.0f, std::stoi(tokens[7])/255.0f);
				float diffuseIntensity = std::stof(tokens[8]);
				float specularIntensity = std::stof(tokens[9]);
				float constant = std::stof(tokens[10]);
				float linear = std::stof(tokens[11]);
				float quadratic = std::stof(tokens[12]);
				glm::vec3 direction = glm::vec3(std::stof(tokens[13]), std::stof(tokens[14]), std::stof(tokens[15]));
				float cutoff = std::stof(tokens[16]);
				float outerCutoff = std::stof(tokens[17]);
				SpotLight spotLight(position, direction, constant, linear, quadratic, cutoff, outerCutoff);
				spotLight.id = id;
				spotLight.color = color;
				spotLight.diffuseIntensity = diffuseIntensity;
				spotLight.specularIntensity = specularIntensity;
				spotLights.push_back(spotLight);
			}else if (tokens[1] == "flashlight") {
				id = std::strtoull(tokens[0].c_str(), &idEndPtr, 0);
				glm::vec3 color = glm::vec3(std::stoi(tokens[2])/255.0f, std::stoi(tokens[3])/255.0f, std::stoi(tokens[4])/255.0f);
				float diffuseIntensity = std::stof(tokens[5]);
				float specularIntensity = std::stof(tokens[6]);
				float constant = std::stof(tokens[7]);
				float linear = std::stof(tokens[8]);
				float quadratic = std::stof(tokens[9]);
				float cutoff = std::stof(tokens[10]);
				float outerCutoff = std::stof(tokens[11]);
				SpotLight spotLight(glm::vec3(0,0,0), glm::vec3(0,0,0), constant, linear, quadratic, cutoff, outerCutoff);
				spotLight.id = id;
				spotLight.color = color;
				spotLight.diffuseIntensity = diffuseIntensity;
				spotLight.specularIntensity = specularIntensity;
				flashLight = spotLight;
				assignedFlashLight = true;
			}else if (i == NUM_ATTRIBUTES - 7 && (tokens[1] == "compoundModelRoot" || tokens[1] == "compoundModel")) {
				id = std::strtoull(tokens[0].c_str(), &idEndPtr, 0);
				float scaleX = std::stof(tokens[2]);
				float scaleY = std::stof(tokens[3]);
				float scaleZ = std::stof(tokens[4]);
				rotationX = std::stof(tokens[5]);
				rotationY = std::stof(tokens[6]);
				rotationZ = std::stof(tokens[7]);
				positionX = std::stof(tokens[8]);
				positionY = std::stof(tokens[9]);
				positionZ = std::stof(tokens[10]);
				uint64_t compoundModelId;
				char* compoundModelIdEndPtr;
				compoundModelId = std::strtoull(tokens[11].c_str(), &compoundModelIdEndPtr, 0);

				glm::vec3 headPosition = glm::vec3(positionX, positionY, positionZ);
				Transform transform(headPosition, glm::vec3(rotationX, rotationY, rotationZ), glm::vec3(scaleX, scaleY, scaleZ));
				// Load nested models recursively and give their lights instance-specific IDs.
				std::shared_ptr<CompoundModel> cm = CompoundModel::create(cfg.COMPOUND_MODELS_PATH + cfg.PATH_SEP + std::to_string(compoundModelId) + ".cmdl", &transform, modelPointsCnt, cubePointsCnt, compoundModelId);
				if (cm->models.empty()) throw std::runtime_error("A referenced compound model has no shapes: " + std::to_string(compoundModelId));
				cm->assignLightInstanceIds(tokens[1] == "compoundModelRoot" ? id : 0);
				if (tokens[1] == "compoundModelRoot") { // mark the compound models root
					cm->models[0]->isRootModel = true;
					cm->models[0]->id = id;
					for (auto& mdl : cm->models) { // make every part point to the compound model root
						mdl->rootModel = cm->models[0];
					}
				}
				models.insert(models.end(), cm->models.begin(), cm->models.end());
				pointLights.insert(pointLights.end(), cm->pointLights.begin(), cm->pointLights.end());
				spotLights.insert(spotLights.end(), cm->spotLights.begin(), cm->spotLights.end());
				// Continue vertex offsets after the models loaded by this instance.
				modelPointsCnt = cm->modelPointsCnt;
				cubePointsCnt = cm->cubePointsCnt;
			}else if (tokens[0] == "model_name" && i >= 1) {
				meta.compoundModelName = linestring.substr(linestring.find(',') + 1);
				if (!meta.compoundModelName.empty() && meta.compoundModelName.back() == '\r') meta.compoundModelName.pop_back();
			}else if (i == 1 && tokens[0]== "metadata") {
				char* compoundModelIdEndPtr;
				meta.compoundModelId = std::strtoull(tokens[1].c_str(), &compoundModelIdEndPtr, 0);
			}
		}
	}
	std::cout << "Loaded " << models.size() << " models." << std::endl;
}
