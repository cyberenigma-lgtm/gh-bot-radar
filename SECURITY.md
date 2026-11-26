# Security Policy

## Scope & Privacy Guarantees

- **Read-Only Public Telemetry:** `gh-bot-radar` only issues HTTP `GET` requests against public GitHub REST API v3 endpoints (`/users/{username}`, `/users/{username}/events/public`, `/users/{username}/followers`). It never mutates, blocks, or modifies accounts.
- **Token Handling:** Optional `GITHUB_TOKEN` is read exclusively from process environment memory (`getenv("GITHUB_TOKEN")`) to authenticate with `api.github.com` over TLS and is **never** logged, printed, or written to `gh_bot_watchlist.db`.
- **Bounded Buffers:** All JSON responses and watchlist entries are processed in fixed-capacity buffers with strict bounds checking (`snprintf`, bounded reads) to prevent buffer overflows on malformed payloads.

## Reporting a Vulnerability

Please report security issues privately via GitHub Security Advisories on the repository rather than opening a public issue with exploit details.

