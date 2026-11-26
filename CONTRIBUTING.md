# Contributing to GH-Bot-Radar

Thank you for helping keep open-source communities free from automated spam **without harming legitimate human developers**.

## Core Engineering Rules

1. **Zero False Positives Above All:** Every scoring adjustment must pass `--self-test` (`0` failures) and preserve immunity for:
   - Newly created developer accounts with low follower counts.
   - Corporate engineers working exclusively in private repositories (`public_repos == 0`).
   - Prolific open-source package maintainers (`> 300` repositories with healthy follower traction).
   - Veteran active programmers with high historical `following` counts and real `PushEvent`/`PullRequestEvent` commits.
2. **Zero External Runtime Dependencies:** Keep `gh_bot_radar.c` strictly compliant with ANSI C99 + standard OS primitives (`WinHTTP` on Windows, POSIX `popen`/`curl` on Linux/macOS).
3. **Bounded $O(1)$ Memory:** Avoid unbounded heap allocations; every OS handle (`HINTERNET`, `FILE*`) must have deterministic scope-bound cleanup.

## Running Tests Locally

```bash
# Windows
build.bat

# Linux / macOS
make && make test
```

