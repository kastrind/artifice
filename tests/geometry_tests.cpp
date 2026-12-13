#include <gtest/gtest.h>
#include "../Constructs3D.h"
#include "../CompoundModel.h"
#include "../Engine3D.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <set>
#include <thread>
#include <glm/glm.hpp>

TEST(GeometryTest, ModelSelectionDisplaysNameOrFilename) {
    const auto directory = std::filesystem::temp_directory_path() /
        ("artifice-model-names-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct RestoreDirectory {
        std::filesystem::path path;
        std::string original;
        ~RestoreDirectory() { cfg.COMPOUND_MODELS_PATH = original; std::error_code error; std::filesystem::remove_all(path, error); }
    } cleanup{directory, cfg.COMPOUND_MODELS_PATH};
    ASSERT_TRUE(std::filesystem::create_directory(directory));
    cfg.COMPOUND_MODELS_PATH = directory.string();
    {
        std::ofstream named(directory / "1001.cmdl");
        named << "metadata,1001\nmodel_name,Reading lamp, brass\n";
        std::ofstream unnamed(directory / "1002.cmdl");
        unnamed << "metadata,1002\n";
    }
    EventController events;
    events.clearMouseMotionState();
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &events);
    bool* keys = events.getKeysPressed();
    testing::internal::CaptureStdout();
    keys[SupportedKeys::P] = true;
    engine.update(0.016f);
    keys[SupportedKeys::P] = false;
    engine.update(0.016f);
    for (int index = 0; index < 2; ++index) {
        keys[SupportedKeys::MOUSE_WHEEL_UP] = true;
        engine.update(0.016f);
        keys[SupportedKeys::MOUSE_WHEEL_UP] = false;
        engine.update(0.016f);
    }
    std::string output = testing::internal::GetCapturedStdout();
    EXPECT_NE(output.find("model: Reading lamp, brass"), std::string::npos);
    EXPECT_NE(output.find("model: 1002"), std::string::npos);
}

TEST(LevelTest, PlayerFrontRoundTripsAndSurvivesEngineUpdate) {
    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-player-front-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".lvl");
    struct RemoveFile {
        std::filesystem::path path;
        ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); }
    } cleanup{path};

    Level original;
    original.playerPosition = glm::vec3(2.0f, 3.0f, 4.0f);
    original.playerFront = glm::vec3(0.36f, 0.48f, -0.8f);
    original.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    original.save(path.string());

    Level loaded;
    std::ifstream input(path);
    ASSERT_TRUE(input.is_open());
    loaded.deserializeModels(input, loaded.models);
    EXPECT_NEAR(loaded.playerFront.x, original.playerFront.x, 0.00001f);
    EXPECT_NEAR(loaded.playerFront.y, original.playerFront.y, 0.00001f);
    EXPECT_NEAR(loaded.playerFront.z, original.playerFront.z, 0.00001f);

    EventController events;
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::PLAYER, &events);
    engine.setLevel(&loaded);
    EXPECT_NEAR(engine.getPersonPos().x, original.playerPosition.x, 0.00001f);
    ASSERT_TRUE(engine.update(0.016f));
    EXPECT_NEAR(engine.getPersonFront().x, original.playerFront.x, 0.00001f);
    EXPECT_NEAR(engine.getPersonFront().y, original.playerFront.y, 0.00001f);
    EXPECT_NEAR(engine.getPersonFront().z, original.playerFront.z, 0.00001f);
}

TEST(LevelTest, LegacyLevelUsesDefaultPlayerFront) {
    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-legacy-level-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".lvl");
    struct RemoveFile {
        std::filesystem::path path;
        ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); }
    } cleanup{path};
    {
        std::ofstream output(path);
        output << "player_position,1,2,3\n";
    }
    Level loaded;
    std::ifstream input(path);
    ASSERT_TRUE(input.is_open());
    loaded.deserializeModels(input, loaded.models);
    EXPECT_FLOAT_EQ(loaded.playerFront.x, 0.0f);
    EXPECT_FLOAT_EQ(loaded.playerFront.y, 0.0f);
    EXPECT_FLOAT_EQ(loaded.playerFront.z, -1.0f);
}

TEST(GeometryTest, NestedCompoundModelEditPreservesChildReferences) {
    const auto directory = std::filesystem::temp_directory_path() /
        ("artifice-nesting-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct RestoreDirectory {
        std::filesystem::path path;
        std::string original;
        ~RestoreDirectory() { cfg.COMPOUND_MODELS_PATH = original; std::error_code error; std::filesystem::remove_all(path, error); }
    } cleanup{directory, cfg.COMPOUND_MODELS_PATH};
    ASSERT_TRUE(std::filesystem::create_directory(directory));
    cfg.COMPOUND_MODELS_PATH = directory.string();
    {
        std::ofstream leaf(directory / "1003.cmdl");
           leaf << "metadata,1003\n31,cube,box,1,1,1,true,0,0,0,0,0,0\n"
               << "32,rectangle,transparent,0.01,0.01,0,false,0,0,0,1,0,0\n"
               << "32,point_light,1,0,0,255,255,255,0.5,0.9,1,0.7,1.8\n";
        std::ofstream child(directory / "1002.cmdl");
        child << "metadata,1002\n21,compoundModel,1,1,1,0,0,0,0,0,0,1003\n";
        std::ofstream parent(directory / "1001.cmdl");
        parent << "metadata,1001\n11,compoundModel,1,1,1,0,0,0,0,0,0,1002\n";
    }
    Transform transform(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    auto loaded = CompoundModel::create((directory / "1001.cmdl").string(), &transform, 0, 0, 1001);
    EXPECT_TRUE(loaded->name.empty());
    ASSERT_EQ(loaded->models.size(), 2u);
    ASSERT_EQ(loaded->pointLights.size(), 1u);
    EXPECT_EQ(loaded->pointLights[0].compoundModelId, 1003u);
    loaded->save((directory / "1001.cmdl").string());

    std::ifstream saved(directory / "1001.cmdl");
    std::string content((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    EXPECT_NE(content.find(",compoundModel,1,1,1,"), std::string::npos);
    EXPECT_NE(content.find(",1002\n"), std::string::npos);
    EXPECT_EQ(content.find(",point_light,"), std::string::npos);
    auto reloaded = CompoundModel::create((directory / "1001.cmdl").string(), &transform, 0, 0, 1001);
    EXPECT_EQ(reloaded->models.size(), 2u);
    EXPECT_EQ(reloaded->pointLights.size(), 1u);

    {
        std::ofstream parent(directory / "1001.cmdl");
        parent << "metadata,1001\n10,cube,box,1,1,1,true,0,0,0,0,0,0\n"
               << "11,compoundModel,1,1,1,0,0,0,2,0,0,1002\n";
    }
    loaded = CompoundModel::create((directory / "1001.cmdl").string(), &transform, 0, 0, 1001);
    ASSERT_EQ(loaded->models.size(), 3u);
    EXPECT_EQ(loaded->models[1]->compoundModelId, 1002u);
    loaded->save((directory / "1001.cmdl").string());
    std::ifstream savedWithOwnShape(directory / "1001.cmdl");
    content.assign(std::istreambuf_iterator<char>(savedWithOwnShape), std::istreambuf_iterator<char>());
    EXPECT_NE(content.find(",cube,box,"), std::string::npos);
    EXPECT_NE(content.find(",1002\n"), std::string::npos);
    auto reloadedWithOwnShape = CompoundModel::create((directory / "1001.cmdl").string(), &transform, 0, 0, 1001);
    ASSERT_EQ(reloadedWithOwnShape->models.size(), 3u);
    EXPECT_EQ(reloadedWithOwnShape->pointLights.size(), 1u);

    CompoundModel wrapper(1004);
    wrapper.models = loaded->models;
    wrapper.pointLights = loaded->pointLights;
    wrapper.save((directory / "1004.cmdl").string());
    std::ifstream savedWrapper(directory / "1004.cmdl");
    content.assign(std::istreambuf_iterator<char>(savedWrapper), std::istreambuf_iterator<char>());
    EXPECT_NE(content.find(",1001\n"), std::string::npos);
    EXPECT_EQ(content.find(",1002\n"), std::string::npos);
    EXPECT_EQ(content.find(",point_light,"), std::string::npos);
    auto reloadedWrapper = CompoundModel::create((directory / "1004.cmdl").string(), &transform, 0, 0, 1004);
    EXPECT_EQ(reloadedWrapper->models.size(), 3u);
    EXPECT_EQ(reloadedWrapper->pointLights.size(), 1u);
}

TEST(GeometryTest, LevelLoadsRepeatedCompoundLightsIndependently) {
    const auto directory = std::filesystem::temp_directory_path() /
        ("artifice-instances-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct RestoreDirectory {
        std::filesystem::path path;
        std::string original;
        ~RestoreDirectory() { cfg.COMPOUND_MODELS_PATH = original; std::error_code error; std::filesystem::remove_all(path, error); }
    } cleanup{directory, cfg.COMPOUND_MODELS_PATH};
    ASSERT_TRUE(std::filesystem::create_directory(directory));
    cfg.COMPOUND_MODELS_PATH = directory.string();
    {
        std::ofstream asset(directory / "1001.cmdl");
        asset << "metadata,1001\n"
              << "21,cube,box,1,1,1,true,0,0,0,0,0,0\n"
              << "22,rectangle,transparent,0.01,0.01,0,false,0,0,0,1,0,0\n"
              << "23,rectangle,transparent,0.01,0.01,0,false,0,0,0,0,1,0\n"
              << "22,point_light,1,0,0,255,255,255,0.5,0.9,1,0.7,1.8\n"
              << "23,spot_light,0,1,0,255,255,255,0.5,0.9,1,0.7,1.8,0,0,-1,15,20\n";
        std::ofstream levelFile(directory / "scene.lvl");
        levelFile << "101,compoundModelRoot,1,1,1,0,0,0,0,0,0,1001\n"
                  << "102,compoundModelRoot,1,1,1,0,0,0,10,0,0,1001\n";
    }
    Level level;
    std::ifstream input(directory / "scene.lvl");
    level.deserializeModels(input, level.models);
    ASSERT_EQ(level.pointLights.size(), 2u);
    ASSERT_EQ(level.spotLights.size(), 2u);
    EXPECT_NE(level.pointLights[0].id, level.pointLights[1].id);
    EXPECT_NE(level.spotLights[0].id, level.spotLights[1].id);
    EXPECT_NEAR(level.pointLights[0].position.x, 1.0f, 0.0001f);
    EXPECT_NEAR(level.pointLights[1].position.x, 11.0f, 0.0001f);
    for (const PointLight& light : level.pointLights) {
        EXPECT_EQ(std::count_if(level.models.begin(), level.models.end(),
            [&](const std::shared_ptr<model>& part) { return part->id == light.id; }), 1);
    }
    for (const SpotLight& light : level.spotLights) {
        EXPECT_EQ(std::count_if(level.models.begin(), level.models.end(),
            [&](const std::shared_ptr<model>& part) { return part->id == light.id; }), 1);
    }
}

TEST(GeometryTest, CompoundPlacementTransformsRootOnce) {
    cube cubeShape(0.1f);
    auto head = std::make_shared<cubeModel>(1, 0, "box", glm::vec3(0.0f), cubeShape);
    auto child = std::make_shared<cubeModel>(2, 0, "box", glm::vec3(0.0f), cubeShape);
    child->localOffset = glm::vec3(1.0f, 0.0f, 0.0f);
    std::vector<std::shared_ptr<model>> models{head, child};

    CompoundModel::updatePlacementTransforms(models, 2, glm::vec3(3.0f, 4.0f, 5.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(90.0f)), 2.0f);

    glm::vec3 rootAxis = glm::vec3(head->modelMatrix * glm::vec4(1.0f, 0.0f, 0.0f, 0.0f));
    EXPECT_NEAR(rootAxis.x, 0.0f, 0.0001f);
    EXPECT_NEAR(rootAxis.y, 2.0f, 0.0001f);
    EXPECT_NEAR(child->position.x, 3.0f, 0.0001f);
    EXPECT_NEAR(child->position.y, 6.0f, 0.0001f);
}

TEST(GeometryTest, CompoundInstancesHaveDistinctLightAndHandleIds) {
    rectangle rectangleShape(0.01f, 0.01f);
    CompoundModel first(10), second(10);
    for (CompoundModel* instance : {&first, &second}) {
        instance->models.push_back(std::make_shared<model>(41, 0, "transparent", glm::vec3(1.0f), rectangleShape, false));
        instance->models.push_back(std::make_shared<model>(42, 6, "transparent", glm::vec3(2.0f), rectangleShape, false));
        PointLight point(glm::vec3(1.0f), 1.0f, 0.7f, 1.8f);
        point.id = 41;
        instance->pointLights.push_back(point);
        SpotLight spot(glm::vec3(2.0f), glm::vec3(0.0f, -1.0f, 0.0f), 1.0f, 0.7f, 1.8f, 15.0f, 20.0f);
        spot.id = 42;
        instance->spotLights.push_back(spot);
        instance->assignLightInstanceIds();
    }
    EXPECT_EQ(first.models[0]->id, first.pointLights[0].id);
    EXPECT_EQ(first.models[1]->id, first.spotLights[0].id);
    EXPECT_EQ(second.models[0]->id, second.pointLights[0].id);
    EXPECT_EQ(second.models[1]->id, second.spotLights[0].id);
    EXPECT_NE(first.pointLights[0].id, second.pointLights[0].id);
    EXPECT_NE(first.spotLights[0].id, second.spotLights[0].id);
}

TEST(GeometryTest, TimestampIdsAreDistinctDuringConcurrentCreation) {
    constexpr size_t threadCount = 8;
    constexpr size_t idsPerThread = 1000;
    std::vector<int64_t> ids(threadCount * idsPerThread);
    std::vector<std::thread> threads;
    for (size_t threadIndex = 0; threadIndex < threadCount; ++threadIndex) {
        threads.emplace_back([&, threadIndex] {
            for (size_t index = 0; index < idsPerThread; ++index) {
                ids[threadIndex * idsPerThread + index] = Utility::nextTimestampId();
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    std::sort(ids.begin(), ids.end());
    EXPECT_EQ(std::adjacent_find(ids.begin(), ids.end()), ids.end());
}

TEST(GeometryTest, EditedCompoundModelSavesItsOwnParts) {
    const uint64_t assetId = 1781038540257ULL;
    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-compound-edit-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cmdl");
    struct RemoveFile {
        std::filesystem::path path;
        ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); }
    } cleanup{path};

    cube cubeShape(0.1f);
    auto head = std::make_shared<cubeModel>(1, 0, "box", glm::vec3(3.0f, 4.0f, 5.0f), cubeShape);
    head->compoundModelId = assetId;
    head->isHeadModel = true;
    auto child = std::make_shared<cubeModel>(2, 0, "box", glm::vec3(3.2f, 4.0f, 5.0f), cubeShape);
    child->compoundModelId = assetId;
    child->headModel = head;
    rectangle rectangleShape(0.1f, 0.1f);
    auto added = std::make_shared<model>(3, 0, "brickwall", glm::vec3(3.0f, 4.3f, 5.0f), rectangleShape);

    CompoundModel edited(assetId);
    edited.name = "Lamp, left side";
    edited.models = {head, child, added};
    edited.save(path.string());

    Transform transform(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    auto reloaded = CompoundModel::create(path.string(), &transform, 0, 0, assetId);
    EXPECT_EQ(reloaded->id, assetId);
    EXPECT_EQ(reloaded->name, "Lamp, left side");
    ASSERT_EQ(reloaded->models.size(), 3u);
    EXPECT_NEAR(reloaded->models[1]->position.x, 0.2f, 0.0001f);
    EXPECT_NEAR(reloaded->models[2]->position.y, 0.3f, 0.0001f);
    edited.name = std::string(300, 'x') + ", lamp";
    edited.save(path.string());
    auto longName = CompoundModel::create(path.string(), &transform, 0, 0, assetId);
    EXPECT_EQ(longName->name, edited.name);
}

// Test triangle area calculation
TEST(GeometryTest, TriangleArea) {
    triangle tri;
    tri.p[0] = {0.0f, 0.0f, 0.0f, 1.0f};
    tri.p[1] = {1.0f, 0.0f, 0.0f, 1.0f};
    tri.p[2] = {0.0f, 1.0f, 0.0f, 1.0f};
    
    // Area of right triangle with base 1 and height 1 should be 0.5
    EXPECT_NEAR(tri.area(), 0.5f, 1e-5f);
}

// Test point inside triangle
TEST(GeometryTest, TriangleContains) {
    triangle tri;
    tri.p[0] = {0.0f, 0.0f, 0.0f, 1.0f};
    tri.p[1] = {1.0f, 0.0f, 0.0f, 1.0f};
    tri.p[2] = {0.0f, 1.0f, 0.0f, 1.0f};
    
    EXPECT_TRUE(tri.contains({0.2f, 0.2f, 0.0f, 1.0f}));
    EXPECT_FALSE(tri.contains({0.6f, 0.6f, 0.0f, 1.0f}));
    EXPECT_FALSE(tri.contains({-0.1f, 0.1f, 0.0f, 1.0f}));
}

namespace {

void expectFace(const std::vector<triangle>& triangles, size_t firstTriangle,
                const std::array<glm::vec3, 4>& corners, const glm::vec3& expectedNormal,
                float expectedTriangleArea) {
    ASSERT_LE(firstTriangle + 2, triangles.size());
    std::array<int, 4> occurrences{};
    for (size_t triangleIndex = firstTriangle; triangleIndex < firstTriangle + 2; ++triangleIndex) {
        SCOPED_TRACE(triangleIndex);
        const triangle& faceTriangle = triangles[triangleIndex];
        std::set<size_t> triangleCorners;
        for (const glm::vec4& vertex : faceTriangle.p) {
            size_t cornerIndex = 0;
            for (; cornerIndex < corners.size(); ++cornerIndex) {
                if (glm::length(glm::vec3(vertex) - corners[cornerIndex]) < 0.00001f) break;
            }
            ASSERT_LT(cornerIndex, corners.size());
            EXPECT_FLOAT_EQ(vertex.w, 1.0f);
            ++occurrences[cornerIndex];
            triangleCorners.insert(cornerIndex);
        }
        EXPECT_EQ(triangleCorners.size(), 3u);
        glm::vec3 edge1 = faceTriangle.p[1] - faceTriangle.p[0];
        glm::vec3 edge2 = faceTriangle.p[2] - faceTriangle.p[0];
        glm::vec3 crossProduct = glm::cross(edge1, edge2);
        EXPECT_NEAR(glm::length(crossProduct), 2.0f * expectedTriangleArea, 0.00001f);
        glm::vec3 normal = glm::normalize(crossProduct);
        EXPECT_NEAR(normal.x, expectedNormal.x, 0.00001f);
        EXPECT_NEAR(normal.y, expectedNormal.y, 0.00001f);
        EXPECT_NEAR(normal.z, expectedNormal.z, 0.00001f);
    }
    EXPECT_EQ(std::count(occurrences.begin(), occurrences.end(), 1), 2);
    EXPECT_EQ(std::count(occurrences.begin(), occurrences.end(), 2), 2);
    glm::vec3 cornerSum(0.0f);
    glm::vec3 sharedSum(0.0f);
    for (size_t cornerIndex = 0; cornerIndex < corners.size(); ++cornerIndex) {
        cornerSum += corners[cornerIndex];
        if (occurrences[cornerIndex] == 2) sharedSum += corners[cornerIndex];
    }
    EXPECT_NEAR(glm::length(sharedSum - cornerSum * 0.5f), 0.0f, 0.00001f);
}

}

TEST(GeometryTest, RectangleFacesAndNormals) {
    rectangle rect(2.0f, 3.0f);
    ASSERT_EQ(rect.triangles.size(), 2u);
    expectFace(rect.triangles, 0, {{{0, 0, 0}, {2, 0, 0}, {0, 3, 0}, {2, 3, 0}}},
               {0, 0, -1}, 3.0f);
}

TEST(GeometryTest, CuboidFacesAndNormals) {
    cuboid box(2.0f, 3.0f, 4.0f);
    ASSERT_EQ(box.triangles.size(), 12u);
    expectFace(box.triangles, 0, {{{0, 0, 4}, {2, 0, 4}, {0, 3, 4}, {2, 3, 4}}}, {0, 0, 1}, 3.0f);
    expectFace(box.triangles, 2, {{{2, 0, 0}, {2, 0, 4}, {2, 3, 0}, {2, 3, 4}}}, {1, 0, 0}, 6.0f);
    expectFace(box.triangles, 4, {{{0, 0, 0}, {2, 0, 0}, {0, 3, 0}, {2, 3, 0}}}, {0, 0, -1}, 3.0f);
    expectFace(box.triangles, 6, {{{0, 0, 0}, {0, 0, 4}, {0, 3, 0}, {0, 3, 4}}}, {-1, 0, 0}, 6.0f);
    expectFace(box.triangles, 8, {{{0, 3, 0}, {2, 3, 0}, {0, 3, 4}, {2, 3, 4}}}, {0, 1, 0}, 4.0f);
    expectFace(box.triangles, 10, {{{0, 0, 0}, {2, 0, 0}, {0, 0, 4}, {2, 0, 4}}}, {0, -1, 0}, 4.0f);
}

TEST(GeometryTest, CubeFacesAndNormals) {
    cube box(2.0f);
    ASSERT_EQ(box.triangles.size(), 12u);
    expectFace(box.triangles, 0, {{{1, -1, -1}, {1, -1, 1}, {1, 1, -1}, {1, 1, 1}}}, {1, 0, 0}, 2.0f);
    expectFace(box.triangles, 2, {{{-1, -1, -1}, {-1, -1, 1}, {-1, 1, -1}, {-1, 1, 1}}}, {-1, 0, 0}, 2.0f);
    expectFace(box.triangles, 4, {{{-1, 1, -1}, {1, 1, -1}, {-1, 1, 1}, {1, 1, 1}}}, {0, 1, 0}, 2.0f);
    expectFace(box.triangles, 6, {{{-1, -1, -1}, {1, -1, -1}, {-1, -1, 1}, {1, -1, 1}}}, {0, -1, 0}, 2.0f);
    expectFace(box.triangles, 8, {{{-1, -1, -1}, {1, -1, -1}, {-1, 1, -1}, {1, 1, -1}}}, {0, 0, -1}, 2.0f);
    expectFace(box.triangles, 10, {{{-1, -1, 1}, {1, -1, 1}, {-1, 1, 1}, {1, 1, 1}}}, {0, 0, 1}, 2.0f);
}

TEST(GeometryTest, SnapToUsesSignedDominantCameraAxis) {
    cuboid box(2.0f, 3.0f, 4.0f);
    auto target = std::make_shared<model>(1, 0, "", glm::vec3(10.0f, 20.0f, 30.0f), box);
    model placed;
    struct SnapCase {
        glm::vec3 cameraFront;
        glm::vec3 expectedPosition;
    };
    const std::array<SnapCase, 7> cases{{
        {{1.0f, 0.2f, -0.3f}, {12.0f, 20.0f, 30.0f}},
        {{-1.0f, 0.2f, 0.3f}, {8.0f, 20.0f, 30.0f}},
        {{0.2f, 1.0f, -0.3f}, {10.0f, 23.0f, 30.0f}},
        {{0.2f, -1.0f, 0.3f}, {10.0f, 17.0f, 30.0f}},
        {{0.2f, -0.3f, 1.0f}, {10.0f, 20.0f, 34.0f}},
        {{0.2f, 0.3f, -1.0f}, {10.0f, 20.0f, 26.0f}},
        {{1.0f, 1.0f, 0.0f}, {10.0f, 20.0f, 30.0f}}
    }};
    for (const auto& testCase : cases) {
        placed.snapTo(testCase.cameraFront, target);
        EXPECT_FLOAT_EQ(placed.position.x, testCase.expectedPosition.x);
        EXPECT_FLOAT_EQ(placed.position.y, testCase.expectedPosition.y);
        EXPECT_FLOAT_EQ(placed.position.z, testCase.expectedPosition.z);
    }
}

TEST(GeometryTest, EditorMovementUsesCameraRelativeAxes) {
    EventController events;
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 2.0f, UserMode::EDITOR, &events);
    Level level;
    level.playerPosition = glm::vec3(0.0f);
    level.playerFront = glm::vec3(1.0f, 0.0f, 0.0f);
    engine.setLevel(&level);
    EXPECT_NEAR(engine.getPersonRight().x, 0.0f, 0.00001f);
    EXPECT_NEAR(engine.getPersonRight().y, 0.0f, 0.00001f);
    EXPECT_NEAR(engine.getPersonRight().z, 1.0f, 0.00001f);

    bool* keys = events.getKeysPressed();
    keys[SupportedKeys::D] = true;
    keys[SupportedKeys::UP_ARROW] = true;
    ASSERT_TRUE(engine.update(0.25f));
    EXPECT_NEAR(engine.getPersonPos().x, 0.0f, 0.00001f);
    EXPECT_NEAR(engine.getPersonPos().y, 0.5f, 0.00001f);
    EXPECT_NEAR(engine.getPersonPos().z, 0.5f, 0.00001f);

    keys[SupportedKeys::D] = false;
    keys[SupportedKeys::UP_ARROW] = false;
    keys[SupportedKeys::A] = true;
    keys[SupportedKeys::DOWN_ARROW] = true;
    ASSERT_TRUE(engine.update(0.25f));
    EXPECT_NEAR(engine.getPersonPos().x, 0.0f, 0.00001f);
    EXPECT_NEAR(engine.getPersonPos().y, 0.0f, 0.00001f);
    EXPECT_NEAR(engine.getPersonPos().z, 0.0f, 0.00001f);
}

// Test Shape generation (Rectangle)
TEST(GeometryTest, RectangleGeneration) {
    rectangle rect(2.0f, 3.0f); // width=2, height=3
    
    EXPECT_EQ(rect.type, shapetype::RECTANGLE);
    EXPECT_EQ(rect.triangles.size(), 2);
    
    // Check dimensions from triangles
    // tri1: (0,h), (w,h), (w,0)
    // tri2: (0,h), (w,0), (0,0)
    float minX = 1e9, maxX = -1e9, minY = 1e9, maxY = -1e9;
    for (const auto& tri : rect.triangles) {
        for (int i = 0; i < 3; i++) {
            minX = std::min(minX, tri.p[i].x);
            maxX = std::max(maxX, tri.p[i].x);
            minY = std::min(minY, tri.p[i].y);
            maxY = std::max(maxY, tri.p[i].y);
        }
    }
    
    EXPECT_FLOAT_EQ(minX, 0.0f);
    EXPECT_FLOAT_EQ(maxX, 2.0f);
    EXPECT_FLOAT_EQ(minY, 0.0f);
    EXPECT_FLOAT_EQ(maxY, 3.0f);
}

// Test Cube generation
TEST(GeometryTest, CubeGeneration) {
    cube c(1.0f); // size=1
    
    EXPECT_EQ(c.type, shapetype::CUBE);
    EXPECT_EQ(c.triangles.size(), 12); // 6 faces * 2 triangles per face
    
    // Cube is centered at origin by default in constructor (using s = size/2)
    float minX = 1e9, maxX = -1e9;
    for (const auto& tri : c.triangles) {
        for (int i = 0; i < 3; i++) {
            minX = std::min(minX, tri.p[i].x);
            maxX = std::max(maxX, tri.p[i].x);
        }
    }
    
    EXPECT_FLOAT_EQ(minX, -0.5f);
    EXPECT_FLOAT_EQ(maxX, 0.5f);
}

// Test Tangent calculation
TEST(GeometryTest, TangentCalculation) {
    triangle tri;
    // CCW Rectangle face on XY plane
    tri.p[0] = {0.0f, 1.0f, 0.0f, 1.0f}; tri.t[0] = {0.0f, 0.0f, 1.0f};
    tri.p[1] = {1.0f, 1.0f, 0.0f, 1.0f}; tri.t[1] = {1.0f, 0.0f, 1.0f};
    tri.p[2] = {1.0f, 0.0f, 0.0f, 1.0f}; tri.t[2] = {1.0f, 1.0f, 1.0f};
    
    glm::vec3 tangent = tri.calcTangent();
    
    // For this configuration, tangent should be along the X axis
    EXPECT_NEAR(tangent.x, 1.0f, 1e-5f);
    EXPECT_NEAR(tangent.y, 0.0f, 1e-5f);
    EXPECT_NEAR(tangent.z, 0.0f, 1e-5f);
}
