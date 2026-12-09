#version 330 core

out vec4 frag_color;

in vec3 world_position;
in vec3 world_normal;
in vec2 tex_coord;
in float occlusion;

uniform vec3 base_color;
uniform bool diffuse_texture_enabled;
uniform sampler2D diffuse_texture;
uniform bool transparent_pass;

uniform bool light_enabled;
uniform vec3 light_direction;
uniform vec3 light_color;

uniform sampler2D ramp_texture;
uniform bool occlusion_enabled;
uniform float occlusion_strength;

uniform vec3 camera_position;
uniform float rim_threshold;
uniform float rim_softness;
uniform float rim_strength;

uniform bool is_face;
uniform vec3 face_center;
uniform vec3 face_forward;
uniform vec3 face_right;
uniform float face_half_width;

void main() {
    vec4 texel = vec4(base_color, 1.0);
    if (diffuse_texture_enabled) {
        texel = texture(diffuse_texture, tex_coord);
    }
    float alpha = texel.a;
    if (transparent_pass) {
        if (alpha >= 0.95 || alpha <= 0.02) {
            discard;
        }
    } else if (alpha < 0.95) {
        discard;
    }

    if (!light_enabled) {
        frag_color = vec4(0.0, 0.0, 0.0, alpha);
        return;
    }

    vec3 normal = normalize(world_normal);
    vec3 to_light = normalize(-light_direction);
    float n_dot_l = dot(normal, to_light);
    float facing_light = n_dot_l;
    if (is_face) {
        vec3 light_flat = vec3(to_light.x, 0.0, to_light.z);
        if (length(light_flat) < 1e-4) {
            light_flat = face_forward;
        }
        light_flat = normalize(light_flat);
        float front = dot(face_forward, light_flat);
        float side = dot(face_right, light_flat);
        float across = dot(world_position - face_center, face_right) /
                       face_half_width;
        if (side < 0.0) {
            across = -across;
        }
        n_dot_l = (across + front) * 2.0;
    } else if (occlusion_enabled) {
        n_dot_l -= occlusion_strength * (1.0 - occlusion);
    }
    float ramp_position = clamp(n_dot_l * 0.5 + 0.5, 0.0, 1.0);
    vec3 ramp = texture(ramp_texture, vec2(ramp_position, 0.5)).rgb;

    vec3 color = texel.rgb * ramp * light_color;

    vec3 view_dir = normalize(camera_position - world_position);
    float edge = 1.0 - max(dot(normal, view_dir), 0.0);
    float rim = smoothstep(rim_threshold - rim_softness,
                           rim_threshold + rim_softness, edge);
    rim *= smoothstep(0.0, 0.1, facing_light);
    if (is_face) {
        rim = 0.0;
    }
    color += texel.rgb * rim * rim_strength * light_color;

    frag_color = vec4(color, alpha);
}