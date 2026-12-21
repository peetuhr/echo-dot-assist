/* Sonos players' audio clips: when a reply Home Assistant plays on a Sonos ends, and stopping it (replyspk.c's Home
 * Assistant player, proto_esphome.c player_play).
 *
 * Home Assistant's Sonos integration plays an announcement as an audio clip (the player's local Control API over
 * wss://<player>:1443/websocket/api, namespace audioClip:1, loadAudioClip) and returns once the player took it: it
 * never hears when the clip ends.  The player tells anyone who subscribed to its audioClip namespace, clips of other
 * apps included (status INACTIVE when loaded, ACTIVE, then DONE, DISMISSED, INTERRUPTED or ERROR), and stops one on
 * cancelAudioClip { id }.  So this Echo watches every Sonos player in the household and picks out the clip Home
 * Assistant started right after it asked for the reply: no setting names the player, and nothing is found by address
 * (players are found by SSDP, then the household's own list, every time one is missing).
 *
 * One connection per player (a player refuses another's id: ERROR_INVALID_OBJECT_ID); the request header
 * X-Sonos-Api-Key must be there (any value: the player answers 400 without it).  Started on first use only. */
#ifndef SONOS_H
#define SONOS_H

#define SONOS_ID_MAX 64

struct sonos_clip { char player[SONOS_ID_MAX], id[SONOS_ID_MAX], name[64]; };     /* name: the player's (its room) */

enum { SONOS_PLAYING, SONOS_ENDED, SONOS_FAILED, SONOS_LOST };

void sonos_start(void);                 /* the watcher, once; any thread, never with core_lock held */
int  sonos_players(int wait_ms);        /* players watched now; waits up to WAIT_MS for the first look to finish */
long long sonos_now(void);              /* the clock sonos_find takes (monotonic ms) */
/* the clip Home Assistant's Sonos integration loaded at SINCE or later, on any player: waits up to WAIT_MS.  1 found */
int  sonos_find(long long since, int wait_ms, struct sonos_clip *c);
/* the clip's state, waiting up to MS for it to change from SONOS_PLAYING: PLAYING (loaded or playing), ENDED (DONE,
 * DISMISSED, INTERRUPTED), FAILED (ERROR before it played), LOST (the player's link went, or the clip is forgotten) */
int  sonos_wait(const struct sonos_clip *c, int ms);
int  sonos_cancel(const struct sonos_clip *c);      /* asks the player to stop it: 0 sent */
#endif
