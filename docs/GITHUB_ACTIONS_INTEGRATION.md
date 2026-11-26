# GitHub Actions & Maintainer Integration Guide — GH-Bot-Radar

**Automate spam & bot-farm triage on Issues and Pull Requests without punishing new contributors.**

---

## 1. Drop-In Workflow: Triage Issue & PR Authors (`.github/workflows/bot-radar.yml`)

Copy this workflow into any GitHub repository to automatically audit external accounts opening Issues or Pull Requests. Because `gh-bot-radar` compiles in `< 1 second` with standard `gcc` on `ubuntu-latest`, **no third-party marketplace dependencies or Docker containers are required**:

```yaml
name: GH-Bot-Radar Triage

on:
  issues:
    types: [opened]
  pull_request_target:
    types: [opened]

permissions:
  issues: write
  pull-requests: write

jobs:
  audit-author:
    runs-on: ubuntu-latest
    steps:
      - name: Build GH-Bot-Radar (Pure C99, <1s)
        run: |
          git clone --depth 1 https://github.com/cyberenigma-lgtm/gh-bot-radar.git /tmp/gh-bot-radar
          make -C /tmp/gh-bot-radar

      - name: Evaluate Account Behavior
        id: radar
        env:
          GITHUB_TOKEN: ${{ secrets.GITHUB_TOKEN }}
          ACTOR: ${{ github.event.sender.login }}
        run: |
          set +e
          REPORT=$(/tmp/gh-bot-radar/gh-bot-radar --ci "$ACTOR")
          EXIT_CODE=$?
          set -e
          echo "report=$REPORT" >> "$GITHUB_OUTPUT"
          echo "exit_code=$EXIT_CODE" >> "$GITHUB_OUTPUT"
          echo "$REPORT"

      - name: Label Confirmed Bot Farm (Exit Code 2)
        if: steps.radar.outputs.exit_code == '2' && github.event_name == 'issues'
        uses: actions/github-script@v7
        with:
          script: |
            await github.rest.issues.addLabels({
              owner: context.repo.owner,
              repo: context.repo.repo,
              issue_number: context.issue.number,
              labels: ['needs-human-verification']
            });
```

---

## 2. Scheduled 5-Day Watchlist Cron Job

To monitor borderline accounts over the full **5-day (`120h`) window** automatically using GitHub Actions cache or artifacts:

```bash
# Day 0: Register borderline accounts into gh_bot_watchlist.db
./gh-bot-radar --watch suspect_account_1 suspect_account_2

# Daily Cron (Days 1..5): Re-evaluate deltas (Delta-Following/day vs PushEvents)
GITHUB_TOKEN="$GH_PAT" ./gh-bot-radar --check
```

---

## 3. JSON Output Schema (`--json <username>`)

```json
{
  "login": "example_user",
  "followers": 245,
  "following": 259,
  "public_repos": 7,
  "code_events": 5,
  "bot_probability": 0,
  "authenticity_score": 100,
  "verdict": "CLEAN_HUMAN",
  "watchlist": "NONE",
  "reasons": "Verified active code contributions (5 Push/PR events)"
}
```

### Exit Codes (`--ci <username>`)
- **`0`**: `CLEAN_HUMAN`, `VERIFIED_HUMAN`, or `QUARANTINE_5D_CANDIDATE` *(never blocks legitimate or unconfirmed users)*.
- **`2`**: `CONFIRMED_BOT` (`bot_probability >= 75%`).

---

## 4. Guía Rápida en Español para Mantenedores

- **Sin límite de tasa (5,000 consultas/hora):** Exporta tu token antes de escanear listas grandes:
  - **PowerShell (Windows):** `$env:GITHUB_TOKEN = "ghp_tu_token"`
  - **Linux / macOS:** `export GITHUB_TOKEN="ghp_tu_token"`
- **Integración con `jq` en Linux:**
  ```bash
  ./gh-bot-radar --json usuario | jq '.bot_probability, .verdict'
  ```

