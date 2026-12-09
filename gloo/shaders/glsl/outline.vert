#version 330 core

uniform mat4 model_matrix;
uniform mat3 normal_matrix;
uniform mat4 view_matrix;
uniform mat4 projection_matrix;
uniform bool smooth_normals_enabled;
uniform float outline_width;
uniform float viewport_width;
uniform float viewport_height;

layout(location = 0) in vec3 vertex_position;
layout(location = 1) in vec3 vertex_normal;
layout(location = 2) in vec2 vertex_tex_coord;
layout(location = 3) in vec4 vertex_color;

out vec2 tex_coord;

void main() {
    vec3 normal = smooth_normals_enabled ? vertex_color.gba : vertex_normal;
    vec3 world_normal = normalize(normal_matrix * normal);
    vec4 clip_position = projection_matrix * view_matrix *
                         model_matrix * vec4(vertex_position, 1.0);

    vec3 view_normal = mat3(view_matrix) * world_normal;
    vec2 clip_normal = (projection_matrix * vec4(view_normal, 0.0)).xy;

    vec2 viewport_size = vec2(viewport_width, viewport_height);
    vec2 screen_direction = clip_normal * viewport_size;
    if (length(screen_direction) > 1e-6) {
        screen_direction = normalize(screen_direction);
    }
    clip_position.xy += screen_direction * outline_width * 2.0 /
                        viewport_size * clip_position.w;

    gl_Position = clip_position;
    tex_coord = vertex_tex_coord;
}