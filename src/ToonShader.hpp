#ifndef TOON_SHADER_H_
#define TOON_SHADER_H_

#include <memory>
#include <unordered_map>

#include "gloo/Material.hpp"
#include "gloo/shaders/ShaderProgram.hpp"
#include "gloo/gl_wrapper/Texture.hpp"

namespace GLOO
{
    struct RampSettings
    {
        glm::vec3 shadow_tint{0.75f, 0.68f, 0.78f};
        float threshold{0.5f};
        float softness{0.015f};
    };

    class ToonShader : public ShaderProgram
    {
    public:
        ToonShader();
        void SetTargetNode(const SceneNode &node,
                           const glm::mat4 &model_matrix) const override;
        void SetCamera(const CameraComponent &camera) const override;
        void SetLightSource(const LightComponent &component) const override;
        void SetTransparentPass(bool transparent) const override;

        void SetRamp(const Material *material, const RampSettings &settings);
        RampSettings GetRamp(const Material *material) const;

        void SetOcclusionStrength(float strength)
        {
            occlusion_strength_ = strength;
        }
        float GetOcclusionStrength() const
        {
            return occlusion_strength_;
        }

    private:
        struct Ramp
        {
            RampSettings settings;
            std::unique_ptr<Texture> texture;
        };

        void AssociateVertexArray(VertexArray &vertex_array) const;
        static void UpdateRampTexture(Ramp &ramp);

        Ramp default_ramp_;
        std::unordered_map<const Material *, Ramp> ramps_;
        float occlusion_strength_{1.0f};
    };
} // namespace GLOO

#endif