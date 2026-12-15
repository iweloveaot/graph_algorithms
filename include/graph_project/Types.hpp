#pragma once

#include <cstdint>
#include <limits>

using VertexId = std::uint32_t;
using EdgeId = std::uint32_t;
using ColorId = std::uint32_t;
using Weight = std::int32_t;
using Distance = std::uint64_t;

inline constexpr VertexId noVertex = 0;
inline constexpr EdgeId noEdge = 0;
inline constexpr ColorId noColor = 0;
inline constexpr Weight defaultWeight = 1;
inline constexpr Distance unreachable = std::numeric_limits<Distance>::max();

enum class CoreError {
    CapacityExceeded,
    OutOfMemory,
    InvalidVertex,
    InvalidEdge,
    LoopNotAllowed,
    InvalidWeight,
    InvalidMarksSize,
    InvalidColoringMethod,
    InvalidPath,
    InvalidFrontier,
    ElementOperationFailed
};
