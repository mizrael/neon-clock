#pragma once

#include "board.hpp"

namespace layout {
constexpr int W = 320, H = 240;
constexpr bool SCALED = board::SCALE_NUM != board::SCALE_DEN;
constexpr int S(int v) { return v * board::SCALE_NUM / board::SCALE_DEN; }
constexpr int OX = (board::WIDTH - S(W)) / 2;
constexpr int X(int v) { return OX + S(v); }
constexpr int logicalX(int x) { return (x - OX) * board::SCALE_DEN / board::SCALE_NUM; }
constexpr int logicalY(int y) { return y * board::SCALE_DEN / board::SCALE_NUM; }
}
