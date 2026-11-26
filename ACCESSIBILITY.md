# Accessibility Statement — GH-Bot-Radar

GH-Bot-Radar is a plain-text command-line utility designed to work seamlessly with screen readers, Braille displays, high-contrast terminal themes, and automated JSON pipelines (`--json`).

- **No Color-Only Signals:** Every verdict uses explicit ASCII text labels (`[CLEAN_HUMAN]`, `[QUARANTINE_5D]`, `[CONFIRMED_BOT]`) rather than relying on ANSI terminal colors or emojis in CLI output.
- **Machine & Assistive Readability:** Pass `--json <username>` for structured screen-reader or script-friendly output.
- **Reporting Barriers:** Open an issue in this repository if any CLI output or documentation table presents an accessibility barrier.

