/**
 * Active Pebble Round 2 layout (standard or expanded), see round_geometry.h.
 *
 * @author    Kai Timmer
 * @copyright 2026 Kai Timmer
 * @license   https://www.gnu.org/licenses/gpl-3.0.html GPL-3.0-or-later
 * @link      https://github.com/kaitimmer/dwd-carbon
 */

#pragma once

#include "round_geometry.h"
#include <stdbool.h>

// Layout used by all round layers when they draw.
const RoundLayout *round_layout_get(void);

// Select the expanded layout (both clock labels hidden). Returns true when
// the layout changed, so the caller can re-frame and redraw.
bool round_layout_set_expanded(bool expanded);
