# Mountain Cabin | Assignment 2 controls

## Project highlights

- **An orange cat with its own routine.** The cat chooses where to walk and when to sit and look around. Near the bed, it may jump onto the quilt, turn towards the player, settle down for a nap and jump back down. Watch its paws and tail as it moves.
- **A different view from the same window.** Each launch generates a new mountain skyline, river bends and plant distribution. Open the window with **G**, then press **R** without moving the camera to compare landscapes. The cabin foundation and entrance path stay level.
- **Light from the window, ceiling and hearth.** Press **Y** twice from clear weather to see the moon and stars. Switch off the lamps with **L** and watch the firelight flicker across the floor as sparks rise from the logs.
- **A walk from the cabin to the river.** Press **E** near the door to see the handle turn before the door swings open. Follow the path outside, then turn back to see the torchlit entrance, exposed rafters and chimney. Along the river, reeds and wildflowers frame shallow water with moving ripples and sky reflections.

## Launch

Open first_programs/graphics_examples/graphics_examples.sln in Visual Studio 2022 with the Desktop development with C++ workload installed. Set postlight as the startup project, select Release and x64, then press Ctrl+F5. The graphics driver must support OpenGL 4.2.

To build the named executable from a Visual Studio Developer PowerShell at the repository root, run:

    msbuild first_programs/graphics_examples/postlight/postlight.vcxproj /p:Configuration=Release /p:Platform=x64 /p:TargetName=MountainCabin

Run MountainCabin.exe from first_programs/graphics_examples/postlight/x64/Release. Keep the models folder, poslight.vert and poslight.frag beside the executable.

## Imported objects

Look down near the window seat to see the cat. When it jumps onto the quilt, it faces the player as it settles and holds that direction while asleep. Turn around from the starting view to see the green-panelled wardrobe. Press **L** to compare both models under different lighting.

The project loads two GLB files at startup. See the [model credits](models/SOURCES.txt), [lighting comparison](docs/model-lighting.png) and [sleep pose](docs/sleeping-cat.png). Run `MountainCabin.exe --check-models` in a writable build folder to save four PPM images and check door clearance.

## Controls

You start in the centre of the cabin facing the window. The door is on your left. Click inside the window to focus the game. The title bar shows the light, window, weather and terrain seed.

| Key | Action |
| --- | --- |
| W / S | Walk forward / backward |
| A / D | Step left / right |
| Mouse or arrow keys | Look around |
| G | Open or close the two central window panels from the starting position or near the window |
| E | Open or close the door within 3 metres. Step back if you block the swing. |
| L | Toggle the ceiling light and reading lamp. The fireplace and outdoor torches stay lit. |
| Y | Cycle through clear weather, mist and night |
| R | Generate a new landscape, river and vegetation while keeping the current weather |
| T | Toggle the grass texture |
| Home | Return to the starting view without regenerating the landscape |
| O | Switch between the cabin and the earlier workcell scene |
| Esc | Exit |

## Quick walkthrough

1. Press G to open the window. Hold the camera still and press R to compare the river bends and mountain silhouettes. Each launch also chooses a new seed.
2. Turn right towards the fireplace. Press Y twice from clear weather to reach night. Press L to see how the fire lights the room on its own, then press L again.
3. Press Home, turn left and walk towards the door. Press E, wait for the door to open and follow the path outside.
4. Turn around to see the roof, chimney and torches. Press Y once from night to return to daylight. Walk towards the river on the window side of the cabin.
