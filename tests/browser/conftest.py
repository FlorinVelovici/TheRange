"""Browser tests: the real WebAssembly build in Chromium (an Android phone)
and WebKit (an iPhone), driven like a person would, by touch.

    pytest tests/browser --site <folder with index.html, TheRange.js, .wasm>

The game publishes what is on screen when the address has ?test
(Game::runTestHooks), so the tests read positions instead of pixels.
"""
import functools
import http.server
import json
import pathlib
import threading
import time

import pytest
from playwright.sync_api import sync_playwright

OUT = pathlib.Path(__file__).parent / "out"   # screenshots, kept for a look after a run

# Game ids the tests use (src/core/Game.h, Input.h, Types.h).
MENU, PLAYING, ENDED = 0, 4, 6
SPEEDER, BOMBER, DESTROYER = 7, 8, 9          # Action, as the touch buttons know them
SHIP = {SPEEDER: 0, BOMBER: 1, DESTROYER: 2}  # ShipType

PHONES = {
    # name: (browser, Playwright device)
    "android": ("chromium", "Pixel 7 landscape"),
    "iphone": ("webkit", "iPhone 14 Pro Max landscape"),
}


def pytest_addoption(parser):
    parser.addoption("--site", required=True, help="folder with the built game and web/ files")


@pytest.fixture(scope="session")
def site_url(pytestconfig):
    folder = pathlib.Path(pytestconfig.getoption("--site")).resolve()
    assert (folder / "index.html").exists() and (folder / "TheRange.wasm").exists(), folder
    handler = functools.partial(http.server.SimpleHTTPRequestHandler, directory=str(folder))
    handler.log_message = lambda *a: None
    server = http.server.ThreadingHTTPServer(("localhost", 0), handler)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    # "localhost" (not 127.0.0.1): the service worker needs a secure origin.
    yield f"http://localhost:{server.server_address[1]}/index.html"
    server.shutdown()


@pytest.fixture(scope="session")
def playwright():
    with sync_playwright() as p:
        yield p


class Game:
    """One page with the game, and the moves a player makes."""

    def __init__(self, page, name):
        self.page, self.name = page, name
        self.errors = []
        page.on("pageerror", lambda e: self.errors.append(str(e)))

    def open(self, url, query="test"):
        self.page.goto(f"{url}?{query}")
        return self.wait(lambda s: s["screen"] == MENU, "the menu", timeout=60)

    def state(self):
        raw = self.page.evaluate("globalThis.theRangeState")
        return json.loads(raw) if raw else None

    def wait(self, check, what, timeout=10):
        end = time.time() + timeout
        while time.time() < end:
            s = self.state()
            if s and check(s):
                return s
            time.sleep(0.1)
        self.shot(f"timeout")
        raise AssertionError(f"{self.name}: waited {timeout} s for {what}; last state {self.state()}")

    def screen_point(self, at):
        """The game counts from the page's corner (Qt does); the viewport may be scrolled."""
        box = self.page.evaluate("(() => { const r = document.body.getBoundingClientRect(); return [r.left, r.top]; })()")
        return at[0] + box[0], at[1] + box[1]

    def tap(self, at):
        self.page.touchscreen.tap(*self.screen_point(at))

    def tap_option(self, label):
        s = self.wait(lambda s: any(o["label"].startswith(label) for o in s["options"]), f'the option "{label}"')
        self.tap(next(o["at"] for o in s["options"] if o["label"].startswith(label)))

    def button(self, action):
        return self.state()["buttons"][str(action)]["at"]

    def shot(self, tag):
        OUT.mkdir(exist_ok=True)
        self.page.screenshot(path=str(OUT / f"{self.name}_{tag}.png"))

    def start_playing(self, url):
        self.open(url)
        self.tap_option("Play")
        return self.wait(lambda s: s["screen"] == PLAYING and "ship" in s, "the game to start")


# An iPhone with a camera cut-out (Dynamic Island) keeps the page out of the
# corners: env(safe-area-inset-*). The emulators have none, so the tests that
# need it push the game in by the same amount.
NOTCH_CSS = "#screen { left: 59px !important; right: 59px !important; bottom: 21px !important; }"


def make_game(playwright, name, notch=False, **context):
    browser_name, device = PHONES[name]
    browser = getattr(playwright, browser_name).launch()
    options = dict(playwright.devices[device]) if device else {}
    options.update(context)
    page = browser.new_context(**options).new_page()
    if notch:
        page.add_init_script(f"""document.addEventListener("DOMContentLoaded", () => {{
            const s = document.createElement("style"); s.textContent = {NOTCH_CSS!r}; document.head.appendChild(s); }});""")
    return browser, Game(page, name)


@pytest.fixture(params=list(PHONES))
def phone(request, playwright):
    browser, game = make_game(playwright, request.param)
    yield game
    game.shot("last")
    assert not game.errors, game.errors
    browser.close()


@pytest.fixture
def android(playwright):
    browser, game = make_game(playwright, "android")
    yield game
    game.shot("last")
    browser.close()
