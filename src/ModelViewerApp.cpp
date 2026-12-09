#include "ModelViewerApp.hpp"

#include "gloo/MeshLoader.hpp"
#include "gloo/external.hpp"
#include "gloo/cameras/ArcBallCameraNode.hpp"
#include "gloo/components/CameraComponent.hpp"
#include "gloo/components/LightComponent.hpp"
#include "gloo/components/MaterialComponent.hpp"
#include "gloo/components/RenderingComponent.hpp"
#include "gloo/components/ShadingComponent.hpp"
#include "gloo/lights/DirectionalLight.hpp"
#include "AmbientOcclusion.hpp"

namespace GLOO
{
  ModelViewerApp::ModelViewerApp(const std::string &app_name,
                                 glm::ivec2 window_size,
                                 const std::string &model_path)
      : Application(app_name, window_size), model_path_(model_path) {}

  void ModelViewerApp::SetupScene()
  {
    SceneNode &root = scene_->GetRootNode();

    MeshData mesh_data = MeshLoader::Import(model_path_);
    std::shared_ptr<VertexObject> vertex_obj = std::move(mesh_data.vertex_obj);

    if (vertex_obj->HasNormals())
    {
      std::vector<float> occlusion = ComputeVertexOcclusion(
          vertex_obj->GetPositions(), vertex_obj->GetNormals(),
          vertex_obj->GetIndices());
      auto colors = make_unique<ColorArray>();
      for (float o : occlusion)
        colors->emplace_back(o, o, o, 1.0f);
      vertex_obj->UpdateColors(std::move(colors));
    }

    glm::vec3 min_corner(1e9f), max_corner(-1e9f);
    for (const glm::vec3 &p : vertex_obj->GetPositions())
    {
      min_corner = glm::min(min_corner, p);
      max_corner = glm::max(max_corner, p);
    }
    glm::vec3 center = (min_corner + max_corner) / 2.0f;
    float height = max_corner.y - min_corner.y;

    auto camera_node = make_unique<ArcBallCameraNode>(45.0f, 0.75f, 1.5f * height);
    camera_node->GetTransform().SetPosition(-center);
    camera_node->Calibrate();
    scene_->ActivateCamera(camera_node->GetComponentPtr<CameraComponent>());
    root.AddChild(std::move(camera_node));

    auto light = std::make_shared<DirectionalLight>();
    light->SetDiffuseColor(glm::vec3(1.0f));
    light->SetDirection(glm::vec3(-1.0f, -1.0f, -1.0f));
    auto light_node = make_unique<SceneNode>();
    light_node->CreateComponent<LightComponent>(light);
    root.AddChild(std::move(light_node));

    shader_ = std::make_shared<ToonShader>();
    if (mesh_data.groups.empty())
    {
      auto model_node = make_unique<SceneNode>();
      model_node->CreateComponent<ShadingComponent>(shader_);
      model_node->CreateComponent<RenderingComponent>(vertex_obj);
      root.AddChild(std::move(model_node));
    }
    for (const MeshGroup &group : mesh_data.groups)
    {
      auto group_node = make_unique<SceneNode>();
      group_node->CreateComponent<ShadingComponent>(shader_);
      auto &rendering = group_node->CreateComponent<RenderingComponent>(vertex_obj);
      rendering.SetDrawRange(group.start_face_index, group.num_indices);
      if (group.material != nullptr)
      {
        group_node->CreateComponent<MaterialComponent>(group.material);
        bool seen = false;
        for (const MaterialEntry &entry : materials_)
          seen = seen || entry.material == group.material.get();
        if (!seen)
          materials_.push_back({group.material_name, group.material.get()});
      }
      root.AddChild(std::move(group_node));
    }
  }

  void ModelViewerApp::DrawGUI()
  {
    ImGui::Begin("Cel shading");

    float strength = shader_->GetOcclusionStrength();
    if (ImGui::SliderFloat("Crease darkening", &strength, 0.0f, 2.0f))
      shader_->SetOcclusionStrength(strength);

    for (size_t i = 0; i < materials_.size(); i++)
    {
      ImGui::PushID(static_cast<int>(i));
      std::string label =
          "Material " + std::to_string(i + 1) + ": " + materials_[i].name;
      if (ImGui::TreeNode(label.c_str()))
      {
        RampSettings settings = shader_->GetRamp(materials_[i].material);
        bool changed = ImGui::ColorEdit3("Shadow color", &settings.shadow_tint[0]);
        changed |= ImGui::SliderFloat("Shadow amount", &settings.threshold,
                                      0.0f, 1.0f);
        changed |= ImGui::SliderFloat("Edge softness", &settings.softness,
                                      0.001f, 0.2f);
        if (changed)
          shader_->SetRamp(materials_[i].material, settings);
        ImGui::TreePop();
      }
      ImGui::PopID();
    }

    ImGui::End();
  }
} // namespace GLOO