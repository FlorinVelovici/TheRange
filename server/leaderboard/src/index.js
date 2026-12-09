// Online leaderboards for TheRange.
//
//   GET  /scores?board=daily:2026-12-09&limit=10  -> { board, top: [{ rank, name, score, seconds }] }
//   POST /scores { board, name, score, seconds, kills }  -> { rank, best, total }
//
// Boards: "daily:<yyyy-mm-dd>" (the daily challenge, UTC days), "level:<1-25>:<mode>"
// and "run:<mode>", with mode easy, normal or hard.
// Checks are simple on purpose: scores too high for the time played are
// refused, and one player can send only a few scores a minute.

const MODES = ["easy", "normal", "hard"];
const LEVELS = 25;
const SENDS_PER_MINUTE = 6;
// The most a very good run can make: about 1500 points a second of play,
// plus room for boss bonuses (see the game's Balance.h and Combat.cpp).
const POINTS_PER_SECOND = 1500;
const POINTS_SPARE = 10000;
const MAX_SECONDS = 4 * 3600;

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
  if (p[0] === "run" && p.length === 2)
    return MODES.includes(p[1]);
  return false;
}

export function validBoardToRead(board) {
  // Reading any day is fine (past dailies), the shape still has to be right.
  if (typeof board === "string" && /^daily:\d{4}-\d{2}-\d{2}$/.test(board))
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
    headers: { "Content-Type": "application/json", ...headers },
  });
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

export default {
  async fetch(request, env) {
    const headers = cors(request, env);
    const url = new URL(request.url);
    if (request.method === "OPTIONS")
      return new Response(null, { status: 204, headers });
    if (url.pathname !== "/scores")
      return json({ error: "not found" }, 404, headers);

    if (request.method === "GET") {
      const board = url.searchParams.get("board");
      if (!validBoardToRead(board))
        return json({ error: "unknown board" }, 400, headers);
      const limit = Math.min(50, Math.max(1, parseInt(url.searchParams.get("limit") || "10", 10) || 10));
      return json({ board, top: await top(env, board, limit) }, 200,
                  { ...headers, "Cache-Control": "public, max-age=15" });
    }

    if (request.method === "POST") {
      const now = Math.floor(Date.now() / 1000);
      const today = new Date().toISOString().slice(0, 10);
      let s;
      try {
        s = await request.json();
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
    return json({ error: "method not allowed" }, 405, headers);
  },
};
