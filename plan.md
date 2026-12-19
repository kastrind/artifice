# Plan: Add Light Support to Compound Models

Support adding PointLights and SpotLights to Compound Models, recursive transformations for nested compound models, automatic light cleanup upon compound model deletion, and runtime dynamic adjustment of `NR_POINT_LIGHTS` and `NR_SPOT_LIGHTS` in shaders.

## Steps

### Phase 1: Compound Model Serialization & Parsing (.cmdl & .lvl)
1. **CompoundModel Serialization ([CompoundModel.cpp](CompoundModel.cpp))**:
   - Update `CompoundModel::save()` to serialize `pointLights` and `spotLights` into `.cmdl` format.
   - Save light positions relative to the first model position (`pl.position - first_position`).
   - Save spot light relative direction vectors.
2. **CompoundModel Deserialization ([CompoundModel.cpp](CompoundModel.cpp) & [Level.cpp](Level.cpp))**:
   - Update `CompoundModel::load()` to extract `pointLights` and `spotLights` from `tempLevel` after calling `tempLevel.deserializeModels()`.
   - Apply the compound model's `Transform` matrix (rotation, scale, position) to transform all light local positions into world positions.
   - For spot lights, rotate direction vectors using the rotation matrix component.
3. **Recursive Level Parsing ([Level.cpp](Level.cpp))**:
   - Update `Level::deserializeModels()` when parsing `compoundModel` or `compoundModelRoot` tokens:
     - Transfer `cm->pointLights` to `Level::pointLights` and `cm->spotLights` to `Level::spotLights`.
     - Support arbitrary nesting: as nested compound models are deserialized recursively, their lights cascade up the hierarchy and receive cumulative matrix transformations.

### Phase 2: Editor Placement & Real-time Light Handles ([Engine3DEd.cpp](Engine3DEd.cpp) & [Engine3DEdModel.cpp](Engine3DEdModel.cpp))
1. **Editor Saving of Compound Models ([Engine3DEd.cpp](Engine3DEd.cpp))**:
   - Update `LCTRL + S` handler in CREATE/EDIT mode to collect both primitive models and in-focus light handle models/lights into the saved `CompoundModel`.
2. **Compound Model Placement & Handle Generation ([Engine3DEdModel.cpp](Engine3DEdModel.cpp))**:
   - Update `placeCompoundModel()` when instantiating a `CompoundModel`:
     - Create editor light handle models (transparent rectangle shapes) for each light in `compModel->pointLights` and `compModel->spotLights`.
     - Set light handle model attributes (`id = light.id`, `compoundModelId`, `headModel`, `localOffset`).
     - Update real-time position/direction of compound model lights as the compound model is moved, rotated, or scaled during placement.
3. **Shader Light Counts (`NR_POINT_LIGHTS` & `NR_SPOT_LIGHTS`)**:
   - Ensure [shaders/lighting.glfs](shaders/lighting.glfs) line 7 (`NR_POINT_LIGHTS`) and line 10 (`NR_SPOT_LIGHTS`) are updated whenever compound models containing lights are placed or loaded into a level.

### Phase 3: Compound Model Deletion with Attached Lights ([Engine3DEd.cpp](Engine3DEd.cpp))
1. **Cascade Light Deletion on Model Delete**:
   - Update compound model deletion logic in [Engine3DEd.cpp](Engine3DEd.cpp):
     - When deleting a compound model root (`modelIdToDelete`), identify all associated light handles and light objects (`PointLight` & `SpotLight`) matching the compound model hierarchy ID.
     - Erase corresponding lights from `pointLights` and `spotLights` vectors.
     - Remove light handle models from `ptrModelsToRender`.
2. **Shader Bounds Safety & Unlit Fallbacks**:
   - Check if `pointLights` or `spotLights` vectors become empty after removal:
     - If empty, push dummy unlit light (`id=0`) and set `#define NR_POINT_LIGHTS 1` / `#define NR_SPOT_LIGHTS 1`.
     - Otherwise update `#define NR_POINT_LIGHTS` and `#define NR_SPOT_LIGHTS` to match actual vector sizes using `Utility::replaceLineInFile`.

## Relevant Files
- [CompoundModel.h](CompoundModel.h) — Header declaring `pointLights` and `spotLights` vectors on `CompoundModel`.
- [CompoundModel.cpp](CompoundModel.cpp) — Implementation of `.cmdl` save/load logic and relative light transformations.
- [Level.h](Level.h) — Level header declaring overall light vectors.
- [Level.cpp](Level.cpp) — Implementation of `.lvl` parsing and recursive compound model light aggregation.
- [Engine3DEd.cpp](Engine3DEd.cpp) — Editor mode handling light saving, deletion cascade, and [shaders/lighting.glfs](shaders/lighting.glfs) updating.
- [Engine3DEdModel.cpp](Engine3DEdModel.cpp) — Placement and real-time transform updates for compound models with lights.
- [shaders/lighting.glfs](shaders/lighting.glfs) — Fragment shader containing `NR_POINT_LIGHTS` (Line 7) and `NR_SPOT_LIGHTS` (Line 10).

## Verification
1. **Build Verification**: Run `make all` to verify header updates and compilation.
2. **Unit / Integration Tests**: Run `make test` to ensure existing geometry and level tests pass.
3. **Compound Model Light Serialization Verification**: Create a compound model with point and spot lights, save to `.cmdl`, and verify light entries appear with correct relative offsets.
4. **Nested Compound Model Verification**: Instantiate a compound model containing sub-compound models with lights; verify transformed world positions match matrix hierarchy.
5. **Deletion & Shader Verification**: Delete a compound model in editor mode and verify attached lights are removed from scene and [shaders/lighting.glfs](shaders/lighting.glfs) line 7 and line 10 reflect accurate `NR_POINT_LIGHTS` and `NR_SPOT_LIGHTS` values.
