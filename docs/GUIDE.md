# User guide

The user guide is now the [wiki](https://github.com/Gamer92000/echo-dot-assist/wiki): every feature and setting, troubleshooting, and why things work the way
they do, written for people who are not developers. Its pages are made from [docs/wiki/](wiki/) in this repository.

This file only keeps the guide's old headings, so links to them from issues and the changelog still lead somewhere:
each one points to the page that has it now.

## Voice

Now on the wiki: [Talking to your Echo](https://github.com/Gamer92000/echo-dot-assist/wiki/Talking-to-your-Echo), [Timers](https://github.com/Gamer92000/echo-dot-assist/wiki/Timers).

## Wake word

Now on the wiki: [Wake words](https://github.com/Gamer92000/echo-dot-assist/wiki/Wake-words), [The start of a request after the wake word](https://github.com/Gamer92000/echo-dot-assist/wiki/Wake-word-end).

### Amazon's wake words

Now on the wiki: [Wake words › Amazon's wake words](https://github.com/Gamer92000/echo-dot-assist/wiki/Wake-words#amazons-wake-words).

### microWakeWord

Now on the wiki: [Wake words › microWakeWord](https://github.com/Gamer92000/echo-dot-assist/wiki/Wake-words#microwakeword-built-in-deprecated).

### Two wake words

Now on the wiki: [Wake words › Two wake words](https://github.com/Gamer92000/echo-dot-assist/wiki/Wake-words#two-wake-words).

### Home Assistant's

Now on the wiki: [Wake words › Home Assistant listens for the wake word](https://github.com/Gamer92000/echo-dot-assist/wiki/Wake-words#home-assistant-listens-for-the-wake-word).

## Several Echos

Now on the wiki: [Several Echos](https://github.com/Gamer92000/echo-dot-assist/wiki/Several-Echos).

### Together with Kiosk Satellite tablets

Now on the wiki: [Several Echos › Together with Kiosk Satellite tablets](https://github.com/Gamer92000/echo-dot-assist/wiki/Several-Echos#together-with-kiosk-satellite-tablets).

## Drop In

Now on the wiki: [Drop In](https://github.com/Gamer92000/echo-dot-assist/wiki/Drop-In).

## Phone calls over Bluetooth

Now on the wiki: [Phone calls](https://github.com/Gamer92000/echo-dot-assist/wiki/Phone-calls).

## Replies on another speaker

For a room where the Echo is hard to hear (a bathroom with the water running, a kitchen with the extractor on), the
assistant can answer through another speaker. The Echo still does everything else: it hears the wake word and the
request, its ring shows listening, thinking and the reply, and "<wake word>, stop", the wake word or the action button
cut the reply where it plays. Stopped on the other Echo instead (its wake word, "stop", its button), the reply ends
there and this Echo does not listen again: whoever stopped it talks to that one now. Settings page, Voice, **Replies
play on**:

- **This Echo**: as always (the default).
- **Another of your Echos**: any Echo of the same Echo network (see [Several Echos](#several-echos)) that has "Play
  other Echos' replies" on. The reply plays there at that Echo's replies' volume, and this Echo waits for it: when the
  other Echo has played it, a question's follow-up starts here, as if the reply had played here. Between the two
  Echos only (TCP 28933), signed with the network's key: nothing else on the network can make an Echo play anything.
- **The speaker in this room**: the media player Home Assistant has in the area of this Echo's device (not the Echo's
  own; one that is up first, then by entity id). The page shows which one it found, and the others in the area. Home
  Assistant is asked again when the Echo connects, every 30 minutes, and with **Ask again**.
- **A Home Assistant player**: any media player by its entity id (`media_player.bathroom`).

A Home Assistant player plays the reply as an announcement (`media_player.play_media` with `announce`): music there
goes quiet for it and carries on. This needs **"Allow the device to perform Home Assistant actions"** in the Echo's
ESPHome options in Home Assistant (Settings › Devices & services › ESPHome › the Echo › Configure); the page says when
it is off. Home Assistant does not tell when such a player has finished, so the Echo waits for the reply's length plus
**Home Assistant player start time** (1.5 s by default: Sonos and Google Cast take 1 to 2 s, an ESPHome player a few
hundred ms), then listens again or goes idle. If the player is in the same room and continued conversation is on, a
start time too short lets the Echo hear the end of its own reply; raise it.

**Nothing is lost.** An Echo that goes off or hangs mid-reply is given up within about 6 seconds. Whatever cannot
take the reply has it play on this Echo instead: the other Echo is off, busy
(its own request, reply, media or Drop In, a timer ringing), has do not disturb on (so a bedroom Echo stays quiet at
night), has "Play other Echos' replies" off, or could not fetch it; a wake word said to it while the reply is still on
its way there (its own request comes first); the player is
unavailable or unknown to Home Assistant; Home Assistant refuses the action or does not run this Echo's actions; the
room has no other player. The card says what came of the last reply, and why it played here.

**What goes.** The assistant's replies. Announcements Home Assistant sends to the Echo (`assist_satellite.announce`,
`start_conversation`) only with **Announcements play there too**. The Echo's own sounds (wake sound, timers, Drop In)
always stay on it, and so does what Home Assistant plays on the Echo's media player (`tts.speak`, `play_media`), so two
Echos sending each other their announcements cannot go round in circles. ESPHome only: with Wyoming the replies come as
audio, not as an address to hand on, and play here.

**In Home Assistant** the select "Replies play on" (This Echo, Speaker in this room, Home Assistant player, and every
Echo of the network that takes replies, by its node name) and the text "Reply player" (a media player's entity id:
setting it makes replies go there, emptying it brings them back to the Echo) let an automation switch it: the shower
on, the bathroom's speaker.

## Buttons and light ring

Now on the wiki: [Buttons](https://github.com/Gamer92000/echo-dot-assist/wiki/Buttons), [Light ring](https://github.com/Gamer92000/echo-dot-assist/wiki/Light-ring), [Light ring designs](https://github.com/Gamer92000/echo-dot-assist/wiki/Light-ring-designs), [Sounds](https://github.com/Gamer92000/echo-dot-assist/wiki/Sounds).

## The screen (Echo Show)

Now on the wiki: [Echo Show](https://github.com/Gamer92000/echo-dot-assist/wiki/Echo-Show).

### Music Assistant on the screen

Now on the wiki: [Music Assistant on the Echo Show](https://github.com/Gamer92000/echo-dot-assist/wiki/Echo-Show-music).

## Music

Now on the wiki: [Music and volume](https://github.com/Gamer92000/echo-dot-assist/wiki/Music-and-volume), [Music from a phone over Bluetooth](https://github.com/Gamer92000/echo-dot-assist/wiki/Music-from-a-phone).

### Even volume steps

Now on the wiki: [Music and volume › Even volume steps](https://github.com/Gamer92000/echo-dot-assist/wiki/Music-and-volume#even-volume-steps).

### Separate volumes

Now on the wiki: [Music and volume › Separate volumes](https://github.com/Gamer92000/echo-dot-assist/wiki/Music-and-volume#separate-volumes).

### Playing on a Bluetooth speaker

Now on the wiki: [Playing on a Bluetooth speaker](https://github.com/Gamer92000/echo-dot-assist/wiki/Bluetooth-speaker).

## Bluetooth proxy

Now on the wiki: [In Home Assistant › Bluetooth proxy](https://github.com/Gamer92000/echo-dot-assist/wiki/In-Home-Assistant#bluetooth-proxy).

## Thread and Zigbee (Echo 4)

Now on the wiki: [Thread and Zigbee](https://github.com/Gamer92000/echo-dot-assist/wiki/Thread-and-Zigbee).

## In Home Assistant

Now on the wiki: [In Home Assistant](https://github.com/Gamer92000/echo-dot-assist/wiki/In-Home-Assistant).
| Always there | |
|---|---|
| Media player | TTS, `play_media`; its volume is the Echo's (the music's, see [Separate volumes](#separate-volumes)) |
| Mute, Do not disturb | DND drops announcements; purple flash when switched on |
| Wake sound | the wake sound only, on or off; off keeps the one you chose |
| Equalizer | bass, mid, treble, −6 to +6 dB, Amazon's own, on everything the Echo plays |
| LED auto brightness, LED brightness | a level holds the ring there and switches the automatic off (Echo Show 5: the band's brightness, no automatic) |
| Adaptive brightness, Screen brightness, Adaptive brightness adjustment | Echo Show: the screen's backlight, see [The screen](#the-screen-echo-show) |
| Timer ringing, Ringing timers | on while a finished timer rings; their names (diagnostic), see [Voice](#voice) |
| Stop ringing | button: ends a ringing timer and nothing else |
| Next timer, Next timer name, Next timer length | the running timer that ends first: when (timestamp), its name, the length it was set for (s); unknown while none runs, see [Voice](#voice) |
| Button | event: each press and 1 s hold of the action and volume buttons, see [Buttons and light ring](#buttons-and-light-ring) |
| Light ring | light: colour, brightness, effects; the Echo's own lights first, see [Buttons and light ring](#buttons-and-light-ring) |
| Firmware | update entity, see [Updating](../README.md#updating) |
| Identify, Restart, Factory reset | buttons; Restart reboots the Echo |
| Web UI address | diagnostic: the settings page's address |
| Replies play on, Reply player | configuration: where the assistant's replies play, see [Replies on another speaker](#replies-on-another-speaker) |
| Sendspin pairing token | diagnostic, disabled by default, no state until Home Assistant has set the Echo's key: Music Assistant gets the token from Home Assistant by itself (2026.11 and later) |

### The encryption key

Now on the wiki: [In Home Assistant › The encryption key](https://github.com/Gamer92000/echo-dot-assist/wiki/In-Home-Assistant#the-encryption-key).

## Kiosk Satellite on the screen

Now on the wiki: [Kiosk Satellite](https://github.com/Gamer92000/echo-dot-assist/wiki/Kiosk-Satellite).

## Sound detection

Now on the wiki: [Sensors › Sound detection](https://github.com/Gamer92000/echo-dot-assist/wiki/Sensors#sound-detection).

## Whisper detection

Now on the wiki: [Sensors › Whisper detection](https://github.com/Gamer92000/echo-dot-assist/wiki/Sensors#whisper-detection).

## Wi-Fi motion

Now on the wiki: [Sensors › Wi-Fi motion](https://github.com/Gamer92000/echo-dot-assist/wiki/Sensors#wi-fi-motion).

## Ultrasound motion (Echo 4, Echo Dot 4 and 5)

Now on the wiki: [Sensors › Ultrasound motion](https://github.com/Gamer92000/echo-dot-assist/wiki/Sensors#ultrasound-motion).

## Ambient temperature (Echo 4 and Echo Dot 5)

Now on the wiki: [Sensors › Ambient temperature](https://github.com/Gamer92000/echo-dot-assist/wiki/Sensors#ambient-temperature).

## Audio jack

Now on the wiki: [Sensors › Audio jack](https://github.com/Gamer92000/echo-dot-assist/wiki/Sensors#audio-jack).

## Settings page

Now on the wiki: [Settings page](https://github.com/Gamer92000/echo-dot-assist/wiki/Settings-page), [Speaker gain](https://github.com/Gamer92000/echo-dot-assist/wiki/Music-and-volume#speaker-gain-louder-than-full-volume), [Switching networks, a fixed address](https://github.com/Gamer92000/echo-dot-assist/wiki/Network-and-Wi-Fi).

## Setting up from a phone

Now on the wiki: [Setting up from a phone](https://github.com/Gamer92000/echo-dot-assist/wiki/Setting-up-from-a-phone).

## Factory reset

Now on the wiki: [Reset and undo › Factory reset](https://github.com/Gamer92000/echo-dot-assist/wiki/Reset-and-undo#factory-reset).

## Plugins

Now on the wiki: [Plugins](https://github.com/Gamer92000/echo-dot-assist/wiki/Plugins), [What a plugin may do](https://github.com/Gamer92000/echo-dot-assist/wiki/Plugin-permissions), [The plugin index](https://github.com/Gamer92000/echo-dot-assist/wiki/Plugin-index), [Copying plugins](https://github.com/Gamer92000/echo-dot-assist/wiki/Copying-plugins).

## Where software comes from

Now on the wiki: [Updates › Where software comes from](https://github.com/Gamer92000/echo-dot-assist/wiki/Updates#where-software-comes-from).

## hassmic.conf

Now on the wiki: [Advanced › hassmic.conf](https://github.com/Gamer92000/echo-dot-assist/wiki/Advanced#hassmicconf).
One file on the Echo, `/data/local/hassmic/hassmic.conf`, read at boot (edit over adb, reboot):

```sh
PROTO=esphome               # or wyoming (port 16700)
ARGS=""                     # extra options, below
#MODE=stock-online          # temporary: stock Alexa online without updates, see the model's install page
#ADB_WIFI=1                 # leave adb over Wi-Fi open, see below
```

| `ARGS` option | Effect |
|---|---|
| `-W 0` | no settings page (port 28931) |
| `-m <pryon.manifest>` | wake word model to start with, until one is picked in Home Assistant |
| `-w remote` | wake word in Home Assistant; the page then cannot change it |
| `-E` | no sound on wake |
| `-D` | the microphone keeps streaming while a reply plays (Wyoming, for a realtime agent such as hermes-talk's Echo surface; the echo canceller keeps the reply out) |
| `-L` | leave the LED ring alone |
| `-V` | leave the volume buttons alone |
| `-z 0` | no Sendspin player |
| `-a 0` | no arbitration with other Echos (UDP 28930), and so no Drop In |
| `-i 0` | no Drop In (UDP 28932) |
| `-r 0` | no replies from other Echos played here (TCP 28933); this Echo's own can still go elsewhere |
| `-B` | no Bluetooth |
| `-p <port>` | another port (the firewall only admits inbound TCP 16384–32767) |

## adb over Wi-Fi

Now on the wiki: [Advanced › adb over Wi-Fi](https://github.com/Gamer92000/echo-dot-assist/wiki/Advanced#adb-over-wi-fi).

## ESPHome or Wyoming

Now on the wiki: [Advanced › ESPHome or Wyoming](https://github.com/Gamer92000/echo-dot-assist/wiki/Advanced#esphome-or-wyoming).

## Echo Dot 5 (Cannoli) development

Now on the wiki: [Advanced › Echo Dot 5 development](https://github.com/Gamer92000/echo-dot-assist/wiki/Advanced#echo-dot-5-development).
