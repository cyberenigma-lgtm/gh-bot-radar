<p align="center">
  <img src="assets/logo_gh_bot_radar.jpg" alt="GH-Bot-Radar Official Emblem" width="230"/><br/>
  <img src="assets/banner_gh_bot_radar.jpg" alt="GH-Bot-Radar Zero-False-Positive GitHub Anti-Bot & 5-Day Behavioral Engine" width="880"/>
</p>

<h1 align="center">GH-Bot-Radar</h1>
<h3 align="center">False-Positive-Resistant GitHub Anti-Bot &amp; 5-Day Behavioral Surveillance Engine</h3>
<p align="center">
  <b>Standalone Native CLI (ANSI C99 &amp; UPL+ v2.3.0) &bull; WebAssembly HUD &bull; 0% External Dependencies &bull; WinHTTP / POSIX</b>
</p>

<p align="center">
  <a href=".github/workflows/ci.yml"><img src="https://img.shields.io/badge/CI-Windows%20%26%20Linux%20PASS-brightgreen.svg" alt="CI Status"/></a>
  <a href="docs/ARCHITECTURE_AND_SCORING_SPEC.md"><img src="https://img.shields.io/badge/Calibration%20Suite-0%20False%20Positives%20(14%2F14)-00E5FF.svg" alt="Calibration Suite"/></a>
  <a href="docs/ARCHITECTURE_AND_SCORING_SPEC.md"><img src="https://img.shields.io/badge/Quarantine%20DB-5--Day%20Behavioral%20Engine-orange.svg" alt="5-Day Behavioral DB"/></a>
  <a href="upl_source/gh_bot_radar.upl"><img src="https://img.shields.io/badge/Powered%20by-UPL%2B%20v2.3.0%20%2F%20ANSI%20C99-blue.svg" alt="UPL+ v2.3.0"/></a>
  <a href="gh_bot_radar.c"><img src="https://img.shields.io/badge/Dependencies-0%25%20(No%20Python%20%2F%20No%20Node)-success.svg" alt="Zero Dependencies"/></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="License GPLv3"/></a>
</p>

<p align="center">
  <b>🌐 Live Web Radar (No Download Required):</b>
  <a href="https://cyberenigma-lgtm.github.io/gh-bot-radar/"><b>https://cyberenigma-lgtm.github.io/gh-bot-radar/</b></a><br/>
  <b>Language / Idioma:</b> &nbsp;
  <a href="#-english--gh-bot-radar-documentation">🇬🇧 <b>English</b></a> &nbsp;|&nbsp;
  <a href="#-español--documentación-oficial-de-gh-bot-radar">🇪🇸 <b>Español</b></a>
</p>

---

## 🇬🇧 [English] — GH-Bot-Radar Documentation

### 1. The Global Open-Source Problem (And Why Naive Bot Filters Fail)

Open-source maintainers across GitHub are overwhelmed by automated follow-farming rings, mass-cloned repositories, and copy-pasted AI spam comments. Because GitHub provides no built-in behavioral telemetry to maintainers, projects frequently resort to **blunt, single-variable heuristics**—unfairly penalizing real human engineers who happen to be new or have small follower counts.

**GH-Bot-Radar** replaces guesswork with **deterministic multi-factor telemetry + a 5-day behavioral state machine**:

| **Broken Heuristic in Legacy Scripts** | **Real Humans Harmed (False Positives)** | **How GH-Bot-Radar Mitigates It (Calibration-Verified)** |
|---|---|---|
| **Account Age (`created_at < 30d`)** | Newcomers, students, and engineers joining Open Source. | **0% age discrimination.** Account creation date is never penalized. |
| **`public_repos == 0` alone** | Enterprise & security engineers working in private/org repos. | `0` public repos **never** triggers a flag on its own; only compounds primary bot evidence. |
| **`public_repos > 300` alone** | Prolific OSS authors (e.g., `1,752` followers / `547` packages). | **Organic Authority Shield** (`followers >= following` & `>= 50` followers) grants `0%` Bot immunity. |
| **`following > 2,000` blindly** | Veteran developers who followed peers over 10+ years while coding daily. | **Active Coder Shield:** Cross-checks `/events/public`; `>= 5` real `PushEvent`/`PR` commits clear the developer (`0%`). |
| **`IssueCommentEvent >= 15` blindly** | Maintainers & auditors debating intensely in 1–4 repositories. | **Repo Dispersion Check:** Requires spam across `>= 8` distinct alien repos with `0` code events. |

---

### 2. Three-Tier Decision Architecture & 5-Day Quarantine DB

Accounts that look ambiguous on Day 0 (for example, high inverse `following/followers` ratio with `0` recent public commits—could be a developer on vacation or a dormant follow-farm) are **never condemned blindly**. Instead, they enter **`gh_bot_watchlist.db`** for **5.0 days (`432,000` seconds)** of behavioral delta tracking:

```mermaid
flowchart LR
    A["GitHub REST API v3<br/>/users/{u} + /events/public"] --> B["Multi-Factor O(1) Engine<br/>+ 4 Anti-False-Positive Shields"]
    B -->|"0% - 34%"| C["CLEAN_HUMAN<br/>Immediate Pass"]
    B -->|"35% - 74%<br/>(Ambiguous / 0 recent Push)"| D["QUARANTINE_5D<br/>gh_bot_watchlist.db (120h)"]
    B -->|"75% - 99%<br/>(Irrefutable Farm / Spam)"| E["CONFIRMED_BOT<br/>Immediate Detection"]
    D -->|"+50 follows or >=20/day<br/>with 0 commits"| E
    D -->|"5.0 Days Completed<br/>Normal delta / Real Push"| F["CLEARED_HUMAN<br/>0% False Positive"]
```

---

### 3. Quick Start (Live Web App, Profile Badge, or Native CLI — Zero Dependencies)

#### Option A: Instant Browser Radar via GitHub Pages (0 Install, WebAssembly Core)
Open **[https://cyberenigma-lgtm.github.io/gh-bot-radar/](https://cyberenigma-lgtm.github.io/gh-bot-radar/)** — runs our **807-byte UPL+ `.wasm` engine** 100% client-side in your browser, stores your 5-day quarantine watchlist in `localStorage` (import/export compatible with `gh_bot_watchlist.db`), and generates a **1-click Verified Profile Badge** for your GitHub `README.md`:

```markdown
[![GH-Bot-Radar](https://img.shields.io/badge/GH--Bot--Radar-Verified%20Human%20%7C%20Scan%20Followers-00E5FF?style=plastic&logo=github&logoColor=white&labelColor=4b5056)](https://cyberenigma-lgtm.github.io/gh-bot-radar/?user=YOUR_GITHUB_USERNAME)
[![GH-Bot-Radar Repo](https://img.shields.io/badge/Repo-gh--bot--radar-24292e?style=plastic&logo=github&logoColor=00E5FF)](https://github.com/cyberenigma-lgtm/gh-bot-radar)
```

#### Option B: Run Standalone Executable (Windows x64 / Linux x64 Releases)
No Python, Node.js, `curl`, or external DLLs required—uses native Windows kernel/OS `WinHTTP` TLS:
```powershell
# Double-click gh-bot-radar.exe for Interactive Console, or run via CLI:
.\gh-bot-radar.exe torvalds
.\gh-bot-radar.exe --followers <your_username> 15
```

#### Option B: Compile from ANSI C99 Source in `< 1 Second`
```bash
# Linux / macOS:
make && make test
./gh-bot-radar <username>

# Windows (MinGW-w64):
build.bat
```

---

### 4. CLI Modes & GitHub Actions Integration

| Command | Description |
|---|---|
| `gh-bot-radar <user1> [user2 ...]` | Full forensic console report; auto-enrolls ambiguous (`35%–74%`) accounts into 5-day watchlist. |
| `gh-bot-radar --followers <user> [max]` | Audits up to `max` (`1–30`) followers of `@user` and computes confirmed bot infiltration `%`. |
| `gh-bot-radar --watch <user>` | Explicitly enrolls `@user` into `gh_bot_watchlist.db` (`T0` snapshot) for 5-day delta tracking. |
| `gh-bot-radar --watchlist` | Prints the 5-day behavioral surveillance table (`Days/5.0d`, `DeltaFollows`, `Score`, `Status`). |
| `gh-bot-radar --check` | Re-queries all `QUARANTINE_5D` accounts against GitHub API and updates 5-day verdicts. |
| `gh-bot-radar --json <user>` | Single-line structured JSON output for `jq`, bots, webhooks, and dashboards. |
| `gh-bot-radar --ci <user>` | **CI Gate:** Prints JSON and exits with code `2` **only** if `CONFIRMED_BOT (>= 75%)`, else `0`. |
| `gh-bot-radar --self-test` | Runs the deterministic offline verification suite (`0%` false-positive regression check). |

> **Scope & Limitations (Advisory Heuristic Telemetry):** Heuristic scoring is probabilistic—no static threshold can mathematically guarantee zero misclassifications on every unseen edge case on Earth. That is precisely why `gh-bot-radar` is strictly **read-only** (never blocks or bans accounts), routes borderline accounts (`35%–74%`) into a **5-day human-reviewed watchlist**, and achieves **0 false positives across its 14-case calibration suite** (`--self-test`). If you spot an edge case, please open a [Calibration Report](.github/ISSUE_TEMPLATE/false_positive_report.md).

> **Tip (`5,000 req/hr`):** Export `GITHUB_TOKEN` (`export GITHUB_TOKEN=ghp_...` or `$env:GITHUB_TOKEN="ghp_..."`) to raise GitHub's unauthenticated rate limit from 60 to 5,000 requests/hour.

📄 **Full Guides:**
- [Architecture & Mathematical Scoring Specification](docs/ARCHITECTURE_AND_SCORING_SPEC.md)
- [Drop-In GitHub Actions Workflow for Maintainers](docs/GITHUB_ACTIONS_INTEGRATION.md)

---
---

## 🇪🇸 [Español] — Documentación Oficial de GH-Bot-Radar

### 1. Por qué existe GH-Bot-Radar (El Problema Global en GitHub)

Los mantenedores de proyectos Open Source sufren a diario oleadas de cuentas granja (*follow-farming*), clones automatizados y comentarios masivos sin supervisión. Al no existir herramientas objetivas integradas en GitHub, muchos proyectos aplican filtros rudimentarios que **castigan injustamente a desarrolladores reales** solo por tener una cuenta reciente, pocos seguidores o trabajar en repositorios privados.

**GH-Bot-Radar** resuelve este problema con ingeniería de sistemas determinista (**C99 / UPL+ v2.3.0**), **0% dependencias externas** y una **Mini Base de Vigilancia Conductual de 5 Días (`gh_bot_watchlist.db`)**:

1. **Cero discriminación por antigüedad:** Nunca penaliza cuentas nuevas ni desarrolladores con pocos seguidores.
2. **Cuatro Escudos Anti-Falsos-Positivos:**
   - **Desarrolladores de empresa (`0` repos públicos):** Tener `0` repositorios públicos jamás marca bot por sí solo.
   - **Autores Open Source prolíficos (`> 300` repositorios):** Inmunidad automática cuando existe tracción orgánica (`followers >= following`).
   - **Programadores veteranos con alto `following` histórico:** Si registran commits/PRs reales (`PushEvent`/`PullRequestEvent` $\ge 5$) sin ráfagas de `FollowEvent`, quedan protegidos como `CLEAN_HUMAN` (`0% Bot`).
   - **Debates técnicos intensos en Issues:** Comentar muchas veces en 1–5 repositorios no penaliza; solo se detecta spam si se dispersa en $\ge 8$ repositorios ajenos sin actividad de código.
3. **Vigilancia Conductual de 5 Días (`432,000` segundos):**  
   Los perfiles grises (`35% – 74%`, sin commits públicos recientes) **no se condenan a ciegas en el Día 0**: se guardan en `gh_bot_watchlist.db` con su foto inicial `T0` y se vigila su evolución real ($\Delta\text{following}/\text{día}$ frente a nuevos commits) durante 5 días antes de emitir sentencia firme (**`CONFIRMED_BOT`** o **`CLEARED_HUMAN`**).

---

### 2. Uso Rápido (Web en Vivo sin Descargas, Insignia de Perfil y CLI Nativa)

#### Opción A: Interfaz Gráfica en Vivo por GitHub Pages (WebAssembly, 0 Instalación)
Entra directamente en **[https://cyberenigma-lgtm.github.io/gh-bot-radar/](https://cyberenigma-lgtm.github.io/gh-bot-radar/)**:
- Ejecuta el núcleo real **`gh_bot_radar.wasm` (807 bytes)** compilado desde UPL+/C99 directamente en tu navegador.
- Guarda tu **cuarentena de 5 días en `localStorage`** (compatible 1:1 para importar/exportar `gh_bot_watchlist.db`).
- Genera en **1 clic el código Markdown y la Tarjeta SVG** para añadir a tu perfil de GitHub (`?user=TU_USUARIO`).

#### Opción B: En Windows (Doble Clic o PowerShell — 0 Dependencias)
El binario `gh-bot-radar.exe` (~97 KB) usa `WinHTTP` nativo del sistema operativo sin requerir Python ni Node.js:
- **Doble clic sobre `gh-bot-radar.exe`:** Abre la consola interactiva (`<usuario>`, `+<usuario>` para vigilar 5 días, `!lista`, `!comprobar`) y mantiene la ventana abierta.
- **Desde PowerShell / CMD:**
  ```powershell
  # Auditar un perfil individual
  .\gh-bot-radar.exe cyberenigma-lgtm

  # Escanear muestra de seguidores de una cuenta
  .\gh-bot-radar.exe --followers cyberenigma-lgtm 15

  # Vigilancia conductual de 5 dias
  .\gh-bot-radar.exe --watch cuenta_dudosa
  .\gh-bot-radar.exe --watchlist
  .\gh-bot-radar.exe --check

  # Salida JSON o filtro automatico para GitHub Actions (exit code 2 si >=75% Bot)
  .\gh-bot-radar.exe --json usuario
  .\gh-bot-radar.exe --ci usuario
  ```

#### En Linux y macOS
```bash
make && make test
./gh-bot-radar <usuario>
```

---

### 3. Estructura del Repositorio / Repository Layout

```text
gh-bot-radar/
├── assets/
│   ├── logo_gh_bot_radar.jpg              # Emblema oficial 1:1
│   └── banner_gh_bot_radar.jpg            # Banner principal 16:9
├── docs/
│   ├── ARCHITECTURE_AND_SCORING_SPEC.md   # Modelo matemático O(1) y máquina de estados 5d
│   └── GITHUB_ACTIONS_INTEGRATION.md      # Workflows listos para copiar en repositorios
├── upl_source/
│   ├── gh_bot_radar.upl                   # Módulo original en UPL+ v2.3.0 (0 fugas uplc audit)
│   └── gh_bot_radar_cli.upl               # Driver CLI en UPL+ v2.3.0
├── .github/workflows/ci.yml               # CI multiplataforma (Ubuntu GCC + Windows MinGW)
├── gh_bot_radar.c                         # Fuente autónomo ANSI C99 (0 dependencias)
├── build.bat                              # Compilador y self-test en 1 clic (Windows)
├── Makefile                               # Build estándar POSIX (Linux / macOS)
├── CHANGELOG.md
├── CONTRIBUTING.md
├── CODE_OF_CONDUCT.md
├── SECURITY.md
└── LICENSE                                # GNU GPLv3
```

---

### 4. Tecnología Base y Autoría / Credits & License

* **Autor / Author:** José Manuel Moreno (**Noxferion** — [@cyberenigma-lgtm](https://github.com/cyberenigma-lgtm))
* **Motor / Powered by:** [UPL+ v2.3.0 (Universal Polyglot Layer Plus)](https://github.com/cyberenigma-lgtm/UNIVERSAL-POLYGLOT-LAYER-UPL) — Auditado formalmente con `uplc audit` (`100.0%` cobertura determinista `defer` LIFO, `0` fugas de memoria o descriptores).
* **Licencia / License:** [GNU General Public License v3.0 (GPLv3)](LICENSE).
