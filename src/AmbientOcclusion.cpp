#include "AmbientOcclusion.hpp"

#include <algorithm>
#include <cmath>

namespace GLOO
{
    namespace
    {
        const int kGridResolution = 160;
        const int kNumRays = 32;
        const float kRadiusFraction = 0.06f;

        class VoxelGrid
        {
        public:
            VoxelGrid(const glm::vec3 &min_corner, const glm::vec3 &max_corner)
            {
                glm::vec3 extent = max_corner - min_corner;
                float longest = std::max(extent.x, std::max(extent.y, extent.z));
                cell_size_ = longest / kGridResolution;
                origin_ = min_corner - glm::vec3(cell_size_);
                dims_ = glm::ivec3(extent / cell_size_) + glm::ivec3(3);
                cells_.assign(size_t(dims_.x) * dims_.y * dims_.z, false);
            }

            float GetCellSize() const
            {
                return cell_size_;
            }

            void Mark(const glm::vec3 &p)
            {
                glm::ivec3 c = ToCell(p);
                if (Inside(c))
                    cells_[Index(c)] = true;
            }

            bool IsFilled(const glm::vec3 &p) const
            {
                glm::ivec3 c = ToCell(p);
                return Inside(c) && cells_[Index(c)];
            }

        private:
            glm::ivec3 ToCell(const glm::vec3 &p) const
            {
                return glm::ivec3(glm::floor((p - origin_) / cell_size_));
            }
            bool Inside(const glm::ivec3 &c) const
            {
                return c.x >= 0 && c.y >= 0 && c.z >= 0 && c.x < dims_.x &&
                       c.y < dims_.y && c.z < dims_.z;
            }
            size_t Index(const glm::ivec3 &c) const
            {
                return (size_t(c.z) * dims_.y + c.y) * dims_.x + c.x;
            }

            glm::vec3 origin_;
            glm::ivec3 dims_;
            float cell_size_;
            std::vector<bool> cells_;
        };

        std::vector<glm::vec3> MakeSphereDirections(int count)
        {
            std::vector<glm::vec3> directions;
            const float golden_angle = 2.39996323f;
            for (int i = 0; i < count; i++)
            {
                float y = 1.0f - 2.0f * (i + 0.5f) / count;
                float r = std::sqrt(1.0f - y * y);
                float theta = golden_angle * i;
                directions.emplace_back(r * std::cos(theta), y, r * std::sin(theta));
            }
            return directions;
        }
    } // namespace

    std::vector<float> ComputeVertexOcclusion(const PositionArray &positions,
                                              const NormalArray &normals,
                                              const IndexArray &indices)
    {
        std::vector<float> occlusion(positions.size(), 1.0f);
        if (positions.empty() || normals.size() != positions.size())
            return occlusion;

        glm::vec3 min_corner(1e9f), max_corner(-1e9f);
        for (const glm::vec3 &p : positions)
        {
            min_corner = glm::min(min_corner, p);
            max_corner = glm::max(max_corner, p);
        }
        VoxelGrid grid(min_corner, max_corner);
        float cell = grid.GetCellSize();

        for (size_t t = 0; t + 2 < indices.size(); t += 3)
        {
            const glm::vec3 &a = positions[indices[t]];
            const glm::vec3 &b = positions[indices[t + 1]];
            const glm::vec3 &c = positions[indices[t + 2]];
            float longest_edge = std::max(glm::length(b - a),
                                          std::max(glm::length(c - b), glm::length(a - c)));
            int steps = std::max(1, int(std::ceil(longest_edge / (0.5f * cell))));
            for (int i = 0; i <= steps; i++)
            {
                for (int j = 0; i + j <= steps; j++)
                {
                    float u = float(i) / steps;
                    float v = float(j) / steps;
                    grid.Mark(a + u * (b - a) + v * (c - a));
                }
            }
        }

        std::vector<glm::vec3> directions = MakeSphereDirections(kNumRays * 2);
        float radius = kRadiusFraction * (max_corner.y - min_corner.y);
        float step = 0.5f * cell;
        float start_offset = 2.0f * cell;

        for (size_t v = 0; v < positions.size(); v++)
        {
            glm::vec3 n = normals[v];
            float len = glm::length(n);
            if (len < 1e-6f)
                continue;
            n /= len;
            glm::vec3 origin = positions[v] + start_offset * n;

            float blocked = 0.0f;
            float total = 0.0f;
            for (const glm::vec3 &d : directions)
            {
                float weight = glm::dot(d, n);
                if (weight <= 0.0f)
                    continue;
                total += weight;
                for (float s = 0.0f; s < radius; s += step)
                {
                    if (grid.IsFilled(origin + s * d))
                    {
                        blocked += weight;
                        break;
                    }
                }
            }
            if (total > 0.0f)
                occlusion[v] = 1.0f - blocked / total;
        }
        return occlusion;
    }
} // namespace GLOO