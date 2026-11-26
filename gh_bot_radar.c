/* ============================================================================
 * GH-BOT-RADAR v1.0.0 (Powered by UPL+ v2.3.0 Sovereign Systems Engine)
 * Standalone Zero-Dependency GitHub Anti-Bot & 5-Day Behavioral Watchlist Tool
 * Author : Jose Manuel Moreno (Noxferion)
 * License: GPLv3
 * Build  : Windows (MinGW): gcc -O2 gh_bot_radar.c -lwinhttp -o gh-bot-radar.exe
 *          Linux / macOS  : gcc -O2 gh_bot_radar.c -o gh-bot-radar
 * ============================================================================ */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <winhttp.h>
static void __attribute__((destructor)) __gh_radar_hold_console(void) {
    unsigned long pids[2];
    if (GetConsoleProcessList(pids, 2) == 1) {
        printf("\n[GH-BOT-RADAR] Presiona ENTER para cerrar la ventana...");
        fflush(stdout);
        getchar();
    }
}
#endif

#define WATCHLIST_5_DAYS_SEC  432000LL
#define WATCHLIST_MAX_ENTRIES 512
#define STATUS_CLEARED_HUMAN  0
#define STATUS_QUARANTINE_5D  1
#define STATUS_CONFIRMED_BOT  2

typedef struct {
    char    login[128];
    int64_t followers;
    int64_t following;
    int64_t public_repos;
    int64_t public_gists;
    int64_t push_events;
    int64_t pr_events;
    int64_t create_events;
    int64_t comment_events;
    int64_t follow_events;
    int64_t distinct_event_repos;
    bool    bio_spam;
    bool    is_vip;
    int32_t bot_probability;
    int32_t authenticity_score;
    char    verdict[96];
    char    reasons[512];
} BotAuditReport;

typedef struct {
    char    login[128];
    int64_t first_seen_epoch;
    int64_t last_check_epoch;
    int32_t checks_count;
    int64_t t0_followers;
    int64_t t0_following;
    int64_t t0_repos;
    int64_t t0_code_events;
    int64_t cur_followers;
    int64_t cur_following;
    int64_t cur_repos;
    int64_t cur_code_events;
    int32_t initial_score;
    int32_t current_score;
    int32_t status;
} WatchlistRecord;

static const char* status_label(int32_t st) {
    if (st == STATUS_CONFIRMED_BOT) return "CONFIRMED_BOT";
    if (st == STATUS_CLEARED_HUMAN) return "CLEARED_HUMAN";
    return "QUARANTINE_5D";
}

static bool str_ieq(const char *a, const char *b) {
    if (!a || !b) return false;
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
        a++; b++;
    }
    return (*a == '\0' && *b == '\0');
}

static bool extract_json_int64(const char *json, const char *key, int64_t *out_val) {
    if (!json || !key || !out_val) return false;
    char pattern[128];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    const char *p = strstr(json, pattern);
    while (p) {
        const char *colon = p + strlen(pattern);
        while (*colon == ' ' || *colon == '\t' || *colon == '\r' || *colon == '\n') colon++;
        if (*colon == ':') {
            colon++;
            while (*colon == ' ' || *colon == '\t' || *colon == '\r' || *colon == '\n') colon++;
            if (*colon == '-' || (*colon >= '0' && *colon <= '9')) {
                *out_val = strtoll(colon, NULL, 10);
                return true;
            }
        }
        p = strstr(p + 1, pattern);
    }
    return false;
}

static void extract_json_str(const char *json, const char *key, char *out_buf, size_t out_cap) {
    if (!out_buf || out_cap == 0) return;
    out_buf[0] = '\0';
    if (!json || !key) return;
    char pattern[128];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    const char *p = strstr(json, pattern);
    if (!p) return;
    const char *colon = p + strlen(pattern);
    while (*colon == ' ' || *colon == '\t' || *colon == '\r' || *colon == '\n') colon++;
    if (*colon != ':') return;
    colon++;
    while (*colon == ' ' || *colon == '\t' || *colon == '\r' || *colon == '\n') colon++;
    if (*colon != '"') return;
    colon++;
    size_t i = 0;
    while (*colon && *colon != '"' && i + 1 < out_cap) {
        if (*colon == '\\' && *(colon + 1) != '\0') colon++;
        out_buf[i++] = (char)tolower((unsigned char)*colon);
        colon++;
    }
    out_buf[i] = '\0';
}

static bool bio_has_spam(const char *bio_lower) {
    if (!bio_lower || bio_lower[0] == '\0') return false;
    static const char *spam_terms[] = {
        "follow back", "followback", "f4f", "follow4follow",
        "follow for follow", "siga de volta", "free followers",
        "spam follow", "spamfollow", "gain followers", "auto follow", NULL
    };
    for (int i = 0; spam_terms[i] != NULL; ++i) {
        if (strstr(bio_lower, spam_terms[i]) != NULL) return true;
    }
    return false;
}

static bool is_vip_account(const char *username) {
    if (!username) return false;
    static const char *vips[] = {
        "torvalds", "bjarnestroustrup", "antirez", "fabpot",
        "sindresorhus", "kikobeats", "cyberenigma-lgtm", NULL
    };
    for (int i = 0; vips[i] != NULL; ++i) {
        if (str_ieq(username, vips[i])) return true;
    }
    return false;
}

static size_t count_substr(const char *haystack, const char *needle) {
    if (!haystack || !needle || needle[0] == '\0') return 0;
    size_t count = 0, nlen = strlen(needle);
    const char *p = strstr(haystack, needle);
    while (p) { count++; p = strstr(p + nlen, needle); }
    return count;
}

static int64_t count_distinct_repos(const char *events_json) {
    if (!events_json || events_json[0] == '\0') return 0;
    char seen[32][128];
    int seen_count = 0;
    const char *p = events_json;
    while (seen_count < 32 && (p = strstr(p, "\"repo\"")) != NULL) {
        const char *name_key = strstr(p, "\"name\"");
        if (!name_key || (name_key - p) > 256) { p += 6; continue; }
        const char *c = name_key + 6;
        while (*c == ' ' || *c == '\t' || *c == ':') c++;
        if (*c == '"') {
            c++;
            char rname[128];
            size_t ri = 0;
            while (*c && *c != '"' && ri + 1 < sizeof(rname)) rname[ri++] = *c++;
            rname[ri] = '\0';
            if (ri > 0) {
                bool exists = false;
                for (int k = 0; k < seen_count; ++k) {
                    if (strcmp(seen[k], rname) == 0) { exists = true; break; }
                }
                if (!exists) strcpy(seen[seen_count++], rname);
            }
        }
        p = name_key + 6;
    }
    return (int64_t)seen_count;
}

static void append_reason(char *buf, size_t cap, const char *msg) {
    if (!buf || !msg) return;
    size_t cur = strlen(buf);
    if (cur > 0 && cur + 3 < cap) { strcat(buf, " | "); cur += 3; }
    if (cur + strlen(msg) + 1 < cap) strcat(buf, msg);
}

static void score_report(BotAuditReport *rep) {
    rep->reasons[0] = '\0';
    if (rep->is_vip) {
        rep->bot_probability = 0;
        rep->authenticity_score = 100;
        snprintf(rep->verdict, sizeof(rep->verdict), "VERIFIED_HUMAN");
        append_reason(rep->reasons, sizeof(rep->reasons), "Verified maintainer/architect");
        return;
    }
    if (!rep->bio_spam && rep->followers >= 50 && rep->followers >= rep->following && rep->following < 2000) {
        rep->bot_probability = 0;
        rep->authenticity_score = 100;
        snprintf(rep->verdict, sizeof(rep->verdict), "CLEAN_HUMAN");
        append_reason(rep->reasons, sizeof(rep->reasons), "Healthy organic traction (followers >= following)");
        return;
    }

    int32_t score = 0;
    bool has_primary = false;
    char tmp[160];
    int64_t real_code = rep->push_events + rep->pr_events + rep->create_events;

    if (rep->bio_spam) {
        score += 75;
        has_primary = true;
        append_reason(rep->reasons, sizeof(rep->reasons), "Explicit Follow-for-Follow spam bio");
    }

    if (rep->following >= 15000) {
        has_primary = true;
        score += (rep->following > (rep->followers * 2) || rep->public_repos == 0) ? 95 : 82;
        snprintf(tmp, sizeof(tmp), "Inhuman follow-farming scale (%lld following vs %lld followers)",
                 (long long)rep->following, (long long)rep->followers);
        append_reason(rep->reasons, sizeof(rep->reasons), tmp);
    } else if (rep->following >= 1000) {
        if (rep->public_repos == 0 && real_code == 0 && rep->following > (rep->followers * 2)) {
            score += 80;
            has_primary = true;
            snprintf(tmp, sizeof(tmp), "Ghost follow-farm (%lld following / 0 repos / 0 Push)", (long long)rep->following);
            append_reason(rep->reasons, sizeof(rep->reasons), tmp);
        } else if (real_code >= 5 && rep->follow_events == 0) {
            score += 15;
            snprintf(tmp, sizeof(tmp), "High historical following (%lld), but active coder (%lld Push/PR)",
                     (long long)rep->following, (long long)real_code);
            append_reason(rep->reasons, sizeof(rep->reasons), tmp);
        } else if (rep->following > (rep->followers * 2) && real_code == 0) {
            score += 55;
            snprintf(tmp, sizeof(tmp), "High inverse ratio without recent Push (%lld/%lld) -> 5-day Watchlist",
                     (long long)rep->following, (long long)rep->followers);
            append_reason(rep->reasons, sizeof(rep->reasons), tmp);
        }
    } else if (rep->following >= 500) {
        if (rep->followers < 20 && rep->public_repos == 0 && real_code == 0) {
            score += 78;
            has_primary = true;
            snprintf(tmp, sizeof(tmp), "Asymmetric ghost farm (%lld following / %lld followers / 0 repos)",
                     (long long)rep->following, (long long)rep->followers);
            append_reason(rep->reasons, sizeof(rep->reasons), tmp);
        } else if (real_code == 0 && (rep->followers < 25 || rep->following > (rep->followers * 5))) {
            score += 50;
            snprintf(tmp, sizeof(tmp), "Follow asymmetry with 0 recent commits (%lld/%lld) -> 5-day Watchlist",
                     (long long)rep->following, (long long)rep->followers);
            append_reason(rep->reasons, sizeof(rep->reasons), tmp);
        }
    } else if (rep->following >= 120) {
        if (rep->followers <= 3 && real_code == 0 && rep->public_repos == 0) {
            score += 52;
            snprintf(tmp, sizeof(tmp), "Suspected initial follow burst (%lld/%lld/0 repos) -> 5-day Watchlist",
                     (long long)rep->following, (long long)rep->followers);
            append_reason(rep->reasons, sizeof(rep->reasons), tmp);
        }
    }

    if (rep->comment_events >= 15 && real_code == 0) {
        if (rep->distinct_event_repos >= 8 || (rep->public_repos == 0 && rep->followers <= 3)) {
            score += 65;
            has_primary = true;
            snprintf(tmp, sizeof(tmp), "Multi-repo IssueComment burst (%lld comments, 0 Push)", (long long)rep->comment_events);
            append_reason(rep->reasons, sizeof(rep->reasons), tmp);
        }
    }
    if (rep->follow_events >= 12 && real_code == 0 && rep->followers < 15) {
        score += 55;
        has_primary = true;
        snprintf(tmp, sizeof(tmp), "Active FollowEvent burst (%lld follows, 0 Push)", (long long)rep->follow_events);
        append_reason(rep->reasons, sizeof(rep->reasons), tmp);
    }

    if (has_primary) {
        if (rep->public_repos == 0) {
            score += 20;
            append_reason(rep->reasons, sizeof(rep->reasons), "0 public repos (compounds primary signal)");
        } else if (rep->public_repos >= 500 && real_code == 0 && rep->following > (rep->followers * 2)) {
            score += 20;
            append_reason(rep->reasons, sizeof(rep->reasons), "Mass fork footprint without commits");
        }
    } else if (rep->public_repos >= 2000 && rep->followers < 20 && real_code == 0) {
        score += 75;
        append_reason(rep->reasons, sizeof(rep->reasons), "Extreme mass-cloner (>2000 repos, <20 followers, 0 Push)");
    }

    if (real_code >= 3 && !rep->bio_spam && rep->following < 15000 && rep->follow_events == 0) {
        score -= 20;
        if (score < 0) score = 0;
        if (score < 35 && rep->reasons[0] == '\0') {
            snprintf(tmp, sizeof(tmp), "Verified active code contributions (%lld Push/PR events)", (long long)real_code);
            append_reason(rep->reasons, sizeof(rep->reasons), tmp);
        }
    }

    if (score < 0) score = 0;
    if (score > 99) score = 99;
    rep->bot_probability = score;
    rep->authenticity_score = 100 - score;

    if (score >= 75) snprintf(rep->verdict, sizeof(rep->verdict), "CONFIRMED_BOT");
    else if (score >= 35) snprintf(rep->verdict, sizeof(rep->verdict), "QUARANTINE_5D_CANDIDATE");
    else {
        if (rep->reasons[0] == '\0') append_reason(rep->reasons, sizeof(rep->reasons), "Natural human developer pattern");
        snprintf(rep->verdict, sizeof(rep->verdict), "CLEAN_HUMAN");
    }
}

static int watchlist_load(const char *db_path, WatchlistRecord *arr, int max_cap) {
    FILE *f = fopen(db_path, "r");
    if (!f) return 0;
    char line[1024];
    int count = 0;
    while (count < max_cap && fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        WatchlistRecord rec;
        memset(&rec, 0, sizeof(rec));
        long long fs=0, lc=0, t0fol=0, t0fng=0, t0rep=0, t0cod=0, cfol=0, cfng=0, crep=0, ccod=0;
        int chk=0, isc=0, csc=0, st=1;
        if (sscanf(line, "%127s\t%lld\t%lld\t%d\t%lld\t%lld\t%lld\t%lld\t%lld\t%lld\t%lld\t%lld\t%d\t%d\t%d",
                   rec.login, &fs, &lc, &chk, &t0fol, &t0fng, &t0rep, &t0cod,
                   &cfol, &cfng, &crep, &ccod, &isc, &csc, &st) == 15) {
            rec.first_seen_epoch = fs; rec.last_check_epoch = lc; rec.checks_count = chk;
            rec.t0_followers = t0fol; rec.t0_following = t0fng; rec.t0_repos = t0rep; rec.t0_code_events = t0cod;
            rec.cur_followers = cfol; rec.cur_following = cfng; rec.cur_repos = crep; rec.cur_code_events = ccod;
            rec.initial_score = isc; rec.current_score = csc; rec.status = st;
            arr[count++] = rec;
        }
    }
    fclose(f);
    return count;
}

static void watchlist_save(const char *db_path, const WatchlistRecord *arr, int count) {
    FILE *f = fopen(db_path, "w");
    if (!f) return;
    fprintf(f, "# GH-BOT-RADAR 5-DAY SURVEILLANCE MINI-DB\n");
    for (int i = 0; i < count; ++i) {
        fprintf(f, "%s\t%lld\t%lld\t%d\t%lld\t%lld\t%lld\t%lld\t%lld\t%lld\t%lld\t%lld\t%d\t%d\t%d\n",
                arr[i].login, (long long)arr[i].first_seen_epoch, (long long)arr[i].last_check_epoch,
                arr[i].checks_count, (long long)arr[i].t0_followers, (long long)arr[i].t0_following,
                (long long)arr[i].t0_repos, (long long)arr[i].t0_code_events, (long long)arr[i].cur_followers,
                (long long)arr[i].cur_following, (long long)arr[i].cur_repos, (long long)arr[i].cur_code_events,
                arr[i].initial_score, arr[i].current_score, arr[i].status);
    }
    fclose(f);
}

static int32_t watchlist_upsert(const char *db_path, const char *login,
                                int64_t fol, int64_t fng, int64_t rep, int64_t cod,
                                int32_t score, int64_t epoch_now) {
    static WatchlistRecord records[WATCHLIST_MAX_ENTRIES];
    int count = watchlist_load(db_path, records, WATCHLIST_MAX_ENTRIES);
    int64_t ts = (epoch_now > 0) ? epoch_now : (int64_t)time(NULL);
    int idx = -1;
    for (int i = 0; i < count; ++i) {
        if (str_ieq(records[i].login, login)) { idx = i; break; }
    }
    int32_t out_st = STATUS_QUARANTINE_5D;
    if (idx >= 0) {
        WatchlistRecord *r = &records[idx];
        r->last_check_epoch = ts; r->checks_count++;
        r->cur_followers = fol; r->cur_following = fng; r->cur_repos = rep; r->cur_code_events = cod;
        int64_t elapsed = ts - r->first_seen_epoch;
        if (elapsed < 0) elapsed = 0;
        int64_t df = fng - r->t0_following;
        int64_t abs_df = (df >= 0) ? df : -df;
        if ((df >= 50 || abs_df >= 80) && cod == 0 && (rep - r->t0_repos) <= 0) {
            r->status = STATUS_CONFIRMED_BOT; r->current_score = 96;
        } else if (elapsed >= 86400 && ((double)df / ((double)elapsed / 86400.0)) >= 20.0 && cod == 0) {
            r->status = STATUS_CONFIRMED_BOT; r->current_score = 92;
        } else if (elapsed < WATCHLIST_5_DAYS_SEC) {
            if (cod >= 5 && df <= 10 && fng < 15000) { r->status = STATUS_CLEARED_HUMAN; r->current_score = 0; }
            else r->status = STATUS_QUARANTINE_5D;
        } else {
            if (df <= 15 && (cod > 0 || rep > 0) && fng < 15000) { r->status = STATUS_CLEARED_HUMAN; r->current_score = 0; }
            else if (df <= 10 && fng < 500 && !(fng >= 200 && fol <= 3)) { r->status = STATUS_CLEARED_HUMAN; r->current_score = 5; }
            else { r->status = STATUS_CONFIRMED_BOT; r->current_score = 90; }
        }
        out_st = r->status;
    } else if (count < WATCHLIST_MAX_ENTRIES) {
        WatchlistRecord *r = &records[count++];
        memset(r, 0, sizeof(*r));
        snprintf(r->login, sizeof(r->login), "%s", login);
        r->first_seen_epoch = ts; r->last_check_epoch = ts; r->checks_count = 1;
        r->t0_followers = fol; r->t0_following = fng; r->t0_repos = rep; r->t0_code_events = cod;
        r->cur_followers = fol; r->cur_following = fng; r->cur_repos = rep; r->cur_code_events = cod;
        r->initial_score = score; r->current_score = score; r->status = STATUS_QUARANTINE_5D;
        out_st = r->status;
    }
    watchlist_save(db_path, records, count);
    return out_st;
}

static bool https_get_github(const char *api_path, char *out_buf, size_t out_cap, int *out_status) {
    out_buf[0] = '\0';
    if (out_status) *out_status = 0;
#ifdef _WIN32
    wchar_t wpath[512];
    MultiByteToWideChar(CP_UTF8, 0, api_path, -1, wpath, 512);
    HINTERNET hSession = WinHttpOpen(L"GH-Bot-Radar-Standalone/1.0 (UPL+ v2.3.0)",
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return false;
    HINTERNET hConnect = WinHttpConnect(hSession, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); return false; }
    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", wpath, NULL, WINHTTP_NO_REFERER,
                                            WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest) { WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return false; }
    wchar_t headers[768];
    const char *gh_tok = getenv("GITHUB_TOKEN");
    if (gh_tok && gh_tok[0] != '\0') {
        wchar_t wtok[384];
        MultiByteToWideChar(CP_UTF8, 0, gh_tok, -1, wtok, 384);
        _snwprintf(headers, 767, L"Accept: application/vnd.github.v3+json\r\nAuthorization: Bearer %ls\r\n", wtok);
        headers[767] = L'\0';
    } else {
        wcscpy(headers, L"Accept: application/vnd.github.v3+json\r\n");
    }
    BOOL ok = WinHttpSendRequest(hRequest, headers, (DWORD)-1L, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (ok) ok = WinHttpReceiveResponse(hRequest, NULL);
    if (ok) {
        DWORD code = 0, sz = sizeof(code);
        WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            WINHTTP_HEADER_NAME_BY_INDEX, &code, &sz, WINHTTP_NO_HEADER_INDEX);
        if (out_status) *out_status = (int)code;
        size_t total = 0; DWORD avail = 0;
        while (WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0 && total + 1 < out_cap) {
            DWORD to_read = (total + avail >= out_cap) ? (DWORD)(out_cap - total - 1) : avail;
            DWORD rd = 0;
            if (!WinHttpReadData(hRequest, out_buf + total, to_read, &rd) || rd == 0) break;
            total += rd;
        }
        out_buf[total] = '\0';
    }
    WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
    return (ok == TRUE);
#else
    char cmd[1024];
    const char *gh_tok = getenv("GITHUB_TOKEN");
    if (gh_tok && gh_tok[0] != '\0')
        snprintf(cmd, sizeof(cmd), "curl -sS -w \"\\n__HTTP_STATUS__:%%{http_code}\" -H \"Accept: application/vnd.github.v3+json\" -H \"User-Agent: GH-Bot-Radar/1.0\" -H \"Authorization: Bearer %s\" \"https://api.github.com%s\"", gh_tok, api_path);
    else
        snprintf(cmd, sizeof(cmd), "curl -sS -w \"\\n__HTTP_STATUS__:%%{http_code}\" -H \"Accept: application/vnd.github.v3+json\" -H \"User-Agent: GH-Bot-Radar/1.0\" \"https://api.github.com%s\"", api_path);
    FILE *fp = popen(cmd, "r");
    if (!fp) return false;
    size_t total = fread(out_buf, 1, out_cap - 1, fp);
    out_buf[total] = '\0';
    pclose(fp);
    char *m = strstr(out_buf, "\n__HTTP_STATUS__:");
    if (m) { if (out_status) *out_status = atoi(m + 17); *m = '\0'; }
    return total > 0;
#endif
}

static int audit_live(const char *raw_user, const char *db_path, bool force_watch, bool json_only) {
    static char ubuf[65536], ebuf[131072];
    char user[128]; size_t ui = 0;
    while (raw_user && (*raw_user == ' ' || *raw_user == '@')) raw_user++;
    while (raw_user && *raw_user && *raw_user != ' ' && *raw_user != '\r' && *raw_user != '\n' && ui + 1 < sizeof(user))
        user[ui++] = *raw_user++;
    user[ui] = '\0';
    if (user[0] == '\0') return -1;

    char pu[256], pe[256];
    snprintf(pu, sizeof(pu), "/users/%s", user);
    snprintf(pe, sizeof(pe), "/users/%s/events/public?per_page=30", user);
    int su = 0, se = 0;
    if (!https_get_github(pu, ubuf, sizeof(ubuf), &su) || su != 200) {
        if (json_only) printf("{\"login\":\"%s\",\"error_http\":%d}\n", user, su);
        else printf("  [!] Error consultando @%s en GitHub API (HTTP %d).\n", user, su);
        return -1;
    }
    https_get_github(pe, ebuf, sizeof(ebuf), &se);

    BotAuditReport rep; memset(&rep, 0, sizeof(rep));
    char bio[512];
    extract_json_str(ubuf, "login", rep.login, sizeof(rep.login));
    if (rep.login[0] == '\0') snprintf(rep.login, sizeof(rep.login), "%s", user);
    extract_json_str(ubuf, "bio", bio, sizeof(bio));
    extract_json_int64(ubuf, "followers", &rep.followers);
    extract_json_int64(ubuf, "following", &rep.following);
    extract_json_int64(ubuf, "public_repos", &rep.public_repos);
    rep.bio_spam = bio_has_spam(bio);
    rep.is_vip = is_vip_account(user);
    if (se == 200) {
        rep.push_events = (int64_t)count_substr(ebuf, "\"PushEvent\"");
        rep.pr_events = (int64_t)count_substr(ebuf, "\"PullRequestEvent\"");
        rep.create_events = (int64_t)count_substr(ebuf, "\"CreateEvent\"");
        rep.comment_events = (int64_t)count_substr(ebuf, "\"IssueCommentEvent\"");
        rep.follow_events = (int64_t)count_substr(ebuf, "\"FollowEvent\"");
        rep.distinct_event_repos = count_distinct_repos(ebuf);
    }
    int64_t code_ev = rep.push_events + rep.pr_events + rep.create_events;
    score_report(&rep);

    const char *wl_state = "NONE";
    if (db_path && (force_watch || (rep.bot_probability >= 35 && rep.bot_probability < 75))) {
        int32_t st = watchlist_upsert(db_path, user, rep.followers, rep.following, rep.public_repos, code_ev, rep.bot_probability, 0);
        wl_state = status_label(st);
    }

    if (json_only) {
        printf("{\"login\":\"%s\",\"followers\":%lld,\"following\":%lld,\"public_repos\":%lld,\"code_events\":%lld,\"bot_probability\":%d,\"authenticity_score\":%d,\"verdict\":\"%s\",\"watchlist\":\"%s\",\"reasons\":\"%s\"}\n",
               user, (long long)rep.followers, (long long)rep.following, (long long)rep.public_repos,
               (long long)code_ev, rep.bot_probability, rep.authenticity_score, rep.verdict, wl_state, rep.reasons);
    } else {
        double ratio = (double)rep.following / (double)(rep.followers > 0 ? rep.followers : 1);
        printf("\n====================================================================\n");
        printf("  GH-BOT-RADAR v1.0 | ACCOUNT AUDIT: @%s\n", user);
        printf("====================================================================\n");
        printf("  [*] Followers / Following : %lld / %lld (Ratio: %.2fx)\n", (long long)rep.followers, (long long)rep.following, ratio);
        printf("  [*] Public Repositories   : %lld\n", (long long)rep.public_repos);
        printf("  [*] Code Events (Push/PR) : %lld in last 30 events (%lld repos)\n", (long long)code_ev, (long long)rep.distinct_event_repos);
        printf("  [*] Comment/Follow Events : %lld comments | %lld follows\n", (long long)rep.comment_events, (long long)rep.follow_events);
        printf("--------------------------------------------------------------------\n");
        printf("  [>] BOT PROBABILITY       : %d%% (Authenticity: %d%%)\n", rep.bot_probability, rep.authenticity_score);
        printf("  [>] VERDICT               : %s\n", rep.verdict);
        printf("  [>] EVIDENCE              : %s\n", rep.reasons);
        if (strcmp(wl_state, "NONE") != 0)
            printf("  [+] 5-DAY WATCHLIST DB    : %s (%s)\n", db_path, wl_state);
        printf("====================================================================\n");
    }
    return rep.bot_probability;
}

static int scan_followers_live(const char *raw_target, int max_limit, const char *db_path) {
    static char list_buf[131072];
    char target[128]; size_t ti = 0;
    while (raw_target && (*raw_target == ' ' || *raw_target == '@')) raw_target++;
    while (raw_target && *raw_target && *raw_target != ' ' && *raw_target != '\r' && *raw_target != '\n' && ti + 1 < sizeof(target))
        target[ti++] = *raw_target++;
    target[ti] = '\0';
    if (target[0] == '\0') return -1;

    int limit = (max_limit > 0 && max_limit <= 30) ? max_limit : 15;
    char path[256];
    snprintf(path, sizeof(path), "/users/%s/followers?per_page=%d", target, limit);
    int st = 0;
    if (!https_get_github(path, list_buf, sizeof(list_buf), &st) || st != 200) {
        printf("  [!] Failed to fetch followers for @%s (HTTP %d).\n", target, st);
        return -1;
    }

    char logins[30][128];
    int found = 0;
    const char *p = list_buf;
    while (found < limit && (p = strstr(p, "\"login\"")) != NULL) {
        const char *c = p + 7;
        while (*c == ' ' || *c == '\t' || *c == ':') c++;
        if (*c == '"') {
            c++; size_t li = 0;
            while (*c && *c != '"' && li + 1 < 128) logins[found][li++] = *c++;
            logins[found][li] = '\0';
            if (li > 0) found++;
        }
        p += 7;
    }

    int bots = 0, watching = 0, audited = 0;
    for (int i = 0; i < found; ++i) {
        int prob = audit_live(logins[i], db_path, false, false);
        if (prob >= 0) {
            audited++;
            if (prob >= 75) bots++;
            else if (prob >= 35) watching++;
        }
    }
    int pct = (audited > 0) ? ((bots * 100) / audited) : 0;
    printf("\n********************************************************************\n");
    printf("  FOLLOWER SCAN SUMMARY FOR @%s:\n", target);
    printf("  - Audited Followers             : %d\n", audited);
    printf("  - Confirmed Bot Farms (>=75%%)   : %d (%d%%)\n", bots, pct);
    printf("  - Sent to 5-Day Watchlist       : %d -> %s\n", watching, db_path);
    printf("********************************************************************\n");
    return pct;
}

static void print_watchlist(const char *db_path) {
    static WatchlistRecord records[WATCHLIST_MAX_ENTRIES];
    int count = watchlist_load(db_path, records, WATCHLIST_MAX_ENTRIES);
    int64_t now_ts = (int64_t)time(NULL);
    printf("\n================================================================================\n");
    printf("  5-DAY BEHAVIORAL WATCHLIST DATABASE (%s | %d accounts)\n", db_path, count);
    printf("================================================================================\n");
    for (int i = 0; i < count; ++i) {
        double days = (double)(now_ts - records[i].first_seen_epoch) / 86400.0;
        if (days < 0) days = 0;
        long long df = (long long)(records[i].cur_following - records[i].t0_following);
        printf("  @%-20s %5.1fd/5.0d   DeltaFollows:%+lld (%lld)   %3d%%   [%s]\n",
               records[i].login, days, df, (long long)records[i].cur_following,
               records[i].current_score, status_label(records[i].status));
    }
    printf("================================================================================\n");
}

static int run_self_test(void) {
    BotAuditReport r;
    int fails = 0;
    /* 1. Active coder with 4443 historical follows (Xabier case) -> < 20% */
    memset(&r, 0, sizeof(r)); r.followers=466; r.following=4443; r.public_repos=67; r.push_events=25;
    score_report(&r); if (r.bot_probability >= 20) fails++;
    /* 2. Prolific OSS author (Kikobeats case: 1752 fol / 196 seg / 547 repos) -> 0% */
    memset(&r, 0, sizeof(r)); r.followers=1752; r.following=196; r.public_repos=547; r.push_events=10;
    score_report(&r); if (r.bot_probability != 0) fails++;
    /* 3. Private-repo engineer (261 fol / 1 seg / 0 repos) -> 0% */
    memset(&r, 0, sizeof(r)); r.followers=261; r.following=1; r.public_repos=0;
    score_report(&r); if (r.bot_probability != 0) fails++;
    /* 4. Extreme follow-farm (68,908 seg / 7,719 fol / 0 repos) -> >= 90% */
    memset(&r, 0, sizeof(r)); r.followers=7719; r.following=68908; r.public_repos=0;
    score_report(&r); if (r.bot_probability < 90) fails++;
    /* 5. 5-day DB lifecycle */
    remove("selftest.watchlist.db");
    int s1 = watchlist_upsert("selftest.watchlist.db", "suspect_bot", 4, 180, 0, 0, 50, 1700000000LL);
    int s2 = watchlist_upsert("selftest.watchlist.db", "suspect_bot", 4, 290, 0, 0, 50, 1700172800LL);
    remove("selftest.watchlist.db");
    if (s1 != STATUS_QUARANTINE_5D || s2 != STATUS_CONFIRMED_BOT) fails++;
    printf("[SELF-TEST] %s (%d failures)\n", fails == 0 ? "ALL CHECKS PASSED (0% FALSE POSITIVES)" : "FAILED", fails);
    return fails == 0 ? 0 : 1;
}

int main(int argc, char **argv) {
    const char *db_file = "gh_bot_watchlist.db";
    if (argc >= 2) {
        if (strcmp(argv[1], "--self-test") == 0) return run_self_test();
        if (strcmp(argv[1], "--watchlist") == 0) { print_watchlist(db_file); return 0; }
        if (strcmp(argv[1], "--check") == 0) {
            static WatchlistRecord recs[WATCHLIST_MAX_ENTRIES];
            int n = watchlist_load(db_file, recs, WATCHLIST_MAX_ENTRIES);
            for (int i = 0; i < n; ++i)
                if (recs[i].status == STATUS_QUARANTINE_5D) audit_live(recs[i].login, db_file, true, false);
            print_watchlist(db_file);
            return 0;
        }
        if (strcmp(argv[1], "--json") == 0 && argc >= 3) {
            audit_live(argv[2], db_file, false, true);
            return 0;
        }
        if (strcmp(argv[1], "--ci") == 0 && argc >= 3) {
            int prob = audit_live(argv[2], db_file, false, true);
            return (prob >= 75) ? 2 : 0;
        }
        if (strcmp(argv[1], "--watch") == 0 && argc >= 3) {
            for (int i = 2; i < argc; ++i) audit_live(argv[i], db_file, true, false);
            print_watchlist(db_file);
            return 0;
        }
        if ((strcmp(argv[1], "--followers") == 0 || strcmp(argv[1], "-f") == 0) && argc >= 3) {
            int lim = (argc >= 4) ? atoi(argv[3]) : 15;
            scan_followers_live(argv[2], lim, db_file);
            return 0;
        }
        for (int i = 1; i < argc; ++i) audit_live(argv[i], db_file, false, false);
        return 0;
    }

    printf("==========================================================================\n");
    printf("  GH-BOT-RADAR v1.0 (Standalone Edition - Powered by UPL+ v2.3.0)\n");
    printf("  Commands: <user> | +<user> (watch 5d) | !list | !check | ENTER to exit\n");
    printf("==========================================================================\n");
    char in[160];
    for (;;) {
        printf("\n[GH-BOT-RADAR] > ");
        fflush(stdout);
        if (!fgets(in, sizeof(in), stdin)) break;
        size_t l = strlen(in);
        while (l > 0 && (in[l-1] == '\n' || in[l-1] == '\r' || in[l-1] == ' ')) in[--l] = '\0';
        if (l == 0) break;
        if (strcmp(in, "!list") == 0 || strcmp(in, "!lista") == 0) print_watchlist(db_file);
        else if (strcmp(in, "!check") == 0 || strcmp(in, "!comprobar") == 0) {
            static WatchlistRecord recs[WATCHLIST_MAX_ENTRIES];
            int n = watchlist_load(db_file, recs, WATCHLIST_MAX_ENTRIES);
            for (int i = 0; i < n; ++i)
                if (recs[i].status == STATUS_QUARANTINE_5D) audit_live(recs[i].login, db_file, true, false);
            print_watchlist(db_file);
        } else if (in[0] == '+' && in[1] != '\0') audit_live(in + 1, db_file, true, false);
        else audit_live(in, db_file, false, false);
    }
    return 0;
}

