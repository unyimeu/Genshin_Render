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
        GLenum GetCulledFace() const override
        {
            return culled_face_;
        }
        void SetTrianglesClockwise(bool clockwise)
        {
            culled_face_ = clockwise ? GL_BACK : GL_FRONT;
        }

    private:
        void AssociateVertexArray(VertexArray &vertex_array) const;

        GLenum culled_face_{GL_FRONT};
    };
} // namespace GLOO

#endif