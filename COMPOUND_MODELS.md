# Compound Models

A compound model is a reusable asset containing shapes, nested compound models, and point or spot lights. Its `.cmdl` file lives in `assets/compoundModels/`; references normally resolve to `<compoundModelId>.cmdl` relative to the runtime working directory.

## File Format

Files are comma-separated text. `metadata` stores the asset ID; optional `model_name` is displayed in the model selector. Unnamed models display their filename.

```text
metadata,1001
model_name,Example
1,cube,box,1,1,1,true,0,0,0,0,0,0
1,pyramid,box,2,3,2,true,0,0,0,0,0,0
1,isoscelesTriangle,box,2,3,0,true,0,0,0,0,0,0
1,triangularPrism,box,2,3,4,true,0,0,0,0,0,0
1,circle,box,4,4,0,true,0,0,0,0,0,0
1,cylinder,sideTexture,frontTexture,backTexture,4,4,3,true,0,0,0,0,0,0
2,compoundModel,1,1,1,0,0,0,2,0,0,1002
```

The first saved part defines the model origin; subsequent part and directly owned light positions are saved relative to it. Shape records include dimensions, solidity, rotation and position. Nested references contain a transform and the child asset ID. Light records contain position, color, intensity and attenuation; spotlights also contain direction and cone angles. Their editor handles are non-solid transparent rectangles with matching IDs. See [CompoundModel.cpp](CompoundModel.cpp) for the full record layouts.

## Loading and Hierarchy

[Level.cpp](Level.cpp) deserializes level and compound-model records. A compound reference recursively loads its child; [CompoundModel.cpp](CompoundModel.cpp) guards against circular asset dependencies, applies the requested transform, and collects the child's parts and lights. The runtime keeps parts in a flat model list rather than a tree.

Each part's `compoundModelAncestry` records outer-to-inner `(asset ID, is head)` pairs. A head is the first part of that compound model; the same part can be the head at several nesting levels. For example, if A starts with its own shape and also contains B with two shapes:

```text
A's head:    [(A, true)]
B's head:    [(A, false), (B, true)]
B's other:   [(A, false), (B, false)]
```

Recursive loading adds each enclosing model to the front of the ancestry list. When saving A, the serializer writes A's own shapes, writes one reference for B's head, and skips B's other parts. It also omits lights owned by nested assets, which are loaded from those assets instead.

## Editor and Levels

- Create or load a model with the Model controls. This clears the current scene and opens that model for editing.
- Edit the model's own shapes and the position, scale, and rotation of immediate submodel references. The referenced geometry and any deeper submodels remain read-only; load a child asset separately to edit its contents.
- Save overwrites the opened model; Save As creates a new asset using the entered name. Save on a new model also uses the entered name. At least one shape is required.
- After a successful model save, the editor returns to the last loaded or saved level, including unsaved in-memory changes. Without a previous level, the model stays open.
- A level stores compound instances as references and transforms. Legacy per-instance shape overrides are rejected when loading so their data is not silently discarded.
- Save detects changes made to the open file by another process. Reload it or use Save As instead of overwriting those changes.
- Lighting shader light counts are fixed at startup; switching between scenes with different light counts may require an engine restart for correct lighting.