# GPUForge dashboard

This is a static reader for the native CLI's results. The production site
needs only the files in `dashboard/dist`. No browser process launches the
CLI, measures the local GPU or sends uploaded reports to a server.

## Run and verify

Use Node 24.11 or newer within 24.x and npm. From the repository root run

```sh
cd dashboard
npm ci
npm run validate
npm run lint
npm test
npm run build
npm run e2e
npm run dev
```

Build includes strict TypeScript checks. Playwright serves the production
build on port 4183 and uses installed Chrome locally. CI installs Chromium
with `npx playwright install --with-deps chromium` and selects it via
`CI=true`. Set `CAPTURE=1` for the browser run to refresh the four
[portfolio captures](screenshots/) and social preview. Review the images
before committing. Run `npm run preview` to inspect the built application.

## Architecture

React 19 renders the workspace and routes by URL fragment. Try
`/#/benchmarks` and `/#/lab?model=cache`. Filters can travel in the
fragment. An imported dataset is available only in the tab that loaded it.
The command palette opens with Ctrl/Cmd+K. Page modules share the report
context, navigation helpers and presentation components. Vite splits the
explorers, lab, React Flow diagram and ECharts renderer into separate chunks.
TanStack Table maintains the result grid. Tailwind 4, CSS variables, local
Inter and JetBrains Mono fonts, Radix dialogs, cmdk and Lucide provide
the interface. Motion handles transitions and layout feedback. Reduced
motion and manual stepping are available for inspecting state changes.

## Data contract

1. Run `npm run data` after changing the committed Phase 3–6 report pairs
   under [benchmarks/data](../benchmarks/data/). The Node script reads
   sorted native reports, parses JSON and CSV independently and checks row
   count, algorithm, workload, shape, status and compute and total means.
2. The generated [manifest](../dashboard/public/manifest.json) contains
   source filenames, SHA256 of the JSON bytes and normalized rows. It is
   committed so the dashboard can build with only its own directory.
   `npm run validate` recomputes it in a full checkout and fails on drift.
   The current snapshot has 47 reports and 262 rows, including historical
   and unavailable results.
3. [data.ts](../dashboard/src/data.ts) handles schema versions 1–4.
   Local files have a 4 MB and 2,500-record limit. Papa Parse and Zod
   validate input before display. Files remain in memory until removed or
   reloaded. Local metadata and validation claims come from the file and
   cannot prove a measurement was performed. Analysis CSV and JSON downloads
   summarize a view. Keep the native files for re-import.
4. Failed or unavailable results cannot supply valid timings. Schema 2 GPU
   profiles, the known b16da4e revision and schema 3 GPU records without a
   known revision are flagged. Their device intervals are excluded. An old
   selector measured queue delay. Independent host totals can still be
   inspected. A revision string alone cannot authenticate an external file.
5. Comparison requires passing results, matching schema, input configuration
   and host/build metadata, and excludes fallback and suspect profiles.
   GPU-to-GPU comparisons also check device, driver, tile and workgroup.
   Overview uses Phase 6 total medians against the fastest measured CPU
   result for each workload. Kernel timings omit host transfers. Consult
   [methodology](BENCHMARKING.md) before interpreting a speedup.

## Simulation assumptions

The six lab models are deterministic illustrations. Playback time has no
relationship to measured latency. Small square matrices show scalar
accumulation and tiled reuse, with logical load counts that exclude caches,
padding and stores. The memory path illustrates host, device and local
storage, including shared physical memory on integrated devices. Workgroups
advance in a teaching order and show inactive lanes at the boundary.
Reduction combines partials in stages and illustrates padding. The CPU
model tracks reads of the right-hand matrix in a two-line fully associative
LRU cache, four elements per line, with 2×2 blocking. Real scheduling,
floating-point order and cache behavior can differ. The architecture graph
is a guide to code paths, independent of these models.

## Vercel handoff

The [production dashboard](https://gpuforge-dashboard.vercel.app/) is live.
Use these steps for a fresh deployment or branch preview.

1. In a terminal run `npx vercel@latest login` with an authorized account.
   Select the intended team and run `npx vercel@latest project create gpuforge`.
   If the project already exists, open it instead.
2. In the project dashboard open Settings and set Root Directory to
   `dashboard`, Framework Preset to Vite, Node.js to 24.x, Install Command
   to `npm ci`, Build Command to `npm run build` and Output Directory to
   `dist`. Save. The committed manifest makes access outside the root
   unnecessary. No application secrets are needed.
3. Under Settings > Environment Variables enable Automatically expose System
   Environment Variables. Under Settings > Git connect
   `Rohit100z/GPUForge`. Keep production tracking `main` and enable previews
   for non-production branches. Do not promote the feature deployment.
4. Open Deployments > Create Deployment. Enter
   `https://github.com/Rohit100z/GPUForge/tree/develop` as the
   Git reference, confirm the branch and Preview environment and select
   Create Deployment. Verify that the build SHA matches the reviewed head.
5. Visit the preview, refresh `/#/benchmarks?dataset=6`, check
   `/manifest.json`, `/forge.svg` and `/preview.png`, try a local report
   and check that documentation links contain the deployed SHA. Check public
   access in a signed-out browser only when publication has been approved.

[vercel.json](../dashboard/vercel.json) sets routing, immutable asset
caching, manifest revalidation and security headers. Git deployments use
VERCEL_GIT_COMMIT_SHA and VERCEL_URL. Builds outside Vercel use GITHUB_SHA
or local Git HEAD for source links, falling back to develop in an unversioned
copy. Build from a Git checkout to preserve exact provenance.

See [Git deployments](https://vercel.com/docs/git) and
[system variables](https://vercel.com/docs/environment-variables/system-environment-variables).
When updating [Downloads](https://gpuforge-dashboard.vercel.app/#/downloads),
check the archive and checksum URLs against the published release assets.
