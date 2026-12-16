# Controls

The firmware and the Android app share one panel layout with
options. The factory layout has three sound pads (SIREN, TWO TONE, LICKSHOT)
and a tempo tap, with zoned Pitch and Rate, the voice character on POT3 and
the echo on POT4-POT6 (configuration A, #72); the other sounds, pot targets,
button actions and sound options are reached from the encoder and its menu.

## Functional behavior and calibration

The factory layout provides three pitch positions, three automatic rates plus
manual, momentary/continuous triggering, 50–1000 ms echo, feedback up to
oscillation, a combined HP/LP filter and temporary wet mute. SINE 1 and SIREN
(formerly SINE 2) are filtered pulse-derived voices; their names do not imply
mathematically pure sines. SIREN uses a narrower pulse and a higher filter
cutoff. TEST TONE is
gated by the LFO; SQUARE alternates high/low pitch. Manual stops the automatic
LFO.

The LFO shapes SIREN and MANUAL use a fixed sweep instead of Depth. Pitch
follows one level between 0 and 1, linear in Hz:
`frequency = pitch * (floor + (1 - floor) * level)`, with
`floor = 2^-RANGE`. The factory RANGE, 3.06 octaves, keeps the former fixed
floor of 0.12. The selected pitch is therefore the top of the sweep. With SIREN the level charges for 82% of the cycle and
discharges quickly in the rest, giving a rising sweep with a sharp drop (about
0.53-0.94 of the selected pitch once settled). Every new Trigger or Hold
activation restarts the cycle from level 0.15, also with tempo sync, so each
press opens with a rising sweep. MANUAL is either the stored shape or the
MANUAL zone of a zoned Rate control, which overrides the stored shape. In
MANUAL a Trigger or Hold activation raises the level to at least 0.85; Mod Up
pulls it to 1 with a 120 ms time constant and holds it there; with nothing held
it sinks with a 3.5 s time constant; Mod Down pushes it to the floor with the
same 120 ms constant.

The other shapes (TRIANGLE, SQUARE, SAW UP, SAW DOWN, ASYM UP, ASYM DOWN,
PULSE 25, PULSE 75) modulate the pitch symmetrically by Depth (0-2 octaves),
honour Retrigger and turn Mod Down into a -1 octave bend; so does SIREN, whose
fixed sweep is bent as a whole. A MOD UP button taps
the tempo outside MANUAL (see BTN4 below); the +1 octave bend remains for
the `MOD_UP` command.

These are this project's implemented behaviors and tuning values. No matched
hardware A/B recording is included, so sonic equivalence is unverified.

| Selector | Current calibration |
|---|---|
| PITCH LOW / MID / HIGH | 330 / 680 / 1000 Hz (top of the sweep) |
| RATE SLOW / MID / FAST | 0.70 / 3.00 / 6.50 Hz |
| RATE MANUAL | automatic phase stopped; Mod Up pulls the pitch up, release lets it sink |
| SIREN / MANUAL sweep | down to RANGE octaves below the selected pitch at most (factory 3.06, that is 0.12 of it) |
| SQUARE interval (SIREN / MANUAL) | selected pitch and INTERVAL semitones below it (factory 8.28, that is 0.62 of it) |

Pitch, rate, depth and harmonic balance are project calibration values.
Their suitability for performance still requires level-matched listening.

Musical calibration, voice defaults and DSP safety constants live in
`firmware/src/audio/PerformanceConfig.h`.

## Factory panel layout

| Control | Function |
|---|---|
| POT1 | PITCH: three approximately equal zones, LOW / MID / HIGH |
| POT2 | RATE: four approximately equal zones, SLOW / MID / FAST / MANUAL |
| POT3 | CHARACTER: the character of the voice, see [Configurazione A](#configurazione-a-72) |
| POT4 | ECHO TIME: 50-1000 ms, logarithmic travel (midpoint about 224 ms) |
| POT5 | ECHO FEEDBACK: 0-1.05, protected feedback |
| POT6 | ECHO LEVEL: wet gain, 0-100% |
| BTN1 | sound pad, SIREN |
| BTN2 | sound pad, TWO TONE |
| BTN3 | sound pad, LICKSHOT |
| BTN4 | TAP TEMPO: a free echo follows the tapped tempo ([tempo](tempo.md)). In MANUAL it is MOD UP: pitch up while held and slow fall after release. BACK while the menu is open |
| Encoder | previous/next sound of the last pressed pad, one step per detent, wraps; with a pad held, the RATE lever x1/2 / x1 / x2 |
| Encoder push | MENU; together with a held pad it locks the sound on (HOLD); while locked, one click unlocks |
| Encoder pushed and turned | ECHO FILTER: LP <- FLAT -> HP, without opening the menu |
| Rear MASTER | final output gain |

MENU > COMANDI reassigns every pot and button. A pot takes NONE, PITCH, RATE, LFO DEPTH,
ECHO LEVEL, ECHO TIME, ECHO FEEDBACK, ECHO FILTER, DECAY, SWEEP AMOUNT, SWEEP
TIME, CHARACTER, RANGE, INTERVAL, PUNCH, LENGTH or SWEEP (the Ping sweep);
Pitch and Rate choose between ZONES and CONTINUOUS (factory continuous
ranges 80-1600 Hz and 0.15-20 Hz). A button takes NONE, TRIGGER, PLAY SOUND,
HOLD, MOD UP, MOD DOWN, ECHO CUT, ECHO LOOP, ECHO SPIN or TAP TEMPO.

Pitch/Rate quantization and hysteresis run in the shared C++ controller, not
Python. Boundaries are 1/3 and 2/3, or 1/4, 1/2 and 3/4. Switching upward
requires crossing the boundary by 0.015 normalized travel, and downward by
0.015 in the opposite direction (about 61 ADC counts on a 12-bit input).
An ADC frontend can send `adc / 4095.0`; this repository still receives panel
controls through commands and does not add GPIO acquisition in this revision.

The filter has a central +/-0.05 deadband in its -1..1 control range. FLAT bypasses
the wet HP/LP processing after a short transition. On the left, LP moves
logarithmically from 16 kHz to 400 Hz (HP 60 Hz); on the right, HP moves from
60 Hz to 4 kHz (LP 16 kHz). These are project values. Direct HPF/LPF commands
remain available for development and leave the FLAT bypass.

In the factory layout no pot drives the filter: turn the encoder while it is
pushed, without a pad held. Each detent moves the filter by 0.1 (right towards
HP, left towards LP) and stops at the ends; ten detents from FLAT reach either
end. The first detent cancels the click, so releasing the encoder does not open
the menu. The banner shows ECHO FILTER and its value while it moves; at Home,
outside FLAT, the value stays in small type in the lower-left corner of the
banner, under the sound name.

## Generator timing and voices

DECAY selects the amplitude envelope of the tonal voices. DECAY 0, the default,
is a finite linear anti-click gate: 2 ms attack and at most 3 ms release,
reaching exact zero (rounding tolerance: one sample). Any other value is the
time constant of an exponential tail after release. TRIGGER OR HOLD opens the
envelope. Choosing a voice sets DECAY to 0 for the sustained voices and to
120 ms for Lickshot, Ping and Gunshot. Queued sub-block taps are replayed: a
tap pressed and released between audio snapshots still opens the gate, for the
2 ms attack with DECAY 0 and for one 10 ms block otherwise. Commands are
applied at a 480-sample block boundary (up to 10 ms), plus output buffering:
the 3 ms bound describes DSP fade time, not total host-to-speaker latency.

Dynamic Sweep, dry Tone/Contour, Echo Color/Loop/Spin and modulation on/off are honoured for every voice; their defaults leave them
off (modulation on).

- SINE 1: PolyBLEP pulse with modulation-dependent duty 0.27-0.45,
  one tracking low-pass, asymmetric saturation and DC blocking; output gain 0.56.
- SIREN (SINE 2 over the protocol): the same stages with duty 0.19-0.29 and a
  different tracking cutoff; output gain 0.54. Both voices contain harmonics.
- SONAR: sine carrier, gain 0.82, with a decaying ping on every rising
  LFO gate. RATE controls repetition, with one ping per automatic LFO cycle.
  Each ping has an exponential time constant set by LENGTH (factory 80 ms,
  20-320 ms), a 2 ms attack and
  a gate closing over 3 ms at the end of the active half-cycle, leaving silent
  gaps even while HOLD is active. Pitch modulation still applies (the fixed
  sweep with SIREN, DEPTH with the other shapes); disabling pitch modulation
  keeps the amplitude pulses. A new trigger, Hold activation or selection of
  Sonar starts the pulse cycle immediately, even with RETRIGGER off. Sonar is
  never manual: a zoned Rate pot has three zones for it, SLOW, MID and FAST
  across the whole travel, and a stored MANUAL shape plays as SIREN. DECAY shapes the outer release after
  Trigger/Hold ends; echo can fill the gaps, so use ECHO LEVEL zero to hear
  the dry ping pattern.
- TEST TONE: fixed base-pitch sine beep; half-cycle automatic gate with the
  same 2/3 ms anti-click ramp. MANUAL gates the beep directly from MOD UP.
- SQUARE: PolyBLEP/one-pole voicing. With SIREN the LFO gate switches between
  the selected pitch and INTERVAL semitones below it (factory 0.62 of it),
  with a 2.5 ms pitch slew; MANUAL switches
  those two targets directly from MOD UP, never from a frozen automatic phase.
  With the other shapes the pitch follows the LFO value and Depth.
- SAW and TRIANGLE: continuous tonal carriers. SAW is a PolyBLEP ramp to limit
  the obvious high-frequency aliasing of a naive digital saw; TRIANGLE is a
  direct continuous triangle with naturally faster harmonic rolloff. Both use
  DC blocking and the normal pitch/modulation/gate/echo chain.
- LICKSHOT, PING (Syndrum) and GUNSHOT are described below; Ping and Gunshot
  are one-shots that respond only to a trigger, not to Hold.
- GUNSHOT: white noise that is full-band at the hit and darkens to a 1.8 kHz
  low-pass as it decays, over a sine thump falling from 225 to 45 Hz, both
  driven into saturation. DECAY (20-1500 ms) sets the one envelope that
  drives level, brightness and the fall of the thump. PITCH sizes the shot:
  those frequencies hold at 680 Hz and scale with it, from 0.5x to 2.5x.
  Tuned by code only: it still needs listening.

On the one-shots (PING and GUNSHOT) a pot assigned to RATE has no LFO to
drive, so it sets DECAY instead, from 120 to 1500 ms, and its cell at Home
reads DECAY. The assignment itself does not change. When the sound changes,
such a pot applies its current position to its new function, so the knob
always owns its value (see [Configurazione A](#configurazione-a-72)).

MANUAL does not advance the automatic LFO.
Stored pot zones keep earlier pitch and rate values until Reset Defaults.
All gains, harmonic proportions and RC timings require listening calibration.

## Independent echo path

The generator branches to dry output and the existing fractional delay.
The final mix is `dry + wet * level * cut`, followed by Master and the existing
safety limiter. Echo never controls the dry gate.

- ECHO LEVEL = 0 excludes wet immediately, including a previously filled buffer.
- FEEDBACK = 0 writes no feedback and permits one repetition.
- Below 100%, feedback makes the repeats decay; higher values produce longer
  tails. Saturation compensates its gain and the delay write limiter's gain,
  and the wet HP/LP filters have no resonant boost. Above 100% (or with
  SPIN), protected self-oscillation remains available. ECHO LOOP deliberately
  sustains the buffer independently of feedback.
- For a short tail, start with ECHO TIME 150-250 ms and FEEDBACK 30-50%.
  ECHO LEVEL controls volume, not tail duration. A pot applies its value as
  soon as it moves.
- ECHO CUT ramps wet gain to zero over 2 ms after the next block snapshot;
  release also takes 2 ms. The ring buffer, filters and feedback continue
  evolving. No buffer is cleared. Perceived clicks still require listening.
- Delay time uses the existing fractional read, smoothing and 2000 ms/s slew.

## Voices, pads and encoder

The panel has one list of five sounds, in this order: SIREN, TWO TONE,
LICKSHOT, SONAR and PING. Selecting a sound applies its defaults: the
sustained ones get the SIREN shape and DECAY 0, Two Tone also Retrigger on,
the one-shots a 120 ms DECAY. The other families and variants (Sine 1, Saw,
Triangle, Test Tone, Gunshot, the other Lickshot variants, the Two Tone and
Ping variants) remain in the DSP and are reachable only over the serial
protocol.

Le impostazioni salvate non cambiano: un pad SINE 1 o GUNSHOT resta tale,
con lo stesso nome e lo stesso suono. Sono fuori dalla lista, quindi il primo
scatto dell'encoder da quel pad, in entrambi i versi, porta alla prima voce,
SIREN. I nuovi pad di fabbrica valgono dopo RIPRISTINA o senza impostazioni
salvate.

A button assigned to PLAY SOUND is a sound pad with its own sound and optional
latch. Last pad wins. At Home, free encoder rotation steps the sound of the
last pressed pad through the list, and MENU > SUONO does the same. A button
assigned to TRIGGER plays the Trigger voice, stepped the same two ways.

Holding a Trigger or Play Sound button and pushing the encoder, in either
order, locks the sound on (HOLD): it stays on after the button is released,
and that key turns red with a padlock before its name; the banner shows HOLD
BLOCCATO. One press of the locked key, or one encoder click, unlocks it
(SBLOCCATO) and does nothing else: the key does not play again and the click
does not open the menu. Pressing another playing key while locked plays its
sound and moves the lock to it. The push of the gesture never opens the menu.
A button assigned to HOLD toggles the same state; it turns red itself, with no
padlock on a sound key, and an encoder click releases it too.

Holding a Trigger or Play Sound button while turning the encoder moves a
three-position lever, one detent per position; it springs back to the centre
when the last playing key is released. Outside MANUAL it is a momentary RATE
multiplier: right x2, left x1/2, centre x1. In SYNC it doubles or halves the
tempo division in the same way. The banner shows RATE and x2, x1/2 or x1. It
never changes BPM, sound, patch, base Tune or the stored RATE, and it returns
to x1 on release. In MANUAL it stays the pitch lever, MOD UP / MOD DOWN: the
banner shows LEVA and MOD UP, MOD DOWN or CENTRO. PING and GUNSHOT have no
lever: N/A. Detents that follow the last lever detent by less than 400 ms,
also after the pad is released, are ignored, so the end of a lever turn does
not step the sound.
Depth is edited in the MOD menu or assigned to a pot.
Tone/Contour, articulation, Color and tempo controls are available through the
shared encoder menu and protocol.

### Two Tone (#7)

Le varianti Triangle e Square modulano il pitch con il valore continuo del LFO
scelto: Rate e Depth mantengono cadenza ed escursione nominale. Il carrier
resta quadrato. La variante Siren e la forma Manual commutano invece i due
livelli discreti (pitch selezionato e la nota INTERVAL semitoni sotto, di
fabbrica 0,62 del pitch); MODULATION 0 esclude la modulazione.

### Lickshot articolato (#5)

Le varianti 0 SAW DOWN e 1 ASYM DOWN usano la sintesi con LFO.
Le varianti 2 SHOT, 3 ROLL e 4 HORN sono selezionabili con PAD_CONFIG.
La variante 5 SHOT ROLL è il LICKSHOT della lista dell'encoder e del pad 3 di
fabbrica (#72). SHOT termina anche tenendo premuto; ROLL ripete a Rate Hz
finché gate/Hold sono attivi e rilascia in massimo 3 ms; HORN sostiene senza LFO.
Il pitch di SHOT/ROLL decade indipendentemente da Rate e dalla durata sonora.

Comandi: `SET LICKSHOT_MODE LEGACY|SHOT|ROLL|HORN|SHOT_ROLL`,
`SET LICKSHOT_LENGTH_MS 20..1000`, `SET LICKSHOT_PUNCH_OCT 0..3`,
`SET LICKSHOT_PITCH_MS 10..300`. Length è il tempo al silenzio, con attacco
di 2 ms; Punch è la caduta iniziale in ottave; Pitch Ms è la costante di tempo
della caduta. Default 150 ms, 2 ottave, 70 ms: tarature iniziali da ascoltare.
Le articolazioni SHOT/ROLL/HORN non usano il LFO per ampiezza/pitch e non azzerano l'echo.
HORN resta selezionato al nuovo colpo se richiamato come variante del pad.

Restano da verificare ascolto sul riddim e costo DSP massimo sull'ESP.

### LICKSHOT live (#72)

Un solo pad per il colpo singolo e le ripetizioni. Alla pressione il primo
colpo parte subito; tenendo premuto, i colpi successivi seguono ogni ciclo di
RATE e ciascuno riavvia l'inviluppo. Al rilascio non partono altri colpi e
l'ultimo completa la sua durata, anche con un tocco brevissimo; l'eco già
generata prosegue. Una nuova pressione, anche durante la coda, fa partire
subito un nuovo colpo. Le ripetizioni nascono dalla pressione, funzionano con
l'eco a zero e non richiedono HOLD.

Selezionarlo applica il punto di partenza delle prove d'ascolto della #72:
durata 260 ms, Punch 2,1 ottave, costante di caduta del pitch 39 ms. PITCH è
la nota d'arrivo, scalata di 310/680: LOW 150, MID 310, HIGH 456 Hz. Overlay
e menu SUONO mostrano gli Hz suonati. RATE resta RATE, la cadenza: con il pot
a zone ha SLOW, MID e FAST su tutta la corsa, senza MANUAL, come SONAR. In
SYNC segue la divisione del LFO. La taratura numerica resta da verificare
all'ascolto.

### Configurazione A (#72)

Pannello di fabbrica: la fila alta suona la voce, la bassa l'eco.

| Pot | Funzione |
|---|---|
| P1 | PITCH a zone |
| P2 | RATE a zone |
| P3 | CHARACTER: il carattere della voce, diverso per ogni suono |
| P4 | ECHO TIME |
| P5 | ECHO FEEDBACK |
| P6 | ECHO LEVEL |

Il filtro dell'eco passa sull'encoder premuto e girato (vedi sopra).

CHARACTER non ha un valore suo: comanda il parametro della voce attiva e la
cella di P3 alla Home ne mostra il nome. Al centro della corsa c'è il suono di
prima, quindi facile da ritrovare; per PING è a fine corsa, tutto a sinistra.

| Voce | P3 | Corsa | Centro |
|---|---|---|---|
| SIREN (forma SIREN o MANUAL) | RANGE, quanto scende la sirena | 0-6,1 ottave, lineare | 3,06 ottave (0,12 del pitch) |
| TWO TONE (forma SIREN o MANUAL) | INTERVAL, distanza tra le due note | 0-16,6 semitoni, lineare | 8,28 semitoni (0,62 del pitch) |
| LICKSHOT SHOT, ROLL, SHOT ROLL | PUNCH, salto di pitch del colpo | 0-4,2 ottave, lineare | 2,1 ottave |
| SONAR | LENGTH, durata di ogni impulso | 20-320 ms, logaritmica | 80 ms |
| PING | SWEEP, caduta o salita del pitch | +2 ottave di caduta a sinistra, piatto al centro, 2 ottave di salita a destra | piatto; il PING di prima, caduta di 2 ottave, è tutto a sinistra |

Con le altre forme del LFO (TRIANGLE, SAW e simili) P3 comanda LFO DEPTH;
LICKSHOT 0 e 1 seguono la stessa regola. Le voci senza un carattere
(GUNSHOT, TEST TONE, LICKSHOT HORN) mostrano NONE. RANGE, INTERVAL, PUNCH,
LENGTH e SWEEP si possono anche assegnare a un pot da soli: agiscono solo
sulla loro voce e con le altre l'overlay mostra STORED - N/A.

La posizione fisica dei pot prevale. Al cambio di pad, di suono o di variante,
al richiamo di una patch e all'accensione, ogni pot di voce già letto (PITCH,
RATE, CHARACTER e gli altri, non quelli dell'eco) applica la sua posizione,
già dal primo colpo. Il resto della patch resta quello salvato. I pot
dell'eco tengono il loro valore anche se il suono cambia. Al passaggio FREE /
SYNC, del LFO o dell'eco, RATE o ECHO TIME riprendono la posizione del pot.

Il cambio di layout porta lo schema delle impostazioni a 8: al primo avvio
dopo l'aggiornamento il firmware e l'app scartano le impostazioni salvate
(pot, tasti e le quattro patch) e partono dalla configurazione A di fabbrica.

### Tone e Contour dry (#8)

`SET DRY_TONE_HZ 200..19000` imposta un passa-basso dry assoluto a due poli
(Q 0,7071). `SET FILTER_CONTOUR_OCT -4..4` sposta il cutoff al trigger e
`SET FILTER_CONTOUR_MS 10..3000` determina il ritorno esponenziale a Tone.
Il rilascio non riavvia o azzera Contour: prosegue durante la coda. Ogni colpo
ROLL lo riattiva. Quantità positiva apre il filtro all'attacco, negativa lo
chiude; il cutoff è limitato a 50..19000 Hz. Nessuna variazione intenzionale del pitch.

Tone 19000 e Contour zero escludono lo stadio (default); vale per ogni voce.
Il filtro usa Biquad già presente, aggiornamento coefficienti ogni millisecondo,
parametri smussati e crossfade del bypass; Sweep conserva il significato sul pitch.
Non è stato aggiunto gain per compensare automaticamente le armoniche rimosse:
la taratura comparata delle voci e l'ascolto restano da validare, insieme al
budget hardware e all'aliasing nelle combinazioni estreme.

### Echo Color e Cut (#9)

`SET ECHO_COLOR 0..1` riutilizza low-pass e saturazione del feedback.
Zero conserva la risposta neutra; aumentando Color si miscela il filtro nel
ritorno anche in FLAT, il limite delle alte scende fino a 1500 Hz e il drive
sale fino a tre volte il valore base, con compensazione della pendenza.
Non c'è guadagno aggiuntivo del loop sotto il 100%; Loop conserva la copia
del materiale, Spin mantiene il feedback temporaneamente elevato.

Echo Cut usa una rampa lineare di massimo 2 ms in entrambe le direzioni,
con zero esatto a fine taglio. Agisce solo sul ritorno: dry e memoria dell'echo
continuano. Nessuna risonanza o wow/flutter aggiunti; richiederebbero una
validazione separata. Ascolto dei tagli ritmici ancora da eseguire.
