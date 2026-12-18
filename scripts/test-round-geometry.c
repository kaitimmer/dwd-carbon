// Host check for the Pebble Round 2 layout geometry (npm test).
#include "../src/c/ui/round_geometry.h"
#include <stdio.h>

static int s_failures;

static void check(int ok, const char *what, int a, int b) {
	if (!ok) {
		printf("FAIL: %s (%d, %d)\n", what, a, b);
		s_failures++;
	}
}

static int inside(int x, int y) {
	int dx = x - ROUND_R, dy = y - ROUND_R;
	return dx * dx + dy * dy <= ROUND_R * ROUND_R;
}

static void check_layout(int expanded) {
	RoundLayout layout = round_layout(expanded);
	const RoundLayout *l = &layout;
	int gx = round_graph_x(l), gw = round_graph_w(l);
	int tag = expanded * 1000;

	check(gx * 2 + gw == ROUND_SIZE, "graph centered", gx, gw);
	check(l->precip_y == l->cloud_y + l->cloud_h &&
	          l->event_y == l->precip_y + l->precip_h &&
	          l->rows_bottom == l->event_y + l->event_h,
	      "rows stacked", tag, l->rows_bottom);

	for (int c = 0; c < ROUND_HOURS; c++) {
		int xl = round_col_x(l, c), xr = xl + l->col_w - 1;
		check(round_arc_y(l, xl) == round_arc_y(l, 2 * ROUND_R - xl),
		      "arc mirror", c, xl);
		// Straight rows: every column corner stays on screen.
		check(inside(xl, l->cloud_y) && inside(xr, l->cloud_y),
		      "rows top inside", tag + c, l->cloud_y);
		check(inside(xl, l->rows_bottom) && inside(xr, l->rows_bottom),
		      "rows bottom inside", tag + c, l->rows_bottom);
		// The 2px arc line (y..y+1) ends above the rows in every column.
		check(round_arc_y(l, xl) + 1 < l->cloud_y &&
		          round_arc_y(l, xr) + 1 < l->cloud_y,
		      "arc clears rows", tag + c, round_arc_y(l, xl));

		// The temperature plot box is above the lower circle edge.
		check(l->temp_bottom < round_bottom_y(xl, ROUND_BOTTOM_INSET) &&
		          l->temp_bottom < round_bottom_y(xr, ROUND_BOTTOM_INSET),
		      "temp plot inside", tag + c, l->temp_bottom);
		check(round_col_at(l, xl) == c && round_col_at(l, xr) == c,
		      "col lookup", tag + c, xl);
	}
	// The 25th temperature point sits on the right edge of the last column.
	check(inside(round_col_x(l, ROUND_HOURS), l->temp_bottom),
	      "last temp point inside", tag, l->temp_bottom);

	// Arc is continuous: adjacent x never differ by more than 2px, is inside
	// the circle and rises monotonically toward the center.
	for (int x = gx + 1; x < gx + gw; x++) {
		int d = round_arc_y(l, x) - round_arc_y(l, x - 1);
		check(round_abs(d) <= 2, "arc continuous", tag + x, d);
		check(inside(x, round_arc_y(l, x)), "arc inside", tag + x,
		      round_arc_y(l, x));
		if (x <= ROUND_R)
			check(d <= 0, "arc rises to center", tag + x, d);
	}
	check(round_arc_y(l, ROUND_R) == l->arc_apex, "arc apex",
	      round_arc_y(l, ROUND_R), l->arc_apex);

	// Sun/moon markers (rays reach ROUND_MARKER_REACH, 5 on diagonals): at
	// every hour column and the wrap position the whole symbol is on screen,
	// below y=0, and clear of the cloud row. Markers keep their column's arc
	// height unless that would touch the rows (see round_marker_pos).
	int prev_mx = 0;
	for (int c = 0; c <= ROUND_HOURS; c++) {
		int mx, my;
		int cx = round_col_x(l, c);
		round_marker_pos(l, cx, &mx, &my);
		// y is clamped first: the arc height, raised to clear the cloud row.
		int want_y = round_arc_y(l, cx);
		if (want_y > l->cloud_y - ROUND_MARKER_REACH - 1)
			want_y = l->cloud_y - ROUND_MARKER_REACH - 1;
		check(my == want_y, "marker y clamped first", tag + c, my);
		// Then the nudge is horizontal, inward and minimal (one pixel less
		// would not fit), and at most 12px in either layout.
		check(round_abs(mx - cx) <= 12, "marker nudge tight", tag + c, mx - cx);
		check(mx == cx || (cx < ROUND_R ? mx > cx : mx < cx),
		      "marker nudges inward", tag + c, mx - cx);
		if (mx != cx)
			check(!round_marker_fits(mx + (cx < ROUND_R ? -1 : 1), my),
			      "marker nudge minimal", tag + c, mx - cx);
		// Marker x never goes backwards across columns, wrap included.
		check(c == 0 || mx >= prev_mx, "marker x monotone", tag + c, mx);
		prev_mx = mx;
		check(my - ROUND_MARKER_REACH >= 0, "marker top on screen", tag + c,
		      my);
		check(my + ROUND_MARKER_REACH < l->cloud_y, "marker clears clouds",
		      tag + c, my);
		check(mx - ROUND_MARKER_REACH >= 0 &&
		          mx + ROUND_MARKER_REACH < ROUND_SIZE,
		      "marker x on screen", tag + c, mx);
		for (int dy = -ROUND_MARKER_REACH; dy <= ROUND_MARKER_REACH; dy++)
			for (int dx = -ROUND_MARKER_REACH; dx <= ROUND_MARKER_REACH; dx++) {
				int d2 = dx * dx + dy * dy;
				int ray = (dx == 0 || dy == 0)
				              ? round_abs(dx + dy) <= 6
				              : round_abs(dx) == round_abs(dy) &&
				                    round_abs(dx) <= 5;
				if (d2 <= 25 || ray) // halo r5, disc r3, rays
					check(inside(mx + dx, my + dy), "marker pixel on screen",
					      tag + c, dx * 100 + dy);
			}
	}

	check(l->rows_bottom <= ROUND_BAND_AREA_H, "frame covers rows",
	      l->rows_bottom, ROUND_BAND_AREA_H);
	// The event glyph box (centered in the event row, as event_layer.c draws
	// it) lies inside the rows; in the expanded layout it ends before the
	// condition row starts. (The standard layout is unchanged.)
	int glyph_top = l->event_y + l->event_h / 2 - ROUND_EVENT_GLYPH_H / 2;
	int glyph_end = glyph_top + ROUND_EVENT_GLYPH_H; // exclusive
	if (expanded) {
		check(glyph_top >= l->event_y && glyph_end <= l->rows_bottom,
		      "event glyph inside row", glyph_top, glyph_end);
		check(glyph_end <= l->icon_row_y, "event glyph above icon row",
		      glyph_end, l->icon_row_y);
	}
	// The icon row stays above the temperature frame.
	check(l->icon_row_y + l->icon_row_h <= l->temp_top + 4 &&
	          l->icon_row_y >= l->rows_bottom - 4,
	      "icon row placed", l->icon_row_y, l->rows_bottom);
	// The clock block (city/digits/date) is ROUND_CLOCK_BLOCK_H tall, centered
	// on the screen plus time_dy; its date line ends above the temperature
	// plot, and its top (city text, ~3px in) clears the icon row's glyphs.
	int clock_top = (ROUND_SIZE - ROUND_CLOCK_BLOCK_H) / 2 + l->time_dy;
	check(clock_top + ROUND_CLOCK_BLOCK_H <= l->temp_top, "date clears temp plot",
	      clock_top + ROUND_CLOCK_BLOCK_H, l->temp_top);
	if (expanded)
		check(clock_top + 3 >= l->icon_row_y + l->icon_row_h - 4,
		      "clock top clears icon row", clock_top, l->icon_row_y);
	check(l->temp_top >= ROUND_TEMP_FRAME_Y && l->temp_top < l->temp_bottom,
	      "temp plot in frame", l->temp_top, l->temp_bottom);
}

int main(void) {
	RoundLayout std = round_layout(0), exp = round_layout(1);
	check_layout(0);
	check_layout(1);

	// Expanded layout is visibly wider and the arc ends reach further down.
	check(round_graph_w(&exp) >= round_graph_w(&std) + 24, "graph widened",
	      round_graph_w(&std), round_graph_w(&exp));
	check(round_arc_y(&std, round_graph_x(&std)) <= 33, "standard arc end y",
	      round_arc_y(&std, round_graph_x(&std)), 33);
	check(round_arc_y(&exp, round_graph_x(&exp)) >=
	          round_arc_y(&std, round_graph_x(&std)) + 10,
	      "expanded arc ends lower", round_arc_y(&exp, round_graph_x(&exp)),
	      round_arc_y(&std, round_graph_x(&std)));

	check(round_isqrt(0) == 0 && round_isqrt(15) == 3 && round_isqrt(16) == 4,
	      "isqrt", round_isqrt(15), round_isqrt(16));

	if (s_failures)
		return 1;
	printf("round geometry: ok\n");
	return 0;
}
