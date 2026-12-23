/*
 * src/gltf.h - A loader for the glTF2.0 model format. Used as an
 * interchange format.
 *
 * A couple things to note:
 * - Only supports KTX2 textures (see `src/textures.h`).
 * - Only supports metallic-roughness base color textures with their factors
 *   (commonly referred to as albedo textures) and normal textures.
 * - Only supports POSITION, NORMAL, TEXCOORD_0 (material textures),
 *   TEXCOORD_1 (shadow maps), and TANGENT vertex attributes.
 * - Only supports TRIANGLES primitive mode.
 * - Loads node hierarchies, meshes, and lights, but ignores
 *   glTF2.0 scene definitions and cameras.
 *
 * Planned features:
 * - Skeletal animation and skinning.
 * - Morph targets.
 * - Draco compression.
 * - Meshopt compression.
 */

#include "gltf.h"
