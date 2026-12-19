// Online leaderboards for TheRange.
//
//   GET  /scores?board=daily:2026-12-09&limit=10[&name=FLO]
//        -> { board, total, top: [{ rank, name, score, seconds }], you: { rank, score } }
//   POST /scores { board, name, score, seconds }  -> { rank, best, total }
//   POST /hit { kind: "visit" | "run", device, app }  -> 204   (counts players, nothing personal)
//   GET  /stats?key=<STATS_KEY>  -> players and runs per day, last 30 days
//   DELETE /scores?board=...&name=ABC&key=<STATS_KEY>  -> removes a cheater's score
//   POST /error { message, where, device, browser }  -> 204   (the page's own crash reports)
//   POST /feedback { text, device, browser }  -> 204
//   GET  /errors?key=..., /feedback?key=...  -> what came in, newest first
//
// Boards: "daily:<yyyy-mm-dd>" (the daily challenge, UTC days), "level:<1-30>:<mode>"
// and "run:<mode>", with mode easy, normal or hard.
// Checks are simple on purpose: scores too high for the time played are
// refused, and one player can send only a few scores a minute.

const MODES = ["easy", "normal", "hard"];
export const LEVELS = 30;   // kLevelCount in the game's core/Level.h (a test checks)
const SENDS_PER_MINUTE = 6;
// The most a very good run can make: about 1500 points a second of play,
// plus room for boss bonuses (see the game's Balance.h and Combat.cpp).
const POINTS_PER_SECOND = 1500;
const POINTS_SPARE = 10000;
const MAX_SECONDS = 4 * 3600;
const DEVICES = ["iphone", "android", "desktop", "other", "app"];

// Names nobody should see on a public board (English and Romanian).
// The game refuses them too (Leaderboard::allowedName), with the same list.
export const BLOCKED_NAMES = new Set([
  "ASS", "CUM", "COC", "COK", "CNT", "DIC", "DIK", "DIX", "FAG", "FCK", "FUC", "FUK", "FKU", "JIZ",
  "KKK", "NIG", "NGR", "NGA", "SEX", "SHT", "TIT", "TWT", "WNK", "NAZ", "KYS", "VAG", "HTL",
  "PUL", "PZD", "PIZ", "FUT", "MUE", "MUI", "CUR", "CRV", "FMM", "MTA",
]);

export function validBoard(board, today) {
  if (typeof board !== "string" || board.length > 32)
    return false;
  const p = board.split(":");
  if (p[0] === "daily" && p.length === 2) {
    if (!/^\d{4}-\d{2}-\d{2}$/.test(p[1]))
      return false;
    // Today, or a day either side (time zones, a run across midnight).
    const day = Date.parse(p[1] + "T00:00:00Z");
    return Math.abs(day - Date.parse(today + "T00:00:00Z")) <= 86400000;
  }
  if (p[0] === "level" && p.length === 3)
    return /^\d{1,2}$/.test(p[1]) && +p[1] >= 1 && +p[1] <= LEVELS && MODES.includes(p[2]);
  if ((p[0] === "run" || p[0] === "endless") && p.length === 2)
    return MODES.includes(p[1]);
  if (p[0] === "week" && p.length === 2) {
    // This week's Monday, or last week's (a run across midnight on Sunday).
    if (!/^\d{4}-\d{2}-\d{2}$/.test(p[1]))
      return false;
    const monday = new Date(p[1] + "T00:00:00Z");
    const now = new Date(today + "T00:00:00Z");
    const thisMonday = new Date(now.getTime() - ((now.getUTCDay() + 6) % 7) * 86400000);
    return monday.getUTCDay() === 1 && monday <= thisMonday && thisMonday - monday <= 7 * 86400000;
  }
  return false;
}

export function validBoardToRead(board) {
  // Reading any day is fine (past dailies), the shape still has to be right.
  if (typeof board === "string" && /^(daily|week):\d{4}-\d{2}-\d{2}$/.test(board))
    return true;
  return validBoard(board, new Date().toISOString().slice(0, 10));
}

export function checkScore(s, today) {
  if (!s || typeof s !== "object")
    return "not a score";
  if (!validBoard(s.board, today))
    return "unknown board";
  if (typeof s.name !== "string" || !/^[A-Z]{3}$/.test(s.name))
    return "the name is three letters";
  if (BLOCKED_NAMES.has(s.name))
    return "pick another name";
  if (!Number.isInteger(s.score) || s.score <= 0)
    return "no score";
  if (typeof s.seconds !== "number" || !(s.seconds > 0) || s.seconds > MAX_SECONDS)
    return "bad time";
  if (s.score > POINTS_SPARE + POINTS_PER_SECOND * s.seconds)
    return "score too high for the time played";
  return null;
}

function cors(request, env) {
  const origin = request.headers.get("Origin") || "";
  const allowed = (env.ORIGINS || "").split(",").map(o => o.trim());
  return {
    "Access-Control-Allow-Origin": allowed.includes(origin) ? origin : allowed[0] || "*",
    "Access-Control-Allow-Methods": "GET, POST, OPTIONS",
    "Access-Control-Allow-Headers": "Content-Type",
    "Access-Control-Max-Age": "86400",
    "Vary": "Origin",
  };
}

function json(body, status, headers) {
  return new Response(JSON.stringify(body), {
    status,
    headers: { "Content-Type": "application/json", "X-Content-Type-Options": "nosniff", ...headers },
  });
}

// The bodies are a few dozen bytes: anything big is refused before reading.
const MAX_BODY = 1024;
async function readJson(request) {
  const text = await request.text();
  if (text.length > MAX_BODY)
    throw new Error("too big");
  return JSON.parse(text);
}

// The key without telling, by timing, how much of it was right.
function sameKey(given, key) {
  if (typeof given !== "string" || !key || given.length !== key.length)
    return false;
  let diff = 0;
  for (let i = 0; i < key.length; i++)
    diff |= given.charCodeAt(i) ^ key.charCodeAt(i);
  return diff === 0;
}

async function playerHash(request, today) {
  // The address with the day: a different, meaningless value every day.
  const ip = request.headers.get("CF-Connecting-IP") || "local";
  const data = new TextEncoder().encode(`${ip}|${today}|therange`);
  const digest = await crypto.subtle.digest("SHA-256", data);
  return [...new Uint8Array(digest).slice(0, 12)].map(b => b.toString(16).padStart(2, "0")).join("");
}

async function top(env, board, limit) {
  const { results } = await env.DB.prepare(
    "SELECT name, score, seconds FROM scores WHERE board = ? ORDER BY score DESC, at ASC LIMIT ?")
    .bind(board, limit).all();
  return results.map((r, i) => ({ rank: i + 1, name: r.name, score: r.score, seconds: r.seconds }));
}

// How many play: per day, device and whether it runs installed. A player is
// counted once a day (the daily hash, as for the scores); runs are counted
// up to 200 a day per player, so a stuck loop cannot fill the numbers.
async function hit(request, env, headers) {
  let h;
  try {
    h = await readJson(request);
  } catch {
    return json({ error: "not JSON" }, 400, headers);
  }
  const kind = h?.kind;
  if (kind !== "visit" && kind !== "run")
    return json({ error: "unknown kind" }, 400, headers);
  const device = DEVICES.includes(h.device) ? h.device : "other";
  const app = h.app ? 1 : 0;
  const today = new Date().toISOString().slice(0, 10);
  const player = await playerHash(request, today);
  // Who played is only needed for today: older days go (the totals stay in "daily").
  await env.DB.prepare("DELETE FROM players WHERE day < date('now', '-1 day')").run();
  const seen = await env.DB.prepare(
    "INSERT INTO players (day, player, runs) VALUES (?, ?, 0) ON CONFLICT (day, player) DO NOTHING")
    .bind(today, player).run();
  const newPlayer = seen.meta.changes > 0 ? 1 : 0;
  let run = 0;
  if (kind === "run") {
    const r = await env.DB.prepare("UPDATE players SET runs = runs + 1 WHERE day = ? AND player = ? AND runs < 200")
      .bind(today, player).run();
    run = r.meta.changes > 0 ? 1 : 0;
  }
  if (newPlayer || run)
    await env.DB.prepare(
      `INSERT INTO daily (day, device, app, players, runs) VALUES (?, ?, ?, ?, ?)
       ON CONFLICT (day, device, app) DO UPDATE SET players = players + excluded.players, runs = runs + excluded.runs`)
      .bind(today, device, app, newPlayer, run).run();
  return new Response(null, { status: 204, headers });
}

async function stats(url, env, headers) {
  if (!sameKey(url.searchParams.get("key"), env.STATS_KEY))
    return json({ error: "not found" }, 404, headers);
  const { results } = await env.DB.prepare(
    "SELECT day, device, app, players, runs FROM daily WHERE day >= date('now', '-30 days') ORDER BY day DESC, players DESC")
    .all();
  const days = {};
  for (const r of results) {
    const d = days[r.day] ??= { players: 0, runs: 0, devices: {} };
    d.players += r.players;
    d.runs += r.runs;
    const key = r.device + (r.app ? " (installed)" : "");
    d.devices[key] = (d.devices[key] || 0) + r.players;
  }
  const scores = (await env.DB.prepare("SELECT COUNT(*) AS n FROM scores").first()).n;
  const errors = (await env.DB.prepare("SELECT COALESCE(SUM(count), 0) AS n FROM errors WHERE day >= date('now', '-7 days')").first()).n;
  const notes = (await env.DB.prepare("SELECT COUNT(*) AS n FROM feedback").first()).n;
  return json({ scores, errors_last_7_days: errors, feedback: notes, days }, 200, headers);
}

// A short, plain text from the page (no markup is ever shown from it: the
// readers are JSON answers), cut to `max` characters.
function text(value, max) {
  return typeof value === "string" ? value.replace(/[\u0000-\u001f]/g, " ").trim().slice(0, max) : "";
}

// How many of `kind` one player may send a day (the daily hash again).
async function allowed(request, env, kind, max) {
  const today = new Date().toISOString().slice(0, 10);
  const player = await playerHash(request, today);
  await env.DB.prepare("DELETE FROM quota WHERE day < ?").bind(today).run();
  const r = await env.DB.prepare(
    `INSERT INTO quota (day, player, kind, n) VALUES (?, ?, ?, 1)
     ON CONFLICT (day, player, kind) DO UPDATE SET n = n + 1 WHERE n < ?`)
    .bind(today, player, kind, max).run();
  return r.meta.changes > 0;
}

// Crash reports: the same error from the same kind of phone is one row, counted.
async function report(request, env, headers) {
  let e;
  try {
    e = await readJson(request);
  } catch {
    return json({ error: "not JSON" }, 400, headers);
  }
  const message = text(e?.message, 300);
  if (!message)
    return json({ error: "no message" }, 400, headers);
  if (!(await allowed(request, env, "error", 10)))
    return new Response(null, { status: 204, headers });
  const today = new Date().toISOString().slice(0, 10);
  await env.DB.prepare(
    `INSERT INTO errors (day, device, browser, message, place, count) VALUES (?, ?, ?, ?, ?, 1)
     ON CONFLICT (day, device, browser, message) DO UPDATE SET count = count + 1`)
    .bind(today, DEVICES.includes(e.device) ? e.device : "other", text(e.browser, 40), message, text(e.where, 200)).run();
  return new Response(null, { status: 204, headers });
}

async function feedback(request, env, headers) {
  let f;
  try {
    f = await readJson(request);
  } catch {
    return json({ error: "not JSON" }, 400, headers);
  }
  const body = text(f?.text, 1000);
  if (body.length < 3)
    return json({ error: "write a few words" }, 400, headers);
  if (!(await allowed(request, env, "feedback", 5)))
    return json({ error: "thanks, that is enough for today" }, 429, headers);
  await env.DB.prepare("INSERT INTO feedback (at, device, browser, text) VALUES (?, ?, ?, ?)")
    .bind(Math.floor(Date.now() / 1000), DEVICES.includes(f.device) ? f.device : "other", text(f.browser, 40), body).run();
  return new Response(null, { status: 204, headers });
}

async function reports(url, env, headers) {
  if (!sameKey(url.searchParams.get("key"), env.STATS_KEY))
    return json({ error: "not found" }, 404, headers);
  if (url.pathname === "/errors") {
    const { results } = await env.DB.prepare(
      "SELECT day, device, browser, message, place, count FROM errors WHERE day >= date('now', '-14 days') ORDER BY day DESC, count DESC LIMIT 200").all();
    return json({ errors: results }, 200, headers);
  }
  const { results } = await env.DB.prepare(
    "SELECT datetime(at, 'unixepoch') AS at, device, browser, text FROM feedback ORDER BY at DESC LIMIT 200").all();
  return json({ feedback: results }, 200, headers);
}

export default {
  async fetch(request, env) {
    const headers = cors(request, env);
    const url = new URL(request.url);
    if (request.method === "OPTIONS")
      return new Response(null, { status: 204, headers });
    if (url.pathname === "/hit" && request.method === "POST")
      return hit(request, env, headers);
    if (url.pathname === "/stats" && request.method === "GET")
      return stats(url, env, headers);
    if (url.pathname === "/error" && request.method === "POST")
      return report(request, env, headers);
    if (url.pathname === "/feedback" && request.method === "POST")
      return feedback(request, env, headers);
    if ((url.pathname === "/errors" || url.pathname === "/feedback") && request.method === "GET")
      return reports(url, env, headers);
    if (url.pathname !== "/scores")
      return json({ error: "not found" }, 404, headers);

    if (request.method === "GET") {
      const board = url.searchParams.get("board");
      if (!validBoardToRead(board))
        return json({ error: "unknown board" }, 400, headers);
      const limit = Math.min(50, Math.max(1, parseInt(url.searchParams.get("limit") || "10", 10) || 10));
      const answer = { board, top: await top(env, board, limit) };
      answer.total = (await env.DB.prepare("SELECT COUNT(*) AS n FROM scores WHERE board = ?").bind(board).first()).n;
      const name = url.searchParams.get("name");
      if (name && /^[A-Z]{3}$/.test(name)) {
        const mine = await env.DB.prepare("SELECT score, at FROM scores WHERE board = ? AND name = ?").bind(board, name).first();
        if (mine) {
          const { better } = await env.DB.prepare(
            "SELECT COUNT(*) AS better FROM scores WHERE board = ? AND (score > ? OR (score = ? AND at < ?))")
            .bind(board, mine.score, mine.score, mine.at).first();
          answer.you = { rank: better + 1, score: mine.score };
        }
      }
      return json(answer, 200, { ...headers, "Cache-Control": "public, max-age=15" });
    }

    if (request.method === "POST") {
      const now = Math.floor(Date.now() / 1000);
      const today = new Date().toISOString().slice(0, 10);
      let s;
      try {
        s = await readJson(request);
      } catch {
        return json({ error: "not JSON" }, 400, headers);
      }
      const problem = checkScore(s, today);
      if (problem)
        return json({ error: problem }, 400, headers);

      const player = await playerHash(request, today);
      await env.DB.prepare("DELETE FROM sends WHERE at < ?").bind(now - 3600).run();
      const { count } = await env.DB.prepare("SELECT COUNT(*) AS count FROM sends WHERE player = ? AND at > ?")
        .bind(player, now - 60).first();
      if (count >= SENDS_PER_MINUTE)
        return json({ error: "too many scores, wait a minute" }, 429, headers);
      await env.DB.prepare("INSERT INTO sends (player, at) VALUES (?, ?)").bind(player, now).run();

      // Keep the best score of each name on each board.
      await env.DB.prepare(
        `INSERT INTO scores (board, name, score, seconds, at) VALUES (?, ?, ?, ?, ?)
         ON CONFLICT (board, name) DO UPDATE SET score = excluded.score, seconds = excluded.seconds, at = excluded.at
         WHERE excluded.score > scores.score`)
        .bind(s.board, s.name, s.score, s.seconds, now).run();
      const best = await env.DB.prepare("SELECT score, at FROM scores WHERE board = ? AND name = ?")
        .bind(s.board, s.name).first();
      const { better } = await env.DB.prepare(
        "SELECT COUNT(*) AS better FROM scores WHERE board = ? AND (score > ? OR (score = ? AND at < ?))")
        .bind(s.board, best.score, best.score, best.at).first();
      const { total } = await env.DB.prepare("SELECT COUNT(*) AS total FROM scores WHERE board = ?")
        .bind(s.board).first();
      return json({ rank: better + 1, best: best.score, total }, 200, headers);
    }
    if (request.method === "DELETE") {
      if (!sameKey(url.searchParams.get("key"), env.STATS_KEY))
        return json({ error: "not found" }, 404, headers);
      const { meta } = await env.DB.prepare("DELETE FROM scores WHERE board = ? AND name = ?")
        .bind(url.searchParams.get("board"), url.searchParams.get("name")).run();
      return json({ removed: meta.changes }, 200, headers);
    }
    return json({ error: "method not allowed" }, 405, headers);
  },
};
