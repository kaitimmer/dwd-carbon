/**
 * Active Pebble Round 2 layout (standard or expanded)
 *
 * @author    Kai Timmer
 * @copyright 2026 Kai Timmer
 * @license   https://www.gnu.org/licenses/gpl-3.0.html GPL-3.0-or-later
 * @link      https://github.com/kaitimmer/dwd-carbon
 */

#include "round_layout.h"

static bool s_expanded;
static RoundLayout s_layout = ROUND_LAYOUT_STANDARD_INIT;

const RoundLayout *round_layout_get(void) { return &s_layout; }

bool round_layout_set_expanded(bool expanded) {
	if (expanded == s_expanded)
		return false;
	s_expanded = expanded;
	s_layout = round_layout(expanded);
	return true;
}
