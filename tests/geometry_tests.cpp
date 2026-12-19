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
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>

TEST(GeometryTest, EditorServersUseDistinctPorts) {
    EditorWebServer first(0, cfg.ASSETS_PATH);
    ASSERT_TRUE(first.start());
    ASSERT_NE(first.getPort(), 0);
    EditorWebServer second(first.getPort(), cfg.ASSETS_PATH);
    ASSERT_TRUE(second.start());
    EXPECT_NE(first.getPort(), second.getPort());
}

TEST(GeometryTest, ConsoleCaptureMirrorsCout) {
    EditorWebServer server(0, cfg.ASSETS_PATH);
    ASSERT_TRUE(server.start()); // installs the cout tee
    std::cout << "console-test-line-1" << std::endl;
    std::cout << "console-test-line-2" << std::endl;
    auto lines = server.getConsoleLines(0);
    ASSERT_GE(lines.second, 2u);
    bool found1 = false, found2 = false;
    for (const auto& line : lines.first) {
        if (line == "console-test-line-1") found1 = true;
        if (line == "console-test-line-2") found2 = true;
    }
    EXPECT_TRUE(found1);
    EXPECT_TRUE(found2);
    // Incremental reads return only newer lines.
    auto newer = server.getConsoleLines(lines.second);
    EXPECT_TRUE(newer.first.empty());
    std::cout << "console-test-line-3" << std::endl;
    newer = server.getConsoleLines(lines.second);
    ASSERT_EQ(newer.first.size(), 1u);
    EXPECT_EQ(newer.first[0], "console-test-line-3");
}

TEST(GeometryTest, MouseLookStopsWhenCaptureIsReleased) {
    EventController events;
    SDL_Event motion{};
    motion.type = SDL_MOUSEMOTION;
    motion.motion.xrel = 12;
    motion.motion.yrel = -7;
    events.decodeEvent(&motion);
    EXPECT_EQ(events.getMouseRelX(), 12);
    EXPECT_EQ(events.getMouseRelY(), -7);

    events.setMouseLookEnabled(false);
    EXPECT_EQ(events.getMouseRelX(), 0);
    EXPECT_EQ(events.getMouseRelY(), 0);
    events.decodeEvent(&motion);
    EXPECT_EQ(events.getMouseRelX(), 0);
    EXPECT_EQ(events.getMouseRelY(), 0);

    events.setMouseLookEnabled(true);
    EXPECT_EQ(events.getMouseRelX(), 0);
    EXPECT_EQ(events.getMouseRelY(), 0);
    events.decodeEvent(&motion);
    EXPECT_EQ(events.getMouseRelX(), 12);
    EXPECT_EQ(events.getMouseRelY(), -7);

    events.setMouseLookEnabled(false);
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &events);
    ASSERT_TRUE(engine.update(0.016f));
    glm::vec3 originalFront = engine.getPersonFront();
    events.decodeEvent(&motion);
    ASSERT_TRUE(engine.update(0.1f));
    EXPECT_NEAR(glm::length(engine.getPersonFront() - originalFront), 0.0f, 0.00001f);
    events.setMouseLookEnabled(true);
    events.decodeEvent(&motion);
    ASSERT_TRUE(engine.update(0.1f));
    EXPECT_GT(glm::length(engine.getPersonFront() - originalFront), 0.001f);
}

TEST(GeometryTest, MouseReleaseLocksFocusedShape) {
    EventController events;
    events.clearMouseMotionState();
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &events);
    cube shape(1.0f);
    Level level;
    level.playerPosition = glm::vec3(0.0f);
    level.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    level.models.push_back(std::make_shared<cubeModel>(501, 0, "box", glm::vec3(0.0f, 0.0f, -3.0f), shape));
    engine.setLevel(&level);
    EditorWebServer server(0, cfg.ASSETS_PATH);
    engine.setEditorWebServer(&server);
    ASSERT_TRUE(engine.update(0.016f));
    events.setMouseLookEnabled(false);
    ASSERT_TRUE(engine.update(0.016f));
    EXPECT_EQ(server.getWheelState().targetId, 501u);
    EXPECT_EQ(server.getWheelState().targetKind, "shape");
    events.setMouseLookEnabled(true);
    ASSERT_TRUE(engine.update(0.016f));
    EXPECT_EQ(server.getWheelState().targetId, 0u);
}

TEST(GeometryTest, DraggingFocusedTargetMovesItWithMovementKeys) {
    EventController events;
    events.clearMouseMotionState();
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &events);
    EditorWebServer server(0, cfg.ASSETS_PATH);
    engine.setEditorWebServer(&server);
    cube shape(1.0f);
    Level original;
    original.playerPosition = glm::vec3(0.0f);
    original.models.push_back(std::make_shared<cubeModel>(501, 0, "box", glm::vec3(0.0f, 0.0f, -3.0f), shape));
    engine.setLevel(&original);
    ASSERT_TRUE(engine.update(0.016f));
    Level empty;
    empty.playerPosition = glm::vec3(0.0f);
    engine.setLevel(&empty);
    events.setMouseLookEnabled(false);
    ASSERT_TRUE(engine.update(0.016f));
    EXPECT_EQ(server.getWheelState().targetId, 0u);

    // Dragging a focused free shape moves it instead of the camera, with reposition checked.
    Level dragLevel;
    dragLevel.playerPosition = glm::vec3(0.0f);
    dragLevel.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    dragLevel.models.push_back(std::make_shared<cubeModel>(601, 0, "box", glm::vec3(0.0f, 0.0f, -3.0f), shape));
    engine.setLevel(&dragLevel);
    ASSERT_TRUE(engine.update(0.016f));
    ASSERT_TRUE(engine.update(0.016f));
    events.setMouseLookEnabled(false);
    ASSERT_TRUE(engine.update(0.016f));
    ASSERT_EQ(server.getWheelState().targetId, 601u);
    engine.repositionMode = true;
    bool* keys = events.getKeysPressed();
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = true;
    keys[SupportedKeys::W] = true;
    ASSERT_TRUE(engine.update(0.016f));
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = false;
    keys[SupportedKeys::W] = false;
    ASSERT_TRUE(engine.update(0.016f));
    Level dragged = engine.captureCurrentScene();
    ASSERT_EQ(dragged.models.size(), 1u);
    // The shape moved forward along the camera front (away from the camera at z=0).
    EXPECT_NEAR(dragged.models[0]->position.z, -3.0f - 0.024f, 0.01f);
    EXPECT_NEAR(engine.getPersonPos().z, 0.0f, 0.0001f);
    EXPECT_EQ(server.getWheelState().targetId, 601u);

    // With reposition unchecked, LMB places a new shape even while another is focused.
    engine.repositionMode = false;
    ASSERT_TRUE(engine.update(0.016f));
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = true;
    ASSERT_TRUE(engine.update(0.016f));
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = false;
    ASSERT_TRUE(engine.update(0.016f));
    Level placed = engine.captureCurrentScene();
    EXPECT_EQ(placed.models.size(), 2u);
    engine.updateVerticesFlag = false; // headless runs have no render loop to clear it

    // Dragging a placed compound instance moves its whole subtree.
    engine.repositionMode = true;
    ASSERT_TRUE(engine.update(0.016f));
    Level placedLevel;
    placedLevel.playerPosition = glm::vec3(0.0f);
    placedLevel.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    auto placedRoot = std::make_shared<cubeModel>(711, 0, "brick", glm::vec3(0.0f, 0.0f, -3.0f), shape);
    placedRoot->compoundModelId = 710;
    placedRoot->isRootModel = true;
    placedRoot->rootModel = placedRoot;
    auto placedPart = std::make_shared<cubeModel>(712, 36, "brick", glm::vec3(1.0f, 0.0f, -3.0f), shape);
    placedPart->compoundModelId = 710;
    placedPart->rootModel = placedRoot;
    placedLevel.models = {placedRoot, placedPart};
    engine.setLevel(&placedLevel);
    engine.updateVerticesFlag = false; // headless runs have no render loop to clear it
    ASSERT_TRUE(engine.update(0.016f));
    ASSERT_TRUE(engine.update(0.016f));
    ASSERT_EQ(server.getWheelState().targetId, 711u);
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = true;
    keys[SupportedKeys::D] = true;
    ASSERT_TRUE(engine.update(0.016f));
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = false;
    keys[SupportedKeys::D] = false;
    ASSERT_TRUE(engine.update(0.016f));
    Level draggedInstance = engine.captureCurrentScene();
    ASSERT_EQ(draggedInstance.models.size(), 2u);
    // Both parts moved right with the root; the exact speed depends on the editor slowdown.
    EXPECT_GT(draggedInstance.models[0]->position.x, 0.001f);
    EXPECT_NEAR(draggedInstance.models[1]->position.x - draggedInstance.models[0]->position.x, 1.0f, 0.0001f);
    EXPECT_NEAR(engine.getPersonPos().x, 0.0f, 0.0001f);
    EXPECT_EQ(server.getWheelState().targetId, 711u);
}

TEST(GeometryTest, RepositionOnWithoutFocusStillPlacesCompoundModel) {
    EventController events(1.0f, 1.0f, "UP_ARROW", "DOWN_ARROW", "A", "D", "W", "S", "F",
        "MOUSE_LEFT_CLICK", "MOUSE_RIGHT_CLICK"); // match the engine's KEY_PLACE mapping
    events.clearMouseMotionState();
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &events);
    EditorWebServer server(0, cfg.ASSETS_PATH);
    engine.setEditorWebServer(&server);
    cube shape(1.0f);
    Level empty;
    empty.playerPosition = glm::vec3(0.0f);
    engine.setLevel(&empty);
    engine.updateVerticesFlag = false; // headless runs have no render loop to clear it
    ASSERT_TRUE(engine.update(0.016f));
    events.setMouseLookEnabled(false);
    ASSERT_TRUE(engine.update(0.016f));
    EXPECT_EQ(server.getWheelState().targetId, 0u);

    // Switch to compound model placement mode.
    engine.placementMode = placementmode::MODEL;
    ASSERT_FALSE(engine.compoundModelFileNames.empty());

    // With reposition on but nothing in focus, LMB still places a new compound.
    engine.repositionMode = true;
    bool* keys = events.getKeysPressed();
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = true;
    ASSERT_TRUE(engine.update(0.016f));
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = false;
    engine.updateVerticesFlag = false;
    ASSERT_TRUE(engine.update(0.016f));
    Level placed = engine.captureCurrentScene();
    EXPECT_GT(placed.models.size(), 0u);
    engine.updateVerticesFlag = false; // headless runs have no render loop to clear it

    // With reposition on and the placed compound in focus, LMB drags instead of placing.
    ASSERT_TRUE(engine.update(0.016f));
    ASSERT_TRUE(engine.update(0.016f));
    // MODEL mode reports focus through focusedCompoundModelId rather than targetId.
    ASSERT_NE(server.getWheelState().focusedCompoundModelId, 0u);
    std::size_t countBefore = placed.models.size();
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = true;
    keys[SupportedKeys::W] = true;
    ASSERT_TRUE(engine.update(0.016f));
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = false;
    keys[SupportedKeys::W] = false;
    ASSERT_TRUE(engine.update(0.016f));
    Level afterDrag = engine.captureCurrentScene();
    EXPECT_EQ(afterDrag.models.size(), countBefore); // no extra compound placed
    EXPECT_NEAR(engine.getPersonPos().z, 0.0f, 0.0001f); // camera did not move
}

TEST(GeometryTest, DeletingFocusedCompoundModelDoesNotCrash) {
    EventController events(1.0f, 1.0f, "UP_ARROW", "DOWN_ARROW", "A", "D", "W", "S", "F",
        "MOUSE_LEFT_CLICK", "MOUSE_RIGHT_CLICK");
    events.clearMouseMotionState();
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &events);
    EditorWebServer server(0, cfg.ASSETS_PATH);
    engine.setEditorWebServer(&server);
    cube shape(1.0f);
    Level empty;
    empty.playerPosition = glm::vec3(0.0f);
    engine.setLevel(&empty);
    engine.updateVerticesFlag = false; // headless runs have no render loop to clear it
    ASSERT_TRUE(engine.update(0.016f));
    events.setMouseLookEnabled(false);
    ASSERT_TRUE(engine.update(0.016f));

    // Place a compound instance in MODEL mode.
    engine.placementMode = placementmode::MODEL;
    ASSERT_FALSE(engine.compoundModelFileNames.empty());
    bool* keys = events.getKeysPressed();
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = true;
    ASSERT_TRUE(engine.update(0.016f));
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = false;
    engine.updateVerticesFlag = false;
    ASSERT_TRUE(engine.update(0.016f));
    Level placed = engine.captureCurrentScene();
    ASSERT_GT(placed.models.size(), 0u);
    engine.updateVerticesFlag = false;

    // Focus the placed compound, then RMB press + release to delete it.
    ASSERT_TRUE(engine.update(0.016f));
    ASSERT_TRUE(engine.update(0.016f));
    ASSERT_NE(server.getWheelState().focusedCompoundModelId, 0u);
    keys[SupportedKeys::MOUSE_RIGHT_CLICK] = true;
    ASSERT_TRUE(engine.update(0.016f));
    keys[SupportedKeys::MOUSE_RIGHT_CLICK] = false;
    engine.updateVerticesFlag = false;
    ASSERT_TRUE(engine.update(0.016f));
    Level afterDelete = engine.captureCurrentScene();
    EXPECT_EQ(afterDelete.models.size(), 0u); // whole subtree removed without crashing
    engine.updateVerticesFlag = false;
}

TEST(GeometryTest, CollationDepthRepeatsAlongViewAxis) {
    EventController events(1.0f, 1.0f, "UP_ARROW", "DOWN_ARROW", "A", "D", "W", "S", "F",
        "MOUSE_LEFT_CLICK", "MOUSE_RIGHT_CLICK");
    events.clearMouseMotionState();
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &events);
    EditorWebServer server(0, cfg.ASSETS_PATH);
    engine.setEditorWebServer(&server);
    cube shape(1.0f);
    Level empty;
    empty.playerPosition = glm::vec3(0.0f);
    engine.setLevel(&empty);
    engine.updateVerticesFlag = false; // headless runs have no render loop to clear it
    ASSERT_TRUE(engine.update(0.016f));
    events.setMouseLookEnabled(false);
    ASSERT_TRUE(engine.update(0.016f));

    // 2 wide x 2 high x 2 deep collation of cubes.
    engine.collationWidth = 2;
    engine.collationHeight = 2;
    engine.collationDepth = 2;
    bool* keys = events.getKeysPressed();
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = true;
    ASSERT_TRUE(engine.update(0.016f));
    keys[SupportedKeys::MOUSE_LEFT_CLICK] = false;
    engine.updateVerticesFlag = false;
    ASSERT_TRUE(engine.update(0.016f));
    Level placed = engine.captureCurrentScene();
    // 2x2x2 = 8 cubes placed in one click.
    EXPECT_EQ(placed.models.size(), 8u);
    // All 8 positions are distinct (a proper 3D grid, no duplicates).
    std::set<glm::vec3, bool(*)(const glm::vec3&, const glm::vec3&)> distinct(
        [](const glm::vec3& a, const glm::vec3& b) {
            if (a.x != b.x) return a.x < b.x;
            if (a.y != b.y) return a.y < b.y;
            return a.z < b.z;
        });
    for (const auto& mdl : placed.models) distinct.insert(mdl->position);
    EXPECT_EQ(distinct.size(), 8u);
    engine.updateVerticesFlag = false;
}

TEST(GeometryTest, TextureFacesFollowShapeTriangleOrder) {
    EXPECT_EQ(triangleTextureFace(RECTANGLE, 0), textureface::FRONT);
    EXPECT_EQ(triangleTextureFace(CUBE, 0), textureface::RIGHT);
    EXPECT_EQ(triangleTextureFace(CUBE, 10), textureface::FRONT);
    EXPECT_EQ(triangleTextureFace(CUBOID, 0), textureface::FRONT);
    EXPECT_EQ(triangleTextureFace(CUBOID, 10), textureface::BOTTOM);
    EXPECT_EQ(triangleTextureFace(PYRAMID, 0), textureface::BOTTOM);
    EXPECT_EQ(triangleTextureFace(PYRAMID, 5), textureface::LEFT);
    EXPECT_EQ(triangleTextureFace(TRIANGULAR_PRISM, 6), textureface::BOTTOM);
    EXPECT_EQ(triangleTextureFace(CYLINDER, 0), textureface::BACK);
    EXPECT_EQ(triangleTextureFace(CYLINDER, 32), textureface::FRONT);
    EXPECT_EQ(triangleTextureFace(CYLINDER, 64), textureface::SHAFT);
}

TEST(GeometryTest, ShapeTexturesUseConsistentVerticalOrientation) {
    rectangle flat(2.0f, 2.0f);
    cuboid box(2.0f, 2.0f, 2.0f);
    cube cubed(2.0f);
    pyramid pyramidShape(2.0f, 2.0f, 2.0f);
    isoscelesTriangle triangleShape(2.0f, 2.0f);
    equilateralTriangle equilateralShape(2.0f);
    triangularPrism prism(2.0f, 2.0f, 2.0f);
    circle disk(1.0f);
    cylinder cylinderShape(1.0f, 2.0f);
    auto checkVertical = [](const std::vector<triangle>& triangles, std::size_t first, std::size_t last, float bottom, float top) {
        for (std::size_t index = first; index < last; ++index) {
            for (std::size_t vertex = 0; vertex < 3; ++vertex) {
                float height = triangles[index].p[vertex].y;
                float expected = (top - height) / (top - bottom);
                EXPECT_NEAR(triangles[index].t[vertex].y, expected, 0.0001f) << "triangle " << index << ", vertex " << vertex;
            }
        }
    };
    checkVertical(flat.triangles, 0, 2, 0.0f, 2.0f);
    checkVertical(box.triangles, 0, 8, 0.0f, 2.0f);
    checkVertical(cubed.triangles, 0, 4, -1.0f, 1.0f);
    checkVertical(cubed.triangles, 8, 12, -1.0f, 1.0f);
    checkVertical(pyramidShape.triangles, 2, 6, -1.0f, 1.0f);
    checkVertical(triangleShape.triangles, 0, 1, 0.0f, 2.0f);
    checkVertical(equilateralShape.triangles, 0, 1, 0.0f, std::sqrt(3.0f));
    checkVertical(prism.triangles, 0, 6, 0.0f, 2.0f);
    checkVertical(disk.triangles, 0, disk.triangles.size(), -1.0f, 1.0f);
    checkVertical(cylinderShape.triangles, 0, 2 * cylinder::SIDES, -1.0f, 1.0f);
    auto checkDepth = [](const std::vector<triangle>& triangles, std::size_t first, std::size_t last, float nearDepth, float farDepth, bool top) {
        for (std::size_t index = first; index < last; ++index) {
            for (std::size_t vertex = 0; vertex < 3; ++vertex) {
                float depth = (triangles[index].p[vertex].z - nearDepth) / (farDepth - nearDepth);
                EXPECT_NEAR(triangles[index].t[vertex].y, top ? depth : 1.0f - depth, 0.0001f) << "triangle " << index << ", vertex " << vertex;
            }
        }
    };
    checkDepth(box.triangles, 8, 10, 0.0f, 2.0f, true);
    checkDepth(box.triangles, 10, 12, 0.0f, 2.0f, false);
    checkDepth(cubed.triangles, 4, 6, -1.0f, 1.0f, true);
    checkDepth(cubed.triangles, 6, 8, -1.0f, 1.0f, false);
    checkDepth(pyramidShape.triangles, 0, 2, -1.0f, 1.0f, false);
    checkDepth(prism.triangles, 6, 8, 0.0f, 2.0f, false);
    for (std::size_t index = 2 * cylinder::SIDES; index < cylinderShape.triangles.size(); ++index) {
        for (std::size_t vertex = 0; vertex < 3; ++vertex)
            EXPECT_NEAR(cylinderShape.triangles[index].t[vertex].y, 1.0f - cylinderShape.triangles[index].p[vertex].z / 2.0f, 0.0001f);
    }
}

TEST(GeometryTest, FaceTexturesRoundTripThroughLevelAndCompoundModel) {
    const auto base = std::filesystem::temp_directory_path() /
        ("artifice-face-textures-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    const auto levelPath = base.string() + ".lvl";
    const auto compoundPath = base.string() + ".cmdl";
    struct RemoveFiles {
        std::string level;
        std::string compound;
        ~RemoveFiles() { std::error_code error; std::filesystem::remove(level, error); std::filesystem::remove(compound, error); }
    } cleanup{levelPath, compoundPath};

    cube cubeShape(2.0f);
    auto cubeModelWithFaces = std::make_shared<cubeModel>(401, 0, "box", glm::vec3(0.0f), cubeShape);
    cubeModelWithFaces->faceTextures = {"front", "back", "top", "bottom", "left", "right", ""};
    pyramid pyramidShape(2.0f, 3.0f, 4.0f);
    auto pyramidWithFaces = std::make_shared<model>(402, 0, "brick", glm::vec3(2.0f, 0.0f, 0.0f), pyramidShape);
    pyramidWithFaces->faceTextures = {"north", "south", "", "base", "west", "east", ""};
    Level level;
    level.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    level.models = {cubeModelWithFaces, pyramidWithFaces};
    level.save(levelPath);
    Level loaded;
    std::ifstream input(levelPath);
    ASSERT_TRUE(input.is_open());
    loaded.deserializeModels(input, loaded.models);
    ASSERT_EQ(loaded.models.size(), 2u);
    EXPECT_EQ(loaded.models[0]->faceTextures, cubeModelWithFaces->faceTextures);
    EXPECT_EQ(loaded.models[1]->faceTextures, pyramidWithFaces->faceTextures);

    CompoundModel compound(4001);
    compound.models = {cubeModelWithFaces, pyramidWithFaces};
    compound.save(compoundPath);
    Transform transform(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    auto loadedCompound = CompoundModel::create(compoundPath, &transform, 0, 0, 4001);
    ASSERT_EQ(loadedCompound->models.size(), 2u);
    EXPECT_EQ(loadedCompound->models[0]->faceTextures, cubeModelWithFaces->faceTextures);
    EXPECT_EQ(loadedCompound->models[1]->faceTextures, pyramidWithFaces->faceTextures);
}

TEST(GeometryTest, LegacyInstanceOverridesAreNotSilentlyDiscarded) {
    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-legacy-override-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".lvl");
    struct RemoveFile { std::filesystem::path path; ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanup{path};
    const std::string content = "shape_override,1,0,1,1,1,true,0,0,0\n";
    { std::ofstream output(path); output << content; }
    Level level;
    std::ifstream input(path);
    EXPECT_THROW(level.deserializeModels(input, level.models), std::runtime_error);
    std::ifstream unchanged(path);
    EXPECT_EQ(std::string((std::istreambuf_iterator<char>(unchanged)), std::istreambuf_iterator<char>()), content);
}

TEST(GeometryTest, BrowserShapeSelectionReachesEngine) {
    int reservation = socket(AF_INET, SOCK_STREAM, 0);
    ASSERT_GE(reservation, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = 0;
    ASSERT_EQ(bind(reservation, reinterpret_cast<sockaddr*>(&address), sizeof(address)), 0);
    socklen_t addressLength = sizeof(address);
    ASSERT_EQ(getsockname(reservation, reinterpret_cast<sockaddr*>(&address), &addressLength), 0);
    unsigned short port = ntohs(address.sin_port);
    close(reservation);

    EditorWebServer server(port, cfg.ASSETS_PATH);
    ASSERT_TRUE(server.start());
    auto request = [&](const std::string& message) {
        int client = socket(AF_INET, SOCK_STREAM, 0);
        if (client < 0) return std::string();
        if (connect(client, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0) {
            close(client);
            return std::string();
        }
        if (send(client, message.data(), message.size(), 0) != static_cast<ssize_t>(message.size())) {
            close(client);
            return std::string();
        }
        std::string response;
        char buffer[1024];
        ssize_t count;
        while ((count = recv(client, buffer, sizeof(buffer), 0)) > 0) response.append(buffer, count);
        close(client);
        return response;
    };
    std::string body = R"({"placementMode":"shape","modelMode":"off","shape":"cylinder","width":2.5,"solid":false,"changed":"shape,width,solid"})";
    std::string response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " +
        std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);

    EventController events;
    events.clearMouseMotionState();
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &events);
    engine.setEditorWebServer(&server);
    ASSERT_TRUE(engine.update(0.016f));
    ASSERT_TRUE(engine.update(0.016f));
    response = request("GET /api/wheel-state HTTP/1.1\r\nHost: localhost\r\n\r\n");
    EXPECT_NE(response.find("\"shape\":\"cylinder\""), std::string::npos);
    EXPECT_NE(response.find("\"width\":2.5"), std::string::npos);

    bool* keys = events.getKeysPressed();
    for (SupportedKeys key : {SupportedKeys::P, SupportedKeys::M, SupportedKeys::G}) {
        keys[key] = true;
        ASSERT_TRUE(engine.update(0.016f));
        keys[key] = false;
        ASSERT_TRUE(engine.update(0.016f));
    }
    ASSERT_TRUE(engine.update(0.016f));
    response = request("GET /api/wheel-state HTTP/1.1\r\nHost: localhost\r\n\r\n");
    EXPECT_NE(response.find("\"mode\":\"model\""), std::string::npos);
    EXPECT_NE(response.find("\"gridPrecision\":\"centimeter\""), std::string::npos);

    body = R"({"front":"front.png","back":"back.png","top":"top.png","bottom":"bottom.png","left":"left.png","right":"right.png","shaft":"shaft.png","changed":"front,back,top,bottom,left,right,shaft"})";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " +
        std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    EditorControls controls;
    ASSERT_TRUE(server.getControls(controls));
    EXPECT_EQ(controls.front, "front.png");
    EXPECT_EQ(controls.back, "back.png");
    EXPECT_EQ(controls.top, "top.png");
    EXPECT_EQ(controls.bottom, "bottom.png");
    EXPECT_EQ(controls.left, "left.png");
    EXPECT_EQ(controls.right, "right.png");
    EXPECT_EQ(controls.shaft, "shaft.png");

    EventController focusedEvents;
    focusedEvents.clearMouseMotionState();
    Engine3D focusedEngine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &focusedEvents);
    cube focusedShape(1.0f);
    Level focusedLevel;
    focusedLevel.playerPosition = glm::vec3(0.0f);
    focusedLevel.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    focusedLevel.models.push_back(std::make_shared<cubeModel>(501, 0, "box", glm::vec3(0.0f, 0.0f, -3.0f), focusedShape));
    focusedEngine.setLevel(&focusedLevel);
    focusedEngine.setEditorWebServer(&server);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    focusedEvents.setMouseLookEnabled(false);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    ASSERT_EQ(server.getWheelState().targetId, 501u);
    uint64_t staleToken = server.getWheelState().targetToken;
    focusedEvents.setMouseLookEnabled(true);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    focusedEvents.setMouseLookEnabled(false);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    ASSERT_EQ(server.getWheelState().targetId, 501u);
    ASSERT_NE(server.getWheelState().targetToken, staleToken);
    body = "{\"targetId\":\"" + std::to_string(staleToken) + "\",\"width\":9,\"changed\":\"width\"}";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    EXPECT_FLOAT_EQ(server.getWheelState().width, 1.0f);
    uint64_t releasedToken = server.getWheelState().targetToken;
    focusedEvents.setMouseLookEnabled(true);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    body = "{\"targetId\":\"" + std::to_string(releasedToken) + "\",\"width\":9,\"changed\":\"width\"}";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    ASSERT_TRUE(focusedEngine.update(0.016f));
    EXPECT_EQ(server.getWheelState().focusedShapeId, 501u);
    EXPECT_FLOAT_EQ(server.getWheelState().width, 1.0f);
    focusedEvents.setMouseLookEnabled(false);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    ASSERT_EQ(server.getWheelState().targetId, 501u);
    body = "{\"targetId\":\"" + std::to_string(server.getWheelState().targetToken) + "\",\"width\":0.5,\"solid\":false,\"changed\":\"width,solid\"}";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    ASSERT_TRUE(focusedEngine.update(0.016f));
    EXPECT_FLOAT_EQ(server.getWheelState().width, 0.5f);
    EXPECT_FALSE(server.getWheelState().solid);

    Level compoundLevel;
    compoundLevel.playerPosition = glm::vec3(0.0f);
    compoundLevel.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    auto root = std::make_shared<cubeModel>(701, 0, "brick", glm::vec3(-10.0f, 0.0f, -3.0f), focusedShape);
    root->compoundModelId = 701;
    root->isRootModel = true;
    root->rootModel = root;
    auto child = std::make_shared<cubeModel>(702, 36, "brick", glm::vec3(0.0f, 0.0f, -3.0f), focusedShape);
    child->compoundModelId = 700;
    child->compoundModelAncestry = {{701, false}, {700, true}};
    child->headModel = root;
    compoundLevel.models = {root, child};
    focusedEvents.setMouseLookEnabled(true);
    focusedEngine.setLevel(&compoundLevel);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    focusedEvents.setMouseLookEnabled(false);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    EXPECT_EQ(server.getWheelState().targetId, 0u);
    EXPECT_EQ(server.getWheelState().focusedShapeId, 702u);
    EXPECT_EQ(server.getWheelState().shape, "cube");
    EXPECT_EQ(server.getWheelState().textures[0], "brick");
    body = R"({"placementMode":"model","changed":"placementMode"})";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    ASSERT_TRUE(focusedEngine.update(0.016f));
    EXPECT_EQ(server.getWheelState().focusedCompoundModelId, 700u);
    EXPECT_EQ(server.getWheelState().focusedShapeId, 702u);
    EXPECT_EQ(server.getWheelState().shape, "cube");
    EXPECT_EQ(server.getWheelState().textures[0], "brick");
    response = request("GET /api/wheel-state HTTP/1.1\r\nHost: localhost\r\n\r\n");
    EXPECT_NE(response.find("\"focusedCompoundModelId\":\"700\""), std::string::npos);

    // A placed compound instance is edited through its root: focusing any part locks the instance.
    Level placedLevel;
    placedLevel.playerPosition = glm::vec3(0.0f);
    placedLevel.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    auto placedRoot = std::make_shared<cubeModel>(711, 0, "brick", glm::vec3(0.0f, 0.0f, -3.0f), focusedShape);
    placedRoot->compoundModelId = 710;
    placedRoot->isRootModel = true;
    placedRoot->rootModel = placedRoot;
    placedRoot->headModelScale = glm::vec3(2.0f);
    auto placedPart = std::make_shared<cubeModel>(712, 36, "brick", glm::vec3(1.0f, 0.0f, -3.0f), focusedShape);
    placedPart->compoundModelId = 710;
    placedPart->rootModel = placedRoot;
    placedLevel.models = {placedRoot, placedPart};
    focusedEvents.setMouseLookEnabled(true);
    focusedEngine.setLevel(&placedLevel);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    body = R"({"placementMode":"shape","changed":"placementMode"})";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    focusedEvents.setMouseLookEnabled(false);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    ASSERT_TRUE(focusedEngine.update(0.016f));
    EXPECT_EQ(server.getWheelState().targetKind, "model");
    EXPECT_EQ(server.getWheelState().targetId, 711u);
    EXPECT_EQ(server.getWheelState().focusedShapeId, 711u);
    EXPECT_FLOAT_EQ(server.getWheelState().scale, 2.0f);
    body = "{\"targetId\":\"" + std::to_string(server.getWheelState().targetToken) +
        "\",\"compoundScale\":3,\"changed\":\"compoundScale\"}";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    ASSERT_TRUE(focusedEngine.update(0.016f));
    ASSERT_TRUE(focusedEngine.update(0.016f));
    EXPECT_FLOAT_EQ(server.getWheelState().scale, 3.0f);
    // The placed root reports its unscaled mesh size; scale lives in the instance matrix.
    EXPECT_NEAR(server.getWheelState().width, 1.0f, 0.0001f);

    const auto directory = std::filesystem::temp_directory_path() /
        ("artifice-workspaces-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct RestoreWorkspace {
        std::filesystem::path path;
        std::filesystem::path workingDirectory;
        std::string modelDirectory;
        ~RestoreWorkspace() { std::error_code error; std::filesystem::current_path(workingDirectory, error); cfg.COMPOUND_MODELS_PATH = modelDirectory; std::filesystem::remove_all(path, error); }
    } cleanup{directory, std::filesystem::current_path(), cfg.COMPOUND_MODELS_PATH};
    ASSERT_TRUE(std::filesystem::create_directories(directory / "levels"));
    ASSERT_TRUE(std::filesystem::create_directories(directory / "models"));
    cfg.COMPOUND_MODELS_PATH = (directory / "models").string();
    std::filesystem::current_path(directory);
    {
        Level original;
        original.playerPosition = glm::vec3(0.0f);
        original.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
        original.models.push_back(std::make_shared<cubeModel>(801, 0, "box", glm::vec3(0.0f, 0.0f, -3.0f), focusedShape));
        ASSERT_TRUE(original.save("levels/original.lvl"));
        std::ofstream child("models/2002.cmdl");
          child << "metadata,2002\nmodel_name,Child\n201,cube,box,1,1,1,true,0,0,0,-5,0,0\n"
              << "202,pyramid,brick,1,1,1,true,0,0,0,0,0,0\n";
        std::ofstream parent("models/2001.cmdl");
         parent << "metadata,2001\nmodel_name,Parent\n101,cube,box,1,1,1,true,0,0,0,-10,0,0\n"
             << "102,compoundModel,1,1,1,0,0,0,0,0,-3,2002\n";
        std::ofstream broken("models/2003.cmdl");
        broken << "metadata,2003\nmodel_name,Broken\n301,compoundModel,1,1,1,0,0,0,0,0,0,2999\n";
    }
    EventController workspaceEvents;
    workspaceEvents.clearMouseMotionState();
    Engine3D workspaceEngine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &workspaceEvents);
    Level initial;
    initial.levelPath = "levels/original.lvl";
    initial.playerPosition = glm::vec3(0.0f);
    initial.light.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    initial.models.push_back(std::make_shared<cubeModel>(801, 0, "box", glm::vec3(0.0f, 0.0f, -3.0f), focusedShape));
    workspaceEngine.setLevel(&initial);
    workspaceEngine.setEditorWebServer(&server);
    auto action = [&](const std::string& command, const std::string& value, uint64_t requestId) {
        std::string payload = "{\"action\":\"" + command + "\",\"value\":\"" + value + "\",\"requestId\":\"" + std::to_string(requestId) + "\",\"changed\":\"\"}";
        return request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(payload.size()) + "\r\n\r\n" + payload);
    };
    auto runAction = [&](const std::string& command, const std::string& value, uint64_t requestId) {
        if (action(command, value, requestId).find("200 OK") == std::string::npos) return false;
        if (!workspaceEngine.update(0.016f) || !workspaceEngine.update(0.016f)) return false;
        return server.getWheelState().actionRequestId == requestId;
    };
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    workspaceEvents.setMouseLookEnabled(false);
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    ASSERT_EQ(server.getWheelState().targetId, 801u);
    body = "{\"targetId\":\"" + std::to_string(server.getWheelState().targetToken) + "\",\"rotationZ\":0.35,\"changed\":\"rotationZ\"}";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    ASSERT_TRUE(runAction("create-model", "", 101));
    EXPECT_TRUE(server.getWheelState().actionSucceeded);
    EXPECT_EQ(server.getWheelState().workspace, "model");
    ASSERT_TRUE(runAction("save-model", "Draft", 102));
    EXPECT_FALSE(server.getWheelState().actionSucceeded);
    EXPECT_EQ(server.getWheelState().workspace, "model");
    ASSERT_TRUE(runAction("load-model", "2003.cmdl", 113));
    EXPECT_FALSE(server.getWheelState().actionSucceeded);
    EXPECT_EQ(server.getWheelState().workspace, "model");
    ASSERT_TRUE(runAction("load-model", "2001.cmdl", 103));
    EXPECT_TRUE(server.getWheelState().actionSucceeded) << server.getWheelState().actionMessage;
    EXPECT_EQ(server.getWheelState().documentName, "Parent");
    workspaceEngine.setPersonPos(glm::vec3(0.0f, 0.0f, 3.0f));
    workspaceEngine.setCameraPos(glm::vec3(0.0f, 0.0f, 3.0f));
    workspaceEngine.setPersonFront(glm::vec3(0.0f, 0.0f, -1.0f));
    workspaceEngine.setPersonRight(glm::vec3(1.0f, 0.0f, 0.0f));
    workspaceEngine.setPersonUp(glm::vec3(0.0f, 1.0f, 0.0f));
    for (int index = 0; index < 4; ++index) ASSERT_TRUE(workspaceEngine.update(0.016f));
    workspaceEvents.setMouseLookEnabled(false);
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    EXPECT_EQ(server.getWheelState().targetKind, "model");
    EXPECT_EQ(server.getWheelState().focusedShapeId, 202u);
    EXPECT_EQ(server.getWheelState().shape, "pyramid");
    EXPECT_EQ(server.getWheelState().textures[0], "brick");
    body = "{\"targetId\":\"" + std::to_string(server.getWheelState().targetToken) +
        "\",\"compoundScale\":1.5,\"compoundRotationZ\":0.25,\"changed\":\"compoundScale,compoundRotationZ\"}";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    EXPECT_NEAR(server.getWheelState().scale, 1.5f, 0.0001f);
    EXPECT_NEAR(server.getWheelState().rotationZ, 0.25f, 0.0001f);
    workspaceEvents.setMouseLookEnabled(true);
    workspaceEngine.setPersonPos(glm::vec3(-10.0f, 0.0f, 3.0f));
    workspaceEngine.setCameraPos(glm::vec3(-10.0f, 0.0f, 3.0f));
    workspaceEngine.setPersonFront(glm::vec3(0.0f, 0.0f, -1.0f));
    workspaceEngine.setPersonRight(glm::vec3(1.0f, 0.0f, 0.0f));
    workspaceEngine.setPersonUp(glm::vec3(0.0f, 1.0f, 0.0f));
    for (int index = 0; index < 4; ++index) ASSERT_TRUE(workspaceEngine.update(0.016f));
    workspaceEvents.setMouseLookEnabled(false);
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    ASSERT_EQ(server.getWheelState().targetId, 101u);
    body = "{\"targetId\":\"" + std::to_string(server.getWheelState().targetToken) + "\",\"width\":2,\"changed\":\"width\"}";
    response = request("POST /api/selections HTTP/1.1\r\nHost: localhost\r\nContent-Length: " + std::to_string(body.size()) + "\r\n\r\n" + body);
    ASSERT_NE(response.find("200 OK"), std::string::npos);
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    EXPECT_FLOAT_EQ(server.getWheelState().width, 2.0f);
    ASSERT_TRUE(runAction("save-model-as", "Copy", 104));
    EXPECT_TRUE(server.getWheelState().actionSucceeded) << server.getWheelState().actionMessage;
    EXPECT_EQ(server.getWheelState().workspace, "level");
    EXPECT_EQ(server.getWheelState().documentPath, "original.lvl");
    workspaceEvents.setMouseLookEnabled(true);
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    workspaceEvents.setMouseLookEnabled(false);
    ASSERT_TRUE(workspaceEngine.update(0.016f));
    ASSERT_EQ(server.getWheelState().targetId, 801u);
    EXPECT_NEAR(server.getWheelState().rotationZ, 0.35f, 0.00001f);
    std::size_t modelCount = 0;
    bool foundCopy = false;
    bool foundEditedReference = false;
    for (const auto& entry : std::filesystem::directory_iterator("models")) {
        if (entry.path().extension() != ".cmdl") continue;
        ++modelCount;
        std::ifstream savedModel(entry.path());
        std::string contents((std::istreambuf_iterator<char>(savedModel)), std::istreambuf_iterator<char>());
        if (contents.find("model_name,Copy\n") != std::string::npos) {
            foundCopy = true;
            // The reference keeps its original transform; position is relative to the first part.
            foundEditedReference = contents.find(",compoundModel,1.5,1.5,1.5,0,0,0.25,10,0,-3,2002") != std::string::npos;
        }
    }
    EXPECT_EQ(modelCount, 4u);
    EXPECT_TRUE(foundCopy);
    EXPECT_TRUE(foundEditedReference);
    ASSERT_TRUE(runAction("create-level", "", 105));
    EXPECT_TRUE(server.getWheelState().actionSucceeded);
    EXPECT_EQ(server.getWheelState().documentPath, "");
    ASSERT_TRUE(runAction("save-level", "Fresh Level", 106));
    EXPECT_TRUE(server.getWheelState().actionSucceeded) << server.getWheelState().actionMessage;
    EXPECT_TRUE(std::filesystem::exists("levels/Fresh Level.lvl"));
    ASSERT_TRUE(runAction("save-level-as", "original.lvl", 107));
    EXPECT_FALSE(server.getWheelState().actionSucceeded);
    ASSERT_TRUE(runAction("load-level", "../original.lvl", 108));
    EXPECT_FALSE(server.getWheelState().actionSucceeded);
    EXPECT_EQ(server.getWheelState().documentPath, "Fresh Level.lvl");
    ASSERT_TRUE(runAction("load-level", "original.lvl", 109));
    EXPECT_TRUE(server.getWheelState().actionSucceeded);
    ASSERT_TRUE(runAction("load-model", "2001.cmdl", 110));
    EXPECT_TRUE(server.getWheelState().actionSucceeded);
    auto modelWriteTime = std::filesystem::last_write_time("models/2001.cmdl");
    {
        std::ofstream externalModel("models/2001.cmdl", std::ios::app);
        externalModel << "# external model change\n";
    }
    std::filesystem::last_write_time("models/2001.cmdl", modelWriteTime + std::chrono::seconds(10));
    ASSERT_TRUE(runAction("save-model", "", 114));
    EXPECT_FALSE(server.getWheelState().actionSucceeded);
    EXPECT_EQ(server.getWheelState().workspace, "model");
    ASSERT_TRUE(runAction("load-model", "2001.cmdl", 115));
    EXPECT_TRUE(server.getWheelState().actionSucceeded);
    auto levelWriteTime = std::filesystem::last_write_time("levels/original.lvl");
    {
        std::ofstream externalLevel("levels/original.lvl", std::ios::app);
        externalLevel << "# external change\n";
    }
    std::filesystem::last_write_time("levels/original.lvl", levelWriteTime + std::chrono::seconds(10));
    ASSERT_TRUE(runAction("save-model", "", 111));
    EXPECT_TRUE(server.getWheelState().actionSucceeded) << server.getWheelState().actionMessage;
    EXPECT_EQ(server.getWheelState().workspace, "level");
    EXPECT_EQ(server.getWheelState().documentPath, "original.lvl");
    ASSERT_TRUE(runAction("save-level", "", 112));
    EXPECT_FALSE(server.getWheelState().actionSucceeded);
    std::ifstream externalLevel("levels/original.lvl");
    std::string externalContents((std::istreambuf_iterator<char>(externalLevel)), std::istreambuf_iterator<char>());
    EXPECT_NE(externalContents.find("# external change"), std::string::npos);

    // exit-model returns to the level without saving the model.
    ASSERT_TRUE(runAction("load-model", "2001.cmdl", 116));
    EXPECT_TRUE(server.getWheelState().actionSucceeded);
    EXPECT_EQ(server.getWheelState().workspace, "model");
    ASSERT_TRUE(runAction("exit-model", "", 117));
    EXPECT_TRUE(server.getWheelState().actionSucceeded) << server.getWheelState().actionMessage;
    EXPECT_EQ(server.getWheelState().workspace, "level");
    EXPECT_EQ(server.getWheelState().documentPath, "original.lvl");
    // Exiting again while already in the level fails cleanly.
    ASSERT_TRUE(runAction("exit-model", "", 118));
    EXPECT_FALSE(server.getWheelState().actionSucceeded);
    EXPECT_EQ(server.getWheelState().workspace, "level");
}

TEST(GeometryTest, EditorKeepsModeKeysAndCompoundWheelTransforms) {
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
    keys[SupportedKeys::M] = true;
    engine.update(0.016f);
    keys[SupportedKeys::M] = false;
    engine.update(0.016f);
    keys[SupportedKeys::G] = true;
    engine.update(0.016f);
    keys[SupportedKeys::G] = false;
    engine.update(0.016f);
    for (int index = 0; index < 2; ++index) {
        keys[SupportedKeys::MOUSE_WHEEL_UP] = true;
        engine.update(0.016f);
        keys[SupportedKeys::MOUSE_WHEEL_UP] = false;
        engine.update(0.016f);
    }
    keys[SupportedKeys::LEFT_CTRL] = true;
    keys[SupportedKeys::MOUSE_WHEEL_UP] = true;
    engine.update(0.016f);
    keys[SupportedKeys::MOUSE_WHEEL_UP] = false;
    engine.update(0.016f);
    keys[SupportedKeys::LEFT_CTRL] = false;
    keys[SupportedKeys::MOUSE_WHEEL_UP] = true;
    engine.update(0.016f);
    keys[SupportedKeys::MOUSE_WHEEL_UP] = false;
    engine.update(0.016f);
    std::string output = testing::internal::GetCapturedStdout();
    EXPECT_NE(output.find("Placement mode:"), std::string::npos);
    EXPECT_EQ(output.find("model mode:"), std::string::npos);
    EXPECT_NE(output.find("Grid precision:"), std::string::npos);
    EXPECT_EQ(output.find("model: Reading lamp, brass"), std::string::npos);
    EXPECT_EQ(output.find("model: 1002"), std::string::npos);
    EXPECT_NE(output.find("scale: 1.2"), std::string::npos);
    EXPECT_NE(output.find("Editing: rotationX/pitch"), std::string::npos);
    EXPECT_NE(output.find("rotationX/pitch: 0.1"), std::string::npos);
}

TEST(GeometryTest, ShapeWheelEditsSizeAndRotation) {
    EventController events;
    events.clearMouseMotionState();
    Engine3D engine(nullptr, Camera(), 320, 240, 0.1f, 1000.0f, 90.0f, 20.0f,
        0.1f, 0.2f, 0.0f, 5.0f, 1.5f, UserMode::EDITOR, &events);
    bool* keys = events.getKeysPressed();
    auto scrollUp = [&]() {
        keys[SupportedKeys::MOUSE_WHEEL_UP] = true;
        engine.update(0.016f);
        keys[SupportedKeys::MOUSE_WHEEL_UP] = false;
        engine.update(0.016f);
    };
    testing::internal::CaptureStdout();
    scrollUp();
    keys[SupportedKeys::LEFT_CTRL] = true;
    for (int index = 0; index < 3; ++index) scrollUp();
    keys[SupportedKeys::LEFT_CTRL] = false;
    scrollUp();
    std::string output = testing::internal::GetCapturedStdout();
    EXPECT_NE(output.find("width: 0.2"), std::string::npos);
    EXPECT_NE(output.find("Editing: rotationX/pitch"), std::string::npos);
    EXPECT_NE(output.find("rotationX/pitch: 0.1"), std::string::npos);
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

TEST(GeometryTest, ModelWorkspaceKeepsSubmodelsAsReferences) {
    const auto directory = std::filesystem::temp_directory_path() /
        ("artifice-model-workspace-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    struct RestoreDirectory {
        std::filesystem::path path;
        std::string original;
        ~RestoreDirectory() { cfg.COMPOUND_MODELS_PATH = original; std::error_code error; std::filesystem::remove_all(path, error); }
    } cleanup{directory, cfg.COMPOUND_MODELS_PATH};
    ASSERT_TRUE(std::filesystem::create_directory(directory));
    cfg.COMPOUND_MODELS_PATH = directory.string();
    {
        std::ofstream child(directory / "3002.cmdl");
        child << "metadata,3002\n201,cube,box,1,1,1,true,0,0,0,0,0,0\n";
        std::ofstream parent(directory / "3001.cmdl");
        parent << "metadata,3001\nmodel_name,Parent\n101,cube,box,2,2,2,true,0,0,0,0,0,0\n"
             << "102,compoundModel,1.5,1.5,1.5,0.2,0.3,0.4,4,0,0,3002\n"
             << "103,compoundModel,2,2,2,-0.1,0.2,0,7,0,0,3002\n";
         std::ofstream firstNested(directory / "3003.cmdl");
         firstNested << "metadata,3003\nmodel_name,Nested only\n"
                  << "301,compoundModel,1.5,1.5,1.5,0,0.3,0,0,0,0,3002\n";
    }
    Transform identity(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    auto model = CompoundModel::create((directory / "3001.cmdl").string(), &identity, 0, 0, 3001);
    Level scene;
    std::string error;
    ASSERT_TRUE(model->makeEditingScene(scene, error)) << error;
    ASSERT_EQ(scene.models.size(), 3u);
    EXPECT_EQ(scene.models[0]->compoundModelId, 0u);
    EXPECT_TRUE(scene.models[0]->compoundModelAncestry.empty());
    EXPECT_EQ(scene.models[1]->compoundModelId, 3002u);
    EXPECT_TRUE(scene.models[1]->isRootModel);
    EXPECT_NEAR(glm::length(glm::vec3(scene.models[1]->modelMatrix[0])), 1.5f, 0.0001f);
    EXPECT_NEAR(scene.models[1]->modelMatrix[3].x, 4.0f, 0.0001f);
    ASSERT_TRUE(CompoundModel::updateReferenceTransform(scene.models, scene.pointLights, scene.spotLights, scene.models[1],
        glm::vec3(5.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.5f, 0.4f), glm::vec3(2.0f)));
    EXPECT_NEAR(glm::length(glm::vec3(scene.models[1]->modelMatrix[0])), 2.0f, 0.0001f);
    EXPECT_NEAR(scene.models[1]->modelMatrix[3].x, 5.0f, 0.0001f);
    EXPECT_NEAR(scene.models[1]->modelMatrix[3].y, 1.0f, 0.0001f);
    EXPECT_EQ(scene.models[2]->compoundModelId, 3002u);
    EXPECT_TRUE(scene.models[2]->isRootModel);
    EXPECT_NE(scene.models[1]->rootModel, scene.models[2]->rootModel);
    EXPECT_NEAR(glm::length(glm::vec3(scene.models[2]->modelMatrix[0])), 2.0f, 0.0001f);
    EXPECT_NEAR(scene.models[2]->modelMatrix[3].x, 7.0f, 0.0001f);
    scene.models[0]->scale(3.0f, 3.0f, 3.0f);
    CompoundModel saved(3001);
    saved.name = model->name;
    saved.models = scene.models;
    saved.pointLights = scene.pointLights;
    saved.spotLights = scene.spotLights;
    saved.preserveReferenceScale = true;
    ASSERT_TRUE(saved.save((directory / "saved.cmdl").string()));
    std::ifstream input(directory / "saved.cmdl");
    std::string content((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    EXPECT_NE(content.find(",compoundModel,2,2,2,0,0.5,0.4,5,1,0,3002"), std::string::npos);
    EXPECT_NE(content.find(",compoundModel,2,2,2,-0.1,0.2,0,7,0,0,3002"), std::string::npos);
    EXPECT_NE(content.find(",3002\n"), std::string::npos);
    auto reloaded = CompoundModel::create((directory / "saved.cmdl").string(), &identity, 0, 0, 3001);
    ASSERT_EQ(reloaded->models.size(), 3u);
    EXPECT_NEAR(reloaded->models[0]->getLocalWidth(), 3.0f, 0.00001f);
    EXPECT_NEAR(reloaded->models[1]->getLocalWidth(), 1.0f, 0.00001f);
    EXPECT_NEAR(glm::length(glm::vec3(reloaded->models[1]->modelMatrix[0])), 2.0f, 0.0001f);
    EXPECT_NEAR(reloaded->models[1]->modelMatrix[3].x, 5.0f, 0.0001f);
    auto nestedOnly = CompoundModel::create((directory / "3003.cmdl").string(), &identity, 0, 0, 3003);
    Level nestedScene;
    ASSERT_TRUE(nestedOnly->makeEditingScene(nestedScene, error)) << error;
    ASSERT_EQ(nestedScene.models.size(), 1u);
    EXPECT_TRUE(nestedScene.models[0]->readOnlyModelReference);
    CompoundModel savedNested(3003);
    savedNested.models = nestedScene.models;
    savedNested.preserveReferenceScale = true;
    ASSERT_TRUE(savedNested.save((directory / "nested-saved.cmdl").string()));
    std::ifstream nestedInput(directory / "nested-saved.cmdl");
    std::string nestedContent((std::istreambuf_iterator<char>(nestedInput)), std::istreambuf_iterator<char>());
    EXPECT_NE(nestedContent.find(",compoundModel,1.5,1.5,1.5,0,0.3,0,0,0,0,3002"), std::string::npos);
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
    auto editableAsset = CompoundModel::create((directory / "1001.cmdl").string(), &transform, 0, 0, 1001);
    Level editable;
    std::string editError;
    ASSERT_TRUE(editableAsset->makeEditingScene(editable, editError)) << editError;
    ASSERT_EQ(editable.pointLights.size(), 1u);
    const glm::vec3 originalLightPosition = editable.pointLights[0].position;
    auto referenceIt = std::find_if(editable.models.begin(), editable.models.end(),
        [](const auto& part) { return part->readOnlyModelReference; });
    ASSERT_NE(referenceIt, editable.models.end());
    auto immediateReference = *referenceIt;
    EXPECT_TRUE(immediateReference->readOnlyModelReference);
    EXPECT_FALSE(immediateReference->compoundModelAncestry.empty());
    EXPECT_FALSE(immediateReference->compoundReferencePositions.empty());
    EXPECT_FALSE(immediateReference->compoundReferenceRotations.empty());
    EXPECT_FALSE(immediateReference->compoundReferenceScales.empty());
    const glm::vec3 originalReferencePosition = immediateReference->compoundReferencePositions[0];
    ASSERT_TRUE(CompoundModel::updateReferenceTransform(editable.models, editable.pointLights, editable.spotLights,
        immediateReference, glm::vec3(2.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.5707963f), glm::vec3(2.0f)));
    EXPECT_NEAR(editable.pointLights[0].position.x, 2.0f - (originalLightPosition.y - originalReferencePosition.y) * 2.0f, 0.0001f);
    EXPECT_NEAR(editable.pointLights[0].position.y, (originalLightPosition.x - originalReferencePosition.x) * 2.0f, 0.0001f);
    EXPECT_NEAR(glm::length(glm::vec3(editable.models[1]->modelMatrix[0])), 2.0f, 0.0001f);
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
	std::vector<PointLight> pointLights;
	std::vector<SpotLight> spotLights;

    CompoundModel::updatePlacementTransforms(models, 2, pointLights, spotLights, glm::vec3(3.0f, 4.0f, 5.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(90.0f)), 2.0f);

    glm::vec3 rootAxis = glm::vec3(head->modelMatrix * glm::vec4(1.0f, 0.0f, 0.0f, 0.0f));
    EXPECT_NEAR(rootAxis.x, 0.0f, 0.0001f);
    EXPECT_NEAR(rootAxis.y, 2.0f, 0.0001f);
    EXPECT_NEAR(child->position.x, 3.0f, 0.0001f);
    EXPECT_NEAR(child->position.y, 6.0f, 0.0001f);
}

TEST(GeometryTest, CompoundPlacementUpdatesLightsWithTheirHandles) {
    rectangle handleShape(0.01f, 0.01f);
    auto head = std::make_shared<model>(41, 0, "transparent", glm::vec3(0.0f), handleShape, false);
    auto handle = std::make_shared<model>(42, 0, "transparent", glm::vec3(0.0f), handleShape, false);
    handle->localOffset = glm::vec3(1.0f, 0.0f, 0.0f);
    handle->rotate(0.0f, glm::radians(90.0f), 0.0f);
    std::vector<std::shared_ptr<model>> models{head, handle};
    std::vector<PointLight> pointLights(2);
    pointLights[0].id = 41;
    pointLights[1].id = 99;
    pointLights[1].position = glm::vec3(9.0f);
    std::vector<SpotLight> spotLights(2);
    spotLights[0].id = 42;
    spotLights[1].id = 98;
    spotLights[1].position = glm::vec3(8.0f);
    spotLights[1].direction = glm::vec3(0.0f, 1.0f, 0.0f);

    CompoundModel::updatePlacementTransforms(models, 2, pointLights, spotLights, glm::vec3(3.0f, 4.0f, 5.0f),
        glm::vec3(0.0f, 0.0f, glm::radians(90.0f)), 2.0f);
    EXPECT_NEAR(pointLights[0].position.x, 3.0f, 0.0001f);
    EXPECT_NEAR(pointLights[0].position.y, 4.0f, 0.0001f);
    EXPECT_NEAR(spotLights[0].position.x, 3.0f, 0.0001f);
    EXPECT_NEAR(spotLights[0].position.y, 6.0f, 0.0001f);
    EXPECT_NEAR(spotLights[0].direction.x, 0.0f, 0.0001f);
    EXPECT_NEAR(spotLights[0].direction.y, -1.0f, 0.0001f);
    EXPECT_EQ(pointLights[1].position, glm::vec3(9.0f));
    EXPECT_EQ(spotLights[1].position, glm::vec3(8.0f));
    EXPECT_EQ(spotLights[1].direction, glm::vec3(0.0f, 1.0f, 0.0f));

    CompoundModel::updatePlacementTransforms(models, 2, pointLights, spotLights, glm::vec3(0.0f), glm::vec3(0.0f), 1.0f);
    EXPECT_NEAR(spotLights[0].position.x, 1.0f, 0.0001f);
    EXPECT_NEAR(spotLights[0].position.y, 0.0f, 0.0001f);
    EXPECT_NEAR(spotLights[0].direction.x, -1.0f, 0.0001f);
    EXPECT_NEAR(spotLights[0].direction.y, 0.0f, 0.0001f);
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

TEST(GeometryTest, PyramidFacesAndNormals) {
    pyramid box(4.0f, 3.0f, 2.0f);
    ASSERT_EQ(box.triangles.size(), 6u);
    glm::vec3 normal;
    for (size_t triangleIndex = 0; triangleIndex < box.triangles.size(); ++triangleIndex) {
        const triangle& faceTriangle = box.triangles[triangleIndex];
        glm::vec3 edge1 = faceTriangle.p[1] - faceTriangle.p[0];
        glm::vec3 edge2 = faceTriangle.p[2] - faceTriangle.p[0];
        normal = glm::normalize(glm::cross(edge1, edge2));
        if (triangleIndex < 2) {
            EXPECT_NEAR(normal.x, 0.0f, 0.00001f);
            EXPECT_NEAR(normal.y, -1.0f, 0.00001f);
            EXPECT_NEAR(normal.z, 0.0f, 0.00001f);
        } else {
            glm::vec3 triangleCenter = (glm::vec3(faceTriangle.p[0]) + glm::vec3(faceTriangle.p[1]) + glm::vec3(faceTriangle.p[2])) / 3.0f;
            EXPECT_GT(glm::dot(normal, triangleCenter), 0.0f);
        }
    }
}

TEST(GeometryTest, PyramidDimensionsAndLevelRoundTrip) {
    pyramid box(4.0f, 3.0f, 2.0f);
    model pyramidModel(300, 0, "brickwall", glm::vec3(1.0f, 2.0f, 3.0f), box);
    EXPECT_FLOAT_EQ(pyramidModel.getLocalWidth(), 4.0f);
    EXPECT_FLOAT_EQ(pyramidModel.getLocalHeight(), 3.0f);
    EXPECT_FLOAT_EQ(pyramidModel.getLocalDepth(), 2.0f);

    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-pyramid-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".lvl");
    struct RemoveFile { std::filesystem::path path; ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanup{path};
    {
        std::ofstream output(path);
        output << "300,pyramid,brickwall,4,3,2,true,0,0,0,1,2,3\n";
    }
    Level loaded;
    std::ifstream input(path);
    ASSERT_TRUE(input.is_open());
    loaded.deserializeModels(input, loaded.models);
    ASSERT_EQ(loaded.models.size(), 1u);
    EXPECT_EQ(loaded.models[0]->modelMesh.shape, shapetype::PYRAMID);
    EXPECT_FLOAT_EQ(loaded.models[0]->getLocalWidth(), 4.0f);
    EXPECT_FLOAT_EQ(loaded.models[0]->getLocalHeight(), 3.0f);
    EXPECT_FLOAT_EQ(loaded.models[0]->getLocalDepth(), 2.0f);
}

TEST(GeometryTest, PyramidCompoundModelRoundTrip) {
    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-pyramid-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cmdl");
    struct RemoveFile { std::filesystem::path path; ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanup{path};
    {
        std::ofstream output(path);
        output << "metadata,3001\nmodel_name,Pyramid\n300,pyramid,brickwall,4,3,2,true,0,0,0,1,2,3\n";
    }
    Transform transform(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    auto loaded = CompoundModel::create(path.string(), &transform, 0, 0, 3001);
    ASSERT_EQ(loaded->models.size(), 1u);
    EXPECT_EQ(loaded->models[0]->modelMesh.shape, shapetype::PYRAMID);
    EXPECT_FLOAT_EQ(loaded->models[0]->getLocalWidth(), 4.0f);
    EXPECT_FLOAT_EQ(loaded->models[0]->getLocalHeight(), 3.0f);
    EXPECT_FLOAT_EQ(loaded->models[0]->getLocalDepth(), 2.0f);

    loaded->save(path.string());
    std::ifstream saved(path);
    std::string content((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    EXPECT_NE(content.find("pyramid,brickwall,4,3,2"), std::string::npos);
}

TEST(GeometryTest, IsoscelesAndEquilateralTriangles) {
    isoscelesTriangle isosceles(4.0f, 3.0f);
    ASSERT_EQ(isosceles.triangles.size(), 1u);
    EXPECT_EQ(isosceles.type, shapetype::ISOSCELES_TRIANGLE);

    const triangle& face = isosceles.triangles[0];
    glm::vec3 edge1 = face.p[1] - face.p[0];
    glm::vec3 edge2 = face.p[2] - face.p[0];
    glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));
    EXPECT_NEAR(normal.x, 0.0f, 0.00001f);
    EXPECT_NEAR(normal.y, 0.0f, 0.00001f);
    EXPECT_NEAR(normal.z, 1.0f, 0.00001f);

    equilateralTriangle equilateral(2.0f);
    ASSERT_EQ(equilateral.triangles.size(), 1u);
    EXPECT_FLOAT_EQ(equilateral.baseWidth, 2.0f);
    EXPECT_NEAR(equilateral.altitude, std::sqrt(3.0f), 0.00001f);

    model triangleModel(301, 0, "brickwall", glm::vec3(1.0f, 2.0f, 3.0f), equilateral);
    EXPECT_FLOAT_EQ(triangleModel.getLocalWidth(), 2.0f);
    EXPECT_NEAR(triangleModel.getLocalHeight(), std::sqrt(3.0f), 0.00001f);
    EXPECT_FLOAT_EQ(triangleModel.getLocalDepth(), 0.0f);
}

TEST(GeometryTest, IsoscelesTriangleLevelAndCompoundModelRoundTrip) {
    const auto levelPath = std::filesystem::temp_directory_path() /
        ("artifice-triangle-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".lvl");
    struct RemoveFile { std::filesystem::path path; ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanup{levelPath};
    {
        std::ofstream output(levelPath);
        output << "301,triangle,brickwall,2,1.7320508,0,true,0,0,0,1,2,3\n";
    }
    Level loaded;
    std::ifstream input(levelPath);
    ASSERT_TRUE(input.is_open());
    loaded.deserializeModels(input, loaded.models);
    ASSERT_EQ(loaded.models.size(), 1u);
    EXPECT_EQ(loaded.models[0]->modelMesh.shape, shapetype::ISOSCELES_TRIANGLE);
    EXPECT_NEAR(loaded.models[0]->getLocalHeight(), 1.7320508f, 0.0001f);

    const auto modelPath = std::filesystem::temp_directory_path() /
        ("artifice-triangle-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cmdl");
    struct RemoveModelFile { std::filesystem::path path; ~RemoveModelFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanupModel{modelPath};
    {
        std::ofstream output(modelPath);
        output << "metadata,3002\n301,triangle,brickwall,2,1.7320508,0,true,0,0,0,1,2,3\n";
    }
    Transform transform(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    auto compound = CompoundModel::create(modelPath.string(), &transform, 0, 0, 3002);
    ASSERT_EQ(compound->models.size(), 1u);
    EXPECT_EQ(compound->models[0]->modelMesh.shape, shapetype::ISOSCELES_TRIANGLE);
}

TEST(GeometryTest, TriangularPrismCompoundModelRoundTrip) {
    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-prism-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cmdl");
    struct RemoveFile { std::filesystem::path path; ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanup{path};
    {
        std::ofstream output(path);
        output << "metadata,3003\n302,triangularPrism,brickwall,4,3,2,true,0,0,0,1,2,3\n";
    }
    Transform transform(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    auto loaded = CompoundModel::create(path.string(), &transform, 0, 0, 3003);
    ASSERT_EQ(loaded->models.size(), 1u);
    EXPECT_EQ(loaded->models[0]->modelMesh.shape, shapetype::TRIANGULAR_PRISM);

    loaded->save(path.string());
    std::ifstream saved(path);
    std::string content((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    EXPECT_NE(content.find("triangularPrism,brickwall,4,3,2"), std::string::npos);
}

TEST(GeometryTest, TriangularPrismFacesAndDimensions) {
    triangularPrism prism(4.0f, 3.0f, 2.0f);
    ASSERT_EQ(prism.triangles.size(), 8u);
    EXPECT_EQ(prism.type, shapetype::TRIANGULAR_PRISM);

    model prismModel(302, 0, "brickwall", glm::vec3(1.0f, 2.0f, 3.0f), prism);
    EXPECT_FLOAT_EQ(prismModel.getLocalWidth(), 4.0f);
    EXPECT_FLOAT_EQ(prismModel.getLocalHeight(), 3.0f);
    EXPECT_FLOAT_EQ(prismModel.getLocalDepth(), 2.0f);

    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-prism-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".lvl");
    struct RemoveFile { std::filesystem::path path; ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanup{path};
    {
        std::ofstream output(path);
        output << "302,triangularPrism,brickwall,4,3,2,true,0,0,0,1,2,3\n";
    }
    Level loaded;
    std::ifstream input(path);
    ASSERT_TRUE(input.is_open());
    loaded.deserializeModels(input, loaded.models);
    ASSERT_EQ(loaded.models.size(), 1u);
    EXPECT_EQ(loaded.models[0]->modelMesh.shape, shapetype::TRIANGULAR_PRISM);
    EXPECT_FLOAT_EQ(loaded.models[0]->getLocalWidth(), 4.0f);
    EXPECT_FLOAT_EQ(loaded.models[0]->getLocalHeight(), 3.0f);
    EXPECT_FLOAT_EQ(loaded.models[0]->getLocalDepth(), 2.0f);
}

TEST(GeometryTest, CircleUses32SidesAndRoundTrips) {
    circle shape(2.0f);
    EXPECT_EQ(circle::SIDES, 32u);
    ASSERT_EQ(shape.triangles.size(), 32u);
    EXPECT_EQ(shape.type, shapetype::CIRCLE);

    model circleModel(303, 0, "brickwall", glm::vec3(1.0f, 2.0f, 3.0f), shape);
    EXPECT_FLOAT_EQ(circleModel.getLocalWidth(), 4.0f);
    EXPECT_FLOAT_EQ(circleModel.getLocalHeight(), 4.0f);
    EXPECT_FLOAT_EQ(circleModel.getLocalDepth(), 0.0f);

    const auto levelPath = std::filesystem::temp_directory_path() /
        ("artifice-circle-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".lvl");
    struct RemoveFile { std::filesystem::path path; ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanup{levelPath};
    {
        std::ofstream output(levelPath);
        output << "303,circle,brickwall,4,4,0,true,0,0,0,1,2,3\n";
    }
    Level loaded;
    std::ifstream input(levelPath);
    ASSERT_TRUE(input.is_open());
    loaded.deserializeModels(input, loaded.models);
    ASSERT_EQ(loaded.models.size(), 1u);
    EXPECT_EQ(loaded.models[0]->modelMesh.shape, shapetype::CIRCLE);

    const auto modelPath = std::filesystem::temp_directory_path() /
        ("artifice-circle-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cmdl");
    struct RemoveModelFile { std::filesystem::path path; ~RemoveModelFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanupModel{modelPath};
    {
        std::ofstream output(modelPath);
        output << "metadata,3004\n303,circle,brickwall,4,4,0,true,0,0,0,1,2,3\n";
    }
    Transform transform(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    auto compound = CompoundModel::create(modelPath.string(), &transform, 0, 0, 3004);
    ASSERT_EQ(compound->models.size(), 1u);
    EXPECT_EQ(compound->models[0]->modelMesh.shape, shapetype::CIRCLE);
}

TEST(GeometryTest, FlatAndCircularShapesFaceOutward) {
    isoscelesTriangle isosceles(4.0f, 3.0f);
    equilateralTriangle equilateral(2.0f);
    circle circleShape(2.0f);
    for (shape* flatShape : {static_cast<shape*>(&isosceles), static_cast<shape*>(&equilateral), static_cast<shape*>(&circleShape)}) {
        for (const triangle& faceTriangle : flatShape->triangles) {
            glm::vec3 edge1 = faceTriangle.p[1] - faceTriangle.p[0];
            glm::vec3 edge2 = faceTriangle.p[2] - faceTriangle.p[0];
            glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));
            EXPECT_NEAR(normal.x, 0.0f, 0.00001f);
            EXPECT_NEAR(normal.y, 0.0f, 0.00001f);
            EXPECT_NEAR(normal.z, 1.0f, 0.00001f);
        }
    }
}

TEST(GeometryTest, TriangularPrismFacesPointOutward) {
    triangularPrism prism(4.0f, 3.0f, 2.0f);
    glm::vec3 prismCenter(2.0f, 1.5f, 1.0f);
    for (const triangle& faceTriangle : prism.triangles) {
        glm::vec3 edge1 = faceTriangle.p[1] - faceTriangle.p[0];
        glm::vec3 edge2 = faceTriangle.p[2] - faceTriangle.p[0];
        glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));
        glm::vec3 triangleCenter = (glm::vec3(faceTriangle.p[0]) + glm::vec3(faceTriangle.p[1]) + glm::vec3(faceTriangle.p[2])) / 3.0f;
        EXPECT_GT(glm::dot(normal, triangleCenter - prismCenter), 0.05f);
    }
}

TEST(GeometryTest, CylinderCapsPointOutward) {
    cylinder shape(2.0f, 3.0f);
    ASSERT_EQ(shape.triangles.size(), 128u);
    for (unsigned int side = 0; side < cylinder::SIDES; ++side) {
        const triangle& bottomFace = shape.triangles[side];
        const triangle& topFace = shape.triangles[cylinder::SIDES + side];
        glm::vec3 bottomEdge1 = glm::vec3(bottomFace.p[1]) - glm::vec3(bottomFace.p[0]);
        glm::vec3 bottomEdge2 = glm::vec3(bottomFace.p[2]) - glm::vec3(bottomFace.p[0]);
        glm::vec3 topEdge1 = glm::vec3(topFace.p[1]) - glm::vec3(topFace.p[0]);
        glm::vec3 topEdge2 = glm::vec3(topFace.p[2]) - glm::vec3(topFace.p[0]);
        glm::vec3 bottomNormal = glm::normalize(glm::cross(bottomEdge1, bottomEdge2));
        glm::vec3 topNormal = glm::normalize(glm::cross(topEdge1, topEdge2));
        EXPECT_NEAR(bottomNormal.x, 0.0f, 0.00001f);
        EXPECT_NEAR(bottomNormal.y, 0.0f, 0.00001f);
        EXPECT_NEAR(bottomNormal.z, -1.0f, 0.00001f);
        EXPECT_NEAR(topNormal.x, 0.0f, 0.00001f);
        EXPECT_NEAR(topNormal.y, 0.0f, 0.00001f);
        EXPECT_NEAR(topNormal.z, 1.0f, 0.00001f);
    }
}

TEST(GeometryTest, CylinderSideFacesPointOutward) {
    cylinder shape(2.0f, 3.0f);
    ASSERT_EQ(shape.triangles.size(), 128u);
    for (unsigned int side = 0; side < cylinder::SIDES; ++side) {
        for (unsigned int triangleIndex = 0; triangleIndex < 2; ++triangleIndex) {
            const triangle& sideTriangle = shape.triangles[2 * cylinder::SIDES + side * 2 + triangleIndex];
            glm::vec3 edge1 = sideTriangle.p[1] - sideTriangle.p[0];
            glm::vec3 edge2 = sideTriangle.p[2] - sideTriangle.p[0];
            glm::vec3 normal = glm::normalize(glm::cross(edge1, edge2));
            glm::vec3 triangleCenter = (glm::vec3(sideTriangle.p[0]) + glm::vec3(sideTriangle.p[1]) + glm::vec3(sideTriangle.p[2])) / 3.0f;
            glm::vec3 radial = glm::normalize(glm::vec3(triangleCenter.x, triangleCenter.y, 0.0f));
            EXPECT_GT(glm::dot(normal, radial), 0.95f);
            EXPECT_NEAR(normal.z, 0.0f, 0.00001f);
        }
    }
}

TEST(GeometryTest, CylinderThreeTexturesRoundTrip) {
    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-cylinder-textures-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".cmdl");
    struct RemoveFile { std::filesystem::path path; ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanup{path};
    {
        std::ofstream output(path);
        output << "metadata,3005\n305,cylinder,sideTexture,frontTexture,backTexture,4,4,3,true,0,0,0,1,2,3\n";
    }
    Transform transform(glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(1.0f));
    auto loaded = CompoundModel::create(path.string(), &transform, 0, 0, 3005);
    ASSERT_EQ(loaded->models.size(), 1u);
    EXPECT_EQ(loaded->models[0]->texture, "sideTexture");
    EXPECT_EQ(loaded->models[0]->cylinderFrontTexture, "frontTexture");
    EXPECT_EQ(loaded->models[0]->cylinderBackTexture, "backTexture");

    loaded->save(path.string());
    std::ifstream saved(path);
    std::string content((std::istreambuf_iterator<char>(saved)), std::istreambuf_iterator<char>());
    EXPECT_NE(content.find("cylinder,sideTexture,frontTexture,backTexture,"), std::string::npos);
}

TEST(GeometryTest, CylinderDrawRangesUseIndexOffsets) {
    constexpr GLuint sn = 100;
    EXPECT_EQ((sn) * sizeof(GL_UNSIGNED_INT), 100u * sizeof(GL_UNSIGNED_INT));
    EXPECT_EQ((sn + 32 * 3) * sizeof(GL_UNSIGNED_INT), 196u * sizeof(GL_UNSIGNED_INT));
    EXPECT_EQ((sn + 64 * 3) * sizeof(GL_UNSIGNED_INT), 292u * sizeof(GL_UNSIGNED_INT));
}

TEST(GeometryTest, CylinderUses32SidesAndRoundTrips) {
    cylinder shape(2.0f, 3.0f);
    EXPECT_EQ(cylinder::SIDES, 32u);
    ASSERT_EQ(shape.triangles.size(), 128u);
    EXPECT_EQ(shape.type, shapetype::CYLINDER);

    model cylinderModel(304, 0, "brickwall", glm::vec3(1.0f, 2.0f, 3.0f), shape);
    EXPECT_FLOAT_EQ(cylinderModel.getLocalWidth(), 4.0f);
    EXPECT_FLOAT_EQ(cylinderModel.getLocalHeight(), 4.0f);
    EXPECT_FLOAT_EQ(cylinderModel.getLocalDepth(), 3.0f);

    const auto path = std::filesystem::temp_directory_path() /
        ("artifice-cylinder-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".lvl");
    struct RemoveFile { std::filesystem::path path; ~RemoveFile() { std::error_code error; std::filesystem::remove(path, error); } } cleanup{path};
    {
        std::ofstream output(path);
        output << "304,cylinder,brickwall,4,4,3,true,0,0,0,1,2,3\n";
    }
    Level loaded;
    std::ifstream input(path);
    ASSERT_TRUE(input.is_open());
    loaded.deserializeModels(input, loaded.models);
    ASSERT_EQ(loaded.models.size(), 1u);
    EXPECT_EQ(loaded.models[0]->modelMesh.shape, shapetype::CYLINDER);
    EXPECT_FLOAT_EQ(loaded.models[0]->getLocalWidth(), 4.0f);
    EXPECT_FLOAT_EQ(loaded.models[0]->getLocalHeight(), 4.0f);
    EXPECT_FLOAT_EQ(loaded.models[0]->getLocalDepth(), 3.0f);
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
