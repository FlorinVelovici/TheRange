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
