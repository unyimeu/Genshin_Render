#ifndef MODEL_VIEWER_APP_H_
#define MODEL_VIEWER_APP_H_

#include <memory>
#include <string>
#include <vector>

#include "gloo/Application.hpp"
#include "OutlineShader.hpp"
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
    std::string model_path_;
    std::shared_ptr<ToonShader> shader_;
    std::shared_ptr<OutlineShader> outline_shader_;
    std::vector<SceneNode *> outline_nodes_;
    bool show_outlines_{true};
  };
} // namespace GLOO

#endif