#include "ModelViewerApp.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <tuple>
#include <vector>

#include "gloo/MeshLoader.hpp"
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
  namespace
  {
    std::vector<glm::vec3> ComputeSmoothNormals(const PositionArray &positions,
                                                const NormalArray &normals)
    {
      std::map<std::tuple<float, float, float>, glm::vec3> sums;
      for (size_t i = 0; i < positions.size(); i++)
      {
        const glm::vec3 &p = positions[i];
        auto key = std::make_tuple(p.x, p.y, p.z);
        auto itr = sums.find(key);
        if (itr == sums.end())
          sums[key] = normals[i];
        else
          itr->second += normals[i];
      }
      std::vector<glm::vec3> smooth(positions.size());
      for (size_t i = 0; i < positions.size(); i++)
      {
        const glm::vec3 &p = positions[i];
        glm::vec3 sum = sums[std::make_tuple(p.x, p.y, p.z)];
        float len = glm::length(sum);
        smooth[i] = len > 1e-6f ? sum / len : normals[i];
      }
      return smooth;
    }

    bool TrianglesAreClockwise(const PositionArray &positions,
                               const NormalArray &normals,
                               const IndexArray &indices)
    {
      size_t clockwise = 0;
      size_t counterclockwise = 0;
      for (size_t t = 0; t + 2 < indices.size(); t += 3)
      {
        unsigned int a = indices[t], b = indices[t + 1], c = indices[t + 2];
        glm::vec3 face_direction = glm::cross(positions[b] - positions[a],
                                              positions[c] - positions[a]);
        float agreement =
            glm::dot(face_direction, normals[a] + normals[b] + normals[c]);
        if (agreement < 0.0f)
          clockwise++;
        else if (agreement > 0.0f)
          counterclockwise++;
      }
      return clockwise > counterclockwise;
    }

    bool NameContainsAny(const std::string &name,
                         const std::vector<std::string> &keywords)
    {
      std::string lower = name;
      std::transform(lower.begin(), lower.end(), lower.begin(), [](char c)
                     { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; });
      for (const std::string &keyword : keywords)
      {
        if (lower.find(keyword) != std::string::npos)
          return true;
      }
      return false;
    }

    bool IsFaceMaterialName(const std::string &name)
    {
      return NameContainsAny(name,
                             {"\u989c", "\u9854", "\u984f", "\u8138", "face"});
    }

    bool IsHairMaterialName(const std::string &name)
    {
      return NameContainsAny(name, {"\u9aea", "\u9aee", "\u53d1", "hair"});
    }

    bool IsMetalMaterialName(const std::string &name)
    {
      return NameContainsAny(name, {"\u9970", "\u98fe", "\u91d1", "\u5fbd",
                                    "metal", "acc"});
    }
  } // namespace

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
      std::vector<glm::vec3> smooth_normals = ComputeSmoothNormals(
          vertex_obj->GetPositions(), vertex_obj->GetNormals());
      auto colors = make_unique<ColorArray>();
      for (size_t i = 0; i < occlusion.size(); i++)
        colors->emplace_back(occlusion[i], smooth_normals[i]);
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
    glm::vec3 face_center(center.x, max_corner.y - 0.085f * height, center.z);

    auto camera_node = make_unique<ArcBallCameraNode>(45.0f, 0.75f, 2.3f * height);
    camera_node->GetTransform().SetPosition(-face_center);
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
    outline_shader_ = std::make_shared<OutlineShader>();
    if (vertex_obj->HasNormals())
    {
      outline_shader_->SetTrianglesClockwise(TrianglesAreClockwise(
          vertex_obj->GetPositions(), vertex_obj->GetNormals(),
          vertex_obj->GetIndices()));
    }
    if (mesh_data.groups.empty())
    {
      auto model_node = make_unique<SceneNode>();
      model_node->CreateComponent<ShadingComponent>(shader_);
      model_node->CreateComponent<RenderingComponent>(vertex_obj);
      root.AddChild(std::move(model_node));

      auto outline_node = make_unique<SceneNode>();
      outline_node->CreateComponent<ShadingComponent>(outline_shader_);
      outline_node->CreateComponent<RenderingComponent>(vertex_obj);
      root.AddChild(std::move(outline_node));
    }

    const MeshGroup *face_group = nullptr;
    for (const MeshGroup &group : mesh_data.groups)
    {
      if (group.material == nullptr || group.material->GetDiffuseTexture() == nullptr)
        continue;
      if (!IsFaceMaterialName(group.material_name))
        continue;
      if (face_group == nullptr || group.num_indices > face_group->num_indices)
        face_group = &group;
    }
    if (face_group != nullptr && vertex_obj->HasNormals())
    {
      const PositionArray &positions = vertex_obj->GetPositions();
      const NormalArray &normals = vertex_obj->GetNormals();
      const IndexArray &indices = vertex_obj->GetIndices();
      size_t start = face_group->start_face_index;
      size_t end = start + face_group->num_indices;

      glm::vec3 head_center(0.0f), forward(0.0f);
      for (size_t k = start; k < end; k++)
      {
        head_center += positions[indices[k]];
        forward += normals[indices[k]];
      }
      head_center /= static_cast<float>(end - start);
      forward.y = 0.0f;
      forward = glm::length(forward) > 1e-6f ? glm::normalize(forward)
                                             : glm::vec3(0.0f, 0.0f, 1.0f);
      glm::vec3 right = glm::normalize(glm::cross(glm::vec3(0.0f, 1.0f, 0.0f),
                                                  forward));
      float half_width = 1e-4f;
      for (size_t k = start; k < end; k++)
      {
        float x = std::abs(glm::dot(positions[indices[k]] - head_center, right));
        half_width = std::max(half_width, x);
      }
      shader_->SetFace(face_group->material->GetDiffuseTexture().get(),
                       head_center, forward, right, half_width);
    }

    for (const MeshGroup &group : mesh_data.groups)
    {
      auto group_node = make_unique<SceneNode>();
      group_node->CreateComponent<ShadingComponent>(shader_);
      auto &rendering = group_node->CreateComponent<RenderingComponent>(vertex_obj);
      rendering.SetDrawRange(group.start_face_index, group.num_indices);

      auto outline_node = make_unique<SceneNode>();
      outline_node->CreateComponent<ShadingComponent>(outline_shader_);
      auto &outline_rendering =
          outline_node->CreateComponent<RenderingComponent>(vertex_obj);
      outline_rendering.SetDrawRange(group.start_face_index, group.num_indices);

      if (group.material != nullptr)
      {
        group_node->CreateComponent<MaterialComponent>(group.material);
        outline_node->CreateComponent<MaterialComponent>(group.material);
        if (IsHairMaterialName(group.material_name))
          shader_->AddHairMaterial(group.material.get());
        else if (IsMetalMaterialName(group.material_name))
          shader_->AddMetalMaterial(group.material.get());
      }
      root.AddChild(std::move(group_node));
      root.AddChild(std::move(outline_node));
    }
  }
} // namespace GLOO