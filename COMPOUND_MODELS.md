# Compound Models

A compound model is a reusable asset containing shapes, nested compound models, and point or spot lights. Its `.cmdl` file lives in `assets/compoundModels/`; references normally resolve to `<compoundModelId>.cmdl` relative to the runtime working directory.

## File Format

Files are comma-separated text. `metadata` stores the asset ID; `model_name` is optional and is displayed when scrolling through models. See [README.md](README.md) for naming instructions.

```text
metadata,1001
model_name,Example
1,cube,box,1,1,1,true,0,0,0,0,0,0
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

- Model placement loads the selected asset, creates runtime light/handle IDs, and updates part transforms and lights during the placement preview.
- In CREATE or EDIT model mode, Ctrl+S saves parts in view and their matching lights. EDIT overwrites the selected asset while retaining its ID and name; parts outside the view are not included.
- A level saves a compound instance as a `compoundModelRoot` reference and transform rather than saving its component shapes or lights separately. Loading the level expands that reference again.
- Deleting a compound model in model placement mode removes matching light handles and lights as well as model parts. Shader light-count definitions are updated in the source file; the running shader is compiled at startup, so the new array sizes take effect after restart.

## Current Limits

- Nested model references are saved with scale `1,1,1`; their original scale is not preserved by `CompoundModel::save()`.
- Editor save uses the visible parts, so check the view before overwriting an asset.
- Automated tests cover several nesting, light-ID, placement and save/load cases; interactive editor workflows still require manual verification.