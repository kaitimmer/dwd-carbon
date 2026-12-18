/**
 * Round (Pebble Round 2 / gabbro, 260x260) layout geometry
 *
 * Pure integer math with no Pebble dependency so it can be compiled and
 * checked on the host (scripts/test-round-geometry.c).
 *
 * @author    Kai Timmer
 * @copyright 2026 Kai Timmer
 * @license   https://www.gnu.org/licenses/gpl-3.0.html GPL-3.0-or-later
 * @link      https://github.com/kaitimmer/dwd-carbon
 */

#pragma once

#define ROUND_SIZE 260
#define ROUND_R (ROUND_SIZE / 2)

// 24 hourly columns centered on the screen; every layer shares them.
#define ROUND_HOURS 24
// Gap between the circle edge and the temperature fill.
#define ROUND_BOTTOM_INSET 2
// Sun marker reach (rays) from its center; moon and halo are smaller.
#define ROUND_MARKER_REACH 6

// Frame height shared by the daylight and row layers (screen coordinates);
// must cover rows_bottom of every layout.
#define ROUND_BAND_AREA_H 80
// The temperature layer frame starts here in both layouts.
#define ROUND_TEMP_FRAME_Y 176
// Event glyph (icon font 12) box height; the clock block is TL_TIME_BLOCK_H
// tall on gabbro (8 + 62 + 22).
#define ROUND_EVENT_GLYPH_H 12
#define ROUND_CLOCK_BLOCK_H 92

// One layout per clock-label state. Rows (cloud, precipitation, event) are
// straight and span the same 24 columns as the arc and temperature graph, so
// they must clear the arc (and the sun/moon markers) at those columns.
//   standard: a TZ or AM/PM label is visible, so the arc is a shallow curve
//             over 168px (7px columns).
//   expanded: both labels are hidden, the space beside the clock is free, so
//             columns widen to 8px (192px), the arc bends down along the
//             circle, and the rows and temperature plot move to fit.
typedef struct {
	int col_w;
	int arc_apex;   // arc y at the center
	int arc_radius; // radius of the shallow circle the arc follows
	int cloud_y, cloud_h;
	int precip_y, precip_h;
	int event_y, event_h;
	int rows_bottom;
	int icon_row_y, icon_row_h;
	int temp_top, temp_bottom; // plot box; the fill continues to the edge
	int time_dy;               // clock block offset from screen center
} RoundLayout;

#define ROUND_LAYOUT_STANDARD_INIT                                             \
	{7, 9, 159, 40, 13, 53, 7, 60, 8, 68, 68, 18, 184, 220, 0}
#define ROUND_LAYOUT_EXPANDED_INIT                                             \
	{8, 9, 148, 48, 13, 61, 7, 68, 12, 80, 80, 18, 184, 212, 8}

static inline RoundLayout round_layout(int expanded) {
	RoundLayout l = expanded ? (RoundLayout)ROUND_LAYOUT_EXPANDED_INIT
	                         : (RoundLayout)ROUND_LAYOUT_STANDARD_INIT;
	return l;
}

static inline int round_graph_w(const RoundLayout *l) {
	return ROUND_HOURS * l->col_w;
}

static inline int round_graph_x(const RoundLayout *l) {
	return (ROUND_SIZE - round_graph_w(l)) / 2;
}

static inline int round_abs(int v) { return v < 0 ? -v : v; }

static inline int round_isqrt(int n) {
	if (n <= 0)
		return 0;
	int r = 0;
	while ((r + 1) * (r + 1) <= n)
		r++;
	return r;
}

// Vertical half-extent of the circle (radius ROUND_R - inset) at pixel x.
static inline int round_half_chord(int x, int inset) {
	int r = ROUND_R - inset;
	int dx = round_abs(x - ROUND_R);
	return dx >= r ? 0 : round_isqrt(r * r - dx * dx);
}

static inline int round_top_y(int x, int inset) {
	return ROUND_R - round_half_chord(x, inset);
}

static inline int round_bottom_y(int x, int inset) {
	return ROUND_R + round_half_chord(x, inset);
}

static inline int round_col_x(const RoundLayout *l, int col) {
	return round_graph_x(l) + col * l->col_w;
}

// Hour column (0..23) a pixel x belongs to; clamped to the graph.
static inline int round_col_at(const RoundLayout *l, int x) {
	int col = (x - round_graph_x(l)) / l->col_w;
	if (x < round_graph_x(l))
		return 0;
	return col >= ROUND_HOURS ? ROUND_HOURS - 1 : col;
}

// Daylight arc: y of the shallow circle at pixel x.
static inline int round_arc_y(const RoundLayout *l, int x) {
	int dx = round_abs(x - ROUND_R);
	return l->arc_apex + l->arc_radius -
	       round_isqrt(l->arc_radius * l->arc_radius - dx * dx);
}

// True when the sun's ray tips around (x, y) all lie on the round display
// (the circle is convex, so the disc and halo inside them do too).
static inline int round_marker_fits(int x, int y) {
	static const signed char tip[8][2] = {{6, 0}, {-6, 0}, {0, 6}, {0, -6},
	                                      {5, 5}, {-5, 5}, {5, -5}, {-5, -5}};
	for (int i = 0; i < 8; i++) {
		int dx = x + tip[i][0] - ROUND_R, dy = y + tip[i][1] - ROUND_R;
		if (dx * dx + dy * dy > ROUND_R * ROUND_R)
			return 0;
	}
	return 1;
}

// Marker position for the column at pixel x. Its height is the column's arc
// height, raised if needed so the symbol clears the cloud row (expanded
// layout ends, where the arc runs low). Then, where the symbol would leave
// the round display, it is moved inward just far enough to fit.
static inline void round_marker_pos(const RoundLayout *l, int col_x, int *mx,
                                    int *my) {
	int x = col_x, y = round_arc_y(l, col_x);
	int max_y = l->cloud_y - ROUND_MARKER_REACH - 1;
	if (y > max_y)
		y = max_y;
	int step = x < ROUND_R ? 1 : -1;
	while (x != ROUND_R && !round_marker_fits(x, y))
		x += step;
	*mx = x;
	*my = y;
}
