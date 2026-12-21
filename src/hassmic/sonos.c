/* Sonos players' audio clips: see sonos.h */
#include "sonos.h"
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#include "json.h"
#include "ws.h"

#define MAX_PLAYERS 12
#define MAX_CLIPS   16                  /* per player, the newest kept */
#define HA_APP      "com.jjlawren.sonos_websocket"      /* Home Assistant's Sonos integration (its sonos-websocket) */
#define LOOK_MS     (30 * 60 * 1000)    /* the household looked at again (a player added, moved, renamed) */
#define RETRY_MS    15000               /* a player that went: looked for again this often */
#define SSDP_MS     1500
/* the player asks for the header, not for a value of it: sonos-websocket sends this example UUID */
#define API_HDR     "X-Sonos-Api-Key: 123e4567-e89b-12d3-a456-426655440000\r\n"

enum { ST_NONE, ST_INACTIVE, ST_ACTIVE, ST_DONE, ST_DISMISSED, ST_INTERRUPTED, ST_ERROR };

struct clip { char id[SONOS_ID_MAX]; int ha, status, first_status, played; long long first; };
struct player {
    char id[SONOS_ID_MAX], name[64], host[64], hh[128]; int port;
    struct ws w; int up, busy, listed;  /* busy: being connected (outside the lock); listed: in the last look */
    struct clip clips[MAX_CLIPS]; unsigned next;
    long long tried;
};

static struct player pl[MAX_PLAYERS];
static int npl, started, looked;
static long long last_look;
static pthread_mutex_t lk = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv;

long long sonos_now(void)
{
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

static void wait_ms(int ms)             /* lock held: on cv, at most MS */
{
    struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
    ts.tv_sec += ms / 1000; ts.tv_nsec += (long)(ms % 1000) * 1000000;
    if (ts.tv_nsec >= 1000000000) { ts.tv_sec++; ts.tv_nsec -= 1000000000; }
    pthread_cond_timedwait(&cv, &lk, &ts);
}

static int status_of(const char *s)
{
    static const char *const n[] = { "", "INACTIVE", "ACTIVE", "DONE", "DISMISSED", "INTERRUPTED", "ERROR" };
    for (int i = 1; i < (int)(sizeof n / sizeof *n); i++) if (!strcmp(s, n[i])) return i;
    return ST_NONE;
}

/* ---------------------------------------------------------------- finding the players */

/* The addresses (network order) of what answered an SSDP search for Sonos players.  Sent from a port in
 * 16384-32767, which the Echo's firewall lets answers in on (as mdns_resolve4 does) */
static int ssdp(uint32_t *out, int max)
{
    static const char q[] = "M-SEARCH * HTTP/1.1\r\nHOST: 239.255.255.250:1900\r\nMAN: \"ssdp:discover\"\r\nMX: 1\r\n"
                            "ST: urn:schemas-upnp-org:device:ZonePlayer:1\r\n\r\n";
    int s = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0), bound = 0, n = 0;
    if (s < 0) return 0;
    struct sockaddr_in me = { .sin_family = AF_INET };
    for (int i = 0; i < 20 && !bound; i++) {
        me.sin_port = htons(16384 + ((unsigned)getpid() * 7919u + 31u + i * 104729u) % 16384);
        bound = !bind(s, (struct sockaddr *)&me, sizeof me);
    }
    if (!bound) { close(s); return 0; }
    unsigned char ttl = 2; setsockopt(s, IPPROTO_IP, IP_MULTICAST_TTL, &ttl, sizeof ttl);
    struct sockaddr_in to = { .sin_family = AF_INET, .sin_port = htons(1900) };
    inet_pton(AF_INET, "239.255.255.250", &to.sin_addr);
    for (int round = 0; round < 2; round++) {
        struct ifaddrs *ifs = NULL; int sent = 0;
        if (!getifaddrs(&ifs)) {
            for (struct ifaddrs *i = ifs; i; i = i->ifa_next) {
                if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || (i->ifa_flags & IFF_LOOPBACK) ||
                    !(i->ifa_flags & IFF_UP) || !(i->ifa_flags & IFF_MULTICAST)) continue;
                struct in_addr via = ((struct sockaddr_in *)i->ifa_addr)->sin_addr;
                setsockopt(s, IPPROTO_IP, IP_MULTICAST_IF, &via, sizeof via);
                if (sendto(s, q, sizeof q - 1, 0, (struct sockaddr *)&to, sizeof to) > 0) sent++;
            }
            freeifaddrs(ifs);
        }
        if (!sent) sendto(s, q, sizeof q - 1, 0, (struct sockaddr *)&to, sizeof to);
        long long until = sonos_now() + SSDP_MS / 2;
        struct pollfd pfd = { .fd = s, .events = POLLIN };
        for (long long left; (left = until - sonos_now()) > 0 && poll(&pfd, 1, (int)left) > 0; ) {
            char r[1500]; struct sockaddr_in from; socklen_t fl = sizeof from;
            ssize_t got = recvfrom(s, r, sizeof r - 1, 0, (struct sockaddr *)&from, &fl);
            if (got <= 0) continue;
            r[got] = 0;
            if (!strcasestr(r, "Sonos") && !strcasestr(r, "ZonePlayer")) continue;
            int dup = 0;
            for (int k = 0; k < n; k++) dup |= out[k] == from.sin_addr.s_addr;
            if (!dup && n < max) out[n++] = from.sin_addr.s_addr;
        }
    }
    close(s);
    return n;
}

static int send_cmd(struct ws *w, const char *ns, const char *cmd, const char *hh, const char *player, const char *opts)
{
    char b[1024], h[160], p[96];
    if (json_esc(h, sizeof h, hh ? hh : "") < 0 || json_esc(p, sizeof p, player ? player : "") < 0) return -1;
    int n = ns ? snprintf(b, sizeof b, "[{\"namespace\":\"%s\",\"command\":\"%s\",\"householdId\":%s%s%s},%s]", ns, cmd, h,
                          player ? ",\"playerId\":" : "", player ? p : "", opts ? opts : "{}")
               : snprintf(b, sizeof b, "[{},{}]");
    if (n < 0 || (size_t)n >= sizeof b) return -1;
    return ws_send(w, WS_TEXT, b, (size_t)n);
}

/* the next text message: 1, with *J parsed (json_free it); 0 closed or nothing in the receive timeout */
static int recv_json(struct ws *w, struct json *j)
{
    for (;;) {
        int op; uint8_t *d; size_t l;
        int r = ws_recv(w, &op, &d, &l);
        if (r != 1) return 0;
        if (op != WS_TEXT) continue;
        memset(j, 0, sizeof *j);        /* json_parse grows j's token array: it starts from none */
        if (json_parse(j, (const char *)d, l) == 0 && json_type(j, 0) == J_ARR && json_len(j, 0) == 2) return 1;
        json_free(j);
    }
}

struct listed { char id[SONOS_ID_MAX], name[64], host[64]; int port; };

/* the household's clip-capable players, as the player at ADDR lists them */
static int household(uint32_t addr, char *hh, size_t hcap, struct listed *out, int max)
{
    char host[INET_ADDRSTRLEN], err[200]; struct ws w; struct json j; int n = 0;
    inet_ntop(AF_INET, &addr, host, sizeof host);
    if (ws_connect_tls_hdr(&w, host, 1443, "/websocket/api", 0, API_HDR, err, sizeof err)) return 0;
    ws_timeout(&w, 5);
    hh[0] = 0;
    /* an empty command: refused, but the answer names the household (as sonos-websocket finds it) */
    if (send_cmd(&w, NULL, NULL, NULL, NULL, NULL) == 0 && recv_json(&w, &j)) {
        json_str(&j, json_get(&j, json_first(&j, 0), "householdId"), hh, hcap);
        json_free(&j);
    }
    if (hh[0] && send_cmd(&w, "groups:1", "getGroups", hh, NULL, NULL) == 0) {
        for (int tries = 0; tries < 4 && recv_json(&w, &j); tries++) {
            int head = json_first(&j, 0), body = json_next(&j, 0, head);
            if (!json_streq(&j, json_get(&j, head, "response"), "getGroups")) { json_free(&j); continue; }
            int players = json_get(&j, body, "players");
            JSON_EACH(&j, players, k) {
                int clip = 0, caps = json_get(&j, k, "capabilities");
                JSON_EACH(&j, caps, c) clip |= json_streq(&j, c, "AUDIO_CLIP");
                char url[160]; struct listed *l = &out[n];
                if (!clip || n >= max || !json_str(&j, json_get(&j, k, "websocketUrl"), url, sizeof url)) continue;
                json_str(&j, json_get(&j, k, "id"), l->id, sizeof l->id);
                json_str(&j, json_get(&j, k, "name"), l->name, sizeof l->name);
                /* wss://<host>:<port>/websocket/api */
                const char *h = strstr(url, "://"); if (!h) continue;
                h += 3; const char *c = strchr(h, ':'), *s = strchr(h, '/');
                if (!c || (s && s < c) || (size_t)(c - h) >= sizeof l->host) continue;
                memcpy(l->host, h, (size_t)(c - h)); l->host[c - h] = 0; l->port = atoi(c + 1);
                if (l->id[0] && l->port > 0) n++;
            }
            json_free(&j);
            break;
        }
    }
    ws_close(&w);
    return n;
}

/* ---------------------------------------------------------------- following the clips */

static void clips_update(struct player *p, const struct json *j, int body)     /* lock held */
{
    int list = json_get(j, body, "audioClips");
    JSON_EACH(j, list, k) {
        char id[SONOS_ID_MAX], app[96], st[24];
        if (!json_str(j, json_get(j, k, "id"), id, sizeof id) || !id[0]) continue;
        json_str(j, json_get(j, k, "appId"), app, sizeof app);
        json_str(j, json_get(j, k, "status"), st, sizeof st);
        int s = status_of(st);
        struct clip *c = NULL;
        for (int i = 0; i < MAX_CLIPS && !c; i++) if (!strcmp(p->clips[i].id, id)) c = &p->clips[i];
        if (!c) {                       /* a new one takes the oldest's place */
            c = &p->clips[p->next++ % MAX_CLIPS];
            memset(c, 0, sizeof *c);
            snprintf(c->id, sizeof c->id, "%s", id);
            c->ha = !strcmp(app, HA_APP); c->first = sonos_now(); c->first_status = s;
        }
        if (s) c->status = s;
        if (s == ST_ACTIVE) c->played = 1;
    }
}

static void handle(struct player *p, const struct json *j)    /* lock held */
{
    int head = json_first(j, 0), body = json_next(j, 0, head);
    if (json_streq(j, json_get(j, head, "type"), "audioClipStatus") || json_streq(j, json_get(j, head, "name"), "audioClipStatus"))
        clips_update(p, j, body);
}

static void *reader(void *arg)
{
    struct player *p = arg; struct json j;
    while (recv_json(&p->w, &j)) {
        pthread_mutex_lock(&lk); handle(p, &j); pthread_cond_broadcast(&cv); pthread_mutex_unlock(&lk);
        json_free(&j);
    }
    pthread_mutex_lock(&lk);
    p->up = 0; ws_close(&p->w);
    fprintf(stderr, "sonos: the link to \"%s\" went\n", p->name);
    pthread_cond_broadcast(&cv);
    pthread_mutex_unlock(&lk);
    return NULL;
}

/* outside the lock (P busy, so nothing else touches its link): connected and subscribed, its reader started: 0 */
static int attach(struct player *p)
{
    char err[200], host[64], hh[128], id[SONOS_ID_MAX]; int port; struct json j; pthread_t t;
    pthread_mutex_lock(&lk);
    snprintf(host, sizeof host, "%s", p->host); snprintf(hh, sizeof hh, "%s", p->hh); snprintf(id, sizeof id, "%s", p->id);
    port = p->port;
    pthread_mutex_unlock(&lk);
    if (ws_connect_tls_hdr(&p->w, host, port, "/websocket/api", 0, API_HDR, err, sizeof err)) return -1;
    ws_timeout(&p->w, 5);
    int ok = 0;
    if (send_cmd(&p->w, "audioClip:1", "subscribe", hh, id, NULL) == 0) {
        for (int tries = 0; tries < 8 && !ok && recv_json(&p->w, &j); tries++) {
            int head = json_first(&j, 0);
            if (json_streq(&j, json_get(&j, head, "response"), "subscribe")) ok = json_bool(&j, json_get(&j, head, "success"), 0) ? 1 : -1;
            else { pthread_mutex_lock(&lk); handle(p, &j); pthread_mutex_unlock(&lk); }
            json_free(&j);
        }
    }
    if (ok != 1) { ws_close(&p->w); return -1; }
    ws_timeout(&p->w, 0);               /* idle is normal: keepalive finds a player that went away */
    int on = 1, idle = 30, intvl = 10, cnt = 3;
    setsockopt(p->w.fd, SOL_SOCKET, SO_KEEPALIVE, &on, sizeof on);
    setsockopt(p->w.fd, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof idle);
    setsockopt(p->w.fd, IPPROTO_TCP, TCP_KEEPINTVL, &intvl, sizeof intvl);
    setsockopt(p->w.fd, IPPROTO_TCP, TCP_KEEPCNT, &cnt, sizeof cnt);
    pthread_mutex_lock(&lk); p->up = 1; pthread_mutex_unlock(&lk);
    if (pthread_create(&t, NULL, reader, p)) {
        pthread_mutex_lock(&lk); p->up = 0; pthread_mutex_unlock(&lk);
        ws_close(&p->w); return -1;
    }
    pthread_detach(t);
    return 0;
}

static void look(void)
{
    uint32_t addr[16]; struct listed l[MAX_PLAYERS]; char hh[128]; int n = 0, na;
    /* HASSMIC_SONOS_SEED (tests; a PC behind NAT): the one player asked, instead of a search */
    const char *seed = getenv("HASSMIC_SONOS_SEED");
    if (seed && seed[0]) na = inet_pton(AF_INET, seed, &addr[0]) == 1;
    else na = ssdp(addr, 16);
    for (int i = 0; i < na && !n; i++) n = household(addr[i], hh, sizeof hh, l, MAX_PLAYERS);
    pthread_mutex_lock(&lk);
    last_look = sonos_now();
    if (n) for (int i = 0; i < npl; i++) pl[i].listed = 0;
    for (int i = 0; i < n; i++) {
        struct player *p = NULL;
        for (int k = 0; k < npl && !p; k++) if (!strcmp(pl[k].id, l[i].id)) p = &pl[k];
        if (!p && npl < MAX_PLAYERS) { p = &pl[npl++]; memset(p, 0, sizeof *p); snprintf(p->id, sizeof p->id, "%.63s", l[i].id); }
        if (!p) break;
        p->listed = 1;
        if (!p->up && !p->busy) {       /* (a player's address or name may have changed meanwhile) */
            snprintf(p->name, sizeof p->name, "%s", l[i].name); snprintf(p->host, sizeof p->host, "%s", l[i].host);
            snprintf(p->hh, sizeof p->hh, "%s", hh); p->port = l[i].port;
        }
    }
    pthread_mutex_unlock(&lk);
    if (!n) { fprintf(stderr, "sonos: no Sonos player found (%d answered the search)\n", na); return; }
    for (int i = 0; i < MAX_PLAYERS; i++) {
        pthread_mutex_lock(&lk);
        struct player *p = i < npl ? &pl[i] : NULL;
        int go = p && p->listed && !p->up && !p->busy;
        if (go) { p->busy = 1; p->tried = sonos_now(); }
        pthread_mutex_unlock(&lk);
        if (!go) continue;
        int r = attach(p);
        pthread_mutex_lock(&lk); p->busy = 0; pthread_cond_broadcast(&cv); pthread_mutex_unlock(&lk);
        fprintf(stderr, "sonos: \"%s\" %s\n", p->name, r ? "did not take a subscription" : "watched");
    }
}

static void *watcher(void *arg)
{
    (void)arg;
    for (;;) {
        pthread_mutex_lock(&lk);
        long long now = sonos_now(); int need = !looked || now - last_look > LOOK_MS;
        for (int i = 0; i < npl && !need; i++) need = pl[i].listed && !pl[i].up && !pl[i].busy && now - pl[i].tried > RETRY_MS;
        pthread_mutex_unlock(&lk);
        if (need) look();
        pthread_mutex_lock(&lk);
        if (!looked) { looked = 1; pthread_cond_broadcast(&cv); }
        wait_ms(5000);
        pthread_mutex_unlock(&lk);
    }
    return NULL;
}

void sonos_start(void)
{
    pthread_t t;
    pthread_mutex_lock(&lk);
    if (!started) {
        pthread_condattr_t a; pthread_condattr_init(&a); pthread_condattr_setclock(&a, CLOCK_MONOTONIC);
        pthread_cond_init(&cv, &a); pthread_condattr_destroy(&a);
        if (pthread_create(&t, NULL, watcher, NULL) == 0) { pthread_detach(t); started = 1; }
        else fprintf(stderr, "sonos: no watcher thread\n");
    }
    pthread_mutex_unlock(&lk);
}

int sonos_players(int ms)
{
    long long until = sonos_now() + ms; int n = 0;
    pthread_mutex_lock(&lk);
    while (started && !looked && sonos_now() < until) wait_ms((int)(until - sonos_now()));
    for (int i = 0; i < npl; i++) n += pl[i].up;
    pthread_mutex_unlock(&lk);
    return n;
}

int sonos_find(long long since, int ms, struct sonos_clip *out)
{
    long long until = sonos_now() + ms; int found = 0;
    pthread_mutex_lock(&lk);
    for (;;) {
        /* new since then: first seen loaded or playing (an older clip shows up ended, if at all) */
        for (int i = 0; i < npl && !found; i++)
            for (int k = 0; k < MAX_CLIPS && !found; k++) {
                struct clip *c = &pl[i].clips[k];
                if (!c->id[0] || !c->ha || c->first < since || (c->first_status != ST_INACTIVE && c->first_status != ST_ACTIVE)) continue;
                snprintf(out->player, sizeof out->player, "%s", pl[i].id); snprintf(out->id, sizeof out->id, "%s", c->id);
                snprintf(out->name, sizeof out->name, "%s", pl[i].name);
                found = 1;
            }
        long long left = until - sonos_now();
        if (found || left <= 0) break;
        wait_ms((int)left);
    }
    pthread_mutex_unlock(&lk);
    return found;
}

static int state(const struct sonos_clip *c)    /* lock held */
{
    for (int i = 0; i < npl; i++) {
        if (strcmp(pl[i].id, c->player)) continue;
        if (!pl[i].up) return SONOS_LOST;
        for (int k = 0; k < MAX_CLIPS; k++) {
            struct clip *x = &pl[i].clips[k];
            if (strcmp(x->id, c->id)) continue;
            if (x->status == ST_ERROR) return x->played ? SONOS_ENDED : SONOS_FAILED;
            return x->status >= ST_DONE ? SONOS_ENDED : SONOS_PLAYING;
        }
        return SONOS_LOST;
    }
    return SONOS_LOST;
}

int sonos_wait(const struct sonos_clip *c, int ms)
{
    pthread_mutex_lock(&lk);
    int s = state(c);
    if (s == SONOS_PLAYING && ms > 0) { wait_ms(ms); s = state(c); }
    pthread_mutex_unlock(&lk);
    return s;
}

int sonos_cancel(const struct sonos_clip *c)
{
    char opts[128], id[SONOS_ID_MAX + 8]; int r = -1;
    if (json_esc(id, sizeof id, c->id) < 0) return -1;
    snprintf(opts, sizeof opts, "{\"id\":%s}", id);
    pthread_mutex_lock(&lk);
    for (int i = 0; i < npl; i++)
        if (!strcmp(pl[i].id, c->player) && pl[i].up) r = send_cmd(&pl[i].w, "audioClip:1", "cancelAudioClip", pl[i].hh, pl[i].id, opts);
    pthread_mutex_unlock(&lk);
    return r;
}
