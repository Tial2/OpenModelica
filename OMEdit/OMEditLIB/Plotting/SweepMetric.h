/*
 * This file is part of OpenModelica.
 *
 * Copyright (c) 1998-2026, Open Source Modelica Consortium (OSMC),
 * c/o Linköpings universitet, Department of Computer and Information Science,
 * SE-58183 Linköping, Sweden.
 *
 * All rights reserved.
 *
 * THIS PROGRAM IS PROVIDED UNDER THE TERMS OF AGPL VERSION 3 LICENSE OR
 * THIS OSMC PUBLIC LICENSE (OSMC-PL) VERSION 1.8.
 * ANY USE, REPRODUCTION OR DISTRIBUTION OF THIS PROGRAM CONSTITUTES
 * RECIPIENT'S ACCEPTANCE OF THE OSMC PUBLIC LICENSE OR THE GNU AGPL
 * VERSION 3, ACCORDING TO RECIPIENTS CHOICE.
 *
 * The OpenModelica software and the OSMC (Open Source Modelica Consortium)
 * Public License (OSMC-PL) are obtained from OSMC, either from the above
 * address, from the URLs:
 * http://www.openmodelica.org or
 * https://github.com/OpenModelica/ or
 * http://www.ida.liu.se/projects/OpenModelica,
 * and in the OpenModelica distribution.
 *
 * GNU AGPL version 3 is obtained from:
 * https://www.gnu.org/licenses/licenses.html#GPL
 *
 * This program is distributed WITHOUT ANY WARRANTY; without
 * even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE, EXCEPT AS EXPRESSLY SET FORTH
 * IN THE BY RECIPIENT SELECTED SUBSIDIARY LICENSE CONDITIONS OF OSMC-PL.
 *
 * See the full OSMC Public License conditions for more details.
 *
 */

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>

namespace SweepMetric {

enum Kind { Final, Minimum, Maximum, Average, Integral, Overshoot, Settling };

inline std::optional<double> evaluate(Kind kind, const double *time, const double *y, std::size_t count)
{
  if (!count || !time || !y) return std::nullopt;
  const double last = y[count - 1];
  if (!std::isfinite(last)) return std::nullopt;
  if (kind == Final) return last;

  const double change = last - y[0];
  double low = y[0], high = y[0], area = 0;
  std::size_t settled = 0;
  for (std::size_t i = 0; i < count; ++i) {
    if (!std::isfinite(y[i]) || !std::isfinite(time[i]) || (i && time[i] < time[i-1])) return std::nullopt;
    low = std::min(low, y[i]);
    high = std::max(high, y[i]);
    if (std::abs(y[i] - last) > 0.02 * std::abs(change)) settled = i + 1;
    // Both sides of an event contribute to extrema, but the jump itself has zero duration.
    if (i && time[i] > time[i-1]) area += (0.5 * y[i-1] + 0.5 * y[i]) * (time[i] - time[i-1]);
  }

  const double duration = time[count-1] - time[0];
  double value;
  switch (kind) {
    case Minimum: return low;
    case Maximum: return high;
    case Average:
      if (duration <= 0) return std::nullopt;
      value = area / duration;
      break;
    case Integral: value = area; break;
    case Overshoot:
      if (change == 0 || !std::isfinite(change)) return std::nullopt;
      value = 100 * ((change > 0 ? high : low) - last) / change;
      break;
    case Settling:
      if (duration <= 0 || !std::isfinite(change)) return std::nullopt;
      value = time[settled] - time[0];
      break;
    default: return std::nullopt;
  }
  if (!std::isfinite(value)) return std::nullopt;
  return value;
}

} // namespace SweepMetric
