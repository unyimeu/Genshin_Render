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

        void SetRamp(const glm::vec3 &shadow_tint, float threshold, float softness);

    private:
        void AssociateVertexArray(VertexArray &vertex_array) const;

        std::unique_ptr<Texture> ramp_texture_;
    };
} // namespace GLOO

#endif