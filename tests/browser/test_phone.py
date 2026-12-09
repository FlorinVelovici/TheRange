"""What a player on a phone does: menus, character buttons, the stick,
sharing a score, playing offline. See conftest.py for how to run."""
import time

from conftest import BOMBER, DESTROYER, ENDED, MENU, PHONES, SHIP, SPEEDER, make_game


def test_menu_opens_in_touch_mode(phone, site_url):
    s = phone.open(site_url)
    assert s["touch"], "a phone gets the touch controls from the start"
    labels = [o["label"] for o in s["options"]]
    assert labels[0] == "Play" and "Levels" in labels


def test_buttons_sit_beside_the_game(phone, site_url):
    s = phone.start_playing(site_url)
    assert s["side"] > 0, "a phone wider than 16:9 has room beside the play field"
    right = s["field"][1][0]
    for action, b in s["buttons"].items():
        assert b["at"][0] - b["r"] >= right - 1, f"button {action} covers the game"
    phone.shot("playing")


def test_taps_switch_characters(phone, site_url):
    phone.start_playing(site_url)
    # Quick taps (shorter than a frame here) must count too.
    for action in (BOMBER, DESTROYER, SPEEDER, DESTROYER):
        phone.tap(phone.button(action))
        phone.wait(lambda s: s["ship"] == SHIP[action], f"the character of button {action}")


def test_taps_land_on_buttons_beside_a_camera_cutout(playwright, site_url):
    """iPhone 15: the game sits in from the edges; taps on a button's centre
    must still hit it (they landed a cut-out's width off before)."""
    for name in PHONES:
        browser, game = make_game(playwright, name, notch=True)
        s = game.start_playing(site_url)
        assert s["field"][0][0] > 59, "the game is pushed in"
        for action in (BOMBER, DESTROYER, SPEEDER):
            game.tap(game.button(action))
            game.wait(lambda s: s["ship"] == SHIP[action], f"{name}: the character of button {action}")
        game.shot("notch")
        browser.close()


def test_share_score(phone, site_url):
    phone.start_playing(site_url)
    phone.page.evaluate("navigator.share = data => { globalThis.shared = data; return Promise.resolve(); }")
    phone.page.evaluate("globalThis.theRangeCommand = 'lose:4321'")
    phone.wait(lambda s: s["screen"] == ENDED, "the end screen")
    phone.shot("end")
    phone.tap_option("Share score")
    deadline = time.time() + 5
    while time.time() < deadline and not phone.page.evaluate("globalThis.shared"):
        time.sleep(0.1)
    shared = phone.page.evaluate("globalThis.shared")
    assert shared, "Share score did not open the share sheet"
    assert "4321" in shared["text"] and shared["url"].startswith("https://")


def test_upright_phone_is_asked_to_turn(playwright, site_url):
    for name in PHONES:
        browser, game = make_game(playwright, name, viewport={"width": 430, "height": 932})
        game.open(site_url)
        game.page.evaluate("document.body.classList.add('touch')")   # WebKit here reports no touch points
        assert game.page.evaluate("getComputedStyle(document.getElementById('rotate')).display") == "block", name
        game.shot("upright")
        browser.close()


# Chromium only: it can hold a finger down (Chrome DevTools touch events).
def touch(game, kind, at=None):
    cdp = game.page.context.new_cdp_session(game.page) if not hasattr(game, "cdp") else game.cdp
    game.cdp = cdp
    points = [] if at is None else [dict(zip("xy", game.screen_point(at)))]
    cdp.send("Input.dispatchTouchEvent", {"type": kind, "touchPoints": points})


def test_hold_slide_and_stick(android, site_url):
    s = android.start_playing(site_url)
    touch(android, "touchStart", android.button(BOMBER))
    android.wait(lambda s: s["ship"] == SHIP[BOMBER], "Bomber while held")
    touch(android, "touchMove", android.button(DESTROYER))   # slide, thumb still down
    android.wait(lambda s: s["ship"] == SHIP[DESTROYER], "Destroyer after sliding")
    touch(android, "touchEnd")
    # The stick: a finger on the left, pushed right, moves the player right.
    start = android.state()["player"][0]
    left = s["field"][0]
    finger = [left[0] + 120, s["field"][1][1] - 120]
    touch(android, "touchStart", finger)
    touch(android, "touchMove", [finger[0] + 60, finger[1]])
    android.wait(lambda s: s["player"][0] > start + 20, "the player to move right")
    touch(android, "touchEnd")


def test_plays_offline_once_loaded(android, site_url):
    android.open(site_url)
    android.page.wait_for_function("navigator.serviceWorker.controller !== null", timeout=15000)
    android.page.reload()   # the second visit fills the cache
    android.wait(lambda s: s["screen"] == MENU, "the menu again", timeout=60)
    android.page.context.set_offline(True)
    android.page.reload()
    android.wait(lambda s: s["screen"] == MENU, "the menu with no network", timeout=60)
    android.page.context.set_offline(False)


def test_desktop_keeps_the_usual_layout(playwright, site_url):
    browser = playwright.chromium.launch()
    page = browser.new_context(viewport={"width": 1280, "height": 720}).new_page()
    from conftest import Game
    game = Game(page, "desktop")
    s = game.open(site_url)
    assert not s["touch"] and s["side"] == 0
    assert not game.errors, game.errors
    browser.close()


def test_inventory_screens(phone, site_url):
    """Achievements and Workshop are grids of icons; a tap moves the cursor
    there, Back returns to the menu."""
    from conftest import MENU
    phone.open(site_url)
    phone.tap_option("Achievements")
    s = phone.wait(lambda s: len(s["options"]) == 17, "the 17 achievements")
    phone.tap(s["options"][8]["at"])
    phone.shot("achievements")
    phone.page.keyboard.press("Escape")
    phone.wait(lambda s: s["screen"] == MENU, "the menu after Esc")
    phone.tap_option("Workshop")
    s = phone.wait(lambda s: [o["label"] for o in s["options"]][:1] == ["Spare heart"], "the workshop's perks")
    assert len(s["options"]) == 4
    phone.shot("workshop")


def test_choose_an_upgrade(phone, site_url):
    from conftest import PLAYING
    phone.start_playing(site_url)
    phone.page.evaluate("globalThis.theRangeCommand = 'upgrade'")
    s = phone.wait(lambda s: s["screen"] == 7 and len(s["options"]) == 3, "three upgrades to choose from")
    phone.shot("upgrade")
    phone.tap(s["options"][1]["at"])
    phone.wait(lambda s: s["screen"] == PLAYING, "the game to go on after choosing")


import pytest


@pytest.mark.parametrize("name", list(PHONES))
def test_online_leaderboard(playwright, site_url, name):
    """Submit a score and read a board. The server is played by the test
    (requests to it are answered here), so no network is needed. The service
    worker is off: it would fetch the fake address itself, past the test."""
    import json as _json
    browser, phone = make_game(playwright, name, service_workers="block")
    sent, hits = [], []

    def server(route):
        request = route.request
        if request.method == "OPTIONS":
            return route.fulfill(status=204, headers={"Access-Control-Allow-Origin": "*",
                                                       "Access-Control-Allow-Headers": "Content-Type",
                                                       "Access-Control-Allow-Methods": "GET, POST, OPTIONS"})
        cors = {"Access-Control-Allow-Origin": "*"}
        if request.url.endswith("/hit"):
            hits.append(_json.loads(request.post_data)["kind"])
            return route.fulfill(status=204, headers=cors)
        if request.method == "POST":
            sent.append(_json.loads(request.post_data))
            return route.fulfill(status=200, headers=cors, content_type="application/json",
                                 body=_json.dumps({"rank": 3, "best": 4321, "total": 41}))
        return route.fulfill(status=200, headers=cors, content_type="application/json",
                             body=_json.dumps({"board": "x", "top": [{"rank": 1, "name": "ANA", "score": 9000, "seconds": 120}]}))

    # On the game's own address: no cross-origin preflight, which WebKit's
    # test driver cannot answer (the real server answers it; see server/leaderboard).
    api = site_url.rsplit("/", 1)[0] + "/fake-leaderboard"
    phone.page.route(api + "/**", server)
    phone.open(site_url, f"test&api={api}")
    phone.tap_option("Play")
    phone.wait(lambda s: s["screen"] == 4 and "ship" in s, "the game")
    phone.page.evaluate("globalThis.theRangeCommand = 'lose:4321'")
    phone.wait(lambda s: s["screen"] == ENDED, "the end screen")
    phone.tap_option("Submit online")
    s = phone.wait(lambda s: s["screen"] == 11, "the name entry")
    first = s["options"][0]["at"]
    phone.tap([first[0] + 60, first[1]])   # the right half of the first letter: A -> B
    phone.wait(lambda s: s["options"][0]["label"].strip("<> ") == "B", "the letter to step")
    phone.tap_option("Send")
    s = phone.wait(lambda s: "#3 of 41" in s.get("body", ""), "the place from the server")
    assert sent and sent[0]["name"] == "BAA" and sent[0]["score"] == 4321 and sent[0]["board"] == "run:normal"
    phone.shot("online_sent")
    phone.page.keyboard.press("Escape")
    phone.wait(lambda s: s["screen"] == ENDED and any(o["label"] == "Submitted" for o in s["options"]), "Submitted")
    phone.tap_option("Main menu")
    # The menu's daily line shows today's leader.
    phone.wait(lambda s: any("top ANA 9000" in o["label"] for o in s["options"]), "the daily leader in the menu")
    assert hits[:2] == ["visit", "run"], hits
    phone.tap_option("Records")
    phone.tap_option("Online leaderboards")
    s = phone.wait(lambda s: "ANA" in s.get("body", ""), "the board from the server")
    phone.shot("online_board")
    assert not phone.errors, phone.errors
    browser.close()


def test_progress_survives_a_reload(phone, site_url):
    """What the game saves (scores, unlocks) is still there after the page
    is closed and opened again: Qt keeps QSettings in the page's localStorage."""
    phone.start_playing(site_url)
    phone.page.evaluate("globalThis.theRangeCommand = 'lose:4321'")
    phone.wait(lambda s: s["screen"] == ENDED, "the end screen")
    phone.page.reload()
    phone.wait(lambda s: s["screen"] == MENU, "the menu again", timeout=60)
    phone.tap_option("Records")
    phone.wait(lambda s: "4321" in s.get("body", ""), "the score from before the reload")


def test_install_banner_and_link_card(playwright, site_url):
    """On an iPhone the page says once how to add the game to the home
    screen; closing it is a plain tap, not one the game sees. The page also
    has the card chats show for a link."""
    browser, phone = make_game(playwright, "iphone")
    phone.page.add_init_script("document.addEventListener('DOMContentLoaded', () => document.body.classList.add('touch'))")
    phone.open(site_url, "test&hint")
    banner = phone.page.locator("#install")
    banner.wait_for(state="visible", timeout=10000)
    assert "Add to Home Screen" in banner.inner_text()
    phone.shot("install_banner")
    phone.page.locator("#install-close").tap()
    banner.wait_for(state="hidden", timeout=3000)
    assert phone.page.evaluate("localStorage.getItem('theRangeInstall')") == "no"
    assert phone.state()["screen"] == MENU   # the tap did not reach a menu option
    card = phone.page.evaluate("[...document.querySelectorAll('meta[property^=og]')].map(m => m.content)")
    assert "https://therange.pages.dev/og.png" in card
    phone.page.reload()   # once closed, it does not come back
    phone.wait(lambda s: s["screen"] == MENU, "the menu", timeout=60)
    phone.page.wait_for_timeout(5000)
    assert not banner.is_visible()
    browser.close()
