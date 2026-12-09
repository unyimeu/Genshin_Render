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
    float n_dot_l = dot(normal, normalize(-light_direction));
    if (occlusion_enabled) {
        n_dot_l -= occlusion_strength * (1.0 - occlusion);
    }
    float ramp_position = clamp(n_dot_l * 0.5 + 0.5, 0.0, 1.0);
    vec3 ramp = texture(ramp_texture, vec2(ramp_position, 0.5)).rgb;

    vec3 color = texel.rgb * ramp * light_color;
    frag_color = vec4(color, alpha);
}