# Artifice Engine v.0.0.2

## Editor WebUI

In editor mode, open the URL printed at startup. Each engine window shows its WebUI port in its title; if port 8080 is occupied, the next available port is used.

The Level controls create, load, and save levels. Enter a name for Save As; Save on a new level also uses that name. Save As does not overwrite an existing level.

The Shape panel shows the focused shape, including shapes inside compound models. Its position controls edit focused free shapes; compound-owned shapes are read-only. In model placement mode, the Compound Model selector follows the immediate compound containing the focused shape.

The Model controls create or load a compound model in a separate workspace, clearing the current scene. The model selector displays asset names, or filenames when no name is available. Edit the model's free shapes and the position, scale, and rotation of its immediate submodel references; referenced geometry and deeper submodels remain read-only. Enter a name for Save As; Save on a new model also uses that name. Saving a model returns to the last loaded or saved level, preserving its unsaved in-memory edits. If there is no such level, the model remains open. A model must contain at least one shape to save.

Save refuses to overwrite a loaded level or model that changed on disk; reload it or use Save As. Levels containing legacy per-instance shape overrides are rejected rather than silently losing those edits. Light counts are compiled into the lighting shader at startup, so changing workspaces with different light counts may require restarting the engine for correct lighting.

See [COMPOUND_MODELS.md](COMPOUND_MODELS.md) for the file format and model workflow.

## Development Environment Setup in Windows

### Instructions

1. Install MSYS2: https://www.msys2.org/

2. In MSYS2, install these packages:
```
pacman -S mingw-w64-x86_64-toolchain
pacman -S mingw-w64-x86_64-SDL2
pacman -S mingw-w64-x86_64-glew
pacman -S mingw-w64-x86_64-glm
```

3. Add this Terminal Profile in VS Code:

```
"MSYS2-MINGW64": {
    "path": "C:\\msys64\\msys2_shell.cmd",
    "args": [
        "-defterm",
        "-here",
        "-no-start",
        "-mingw64"
    ],
    "icon": "terminal-bash"
}
```

4. If `make` does not work, open an elevated CMD prompt and enter:
```
C:\msys64\mingw64\bin>mklink make mingw32-make.exe
```

5. Enter `make all`

## Development Environment Setup in Linux

### Instructions

1. Install these packages:
```
sudo apt install libsdl2-dev libglew-dev libgl1-mesa-dev libglm-dev libgtest-dev
```

2. Enter `make all`
