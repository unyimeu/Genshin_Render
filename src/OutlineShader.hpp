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

        void SetWidth(float width)
        {
            width_ = width;
        }
        float GetWidth() const
        {
            return width_;
        }
        void SetBrightness(float brightness)
        {
            brightness_ = brightness;
        }
        float GetBrightness() const
        {
            return brightness_;
        }

    private:
        void AssociateVertexArray(VertexArray &vertex_array) const;

        float width_{2.0f};
        float brightness_{0.35f};
    };
} // namespace GLOO

#endif