# Still Awake (UE5)

Short first-person horror game I made in Unreal Engine 5.9 and C++.

It's 3:07 AM and you're stuck in a nightmare in your old house. Find the bear, the music box and
the photo, then get out the front door. Something is in the house with you. It only moves when
your flashlight isn't on it... and if you stare at it too long it starts coming anyway.

Eyes grow out of the walls and follow you around, there's blood and guts everywhere and it gets
worse the closer you get to the door. Takes a few minutes. Headphones, lights off.

Warning: jump scare + flashing lights.

![title](docs/title.jpg)

![creature](docs/creature.jpg)

![wall eyes](docs/wall_eyes.jpg)

![blood trail](docs/blood_trail.jpg)

## Download / play

Grab `StillAwake-Windows.zip` from the [latest release](https://github.com/mahirmdmozumder/still-awake-ue5/releases/latest),
unzip it and run `StillAwake.exe`. Windows 10/11 64-bit with a DirectX 12 graphics card.

Windows will probably say "Windows protected your PC" because the exe isn't signed, click
**More info** then **Run anyway**. If it complains about VCRUNTIME, run
`Engine\Extras\Redist\en-us\vc_redist.x64.exe` from the zip once.

## How the stalker works

`Source/StillAwake/SAStalker.cpp`, it's an ACharacter driven by a plain AAIController (no behaviour tree, the logic is small enough to live in Tick).

- **being seen**: your torch has to be on (flicker counts), its chest within 30deg of where the camera points and under 20m, and one of 3 line traces (chest / face / feet) has to get through. any one is enough
- **frozen**: while seen it stops dead, and stays frozen 1.3s after you look away. your nerve drains while you look at it (faster under 6m), nerve hits 0 = caught
- **stare lurch**: keep the light on it for more than 0.6s and it starts jumping toward you along the nav path. jumps go 30 -> 110cm and the gap between them 1s -> 0.22s, ramping over 3.5s. stops 60cm short, torch stutters on every jump. stare timer decays when you look away
- **unseen**: MoveToActor every 0.3s, speed goes up with each item you pick up (230/270/310/360). every time it goes from seen to unseen it gets a new random pose, scaled by how close it is (leaning in, arms reaching, sometimes the head nearly upside down)
- **distance** is nav path length (GetPathLength every 0.25s), not straight line, so a wall between you actually counts. drives fear, heartbeat, breathing volume
- **teleport**: if you haven't seen it for 3.5s and it's more than 20m of path away, it picks a random reachable nav point 12-16m away that you can't see, preferring one behind you. also happens when you grab an item
- **catch**: under 85cm or nerve at 0. it bends over, jaw open, arms forward, gets moved so its face is 42cm in front of the camera and twitches every 40-130ms while the camera locks on and the FOV drops 80 -> 55
- **eyeshine**: eyes only light up when the torch is actually on its face (within 24deg + visible), so you sometimes catch two dots at the end of a dark hall
- **navmesh**: RecastNavMesh with runtime generation set to Dynamic, and the game mode rebuilds it on BeginPlay if the stalker can't project onto it

## Content pipeline

The level, the creature, the gore and the textures are all generated, nothing from the marketplace. Run in this order:

1. `setup_content.py` - base material + material instances, imports the sounds from `RawAudio/`
2. `make_textures.py` - standalone python (numpy + Pillow). tileable 1/f noise through an FFT, stretched per axis for wood grain / drips. makes wallpaper, kids room wall, floorboards, wood panels and ceiling (diffuse / normal / roughness), grime, RGBA blood masks and a lat-long eyeball map
3. `setup_surfaces.py` - imports them, builds `M_SA_Surface` (world aligned / triplanar so the scaled greybox cubes don't stretch anything, grime overlay, dirt along the baseboards), the blood deferred decal material and the eyeball material, then reparents the old greybox MIs to it
4. `build_creature.py` - Geometry Script. the body is a pile of capsules and spheres (spine curve, ribs sitting on chest cross-section slices, vertebrae, tapered limbs, long clawed fingers), then voxel solidify + a morphological close to fuse it into one skin, smoothing, perlin lumps, boolean subtract for the eye sockets and nose, simplify to a triangle budget. saved as separate parts matching the stalker's scene components so it can be posed by rotating them
5. `build_gore.py` - same thing for organs (intestines are random walk tubes) and the wall eye parts: a lat-long sphere turned so the pupil faces +X, lids are plane cut spheres, socket is a torus with veins
6. `build_house.py` - builds the house from the 24x16 character grid (walls merged into runs, windows, portraits, door, props, lighting, fog, post process, nav bounds). tagged SA_Gen so it can be rerun
7. compile the C++
8. `dress_house.py` - works out every bare wall face from the grid, line traces to make sure nothing's in front of it, then places the wall eyes (more of them the closer you get to the exit), floor and wall blood decals (drag trail from its room to the front door) and the organs. tagged SA_Dress, also rerun safe

## open it

- right click `StillAwake.uproject` > Generate Visual Studio project files (only first time / after adding cpp files)
- open `StillAwake.sln`, build `StillAwakeEditor` Development Win64, or just double click the uproject and let it compile
- map is `/Game/Maps/House`, hit Play

## controls

WASD move, mouse look, Shift run, E or click to take stuff, Esc pause (Q quits from pause). F9 = god mode in dev builds.

## where stuff is

- `Source/StillAwake/` - all the gameplay. character + flashlight, the stalker AI, pickups, front door, game mode (states, audio, timer), HUD (all drawn on canvas, no UMG yet)
- `Source/StillAwake/SAWallEye.cpp` - the eyes in the walls
- `Scripts/` - the generators, see the pipeline above. they all run inside the editor except make_textures

run a script headless:

```
UnrealEditor-Cmd.exe StillAwake.uproject -ExecutePythonScript=Scripts/build_house.py -unattended -nosplash
```

(don't add -nullrhi for setup_content, materials won't compile)

## tuning

Most numbers are UPROPERTYs so they show up in the details panel:

- player: walk/run speed, mouse sens, flashlight lumens, exposure bias (-2.5)
- stalker: activate delay, see distance/angle, catch distance, speed per item
- door: width/height/open angle
- wall eyes (`SAWallEye`): max turn, wake distance. actor scale = eye radius in cm, +X points out of the wall

flashlight dims itself when it's pointed at something close, otherwise anything under ~1.5m went pure white.

## todo

- real house: modular walls, props, proper windows (Blender)
- eye squelch / blink sounds
- proper sounds, these are the old synth ones
- serif font for the HUD

---

Made by Mahir Mozumder. (c) 2026 Mahir Mozumder, all rights reserved.
