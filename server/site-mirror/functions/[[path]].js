// therange.pages.dev shows the game from GitHub Pages: every request is
// passed on to it, so each push to GitHub updates this address too, with
// nothing to upload here. Deploy once (see README.md next to this file).
const ORIGIN = "https://florinvelovici.github.io/TheRange";

export async function onRequest({ request }) {
  const url = new URL(request.url);
  if (request.method !== "GET" && request.method !== "HEAD")
    return new Response("Method not allowed", { status: 405 });
  const upstream = await fetch(ORIGIN + url.pathname + url.search, {
    method: request.method,
    headers: { "Accept": request.headers.get("Accept") || "*/*" },
    cf: { cacheTtl: 60, cacheEverything: true },   // a new version shows within a minute
  });
  const headers = new Headers(upstream.headers);
  headers.set("Cache-Control", "public, max-age=60");
  // The browser trusts the file types as sent, and other sites are not
  // told which page of the game someone came from.
  headers.set("X-Content-Type-Options", "nosniff");
  headers.set("Referrer-Policy", "strict-origin-when-cross-origin");
  return new Response(upstream.body, { status: upstream.status, headers });
}
