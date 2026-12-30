#include <stddef.h>
#include <emscripten.h>
#include "../play/ui.h"

extern const unsigned char console_font_4x6_font_bitmap[][6];

EM_JS(void, expose, (game_t *game, ui_t *screen, const unsigned char *font,
                     int result, int events, int castles, int castle_size,
                     int research, int jobs, int sector, int cursor_x,
                     int fields, int field_size, int troops, int field_troops,
                     int item, int castle_owner, int deposit, int names,
                     int speed, int cursor_speed), {
	window.__leaderTest = {
		game, screen, font, result, events, castles, castleSize: castle_size,
		research, jobs, sector, cursorX: cursor_x,
		fields, fieldSize: field_size, troops, fieldTroops: field_troops,
		item, castleOwner: castle_owner, deposit, names, speed,
		cursorSpeed: cursor_speed
	};
});

void web_test_expose(void) {
	expose(&g, &ui, &console_font_4x6_font_bitmap[0][0],
	       offsetof(game_t, result), offsetof(game_t, events),
	       offsetof(game_t, castle), sizeof(castle_t),
	       offsetof(castle_t, research_plan), offsetof(castle_t, job),
	       offsetof(ui_t, sector), offsetof(ui_t, cursor_x),
	       offsetof(game_t, field), sizeof(field_t), offsetof(game_t, troops),
	       sizeof(g.troops[0]), offsetof(ui_t, item), offsetof(castle_t, owner),
	       offsetof(field_t, deposit), offsetof(ui_t, names), offsetof(ui_t, speed),
	       offsetof(ui_t, cursor_speed));
}
