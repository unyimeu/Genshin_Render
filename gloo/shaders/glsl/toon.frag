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

uniform float shadow_threshold;
uniform float shadow_softness;
uniform vec3 shadow_tint;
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
    float lit = smoothstep(shadow_threshold - shadow_softness,
                           shadow_threshold + shadow_softness, n_dot_l);

    vec3 shadow_color = texel.rgb * shadow_tint;
    vec3 color = mix(shadow_color, texel.rgb, lit) * light_color;
    frag_color = vec4(color, alpha);
}