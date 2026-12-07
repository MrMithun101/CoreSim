# Public browser playtest

Play: https://coresim-playground.vercel.app

Published December 7, 2026 on the Vercel project `coresim-playground` in
`mrmithun101s-projects`. This is a desktop mouse, same-computer two-player
experiment. Online hosting does not add online multiplayer.

## Tested coverage

| Browser | Actual evidence | Status |
| --- | --- | --- |
| Chrome 158.0.8127.108, macOS | Local placement/removal/undo and three-shot round; public HTTPS full two-round match, 8-8 score, rematch; no captured console errors/warnings | Passed |
| ChatGPT in-app browser | Local full two-round match and direct controls; public HTTPS load and rendered arena | Passed within this environment |
| Safari | Native desktop-control connection timed out before interaction | Unverified, not a product failure diagnosis |
| Firefox | Not installed; official download succeeded, but native desktop control was unavailable; temporary download removed | Unverified |
| Edge, mobile browsers | No test performed | Unverified |

These results do not establish coverage across all browser engines. Prefer Chrome
for this first public playtest. Test Safari and Firefox on accessible machines
before claiming broad compatibility. FPS samples under automation are not a
benchmark; backgrounding and instrumentation affect them.

## Release provenance and checks

The five public gameplay assets are byte-for-byte identical to artifact
`coresim-browser` from GitHub Actions run 47893685929, built from commit
`34a553176512f8c90f9dd3275ed9c2de01d34583`. That run compiled with Emscripten
4.0.10 and passed the real wasm two-round smoke test. It also passed locally in Node.

Anonymous HTTPS requests returned all five matching files without authentication.
The wasm file is served as `application/wasm`. The static files total 170,804 bytes.
The initial production deployment is:
https://coresim-playground-bgwpm42fo-mrmithun101s-projects.vercel.app

Wasm SHA-256: `0d7f2e05b68213fcf318b95bd3527fbc3c904423429ef0609acd474502a9e3eb`.

## Publish an update

1. Build with the pinned SDK, or download a successful `browser-feasibility`
   workflow artifact for the intended experiment-branch commit.
2. Run `node web/smoke.mjs /absolute/path/to/artifact/coresim.mjs` and playtest.
3. Ensure the static directory contains index.html, app.mjs, style.css,
   coresim.mjs, coresim.wasm and the tracked web/vercel.json configuration.
4. Link and deploy only that directory, using an authenticated Vercel CLI:

```sh
vercel link --yes --project coresim-playground --scope mrmithun101s-projects --cwd /absolute/path/to/artifact
vercel deploy --prod --yes --cwd /absolute/path/to/artifact
```

The CLI creates a local .vercel linkage file; do not commit credentials or the
linkage directory. The repository CI builds/tests artifacts but does not publish
automatically. Production updates are explicit. No backend, database, env vars,
accounts or paid compute service were added.

Cache revalidation is configured for these unversioned asset filenames to reduce
stale JavaScript/wasm combinations. For a rollback, redeploy the last known-good
artifact to this same project, then repeat anonymous HTTP and gameplay checks.
