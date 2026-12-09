#ifndef TOON_SHADER_H_
#define TOON_SHADER_H_

#include <memory>

#include "gloo/shaders/ShaderProgram.hpp"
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

    private:
        void AssociateVertexArray(VertexArray &vertex_array) const;

        std::unique_ptr<Texture> ramp_texture_;

        const Texture *face_texture_{nullptr};
        glm::vec3 face_center_{0.0f};
        glm::vec3 face_forward_{0.0f, 0.0f, 1.0f};
        glm::vec3 face_right_{1.0f, 0.0f, 0.0f};
        float face_half_width_{1.0f};
    };
} // namespace GLOO

#endif