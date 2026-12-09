#ifndef TOON_SHADER_H_
#define TOON_SHADER_H_

#include <memory>
#include <unordered_set>

#include "gloo/shaders/ShaderProgram.hpp"
#include "gloo/Material.hpp"
#include "gloo/gl_wrapper/Texture.hpp"

namespace GLOO
{
    class ToonShader : public ShaderProgram
    {
    public:
        ToonShader();
        void SetTargetNode(const SceneNode &node,
                           const glm::mat4 &model_matrix) const override;
        void SetCamera(const CameraComponent &camera) const override;
        void SetLightSource(const LightComponent &component) const override;
        void SetTransparentPass(bool transparent) const override;
        void SetSceneDepth(const Texture &depth_texture) const override;

        void SetFace(const Texture *face_texture,
                     const glm::vec3 &center,
                     const glm::vec3 &forward,
                     const glm::vec3 &right,
                     float half_width);
        void AddHairMaterial(const Material *material)
        {
            hair_materials_.insert(material);
        }
        void AddMetalMaterial(const Material *material)
        {
            metal_materials_.insert(material);
        }

    private:
        void AssociateVertexArray(VertexArray &vertex_array) const;

        std::unique_ptr<Texture> ramp_texture_;

        const Texture *face_texture_{nullptr};
        glm::vec3 face_center_{0.0f};
        glm::vec3 face_forward_{0.0f, 0.0f, 1.0f};
        glm::vec3 face_right_{1.0f, 0.0f, 0.0f};
        float face_half_width_{1.0f};

        std::unordered_set<const Material *> hair_materials_;
        std::unordered_set<const Material *> metal_materials_;
    };
} // namespace GLOO

#endif