#ifndef OUTLINE_SHADER_H_
#define OUTLINE_SHADER_H_

#include "gloo/shaders/ShaderProgram.hpp"

namespace GLOO
{
    class OutlineShader : public ShaderProgram
    {
    public:
        OutlineShader();
        void SetTargetNode(const SceneNode &node,
                           const glm::mat4 &model_matrix) const override;
        void SetCamera(const CameraComponent &camera) const override;
        void SetLightSource(const LightComponent &component) const override;
        void SetTransparentPass(bool transparent) const override;
        bool CullsFrontFaces() const override
        {
            return true;
        }

    private:
        void AssociateVertexArray(VertexArray &vertex_array) const;
    };
} // namespace GLOO

#endif