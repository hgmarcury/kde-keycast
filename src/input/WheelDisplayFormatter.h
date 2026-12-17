#pragma once

#include <QString>

namespace KDEKeyCast {

class WheelDisplayFormatter {
public:
  static QString displayName(const QString &axisName, double axisValue,
                             bool shiftPressed, bool compactMode);
};

} // namespace KDEKeyCast
