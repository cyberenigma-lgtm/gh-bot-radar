# Changelog — GH-Bot-Radar

All notable changes to this project will be documented in this file.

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

