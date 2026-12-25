# Uso autonomo: firmware del pannello provvisorio

Branch issue #12. Il pinout deriva dalla netlist esportata con Konnect/kicad-cli
il 18 ottobre 2026 dallo schema salvato su origin/main aafeeba.
Nessun file KiCad modificato. Il PCB resta provvisorio; questa configurazione
non certifica montaggio, cablaggio o uscita analogica.

| Funzione | Collegamento verificato nella netlist |
|---|---|
| ADC comune | U1 IO4 / ADC_MUX -> U3 A (pin 3), C9 100 nF a massa |
| Mux S0/S1/S2 | GPIO5 / GPIO6 / GPIO10 -> U3 pin 11 / 10 / 9 |
| POT1..6 | RV1..6 cursore -> U3 A0..A5 |
| Master | RV7 cursore -> U3 A6 |
| Mux enable / A7 | a massa |
| BTN1..4 | GPIO38 / 39 / 40 / 41, switch a massa, pull-up esterni |
| Encoder A/B/push | GPIO1 / 2 / 42, comune e switch a massa |
| I2S BCLK/LRCK/DIN | GPIO16 / 17 / 18 -> Adafruit 6250 |

## Configurazioni

`esp32-s3-devkitc-1-n16r8` mantiene disabilitati gli ingressi fisici per non
leggere pot inesistenti sulla DevKit. `panel-prototype` abilita PanelInputs:
GPIO e ADC Arduino-ESP32, quadratura nel PCNT nativo ESP-IDF. Nessuna nuova
libreria. Compilare con:

```powershell
python -m platformio run -d firmware -e panel-prototype
```

Il PCNT conta quattro transizioni per scatto. Sul primo PCB montato il senso
orario contava all'indietro: il firmware inverte il conteggio, cosi orario
e +1. Il numero di scatti resta da verificare con l'encoder montato. Il filtro PCNT e il debounce pulsanti
(2 ms) sono tarature iniziali, non misure. Un pulsante premuto al boot deve
prima essere rilasciato; nessun gate viene richiamato dalle memorie.

Il mux attende almeno 6 ms per canale, senza bloccare il loop: 20k + 4,7k e
100 nF danno una costante RC nominale massima di circa 0,62 ms. I sette canali
(sei pot e Master) si leggono a giro: ogni controllo ogni 42 ms circa, e ogni
lettura vale subito. Il giro resta da ascoltare sul PCB.
La corsa dei pot vale per ogni PCB, senza taratura: si legge 0 sotto 86 mV e il
massimo da 2436 mV (1971 mV per il Master da 10k), i limiti che qualunque scheda
raggiunge con ogni parte al peggio della sua tolleranza. Contano pot ±20% con
l'1% di residuo a fondo corsa ([PTV111](../hardware/cad/sources/Bourns-PTV-PTT.pdf)),
4,7k e 3,3 V ±1% ([MPM3612](../hardware/docs/MPM3612GLQ-33.pdf)), ADC calibrato
±50 mV ([ESP32-S3](https://documentation.espressif.com/esp32-s3_datasheet_en.pdf),
tabella 5-6) e la soglia di 8 mV. In cambio un pot nominale, che da solo
arriverebbe a 2672 mV, non cambia più valore negli ultimi 10° circa a sinistra e
27° a destra (36° il Master). Ogni lettura è la media di 16
conversioni, con soglia di variazione 8 mV: sul primo PCB montato, a manopole
ferme, una conversione singola oscilla fino a 27 mV picco-picco, la media entro
5 mV. Estremi ADC e diafonia restano da misurare.
Master parte da zero fino alla prima lettura valida.

Il task audio ha il core 0 tutto per sé; `loop()` (pannello, display, NVS,
USB) gira sul core 1. Le funzioni DSP sono in IRAM (`IRAM_ATTR`): i due core
condividono 16 kB di cache istruzioni e, con il DSP in flash, sul core 0 il
render era il 23% più lento a parità di stato. Il frame del display parte via
DMA (`esp_lcd`), quindi `loop()` non aspetta il bus, e il firmware è compilato
con `-O2` al posto di `-Os`. Misure sul primo PCB, con il PC collegato:

| Configurazione | Render audio medio / max | Disegno display | Buco di polling max |
|---|---|---|---|
| Adafruit SPI bloccante, `-Os`, tutto sul core 1 | 7,4 / 9,2 ms | circa 160 ms | circa 240 ms |
| DMA + `-O2`, tutto sul core 1 | 5,5 / 7,1 ms | circa 20 ms | 47-61 ms |
| DMA + `-O2`, audio sul core 0, DSP in flash | 7,0 / 8,3 ms | circa 10 ms | 14-31 ms |
| DMA + `-O2`, audio sul core 0, DSP in IRAM | 5,5 / 5,7 ms | circa 9 ms | 26 ms |

Nessun errore I2S in tutte le prove. Con il PC collegato `loop()` costruisce
anche STATUS, quindi il buco di polling senza PC non è misurato. STATUS espone
`maxInputPollGapUs`; il PCNT continua a contare. Restano in flash le funzioni
matematiche di libreria (`sinf`, `exp2f`, ...) e i costruttori.
Questi tempi non sono una promessa di latenza pulsante/uscita.

## Audio e USB

L'audio esce soltanto via I2S verso il PCM5102A, sempre attivo dopo
un'inizializzazione riuscita, con Trigger/Hold spenti al boot. La USB porta
solo comandi e STATUS. La rimozione improvvisa di USB rilascia gli input remoti
momentanei, preservando input fisici e Hold intenzionali. Il writer USB prova a
scrivere un pacchetto intero solo quando c'e spazio nel ring del driver: non
blocca mai e resta fuori dal task audio.

STATUS aggiunge `i2sWriteFailures`, `panelInputsReady`, `maxInputPollGapUs`.
Gli errori di inizializzazione pannello/I2S/task audio e scrittura I2S
compaiono sul display. `panelInputsReady` conferma solo l'inizializzazione
software: ADC/GPIO non possono riconoscere un pot o un filo assente. Gli errori
latched I2S richiedono riavvio dopo la diagnosi.

## Verifica ancora necessaria sulla scheda

1. Avvio con sola alimentazione: nessun transitorio, Master a zero e poi corsa
   completa, sei pot, quattro pulsanti, encoder/menu e cambio voce.
2. Misurare offset ADC, estremi e diafonia del mux. Verificare conteggio/senso
   encoder e rimbalzo pulsanti; osservare maxInputPollGapUs con display attivo.
3. Trigger/Hold/echo durante collegamento e scollegamento USB.
4. Misurare acquisizione -> audio, render/cycle/I2S/display: percentili e massimo.
   Non chiudere #12 in base alla sola compilazione o all'app Android.

## Confronti offline

Lo script `pc\offline_capture.py` è stato rimosso insieme al Virtual ESP su
cui si basava; la descrizione resta come registro delle metriche salvate in
`artifacts/offline-issues-5-12/metrics.json`.

Lo script generava 37 WAV e metriche in una directory temporanea: SHOT
tap/hold/retrigger, ROLL lento/veloce, HORN, Two Tone, Tone su quattro voci e
tre registri, Contour ed Echo Color/Cut.
I file sono normalizzati allo stesso RMS dei campioni attivi (sopra l'1% del
picco originale), senza clipping. Le metriche originali restano nel JSON.
Questo prepara il confronto d'ascolto, non sostituisce il giudizio sul riddim.
