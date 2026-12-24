# Still Awake (UE5)

Short first-person horror game I made in Unreal Engine 5.9 and C++. It's the remake of my
[original C++ version](https://github.com/mahirmdmozumder/still-awake) (that one's a software raycaster, no engine).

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

## What's in it

- creature, house dressing and gore are all built procedurally (Geometry Script from editor python), no store assets
- textures are generated from noise, the wallpaper, floorboards, blood decals and the eyeball
- stalker AI in C++: freezes in the light, new pose every time you look back, lurches at you if you stare, teleports behind you if you lose it
- wall eyes track your camera, blink, squint when you shine the torch at them and shut if you get too close
- everything on screen is drawn on a canvas HUD, no UMG

## open it

- right click `StillAwake.uproject` > Generate Visual Studio project files (only first time / after adding cpp files)
- open `StillAwake.sln`, build `StillAwakeEditor` Development Win64, or just double click the uproject and let it compile
- map is `/Game/Maps/House`, hit Play

## controls

WASD move, mouse look, Shift run, E or click to take stuff, Esc pause (Q quits from pause). F9 = god mode in dev builds.

## where stuff is

- `Source/StillAwake/` - all the gameplay. character + flashlight, the stalker AI, pickups, front door, game mode (states, audio, timer), HUD (all drawn on canvas, no UMG yet)
- `Scripts/setup_content.py` - makes the base material + material instances and imports the sounds from `RawAudio/`
- `Scripts/build_house.py` - builds the whole greybox level from the same 24x16 grid as the original. deletes and rebuilds everything tagged SA_Gen so you can rerun it
- `Scripts/make_textures.py` - generates all the wall/floor/ceiling texture sets, blood decals and the eyeball texture into `RawTextures/`. plain python, needs numpy + Pillow (NOT the editor python)
- `Scripts/setup_surfaces.py` - imports `RawTextures/`, builds the world-aligned surface material, blood decal material, eyeball material, flesh MIs
- `Scripts/build_creature.py` - the monster meshes (Geometry Script, voxel wrapped) -> `/Game/Creature`
- `Scripts/build_gore.py` - organs + the wall eye parts -> `/Game/Gore`
- `Scripts/dress_house.py` - places the wall eyes, blood and organs. tagged SA_Dress, rerun safe. build_house doesnt touch it

order from scratch: setup_content -> make_textures (outside unreal) -> setup_surfaces -> build_creature -> build_gore -> build_house -> compile C++ -> dress_house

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
