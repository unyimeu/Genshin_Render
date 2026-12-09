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

uniform mat4 view_matrix;
uniform mat4 projection_matrix;
uniform float viewport_width;
uniform float viewport_height;
uniform bool scene_depth_enabled;
uniform sampler2D scene_depth;
uniform float rim_offset_pixels;
uniform float rim_depth_ratio;
uniform float rim_strength;

uniform bool is_face;
uniform vec3 face_center;
uniform vec3 face_forward;
uniform vec3 face_right;
uniform float face_half_width;

uniform vec3 camera_position;
uniform bool is_hair;
uniform bool is_metal;
uniform float hair_band_threshold;
uniform float hair_highlight_strength;
uniform float metal_highlight_strength;

float LinearDepth(float depth) {
    float near = projection_matrix[3][2] / (projection_matrix[2][2] - 1.0);
    float far = projection_matrix[3][2] / (projection_matrix[2][2] + 1.0);
    float ndc_z = depth * 2.0 - 1.0;
    return 2.0 * near * far / (far + near - ndc_z * (far - near));
}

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

    float rim = 0.0;
    vec2 screen_direction = (mat3(view_matrix) * normal).xy;
    if (scene_depth_enabled && length(screen_direction) > 1e-4) {
        vec2 viewport_size = vec2(viewport_width, viewport_height);
        vec2 sample_position = gl_FragCoord.xy +
                               normalize(screen_direction) * rim_offset_pixels;
        float depth_here = LinearDepth(gl_FragCoord.z);
        float depth_there =
            LinearDepth(texture(scene_depth, sample_position / viewport_size).r);
        float depth_jump = (depth_there - depth_here) / depth_here;
        rim = smoothstep(rim_depth_ratio, rim_depth_ratio * 2.0, depth_jump);
    }
    rim *= smoothstep(0.0, 0.1, facing_light);
    if (is_face) {
        rim = 0.0;
    }
    color += texel.rgb * rim * rim_strength * light_color;

    if (is_hair && !is_face) {
        vec3 view_dir = normalize(camera_position - world_position);
        vec3 half_dir = normalize(to_light + view_dir);
        vec3 up = vec3(0.0, 1.0, 0.0);
        vec3 strand = up - normal * dot(normal, up);
        if (length(strand) > 1e-4) {
            float t_dot_h = dot(normalize(strand), half_dir);
            float sin_th = sqrt(max(0.0, 1.0 - t_dot_h * t_dot_h));
            float band = smoothstep(hair_band_threshold,
                                    hair_band_threshold + 0.01, sin_th);
            band *= smoothstep(0.0, 0.1, n_dot_l);
            color += texel.rgb * band * hair_highlight_strength * light_color;
        }
    }

    if (is_metal) {
        vec3 view_normal = normalize(mat3(view_matrix) * normal);
        float spot = dot(view_normal, normalize(vec3(-0.3, 0.5, 0.8)));
        float highlight = smoothstep(0.85, 0.88, spot);
        color += mix(texel.rgb, vec3(1.0), 0.5) * highlight *
                 metal_highlight_strength * light_color;
    }

    frag_color = vec4(color, alpha);
}