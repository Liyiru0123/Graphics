# Outdoor Module Handoff

## Current repository state

- Repository: https://github.com/Liyiru0123/Graphics.git
- Branch: codex/assignment2-outdoor
- Latest commit: 2896d49 Polish cabin transition and outdoor presentation
- Outdoor source changes are committed and pushed.
- Local report and course-material files are intentionally uncommitted.

Sync the branch with:

    git fetch origin
    git switch codex/assignment2-outdoor
    git pull --ff-only origin codex/assignment2-outdoor

To merge it into another team branch:

    git fetch origin
    git switch <team-branch>
    git merge origin/codex/assignment2-outdoor

## Outdoor source files

### Terrain

Files:

- poslight/poslight/outdoor_terrain.h
- poslight/poslight/outdoor_terrain.cpp

Public API:

    std::uint32_t regenerate(std::uint32_t seed = 0);
    void initialiseGL();
    void draw() const;
    float getGroundHeight(float x, float z) const;
    glm::vec3 getGroundNormal(float x, float z) const;

The terrain covers approximately X and Z from -100 to 100 with a 120 by 120 grid. Value-noise layers generate hills and mountains. The cabin footprint around the origin and the path toward negative X are flattened. Vertex colours distinguish grass, high grass and steep rock. The grass texture uses mipmaps.

### Vegetation

Files:

- poslight/poslight/outdoor_vegetation.h
- poslight/poslight/outdoor_vegetation.cpp

PlantKind contains Tree, Bush and Flower. The current generator places 45 trees, 70 bushes and 110 flowers. Placement is deterministic for a supplied seed and avoids the cabin, path, spawn area, stream channel and steep slopes. Plants use independent VAOs and VBOs with position, colour and vertex normal attributes.

### Stream

Files:

- poslight/poslight/outdoor_water.h
- poslight/poslight/outdoor_water.cpp

The stream follows a curved centre line on the east side, runs approximately from Z -90 to 90, follows terrain height, uses a separate mipmapped water texture and scrolls its texture coordinates to suggest flow.

## Application integration

File:

- poslight/poslight/poslight.cpp

Outdoor globals:

    OutdoorTerrain aTerrain;
    OutdoorVegetation aVegetation;
    OutdoorWater aWater;

Initialisation order:

    aTerrain.initialiseGL();
    aVegetation.initialiseGL();
    aVegetation.generate(aTerrain, aTerrain.seed());
    aWater.regenerate(aTerrain);
    aWater.initialiseGL();

Regenerate all outdoor modules together:

    const std::uint32_t newSeed = aTerrain.regenerate();
    aVegetation.generate(aTerrain, newSeed);
    aWater.regenerate(aTerrain);

Use aTerrain.getGroundHeight(cameraX, cameraZ) + 1.7f for first-person ground following.

## Controls

- O toggles the old workcell and outdoor preview. The cabin door is the main indoor/outdoor route.
- WASD moves. Arrow keys look. Home resets the outdoor camera.
- R regenerates terrain, vegetation, stream and weather.
- T toggles the grass texture.
- Y toggles clear weather and mist.
- Esc exits.

## Shader and Visual Studio changes

The vertex shader has a new uniform:

    uniform vec2 textureOffset;

Terrain uses zero offset. The stream uses a changing Z offset. Both shader copies were updated:

- first_programs/shaders/poslight.vert
- poslight/poslight/poslight.vert

The Visual Studio project includes outdoor_water.cpp and outdoor_water.h:

- first_programs/graphics_examples/postlight/postlight.vcxproj
- first_programs/graphics_examples/postlight/postlight.vcxproj.filters

## Cabin integration contract

The current outdoor layout assumes:

- cabin centre near world position (0, 0, 0)
- cabin footprint approximately X [-6, 6], Z [-5, 5]
- door on the negative-X side
- path extending from the door toward negative X
- outdoor spawn starts inside the cabin near (0, 0)

If the cabin position, footprint or door direction changes, update OutdoorTerrain::flatAreaBlend(), OutdoorVegetation::isReserved(), the cabin collision and door transition code, and the player spawn/reset position together. Use the same terrain height query for the first-person controller.

## Assignment 2 rubric mapping

The outdoor module contributes runtime procedural terrain, visibly different terrain and vegetation between runs, grass and mountain context, a procedural stream, vertex normals, lighting, mipmapped textures, fog, clear-weather rendering, movement, regeneration, rendering toggles and an original procedural extension.

The team still needs to complete the indoor-dependent rubric items:

- physical indoor/outdoor connection through the cabin doorway
- door opening and collision
- at least two imported external objects such as bed and cabinet
- original fireplace mesh with normals
- fireplace particle animation and warm indoor light
- executable folder, short video, report, clean ZIP and another-computer test

## Build and test

From the repository root, build the postlight project in Visual Studio or with:

    MSBuild.exe first_programs\\graphics_examples\\graphics_examples.sln /t:postlight:Rebuild /p:Configuration=Debug /p:Platform=x64 /p:GenerateDebugInformation=false /p:LinkIncremental=false /m

The current build succeeds. Existing warnings come from supplied example object and GLFW libraries. The program has launched successfully after the cabin integration, door collision fix, stream and weather changes. Before the final video, walk to the stream and demonstrate R, T and Y briefly.

## Cabin integration

See [Assignment 2 integration notes](ASSIGNMENT2_README.md) for the shared camera, door, updated meadow elevations and verification checklist. Spawn is now inside the cabin facing -Z. Press E near the west door to leave.
