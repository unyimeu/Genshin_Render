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
        std::unique_ptr<Texture> MakeRampTexture()
        {
            return make_unique<Texture>(TextureConfig{
                {GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE},
                {GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE}});
        }
    } // namespace

    ToonShader::ToonShader()
        : ShaderProgram(std::unordered_map<GLenum, std::string>{
              {GL_VERTEX_SHADER, "toon.vert"},
              {GL_FRAGMENT_SHADER, "toon.frag"}})
    {
        default_ramp_.texture = MakeRampTexture();
        UpdateRampTexture(default_ramp_);
    }

    void ToonShader::UpdateRampTexture(Ramp &ramp)
    {
        const size_t kRampWidth = 256;
        const RampSettings &settings = ramp.settings;
        Image image(kRampWidth, 1);
        for (size_t i = 0; i < kRampWidth; i++)
        {
            float u = (i + 0.5f) / kRampWidth;
            float lit = glm::smoothstep(settings.threshold - settings.softness,
                                        settings.threshold + settings.softness, u);
            image.SetPixel(i, 0, glm::mix(settings.shadow_tint, glm::vec3(1.0f), lit));
        }
        ramp.texture->BindToUnit(1);
        ramp.texture->UpdateImage(image);
    }

    void ToonShader::SetRamp(const Material *material,
                             const RampSettings &settings)
    {
        Ramp &ramp = ramps_[material];
        if (ramp.texture == nullptr)
            ramp.texture = MakeRampTexture();
        ramp.settings = settings;
        UpdateRampTexture(ramp);
    }

    RampSettings ToonShader::GetRamp(const Material *material) const
    {
        auto itr = ramps_.find(material);
        if (itr == ramps_.end())
            return default_ramp_.settings;
        return itr->second.settings;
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

        auto ramp_itr = ramps_.find(material_ptr);
        const Ramp &ramp = ramp_itr != ramps_.end() ? ramp_itr->second : default_ramp_;
        ramp.texture->BindToUnit(1);
        SetUniform("ramp_texture", 1);
        SetUniform("occlusion_strength", occlusion_strength_);
    }

    void ToonShader::SetCamera(const CameraComponent &camera) const
    {
        SetUniform("view_matrix", camera.GetViewMatrix());
        SetUniform("projection_matrix", camera.GetProjectionMatrix());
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