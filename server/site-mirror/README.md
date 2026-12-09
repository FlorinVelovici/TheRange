# therange.pages.dev

A short address for the game. It holds no copy of the game: a Pages
Function passes every request on to GitHub Pages, so pushing to GitHub
updates both addresses.

Deploy (once, or when this function changes), from this folder:

    npx wrangler pages deploy public --project-name therange --branch main
