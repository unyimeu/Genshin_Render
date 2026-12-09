# Genshin Render

An OpenGL renderer that makes Hoyoverse character models look the way they do in the game. Load any official Hoyoverse character model, and the renderer applies cel shading, outlines, face shadows, rim light and highlights automatically.

## Requirements

- CMake 3.10 or newer
- A C++17 compiler
- A GPU that supports OpenGL 3.3
- Blender with the MMD Tools add-on

## Setup

```
git clone https://github.com/unyimeu/Genshin_Render.git
cd Genshin_Render
mkdir build
cd build
cmake ..
make
```

## Getting a Character Ready

Genshin character models are released by HoYoverse in MMD format (.pmx). They need to be converted to OBJ before the renderer can load them.

1. Download the character's official MMD model and unzip it.
2. Open Blender and delete the default cube.
3. Import the .pmx file with MMD Tools.
4. In the MMD Tools panel, click **Convert to Blender**.
5. Go to **File → Export → Wavefront (.obj)**. Turn on UVs, normals and materials before exporting.
6. Make a folder named after the character and put the .obj, the .mtl and all of the texture images inside it.
7. Move that folder into the project's `assets` folder.

Your `assets` folder should look like this:

```
assets/
  CharacterName/
    CharacterName.obj
    CharacterName.mtl
    (texture images)
```

## Running

From the `build` folder, pass the path to the .obj file starting from inside `assets`:

```
./final_project CharacterName/CharacterName.obj
```

A window opens with the camera centered on the character's face.

## Using It

Use the mouse to rotate the camera around the character and zoom in and out.

There are no settings to adjust. Every character uses the same look.

## Troubleshooting

**The model doesn't load.**
The path has to start from inside `assets`. Use `CharacterName/CharacterName.obj`, not `assets/CharacterName/CharacterName.obj`.

**Parts of the character are missing their colors.**
The texture images aren't where the .mtl file expects them. Open the .mtl in a text editor and check that each `map_Kd` line names an image that is in the same folder.

**The face has messy shadows around the nose and eyes.**
The renderer finds the face by its material name. Rename the face material in Blender so it contains `face`, then export again.

**The hair has no highlight.**
The renderer finds the hair by its material name. Rename the hair materials in Blender so they contain `hair`, then export again.

**The window is black or the program crashes on start.**
Your graphics driver needs to support OpenGL 3.3. On WSL, update your Windows graphics driver and make sure WSL is up to date.

## Credits

- The cel shading is based on Lake et al., NPAR 2000. https://doi.org/10.1145/340916.340918
- Built on the GLOO framework from MIT 6.4400.
- Character models belong to HoYoverse and are not in this code base.
