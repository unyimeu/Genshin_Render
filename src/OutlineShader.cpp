#include "OutlineShader.hpp"

#include <stdexcept>

#include "gloo/components/CameraComponent.hpp"
#include "gloo/components/LightComponent.hpp"
#include "gloo/components/MaterialComponent.hpp"
#include "gloo/components/RenderingComponent.hpp"
#include "gloo/SceneNode.hpp"

namespace GLOO
{
    namespace
    {
        const float kOutlineWidth = 2.0f;
        const float kOutlineBrightness = 0.35f;
    } // namespace

    OutlineShader::OutlineShader()
        : ShaderProgram(std::unordered_map<GLenum, std::string>{
              {GL_VERTEX_SHADER, "outline.vert"},
              {GL_FRAGMENT_SHADER, "outline.frag"}})
    {
    }

    void OutlineShader::AssociateVertexArray(VertexArray &vertex_array) const
    {
        if (!vertex_array.HasPositionBuffer())
        {
            throw std::runtime_error("Outline shader requires vertex positions!");
        }
        if (!vertex_array.HasNormalBuffer())
        {
            throw std::runtime_error("Outline shader requires vertex normals!");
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

    void OutlineShader::SetTargetNode(const SceneNode &node,
                                      const glm::mat4 &model_matrix) const
    {
        VertexArray &vertex_array = node.GetComponentPtr<RenderingComponent>()
                                        ->GetVertexObjectPtr()
                                        ->GetVertexArray();
        AssociateVertexArray(vertex_array);
        SetUniform("smooth_normals_enabled", vertex_array.HasColorBuffer() ? 1 : 0);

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

        SetUniform("outline_width", kOutlineWidth);
        SetUniform("outline_brightness", kOutlineBrightness);
    }

    void OutlineShader::SetCamera(const CameraComponent &camera) const
    {
        SetUniform("view_matrix", camera.GetViewMatrix());
        SetUniform("projection_matrix", camera.GetProjectionMatrix());

        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);
        SetUniform("viewport_width", static_cast<float>(viewport[2]));
        SetUniform("viewport_height", static_cast<float>(viewport[3]));
    }

    void OutlineShader::SetLightSource(const LightComponent &component) const
    {
        auto light_ptr = component.GetLightPtr();
        if (light_ptr == nullptr)
        {
            throw std::runtime_error("Light component has no light attached!");
        }
        SetUniform("light_enabled",
                   light_ptr->GetType() == LightType::Directional ? 1 : 0);
    }

    void OutlineShader::SetTransparentPass(bool transparent) const
    {
        SetUniform("transparent_pass", transparent ? 1 : 0);
    }
} // namespace GLOO