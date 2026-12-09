#ifndef MODEL_VIEWER_APP_H_
#define MODEL_VIEWER_APP_H_

#include <memory>
#include <string>
#include <vector>

#include "gloo/Application.hpp"
#include "gloo/Material.hpp"
#include "ToonShader.hpp"

namespace GLOO
{
  class ModelViewerApp : public Application
  {
  public:
    ModelViewerApp(const std::string &app_name, glm::ivec2 window_size,
                   const std::string &model_path);
    void SetupScene() override;

  protected:
    void DrawGUI() override;

  private:
    struct MaterialEntry
    {
      std::string name;
      const Material *material;
    };

    std::string model_path_;
    std::shared_ptr<ToonShader> shader_;
    std::vector<MaterialEntry> materials_;
  };
} // namespace GLOO

#endif