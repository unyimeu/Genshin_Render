#include "ToonShader.hpp"

#include <stdexcept>

#include "gloo/components/CameraComponent.hpp"
#include "gloo/components/LightComponent.hpp"
#include "gloo/components/MaterialComponent.hpp"
#include "gloo/components/RenderingComponent.hpp"
#include "gloo/Image.hpp"
#include "gloo/SceneNode.hpp"
#include "gloo/lights/DirectionalLight.hpp"

namespace GLOO
{
    namespace
    {
        const glm::vec3 kShadowTint(0.75f, 0.68f, 0.78f);
        const float kShadowThreshold = 0.5f;
        const float kShadowSoftness = 0.015f;
        const float kOcclusionStrength = 1.0f;
        const float kRimOffsetPixels = 5.0f;
        const float kRimDepthRatio = 0.03f;
        const float kRimStrength = 0.4f;
        const float kHairBandThreshold = 0.985f;
        const float kHairHighlightStrength = 0.5f;
        const float kMetalHighlightStrength = 0.6f;
    } // namespace

    ToonShader::ToonShader()
        : ShaderProgram(std::unordered_map<GLenum, std::string>{
              {GL_VERTEX_SHADER, "toon.vert"},
              {GL_FRAGMENT_SHADER, "toon.frag"}})
    {
        const size_t kRampWidth = 256;
        Image ramp(kRampWidth, 1);
        for (size_t i = 0; i < kRampWidth; i++)
        {
            float u = (i + 0.5f) / kRampWidth;
            float lit = glm::smoothstep(kShadowThreshold - kShadowSoftness,
                                        kShadowThreshold + kShadowSoftness, u);
            ramp.SetPixel(i, 0, glm::mix(kShadowTint, glm::vec3(1.0f), lit));
        }
        ramp_texture_ = make_unique<Texture>(TextureConfig{
            {GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE},
            {GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE}});
        ramp_texture_->UpdateImage(ramp);
    }

    void ToonShader::SetFace(const Texture *face_texture,
                             const glm::vec3 &center,
                             const glm::vec3 &forward,
                             const glm::vec3 &right,
                             float half_width)
    {
        face_texture_ = face_texture;
        face_center_ = center;
        face_forward_ = forward;
        face_right_ = right;
        face_half_width_ = half_width;
    }

    void ToonShader::AssociateVertexArray(VertexArray &vertex_array) const
    {
        if (!vertex_array.HasPositionBuffer())
        {
            throw std::runtime_error("Toon shader requires vertex positions!");
        }
        if (!vertex_array.HasNormalBuffer())
        {
            throw std::runtime_error("Toon shader requires vertex normals!");
        }
        vertex_array.LinkPositionBuffer(GetAttributeLocation("vertex_position"));
        vertex_array.LinkNormalBuffer(GetAttributeLocation("vertex_normal"));
        if (vertex_array.HasTexCoordBuffer())
        {
            GLint loc = GetAttributeLocation("vertex_tex_coord");
            if (loc != -1)
            {
                vertex_array.LinkTexCoordBuffer(loc);
            }
        }
        if (vertex_array.HasColorBuffer())
        {
            GLint loc = GetAttributeLocation("vertex_color");
            if (loc != -1)
            {
                vertex_array.LinkColorBuffer(loc);
            }
        }
    }

    void ToonShader::SetTargetNode(const SceneNode &node,
                                   const glm::mat4 &model_matrix) const
    {
        VertexArray &vertex_array = node.GetComponentPtr<RenderingComponent>()
                                        ->GetVertexObjectPtr()
                                        ->GetVertexArray();
        AssociateVertexArray(vertex_array);
        SetUniform("occlusion_enabled", vertex_array.HasColorBuffer() ? 1 : 0);

        glm::mat3 normal_matrix =
            glm::transpose(glm::inverse(glm::mat3(model_matrix)));
        SetUniform("model_matrix", model_matrix);
        SetUniform("normal_matrix", normal_matrix);

        MaterialComponent *material_component_ptr =
            node.GetComponentPtr<MaterialComponent>();
        const Material *material_ptr;
        if (material_component_ptr == nullptr)
        {
            material_ptr = &Material::GetDefault();
        }
        else
        {
            material_ptr = &material_component_ptr->GetMaterial();
        }
        SetUniform("base_color", material_ptr->GetDiffuseColor());

        std::shared_ptr<Texture> diffuse_texture = material_ptr->GetDiffuseTexture();
        if (diffuse_texture != nullptr)
        {
            diffuse_texture->BindToUnit(0);
            SetUniform("diffuse_texture", 0);
            SetUniform("diffuse_texture_enabled", 1);
        }
        else
        {
            SetUniform("diffuse_texture_enabled", 0);
        }
        SetUniform("transparent_pass", 0);

        ramp_texture_->BindToUnit(1);
        SetUniform("ramp_texture", 1);
        SetUniform("occlusion_strength", kOcclusionStrength);
        SetUniform("rim_offset_pixels", kRimOffsetPixels);
        SetUniform("rim_depth_ratio", kRimDepthRatio);
        SetUniform("rim_strength", kRimStrength);
        SetUniform("scene_depth_enabled", 0);

        bool is_face = face_texture_ != nullptr &&
                       diffuse_texture.get() == face_texture_;
        SetUniform("is_face", is_face ? 1 : 0);
        SetUniform("face_center", face_center_);
        SetUniform("face_forward", face_forward_);
        SetUniform("face_right", face_right_);
        SetUniform("face_half_width", face_half_width_);

        SetUniform("is_hair", hair_materials_.count(material_ptr) ? 1 : 0);
        SetUniform("is_metal", metal_materials_.count(material_ptr) ? 1 : 0);
        SetUniform("hair_band_threshold", kHairBandThreshold);
        SetUniform("hair_highlight_strength", kHairHighlightStrength);
        SetUniform("metal_highlight_strength", kMetalHighlightStrength);
    }

    void ToonShader::SetCamera(const CameraComponent &camera) const
    {
        SetUniform("view_matrix", camera.GetViewMatrix());
        SetUniform("projection_matrix", camera.GetProjectionMatrix());
        glm::mat4 camera_to_world = glm::inverse(camera.GetViewMatrix());
        SetUniform("camera_position", glm::vec3(camera_to_world[3]));
        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);
        SetUniform("viewport_width", static_cast<float>(viewport[2]));
        SetUniform("viewport_height", static_cast<float>(viewport[3]));
    }

    void ToonShader::SetSceneDepth(const Texture &depth_texture) const
    {
        depth_texture.BindToUnit(2);
        SetUniform("scene_depth", 2);
        SetUniform("scene_depth_enabled", 1);
    }

    void ToonShader::SetLightSource(const LightComponent &component) const
    {
        auto light_ptr = component.GetLightPtr();
        if (light_ptr == nullptr)
        {
            throw std::runtime_error("Light component has no light attached!");
        }

        if (light_ptr->GetType() == LightType::Directional)
        {
            auto directional_light_ptr = static_cast<DirectionalLight *>(light_ptr);
            SetUniform("light_enabled", 1);
            SetUniform("light_direction", directional_light_ptr->GetDirection());
            SetUniform("light_color", directional_light_ptr->GetDiffuseColor());
        }
        else
        {
            SetUniform("light_enabled", 0);
        }
    }

    void ToonShader::SetTransparentPass(bool transparent) const
    {
        SetUniform("transparent_pass", transparent ? 1 : 0);
    }
} // namespace GLOO