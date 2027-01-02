#!/usr/bin/env python3
"""Exercise the browser port with the real C game and a headless browser."""

import functools
import http.server
import threading
import unittest
from pathlib import Path

from playwright.sync_api import sync_playwright

ROOT = Path(__file__).resolve().parents[1]
TEST_GAME = ROOT / "out" / "web-test" / "game.js"


class QuietHandler(http.server.SimpleHTTPRequestHandler):
    def log_message(self, format, *args):
        pass


class BrowserTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        handler = functools.partial(QuietHandler, directory=str(ROOT))
        cls.server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), handler)
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.playwright = sync_playwright().start()
        cls.browser = cls.playwright.chromium.launch(headless=True)
        cls.url = f"http://127.0.0.1:{cls.server.server_port}/web/"

    @classmethod
    def tearDownClass(cls):
        cls.browser.close()
        cls.playwright.stop()
        cls.server.shutdown()
        cls.server.server_close()
        cls.thread.join()

    def setUp(self):
        self.touch_context = None
        self.configure_page(self.browser.new_page())

    def configure_page(self, page):
        self.page = page
        self.errors = []
        self.page.on("pageerror", lambda error: self.errors.append(str(error)))
        self.page.route("**/web/game.js", lambda route: route.fulfill(path=TEST_GAME))
        self.page.add_init_script("""
            window.__audioPlays = [];
            const create = AudioContext.prototype.createBufferSource;
            AudioContext.prototype.createBufferSource = function () {
                const source = create.call(this), start = source.start;
                source.start = function (...args) {
                    window.__audioPlays.push(this.buffer.duration);
                    return start.apply(this, args);
                };
                return source;
            };
        """)

    def tearDown(self):
        self.assertEqual(self.errors, [])
        self.page.close()
        if self.touch_context:
            self.touch_context.close()

    def open(self):
        self.page.goto(self.url)
        self.page.wait_for_function("window.__leaderTest && document.querySelector('#status').textContent.startsWith('Bereit')")

    def press(self, key):
        self.page.keyboard.press(key, delay=50)
        self.page.wait_for_timeout(100)

    def tap_game(self, x, y):
        bounds = self.page.locator("#screen").bounding_box()
        px = bounds["x"] + 2 + x * (bounds["width"] - 4) / 240
        py = bounds["y"] + 2 + y * (bounds["height"] - 4) / 100
        self.page.touchscreen.tap(px, py)
        self.page.wait_for_timeout(100)

    def text(self, x, y, value):
        return self.page.evaluate("""([x, y, value]) => {
            const t = window.__leaderTest;
            const data = document.querySelector('canvas').getContext('2d').getImageData(0, 0, 240, 100).data;
            for (let i = 0; i < value.length; i++)
                for (let row = 0; row < 6; row++) {
                    const bits = Module.HEAPU8[t.font + value.charCodeAt(i) * 6 + row];
                    for (let col = 0; col < 4; col++) {
                        const black = data[((y + row) * 240 + x + i * 4 + col) * 4] === 0;
                        if (black !== !!(bits & (0x80 >> col))) return false;
                    }
                }
            return true;
        }""", [x, y, value])

    def wait_text(self, x, y, value):
        for _ in range(50):
            if self.text(x, y, value):
                return
            self.page.wait_for_timeout(100)
        self.fail(f"screen did not show {value!r} at {x},{y}")

    def assert_cart_screen(self, name, omit_version=False, omit_touch_controls=False):
        same = self.page.evaluate("""async ([name, omitVersion, omitTouchControls]) => {
            const img = await createImageBitmap(await (await fetch('../screenshots/' + name + '.png')).blob());
            const c = document.createElement('canvas');
            c.width = 240; c.height = 100;
            const ctx = c.getContext('2d');
            ctx.imageSmoothingEnabled = false;
            ctx.drawImage(img, 0, 0, 240, 100);
            const ref = ctx.getImageData(0, 0, 240, 100).data;
            const actual = document.querySelector('canvas').getContext('2d').getImageData(0, 0, 240, 100).data;
            for (let y = 0; y < 100; y++)
                for (let x = 0; x < 240; x++) {
                    if (omitVersion && y >= 12 && y < 18) continue;
                    if (omitTouchControls &&
                        ((name === 'hauptmenue' && y >= 52 && y < 58 &&
                          ((x >= 132 && x < 136) || (x >= 166 && x < 170))) ||
                         (name === 'inselwahl' && y >= 58 && y < 64 &&
                          ((x >= 148 && x < 152) || (x >= 172 && x < 176))))) continue;
                    if (actual[(y * 240 + x) * 4] !== ref[(y * 240 + x) * 4]) return false;
                }
            return true;
        }""", [name, omit_version, omit_touch_controls])
        self.assertTrue(same, name)

    def start_campaign(self, document=None):
        self.open()
        if document is not None:
            self.page.evaluate(
                "(text) => localStorage.setItem('leaderlomania6000.document.v1', text)",
                document,
            )
            self.page.reload()
            self.page.wait_for_function(
                "window.__leaderTest && document.querySelector('#status').textContent.startsWith('Bereit')"
            )
        self.assert_cart_screen("hauptmenue", omit_version=True, omit_touch_controls=True)
        self.press("Enter")
        self.wait_text(120, 16, "01")
        self.assert_cart_screen("inselwahl", omit_touch_controls=True)
        self.press("Enter")
        self.wait_text(86, 4, "STARTFELD WAEHLEN")
        self.press("Enter")
        self.wait_text(110, 76, "(ENTER) START")
        self.press("Enter")
        self.wait_text(44, 2, "EPO:")
        self.wait_text(64, 2, "01")

    def finish_island(self):
        self.page.evaluate("""() => {
            const t = window.__leaderTest;
            Module.HEAPU8[t.game + t.result] = 1;
        }""")
        self.press("Enter")

    def test_campaign_research_audio_and_persistent_save(self):
        island = "Insel 1:\nEP1\nFFFF\nFFFF\nFFFF\nFFFF\n50\n"
        self.start_campaign(island)
        self.page.wait_for_function("document.querySelector('#status').textContent.includes('Sprache aktiviert')")
        self.press("f")
        self.wait_text(50, 14, "FORSCHUNG")
        self.assertTrue(self.text(150, 37, "A:002"))
        self.press("t")
        self.wait_text(130, 51, "ANG:001")
        self.press("f")
        self.press("Shift+w")
        self.assertTrue(self.text(74, 37, "10"), "Shift+W assigns ten researchers")
        self.press("g")
        self.press("g")
        self.page.wait_for_function("""() => {
            const t = window.__leaderTest;
            const field = Module.HEAPU8[t.screen + t.sector];
            return Module.HEAPU8[t.game + t.castles + field * t.castleSize + t.research] === 255;
        }""", timeout=12000)
        self.page.wait_for_function(
            "window.__audioPlays.some(duration => Math.abs(duration - 14200 / 8000) < 0.01)",
            timeout=5000,
        )
        self.finish_island()
        self.page.wait_for_function("localStorage.getItem('leaderlomania6000.document.v1')?.includes('KAMPAGNE')")
        saved = self.page.evaluate("localStorage.getItem('leaderlomania6000.document.v1')")
        self.assertTrue(saved.startswith(island))
        self.assertIn("INSELN 100", saved)
        self.assertIn("LEUTE 067", saved)
        self.page.reload()
        self.page.wait_for_function("window.__leaderTest && document.querySelector('#status').textContent.startsWith('Bereit')")
        self.press("Enter")
        self.wait_text(108, 38, "WEITER")
        self.press("Enter")
        self.wait_text(120, 16, "02")
        self.assertTrue(self.text(136, 74, "067"))

    def test_editor_document_and_keyboard_only(self):
        self.open()
        self.page.evaluate("""() => localStorage.setItem('leaderlomania6000.document.v1',
          'Insel 1:\\nEP1\\nFFFF\\nFFFF\\nFFFF\\nFFFF\\n50\\n')""")
        self.page.reload()
        self.page.wait_for_function("window.__leaderTest && document.querySelector('#status').textContent.startsWith('Bereit')")
        self.press("s")
        self.press("Enter")
        self.wait_text(120, 16, "01")
        self.assertTrue(self.text(156, 58, "050"))
        self.press("Enter")
        self.wait_text(146, 30, "050")
        self.press("Enter")
        self.wait_text(86, 4, "STARTFELD WAEHLEN")

    def test_text_editor_is_reachable_without_a_mouse(self):
        self.open()
        self.press("Tab")
        self.assertEqual(self.page.evaluate("document.activeElement.tagName"), "SUMMARY")
        self.press("Enter")
        self.assertTrue(self.page.locator("details").evaluate("(e) => e.open"))
        self.press("Tab")
        self.assertEqual(self.page.evaluate("document.activeElement.tagName"), "TEXTAREA")
        self.page.keyboard.type("Insel 1:\nFFFF\nFFFF\nFFFF\nFFFF\n50\n")
        self.page.once("dialog", lambda dialog: dialog.accept())
        self.page.keyboard.press("Control+Enter")
        self.page.wait_for_function(
            "localStorage.getItem('leaderlomania6000.document.v1')?.includes('Insel 1:')"
        )
        self.page.wait_for_function(
            "window.__leaderTest && document.querySelector('#status').textContent.startsWith('Bereit')"
        )
        self.press("s")
        self.press("Enter")
        self.wait_text(156, 58, "050")

    def test_standalone_file_plays_audio_without_a_server(self):
        self.page.goto((ROOT / "web" / "leaderlomania.html").as_uri())
        self.page.wait_for_function("document.querySelector('#status').textContent.startsWith('Bereit')")
        self.press("Enter")
        self.page.wait_for_function(
            "document.querySelector('#status').textContent.includes('Sprache aktiviert')"
        )
        self.assertEqual(self.page.evaluate("window.LEADER_AUDIO.length"), 23)
        self.press("Enter")
        self.press("Enter")
        self.press("Enter")
        self.press("f")
        self.press("Shift+w")
        self.press("g")
        self.press("g")
        self.page.wait_for_function("window.__audioPlays.length > 0", timeout=15000)

    def test_cursor_speed_changes_keyboard_repeat(self):
        self.start_campaign()
        self.press("c")  # speed 3

        def distance():
            return self.page.evaluate(
                "() => Module.HEAPU8[__leaderTest.screen + __leaderTest.cursorX]"
            )

        start = distance()
        self.page.keyboard.down("ArrowRight")
        self.page.wait_for_timeout(800)
        self.page.keyboard.up("ArrowRight")
        self.page.wait_for_timeout(100)
        fast = distance() - start
        self.press("c")  # speed 1
        start = distance()
        self.page.keyboard.down("ArrowRight")
        self.page.wait_for_timeout(800)
        self.page.keyboard.up("ArrowRight")
        self.page.wait_for_timeout(100)
        slow = distance() - start
        self.assertGreater(fast, slow)

    def test_game_speed_is_independent_of_cursor_speed(self):
        self.start_campaign()
        counts = []
        cursor_speeds = []
        for speed in (1, 3):
            before = self.page.evaluate("""speed => {
                const t = __leaderTest, m = Module.HEAPU8;
                m[t.screen + t.speed] = speed;
                return [m[t.game + 1] | m[t.game + 2] << 8,
                        m[t.screen + t.cursorSpeed]];
            }""", speed)
            self.page.wait_for_timeout(2500)
            after = self.page.evaluate("""() => {
                const t = __leaderTest, m = Module.HEAPU8;
                return [m[t.game + 1] | m[t.game + 2] << 8,
                        m[t.screen + t.cursorSpeed]];
            }""")
            counts.append((after[0] - before[0]) & 0xffff)
            cursor_speeds.append(after[1])
        self.assertGreater(counts[1], counts[0])
        self.assertEqual(cursor_speeds, [2, 2])

    def test_arrow_keys_and_double_enter_move_troops(self):
        self.start_campaign()
        for _ in range(3):
            self.press("g")  # pause while setting up the movement
        source, target = self.page.evaluate("""() => {
            const t = __leaderTest, m = Module.HEAPU8;
            const source = m[t.screen + t.sector];
            const target = source % 4 < 3 ? source + 1 : source - 1;
            m[t.game + t.fields + target * t.fieldSize] = 1;
            m[t.game + t.castles + target * t.castleSize] = 255;
            m[t.game + t.troops + source * t.fieldTroops] = 7;
            return [source, target];
        }""")
        self.press("z")
        direction = "ArrowRight" if target > source else "ArrowLeft"
        self.press(direction)
        self.press(direction)
        self.press("Enter")
        self.press("Enter")
        moved = self.page.evaluate("""([source, target]) => {
            const t = __leaderTest, m = Module.HEAPU8;
            return [m[t.game + t.troops + source * t.fieldTroops],
                    m[t.game + t.troops + target * t.fieldTroops],
                    m[t.screen + t.sector]];
        }""", [source, target])
        self.assertEqual(moved, [0, 7, target])

    def test_mobile_taps_navigate_place_and_adjust_resources(self):
        self.page.close()
        self.touch_context = self.browser.new_context(
            viewport={"width": 390, "height": 844},
            device_scale_factor=2,
            has_touch=True,
            is_mobile=True,
        )
        self.configure_page(self.touch_context.new_page())
        self.open()
        self.assertEqual(self.page.locator("#touch-controls").count(), 0)

        self.tap_game(120, 24)
        self.wait_text(120, 16, "01")
        self.tap_game(172, 58)
        self.wait_text(156, 58, "034")
        self.tap_game(148, 58)
        self.wait_text(156, 58, "033")
        self.tap_game(100, 90)
        self.wait_text(86, 4, "STARTFELD WAEHLEN")
        field = self.page.evaluate("""() => {
            const t = __leaderTest, m = Module.HEAPU8;
            for (let i = 0; i < 16; i++)
                if (m[t.game + t.fields + i * t.fieldSize] !== 0 &&
                    m[t.game + t.castles + i * t.castleSize + t.castleOwner] === 255)
                    return i;
            return -1;
        }""")
        self.assertGreaterEqual(field, 0)
        self.tap_game(26 + field % 4 * 20, 21 + field // 4 * 18)
        self.wait_text(110, 76, "(ENTER) START")
        self.tap_game(130, 76)
        self.wait_text(44, 2, "EPO:")
        self.wait_text(64, 2, "01")

        self.page.evaluate("""() => {
            const t = __leaderTest, m = Module.HEAPU8;
            const field = m[t.screen + t.sector];
            const deposit = t.game + t.fields + field * t.fieldSize + t.deposit;
            m[deposit] = 0;
            m[deposit + 1] = 0;
            m[deposit + 2] = 0;
            m[deposit + 3] = 0;
            m[deposit + 4] = 0;
            m[deposit + 5] = 20;
        }""")
        self.tap_game(210, 30)
        self.wait_text(50, 14, "ROHSTOFFE")
        self.tap_game(52, 35)
        selected = self.page.evaluate(
            "() => Module.HEAPU8[__leaderTest.screen + __leaderTest.item]"
        )
        self.assertEqual(selected, 5)
        self.assertTrue(self.text(92, 34, "-"))
        self.assertTrue(self.text(100, 34, "+"))
        self.assertTrue(self.text(188, 93, "(ESC)"))
        self.assertTrue(self.text(216, 93, "(O)"))

        self.tap_game(102, 37)
        self.page.wait_for_function("""() => {
            const t = __leaderTest, m = Module.HEAPU8;
            const field = m[t.screen + t.sector];
            return m[t.game + t.castles + field * t.castleSize + t.jobs + 7] === 1;
        }""")
        self.tap_game(94, 37)
        self.page.wait_for_function("""() => {
            const t = __leaderTest, m = Module.HEAPU8;
            const field = m[t.screen + t.sector];
            return m[t.game + t.castles + field * t.castleSize + t.jobs + 7] === 0;
        }""")
        self.tap_game(200, 93)
        self.wait_text(44, 2, "EPO:")
        self.wait_text(64, 2, "01")
        before = self.page.evaluate("""() => {
            const t = __leaderTest, m = Module.HEAPU8;
            return [m[t.screen + t.cursorSpeed], m[t.screen + t.speed],
                    m[t.screen + t.names]];
        }""")
        self.tap_game(195, 2)
        self.tap_game(220, 2)
        self.tap_game(58, 2)
        after = self.page.evaluate("""() => {
            const t = __leaderTest, m = Module.HEAPU8;
            return [m[t.screen + t.cursorSpeed], m[t.screen + t.speed],
                    m[t.screen + t.names]];
        }""")
        self.assertEqual(after, [before[0] % 3 + 1, (before[1] + 1) % 4, before[2] ^ 1])

        self.page.once("dialog", lambda dialog: dialog.accept())
        self.tap_game(222, 93)
        self.page.wait_for_function(
            "window.__leaderTest && document.querySelector('#status').textContent.startsWith('Bereit')"
        )
        self.page.locator("summary").tap()
        self.page.locator("#document").fill("Insel 1:\nFFFF\nFFFF\nFFFF\nFFFF\n50\n")
        self.page.once("dialog", lambda dialog: dialog.accept())
        self.page.locator("#apply-document").tap()
        self.page.wait_for_function(
            "localStorage.getItem('leaderlomania6000.document.v1')?.includes('Insel 1:')"
        )
        self.page.wait_for_function(
            "window.__leaderTest && document.querySelector('#status').textContent.startsWith('Bereit')"
        )
        self.tap_game(120, 38)
        self.wait_text(96, 16, "INSEL")
        self.tap_game(100, 90)
        self.wait_text(146, 30, "050")
        self.tap_game(164, 30)
        self.wait_text(146, 30, "060")
        self.tap_game(136, 30)
        self.wait_text(146, 30, "050")
        self.tap_game(136, 48)
        self.wait_text(146, 48, "02")

    def test_storage_error_is_reported(self):
        self.start_campaign()
        self.page.evaluate("""() => {
            Storage.prototype.setItem = function () { throw new Error('test quota'); };
        }""")
        self.finish_island()
        self.page.wait_for_function("document.querySelector('#status').textContent.includes('nicht gespeichert')")
        self.assertTrue(self.text(72, 23, "SPEICHERN FEHLGESCHLAGEN"))


if __name__ == "__main__":
    unittest.main()
