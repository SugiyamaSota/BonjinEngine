#pragma once

namespace Bonjin {

// 計算の誤差を無視するためのしきい値
// （長さや時間がほぼ 0 かどうかの判定、0 除算よけの最小値に使う）
inline constexpr float kEpsilon = 0.001f;

} // namespace Bonjin
