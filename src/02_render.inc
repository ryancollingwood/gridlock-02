#include "02_render/01_mesh_builder.inc"  // vertex format, Finish, Mesh, and MB which builds meshes
#include "02_render/02_scene_shaders.inc"  // GLSL: shared light and sky code, scene vertices, every surface material
#include "02_render/03_effect_shaders.inc"  // GLSL: depth, sky, particles, rain, reflections, bloom, grading, 2D
#include "02_render/04_shader_programs.inc"  // Prog: compiling and linking shaders, texture units
#include "02_render/05_visibility.inc"  // Cull (view volume) and Veil (what tall walls hide)
#include "02_render/06_gpu_meshes.inc"  // material families, levels of detail, cook(), brew(), GpuMesh
#include "02_render/07_view_and_targets.inc"  // render targets, textures, View (the camera), puddles, particle vertices
#include "02_render/08_time_and_sky.inc"  // sky colours by height of the sun
#include "02_render/09_renderer_setup.inc"  // inside struct Renderer: state, queues for meshes and lights, init()
#include "02_render/10_painted_textures.inc"  // inside struct Renderer: noise, road wear, waves, leaves
#include "02_render/11_mirror_and_buffers.inc"  // inside struct Renderer: mirror plane, screen buffers, resize()
#include "02_render/12_lighting.inc"  // inside struct Renderer: sun, sky, weather, light grid, glowing air
#include "02_render/12a_lying_water.inc"  // inside struct Renderer: painted puddles as a picture for the shaders
#include "02_render/13_geometry_and_shadows.inc"  // inside struct Renderer: choosing and drawing meshes, shadow cascades
#include "02_render/14_frame.inc"  // inside struct Renderer: GPU timing, resolution, render(); the global R
