# Playing in a browser, privately

The web build is the game compiled to WebAssembly (`game.js`, `game.wasm`)
plus this loader page. The page contains no game data: it downloads your
`.MIX` files from a location **you** control and keeps them in your browser.

The game's data files are EA's copyrighted data. Owning the game lets you
play your copy; it does not let you share the files. Host them only where
you alone (or your own household) can reach them, never on a public site,
public bucket or GitHub.

## Build

You need Emscripten. Ubuntu 24.04's package works (`sudo apt install
emscripten cmake ninja-build`), as does a current
[emsdk](https://emscripten.org/docs/getting_started/downloads.html).

```bash
emcmake cmake -S . -B build-web -G Ninja -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build-web
```

`build-web/code/` then holds `index.html`, `loader.js`, `config.example.js`,
`game.js` and `game.wasm`: the whole site.

### Or download it

Every CI run on GitHub uploads the built site as the **game-web** artifact
(Actions → a `build` run → Artifacts). It is the compiled GPL code only, with
no game data.

## Set it up

1. Copy the site to a folder on your server, and next to it a `data/` folder
   with your files: `REDALERT.MIX` and `MAIN.MIX`, plus `EXPAND.MIX`,
   `EXPAND2.MIX`, `HIRES1.MIX` and `LORES1.MIX` if you have them. They come
   from your installed copy (or its CDs). Names are not case-sensitive.
2. Copy `config.example.js` to `config.js`. The default `dataUrl: "data/"`
   fits the layout above.
3. Put the whole thing behind a login or on a private network (below).
4. Open the page, press **Start**. The first start downloads the files
   (MAIN.MIX from the CD version is several hundred MB); later starts read
   them from the browser's storage and need no download. Saved games and
   settings stay in that browser too.

**Forget stored files** removes the files, saves and settings from the
browser, for example after you change the files on the server.

## Ways to keep it private

Serve the page and the data from the **same** server: the browser then sends
your login with each file request and no cross-origin set-up is needed.

- **Only on your computer.** From the site folder:
  `python3 -m http.server 8000 --bind 127.0.0.1`, then open
  `http://localhost:8000/`. Nothing leaves the machine.
- **Your private network (Tailscale or similar).** Run the same server on a
  machine in your tailnet, bound to its tailnet address, and open it from
  your other devices. Tailscale's `tailscale serve` adds HTTPS.
- **A server of your own, behind a password.** For example with Caddy:

  ```
  games.example.net {
  	basic_auth {
  		you <hash from: caddy hash-password>
  	}
  	root * /srv/rts-port
  	file_server
  }
  ```

  Any web server with HTTP authentication, or a sign-in proxy such as
  Cloudflare Access in front of it, works the same way.

If the data must live on another origin, set `dataUrl` to its full URL. That
server must allow credentialed CORS for the page's origin
(`Access-Control-Allow-Origin: <page origin>` and
`Access-Control-Allow-Credentials: true`), and still needs its own login.

## Notes

- The page needs HTTP(S), not `file://`.
- Sound starts after the first key press or click (a browser rule).
- The whole data set is held in memory while the game runs, so a browser on
  a small phone may run out. Desktop browsers are fine.
- Network play is not part of the web build.
- `tests/web/smoke.js` checks the page in headless Chromium with empty
  stand-in archives (no game data); CI runs it on every push.

## Reporting problems

Open the browser's developer console (F12, Console tab) before pressing
**Start**. If something goes wrong, copy everything in the console (right
click → Save as, or select all and copy) and say what you did and what you
saw. A crash shows a stack trace with function names, which is usually
enough to find the cause. The console never contains your data files.
