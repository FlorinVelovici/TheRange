-- One row per name and board: the best score that name has sent there.
CREATE TABLE IF NOT EXISTS scores (
    board   TEXT    NOT NULL,   -- daily:2026-12-09, level:7:normal, run:hard
    name    TEXT    NOT NULL,   -- three letters, A-Z
    score   INTEGER NOT NULL,
    seconds REAL    NOT NULL,   -- how long the run took
    at      INTEGER NOT NULL,   -- when it was sent (unix seconds)
    PRIMARY KEY (board, name)
);
CREATE INDEX IF NOT EXISTS scores_by_board ON scores (board, score DESC, at ASC);

-- Recent sends per player, to slow down floods. The player is a hash of the
-- address that changes every day; the address itself is never stored.
CREATE TABLE IF NOT EXISTS sends (
    player TEXT    NOT NULL,
    at     INTEGER NOT NULL
);
CREATE INDEX IF NOT EXISTS sends_by_player ON sends (player, at);

-- Who played today (the daily hash: no address) and how many runs, to count
-- each player once a day. Old days can be deleted; "daily" keeps the totals.
CREATE TABLE IF NOT EXISTS players (
    day    TEXT    NOT NULL,
    player TEXT    NOT NULL,
    runs   INTEGER NOT NULL,
    PRIMARY KEY (day, player)
);
CREATE TABLE IF NOT EXISTS daily (
    day     TEXT    NOT NULL,
    device  TEXT    NOT NULL,   -- iphone, android, desktop, app (the desktop program), other
    app     INTEGER NOT NULL,   -- 1: installed to the home screen
    players INTEGER NOT NULL,
    runs    INTEGER NOT NULL,
    PRIMARY KEY (day, device, app)
);

-- The page's crash reports: one row per day, kind of device, browser and message.
CREATE TABLE IF NOT EXISTS errors (
    day     TEXT    NOT NULL,
    device  TEXT    NOT NULL,
    browser TEXT    NOT NULL,   -- "Safari 18", "Chrome 131"
    message TEXT    NOT NULL,
    place   TEXT    NOT NULL,   -- file:line, when the browser says
    count   INTEGER NOT NULL,
    PRIMARY KEY (day, device, browser, message)
);
-- What players wrote with "Send feedback" (no name, no address).
CREATE TABLE IF NOT EXISTS feedback (
    at      INTEGER NOT NULL,
    device  TEXT    NOT NULL,
    browser TEXT    NOT NULL,
    text    TEXT    NOT NULL
);
-- How many reports and notes each player sent today (the daily hash).
CREATE TABLE IF NOT EXISTS quota (
    day    TEXT    NOT NULL,
    player TEXT    NOT NULL,
    kind   TEXT    NOT NULL,
    n      INTEGER NOT NULL,
    PRIMARY KEY (day, player, kind)
);
