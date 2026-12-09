#ifndef MODEL_VIEWER_APP_H_
#define MODEL_VIEWER_APP_H_

#include "gloo/Application.hpp"

namespace GLOO {
class ModelViewerApp : public Application {
 public:
  ModelViewerApp(const std::string& app_name, glm::ivec2 window_size);
  void SetupScene() override;
};
}  // namespace GLOO

#endif