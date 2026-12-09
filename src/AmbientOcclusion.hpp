#ifndef AMBIENT_OCCLUSION_H_
#define AMBIENT_OCCLUSION_H_

#include <vector>

#include "gloo/alias_types.hpp"

namespace GLOO
{
    std::vector<float> ComputeVertexOcclusion(const PositionArray &positions,
                                              const NormalArray &normals,
                                              const IndexArray &indices);
} // namespace GLOO

#endif