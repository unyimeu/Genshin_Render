#include "ObjParser.hpp"

#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <tuple>
#include <vector>

#include "gloo/utils.hpp"

namespace GLOO
{
  ObjParser::ParsedData ObjParser::Parse(const std::string &file_path,
                                         bool &success)
  {
    success = false;
    std::fstream fs(file_path);
    if (!fs)
    {
      std::cerr << "ERROR: Unable to open OBJ file " + file_path + "!"
                << std::endl;
      return {};
    }

    std::string base_path = GetBasePath(file_path);

    ParsedData data;
    MaterialDict material_dict;

    // Positions, texture coordinates and normals exactly as listed in the file.
    // In an OBJ file, each face corner can use a different index for each of
    // these, so below we create one vertex per unique combination that is used.
    std::vector<glm::vec3> file_positions;
    std::vector<glm::vec2> file_tex_coords;
    std::vector<glm::vec3> file_normals;
    std::map<std::tuple<int, int, int>, unsigned int> vertex_indices;

    MeshGroup current_group;
    std::string line;
    while (std::getline(fs, line))
    {
      std::stringstream ss(line);
      std::string command;
      ss >> command;
      if (command == "#" || command == "")
      {
        continue;
      }
      else if (command == "v")
      {
        glm::vec3 p;
        ss >> p.x >> p.y >> p.z;
        file_positions.push_back(p);
      }
      else if (command == "vn")
      {
        glm::vec3 n;
        ss >> n.x >> n.y >> n.z;
        file_normals.push_back(n);
      }
      else if (command == "vt")
      {
        glm::vec2 uv;
        ss >> uv.s >> uv.t;
        file_tex_coords.push_back(uv);
      }
      else if (command == "f")
      {
        if (data.indices == nullptr)
          data.indices = make_unique<IndexArray>();
        if (data.positions == nullptr)
          data.positions = make_unique<PositionArray>();
        if (!file_normals.empty() && data.normals == nullptr)
          data.normals = make_unique<NormalArray>();
        if (!file_tex_coords.empty() && data.tex_coords == nullptr)
          data.tex_coords = make_unique<TexCoordArray>();

        // Each corner looks like "v", "v/vt", "v//vn" or "v/vt/vn".
        std::vector<unsigned int> corners;
        std::string str;
        while (ss >> str)
        {
          std::vector<std::string> parts = Split(str, '/');
          // Minus 1 because OBJ indices start with 1. -1 means "not given".
          int v = std::stoi(parts[0]) - 1;
          int vt = (parts.size() > 1 && !parts[1].empty())
                       ? std::stoi(parts[1]) - 1
                       : -1;
          int vn = (parts.size() > 2 && !parts[2].empty())
                       ? std::stoi(parts[2]) - 1
                       : -1;

          auto key = std::make_tuple(v, vt, vn);
          auto itr = vertex_indices.find(key);
          if (itr != vertex_indices.end())
          {
            // This combination was already turned into a vertex; reuse it.
            corners.push_back(itr->second);
            continue;
          }

          // New combination: add a vertex for it.
          unsigned int index = static_cast<unsigned int>(data.positions->size());
          vertex_indices[key] = index;
          data.positions->push_back(file_positions.at(v));
          if (data.normals != nullptr)
            data.normals->push_back(vn >= 0 ? file_normals.at(vn)
                                            : glm::vec3(0.0f));
          if (data.tex_coords != nullptr)
            data.tex_coords->push_back(vt >= 0 ? file_tex_coords.at(vt)
                                               : glm::vec2(0.0f));
          corners.push_back(index);
        }

        // Split faces with more than 3 corners into triangles.
        for (size_t k = 1; k + 1 < corners.size(); k++)
        {
          data.indices->push_back(corners[0]);
          data.indices->push_back(corners[k]);
          data.indices->push_back(corners[k + 1]);
        }
      }
      else if (command == "g")
      {
        if (current_group.name != "")
        {
          current_group.num_indices =
              data.indices->size() - current_group.start_face_index;
          data.groups.push_back(std::move(current_group));
        }
        ss >> current_group.name;
        if (data.indices == nullptr)
          current_group.start_face_index = 0;
        else
          current_group.start_face_index = data.indices->size();
      }
      else if (command == "usemtl")
      {
        ss >> current_group.material_name;
      }
      else if (command == "mtllib")
      {
        std::string mtl_file;
        ss >> mtl_file;
        material_dict = ParseMTL(base_path + mtl_file);
      }
      else if (command == "o" || command == "s")
      {
        std::cout << "Skipped command: " << command << std::endl;
      }
      else
      {
        std::cerr << "Unknown obj command: " << command << std::endl;
        success = false;
        continue;
      }
    }

    if (current_group.name != "")
    {
      current_group.num_indices =
          data.indices->size() - current_group.start_face_index;
      data.groups.push_back(std::move(current_group));
    }

    // Associate materials.
    for (auto &g : data.groups)
    {
      auto itr = material_dict.find(g.material_name);
      if (itr != material_dict.end())
        g.material = itr->second;
    }

    success = true;
    return data;
  }

  ObjParser::MaterialDict ObjParser::ParseMTL(const std::string &file_path)
  {
    std::fstream fs(file_path);
    if (!fs)
    {
      std::cerr << "ERROR: Unable to open MTL file " + file_path + "!"
                << std::endl;
      return {};
    }
    std::string base_path = GetBasePath(file_path);

    MaterialDict dict;
    std::string line;
    std::shared_ptr<Material> cur_mtl;
    std::string cur_name;
    while (std::getline(fs, line))
    {
      std::stringstream ss(line);
      std::string command;
      ss >> command;
      if (command == "#" || command == "")
      {
        continue;
      }
      else if (command == "newmtl")
      {
        if (cur_mtl != nullptr)
        {
          dict[cur_name] = std::move(cur_mtl);
        }
        ss >> cur_name;
        cur_mtl = std::make_shared<Material>();
      }
      else if (command == "Ns")
      {
        float shininess;
        ss >> shininess;
        cur_mtl->SetShininess(shininess);
      }
      else if (command == "Ka" || command == "Kd" || command == "Ks")
      {
        glm::vec3 color;
        ss >> color.r >> color.g >> color.b;
        if (command == "Ka")
          cur_mtl->SetAmbientColor(color);
        else if (command == "Kd")
          cur_mtl->SetDiffuseColor(color);
        else
        {
          assert(command == "Ks");
          cur_mtl->SetSpecularColor(color);
        }
      }
      else if (command == "map_Ka" || command == "map_Kd" ||
               command == "map_Ks")
      {
        std::string image_file;
        ss >> image_file;
        auto img = Image::LoadPNG(base_path + image_file, false);
        auto texture = std::make_shared<Texture>();
        texture->UpdateImage(*img);
        if (command == "map_Ka")
          cur_mtl->SetAmbientTexture(texture);
        else if (command == "map_Kd")
        {
          cur_mtl->SetDiffuseTexture(texture);
        }
        else
        {
          assert(command == "map_Ks");
          cur_mtl->SetSpecularTexture(texture);
        }
      }
      else if (command == "map_bump")
      {
        // Skip bump map for now.
      }
      else
      {
        std::cerr << "Unknown mtl command: " << command << std::endl;
        continue;
      }
    }
    if (cur_mtl != nullptr)
    {
      dict[cur_name] = std::move(cur_mtl);
    }

    return dict;
  }
} // namespace GLOO