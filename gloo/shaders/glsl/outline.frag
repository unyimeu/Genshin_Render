#version 330 core

out vec4 frag_color;

in vec2 tex_coord;

uniform vec3 base_color;
uniform bool diffuse_texture_enabled;
uniform sampler2D diffuse_texture;
uniform bool transparent_pass;
uniform bool light_enabled;
uniform float outline_brightness;

void main() {
    if (transparent_pass) {
        discard;
    }

    vec4 texel = vec4(base_color, 1.0);
    if (diffuse_texture_enabled) {
        texel = texture(diffuse_texture, tex_coord);
    }
    if (texel.a < 0.95) {
        discard;
    }

    if (!light_enabled) {
        frag_color = vec4(0.0, 0.0, 0.0, 1.0);
        return;
    }
    frag_color = vec4(texel.rgb * outline_brightness, 1.0);
}