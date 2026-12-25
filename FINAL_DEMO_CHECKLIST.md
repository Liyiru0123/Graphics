# Assignment 2 final demo checklist

## Demonstration order

1. Run the `postlight` project with `Release | x64`.
2. Start inside the cabin and show the wooden walls, window seat, furniture, fireplace glow, flame and ember particles.
3. Walk to the negative-X door and press `E`. Show the opening animation and walk through the doorway.
4. Walk through the flat grass corridor outside the cabin and show the gradual terrain transition and the nearer mountain ridge.
5. Press `R` twice. Show that the procedural hills and vegetation change between seeds while the cabin platform and path remain level.
6. Press `T` to compare textured and untextured grass.
7. Press `Y` to compare clear weather and mist.
8. Walk toward the east-side stream and show its terrain-following banks and scrolling mipmapped water texture.
9. Press `Home` to return to the cabin start point, then press `Esc` to exit.

## Controls

| Key | Action |
| --- | --- |
| `W` `A` `S` `D` | First-person movement |
| Mouse | Look around |
| Arrow keys | Look around in fixed increments |
| `E` | Open or close the cabin door when nearby |
| `Home` | Reset the first-person camera |
| `R` | Regenerate terrain, vegetation and stream in the current weather |
| `T` | Toggle grass texture |
| `Y` | Cycle through clear weather, mist and night |
| `O` | Toggle the Assignment 1 workcell preview |
| `Esc` | Exit |

## Rubric evidence

- Runtime procedural generation uses seeded value-noise terrain and deterministic vegetation placement.
- The cabin platform, doorway path and player movement all use `getGroundHeight()` from the same terrain instance.
- Terrain, plants and water carry vertex normals and use the existing positional-light shader.
- Grass and water textures are generated at runtime with mipmaps. Water texture coordinates scroll over time.
- Fog, clear weather, fireplace lighting, animated flames and embers provide advanced visual effects.
- The door is animated and the doorway collision is released after it opens.
- The title bar identifies the final program as `Assignment 2 - Mountain Cabin`.

## Submission checks

- Check that the cat and wardrobe load from their GLB files, then press `L` to compare the lighting.
- Build `Release | x64` and copy the executable together with the `models` folder, `poslight.vert` and `poslight.frag`.
- Test the Release folder on a second computer before producing the ZIP.
- Capture screenshots or a short video covering the demonstration order above.
- Complete the report's implementation, testing, contribution, citations and AI disclosure sections.
