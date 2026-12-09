#ifndef MODEL_VIEWER_APP_H_
#define MODEL_VIEWER_APP_H_

#include "gloo/Application.hpp"

namespace GLOO
{
  class ModelViewerApp : public Application
  {
  public:
    ModelViewerApp(const std::string &app_name, glm::ivec2 window_size,
                   const std::string &model_path);
    void SetupScene() override;

  private:
    std::string model_path_;
  };
} // namespace GLOO

#endif