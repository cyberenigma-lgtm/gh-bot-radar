# Architecture & Mathematical Scoring Specification — GH-Bot-Radar v1.0

**Engine:** Pure ANSI C99 / UPL+ v2.3.0 Sovereign Systems  
**Memory Complexity:** $O(1)$ Bounded Static Buffers (Zero Dynamic `malloc` Leaks)  
**Transport:** Native Win32 `WinHTTP` TLS 1.2/1.3 (Windows) / POSIX `curl` stream (Linux & macOS)

---

## 1. Design Philosophy: Zero False Positives First

Traditional GitHub anti-spam scripts rely on naive single-variable heuristics that systematically harm legitimate developers:

| Naive Heuristic (Broken) | Why It Fails in Production (False Positives) | GH-Bot-Radar Solution |
|---|---|---|
| Account age (`created_at < 30 days`) | Penalizes every legitimate newcomer, student, or newly migrated engineer. | **0% age penalty.** Age is never used against an account. |
| `public_repos == 0` alone | Flags corporate/enterprise engineers whose daily work lives in private or org repositories. | `0` public repos **only** acts as a secondary multiplier when a primary automation signal is already present. |
| `public_repos > 300` alone | Flags prolific open-source package authors (e.g., `1,752` followers / `547` npm packages). | Organic authority shield (`followers >= following` & `followers >= 50`) grants full immunity. |
| `following > 2000` blindly | Flags veteran developers who followed thousands of peers over 8–12 years while actively coding. | Cross-checks `/events/public`: active coders (`>= 5` `PushEvent`/`PR` & `0` `FollowEvent`) are cleared (`0%–15%`). |
| `IssueCommentEvent >= 15` blindly | Flags maintainers and security auditors debating intensely inside 1–4 upstream repositories. | Measures **distinct repository dispersion**: requires `>= 8` distinct repos with `0` code events (or `0`-repo ghost profile). |

---

## 2. Three-Tier Decision Pipeline & 5-Day State Machine

Instead of forcing a binary guess on Day 0 when an account has insufficient recent public events, GH-Bot-Radar introduces a **three-tier classifier** backed by a persistent **5-Day (`432,000` second) Behavioral Watchlist (`gh_bot_watchlist.db`)**:

```mermaid
stateDiagram-v2
    [*] --> InstantAudit : Query /users/{u} + /events/public
    InstantAudit --> CLEAN_HUMAN : Score 0% - 34%
    InstantAudit --> QUARANTINE_5D : Score 35% - 74% (Ambiguous / 0 recent Push)
    InstantAudit --> CONFIRMED_BOT : Score 75% - 99% (Irrefutable Day-0 Farm)

    QUARANTINE_5D --> CONFIRMED_BOT : DeltaFollowing >= +50 (0 commits) or >= 20 follows/day
    QUARANTINE_5D --> CONFIRMED_BOT : Unfollow churn >= 80 with 0 commits
    QUARANTINE_5D --> CLEARED_HUMAN : Early clearance (>= 5 Push/PR & DeltaFollowing <= +10)
    QUARANTINE_5D --> Day5Verdict : Elapsed >= 432,000s (5.0 Days)

    Day5Verdict --> CLEARED_HUMAN : DeltaFollowing <= +15 & organic footprint
    Day5Verdict --> CONFIRMED_BOT : Persistent farm asymmetry & 0 code activity
```

---

## 3. Formal Scoring Specification ($S \in [0, 99]$)

Let:
- $F_{in} = \text{followers}$, $F_{out} = \text{following}$, $R = \text{public\_repos}$
- $E_{code} = E_{push} + E_{pr} + E_{create}$ (verified code contribution events in the 30-event window)
- $E_{comment} = \text{IssueCommentEvent}$, $E_{follow} = \text{FollowEvent}$, $D_{repos} = \text{distinct event repositories}$

### Step 1 — Organic Authority Immunity
If $\neg \text{bio\_spam} \land F_{in} \ge 50 \land F_{in} \ge F_{out} \land F_{out} < 2000$:
$$S = 0 \quad (\text{Authenticity} = 100\%)$$

### Step 2 — Primary Automation Signals ($P$)
1. **Explicit Follow-for-Follow Bio Marker (`f4f`, `follow4follow`, `follow back`, `free followers`):** $+75$ ($P = \text{true}$).
2. **Following Volume & Inverse Ratio Crossed with Code Activity:**
   - **Inhuman Scale ($F_{out} \ge 15,000$):** $+95$ if $(F_{out} > 2 F_{in} \lor R = 0)$, else $+82$ ($P = \text{true}$).
   - **High Scale ($1,000 \le F_{out} < 15,000$):**
     - Ghost farm ($R = 0 \land E_{code} = 0 \land F_{out} > 2 F_{in}$): $+80$ ($P = \text{true}$).
     - Active veteran coder ($E_{code} \ge 5 \land E_{follow} = 0$): $+15$ (subsequently reduced to $0$ by Step 4).
     - Silent inverse ratio ($F_{out} > 2 F_{in} \land E_{code} = 0$): $+55$ (**routed to 5-Day Watchlist**, not condemned on Day 0).
   - **Medium Scale ($500 \le F_{out} < 1,000$):**
     - Ghost asymmetry ($F_{in} < 20 \land R = 0 \land E_{code} = 0$): $+78$ ($P = \text{true}$).
     - Silent asymmetry ($E_{code} = 0 \land (F_{in} < 25 \lor F_{out} > 5 F_{in})$): $+50$ (**5-Day Watchlist**).
   - **Initial Burst ($120 \le F_{out} < 500$):**
     - If $F_{in} \le 3 \land E_{code} = 0 \land R = 0$: $+52$ (**5-Day Watchlist**).
3. **Public Event Stream Spam Dispersion:**
   - Comment spam: $E_{comment} \ge 15 \land E_{code} = 0 \land (D_{repos} \ge 8 \lor (R = 0 \land F_{in} \le 3)) \implies +65$ ($P = \text{true}$).
   - Follow burst: $E_{follow} \ge 12 \land E_{code} = 0 \land F_{in} < 15 \implies +55$ ($P = \text{true}$).

### Step 3 — Conditional Secondary Multipliers
Applied **only** if $P = \text{true}$:
- $R = 0 \implies +20$
- $R \ge 500 \land E_{code} = 0 \land F_{out} > 2 F_{in} \implies +20$

### Step 4 — Active Engineering Shield
If $E_{code} \ge 3 \land \neg \text{bio\_spam} \land F_{out} < 15,000 \land E_{follow} = 0$:
$$S \leftarrow \max(0, S - 20)$$

---

## 4. Watchlist Storage Format (`gh_bot_watchlist.db`)

`gh_bot_watchlist.db` uses an atomic, human-auditable 15-column TSV ledger (up to 512 concurrent tracked accounts in static memory, zero SQLite/external DLL dependencies):

```tsv
# login  first_seen  last_check  checks  t0_fol  t0_fng  t0_rep  t0_cod  cur_fol  cur_fng  cur_rep  cur_cod  init_sc  cur_sc  status
```

Where `status` is:
- `0` = `CLEARED_HUMAN`
- `1` = `QUARANTINE_5D`
- `2` = `CONFIRMED_BOT`

---

## 5. Especificación Resumida (Español)

1. **Memoria Constante $O(1)$:** Búferes estáticos acotados en pila/segmento BSS (`64 KB` perfil, `128 KB` eventos), eliminando por completo fugas de `malloc`, fragmentación de heap y dependencias externas.
2. **Doble Implementación Sincronizada:** Disponible como archivo autónomo ANSI C99 (`gh_bot_radar.c`) y como módulo verificado formalmente en UPL+ v2.3.0 (`gh_bot_radar.upl`, auditado con `uplc audit` con **0 fugas**).

