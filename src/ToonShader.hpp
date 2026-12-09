#ifndef TOON_SHADER_H_
#define TOON_SHADER_H_

#include "gloo/shaders/ShaderProgram.hpp"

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

    private:
        void AssociateVertexArray(VertexArray &vertex_array) const;
    };
} // namespace GLOO

#endif