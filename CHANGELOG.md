# Changelog — GH-Bot-Radar

All notable changes to this project will be documented in this file.

## [1.1.0] - 2026-11-26 — GitHub Pages WebAssembly HUD & Viral Profile Badges

### Added
- **100% Client-Side GitHub Pages Web Application (`docs/index.html` -> `https://cyberenigma-lgtm.github.io/gh-bot-radar/`):**
  - Zero server costs, zero downloads required: runs directly in the visitor's browser using their own GitHub API quota (60 req/hr unauthenticated or 5,000 req/hr with optional in-memory `GITHUB_TOKEN`).
  - **Native WebAssembly Scoring Core (`docs/gh_bot_radar.wasm`, 807 bytes):** Compiled from the exact $O(1)$ UPL+ v2.3.0 / C99 multi-factor engine with 14/14 bit-for-bit parity checks.
  - **URL Deep-Linking (`?user=<username>` & `&mode=followers`):** Clicking any profile badge automatically launches a live audit in the browser.
  - **Embeddable Profile Badge & Custom SVG Radar Card Generator:** 1-click Markdown snippet copy + downloadable SVG verification card for GitHub Profile `README.md` files.
  - **Browser-Persisted 5-Day Behavioral Quarantine (`localStorage` + `.db` TSV Import/Export):** 100% compatible with desktop `gh-bot-radar.exe` `gh_bot_watchlist.db` files.
- **Automated Deployment & Binary Release Pipelines:**
  - `.github/workflows/pages.yml` for automatic GitHub Pages deployment.
  - `.github/workflows/release.yml` for automated Windows (`win64.exe`), Linux (`linux-x64`), and `.wasm` release asset publishing.

---

## [1.0.0] - 2026-11-26

### Added
- **Standalone Zero-Dependency Native Engine (`gh_bot_radar.c` & `gh_bot_radar.upl`):** Compiles directly to a `< 100 KB` native binary using Win32 `WinHTTP` on Windows and POSIX `curl` on Linux/macOS.
- **Zero-False-Positive Multi-Factor Calibration:**
  - Zero account-age discrimination (protects legitimate newcomers).
  - Organic authority shield protecting private-repo corporate engineers (`0` public repos) and prolific open-source authors (`> 300` repos).
  - Active-coder shield protecting veteran developers with high historical `following` who actively push code (`PushEvent` / `PullRequestEvent`).
  - Multi-repo comment dispersion analysis (`>= 8` distinct repositories required before flagging `IssueCommentEvent` spam).
- **5-Day Behavioral Surveillance Mini-Database (`gh_bot_watchlist.db`):** Tracks temporal deltas ($\Delta\text{following}/\text{day}$, unfollow churn, and new code commits) over `432,000` seconds before confirming borderline accounts as `CONFIRMED_BOT` or clearing them as `CLEARED_HUMAN`.
- **Maintainer Automation Flags:** `--json`, `--ci`, `--watch`, `--watchlist`, `--check`, `--self-test`, plus interactive console mode on Windows double-click.

