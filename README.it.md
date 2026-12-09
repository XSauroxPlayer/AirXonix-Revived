# AirXonix Revived

*[Read in English](README.md)*

[![Support me on Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/xsauroxplayer)

![Un livello a 3440x1440, 21:9](docs/screenshot.png)

**AirXonix** (AxySoft, 2000-2001), Xonix in 3D: guida un elicottero sul campo e chiudi aree libere dalle sfere.
È l'edizione italiana (Microforum, versione 1.35g), che gira su Windows 10 e 11 alla risoluzione del monitor, anche
widescreen.

Il gioco è fatto per DirectX 7 (DirectDraw e Direct3D 7). Questo progetto gli dà un nuovo `ddraw.dll`: DirectDraw e
Direct3D 7 scritti sopra Direct3D 9, così il gioco disegna a qualsiasi grandezza con le schede video di oggi. I file
del gioco restano invariati sul disco; Windows carica la DLL insieme a loro, quindi il gioco si avvia come sempre.

## Giocare

1. Scarica `AirXonix-Revived.zip` dalla pagina [Releases](../../releases) ed estrailo.
2. Avvia `AirXonix\AirXonix.exe`, poi GIOCA.

Non serve installare nulla, niente CD e niente diritti di amministratore. La prima volta il gioco parte alla
risoluzione del monitor; OPZIONI nella finestra iniziale la cambia. Impostazioni e record restano nella cartella del
gioco.

## Cosa sistema

- **Grafica.** Su Windows 10/11 il gioco si fermava all'avvio ("Creating Texture Surfaces error"). Il nuovo
  `ddraw.dll` implementa ciò che usano il gioco e la sua libreria D3DX, e lo disegna con Direct3D 9.
- **Risoluzione.** Le opzioni arrivavano al massimo a 1600x1200; ora a ogni grandezza fino a quella del monitor.
- **Widescreen.** Sono offerte anche grandezze della forma del monitor (16:9, 21:9...) e il gioco mostra di più ai
  lati invece di stirarsi (Hor+). Vite, tempo, livello e punteggio mantengono la loro grandezza negli angoli; il mare
  intorno al campo e lo sfondo dei menu sono allargati per riempire lo schermo.
- **Fluidità.** Il gioco misurava i frame con un orologio a passi di 15,6 ms, quindi andava a circa 64 fotogrammi al
  secondo. Ora va fino a 166, al passo con il monitor (120 su un monitor a 240 Hz), e non è più lento del 4% per un
  arrotondamento.
- **Schermo intero.** Una finestra senza bordi sopra il monitor, senza cambiare la modalità video; Alt+Tab funziona.
  Può anche girare in una finestra.

## Impostazioni

`AirXonixRevived.ini`, accanto al gioco (aprilo con il Blocco note):

| Sezione | Chiave | Valori (predefinito per primo) | Effetto |
| --- | --- | --- | --- |
| `[display]` | `mode` | `fullscreen`, `window` | fullscreen è una finestra senza bordi sopra il monitor |
| `[display]` | `widescreen` | `1`, `0` | 1 = offre grandezze della forma del monitor e mostra di più ai lati; 0 = solo grandezze 4:3, come l'originale |
| `[display]` | `vsync` | `1`, `0` | aspetta il refresh del monitor |
| `[display]` | `stretch` | `0`, `1` | 1 = riempie lo schermo invece di mantenere le proporzioni |
| `[display]` | `renderer` | `d3d9`, `system` | il renderer del port, oppure il DirectDraw di Windows (per confronto; può non funzionare) |
| `[port]` | `log` | `1`, `0`, `2` | `AirXonixRevived.log`: 0 niente, 1 avvio e problemi, 2 tutto |

Risoluzione, mip-mapping e qualità delle texture sono nella finestra OPZIONI del gioco; suoni, musica e tasti nel
suo menu Opzioni.

## Compilare

Servono Python 3 (con `pefile` e `capstone` solo per `tools\disasm.py`), 7-Zip e Visual Studio 2022 con C++. Il gioco
non è in questo repository: `tools\build.py` prende la cartella di un AirXonix installato (il suo `program.exe` deve
essere la versione 1.35g, MD5 `887e9f6ff24a94f95b608667da804523`), per default `AirXonix\` nella cartella del
progetto.

```
powershell -ExecutionPolicy Bypass -File tools/make_dist.ps1 -Src "percorso\di\AirXonix"
```

Esegue `build.bat` (la DLL) e `tools\build.py` (la cartella del gioco, senza disinstallatore e senza le impostazioni
del proprietario precedente), poi scrive `dist\AirXonix\` e `dist\AirXonix-Revived.zip`. Per lo sviluppo,
`python tools\build.py` crea `game\` e `build.bat` ci mette la DLL.

| Percorso | Contenuto |
| --- | --- |
| `wrapper\src\` | i sorgenti di `ddraw.dll` (C): `dd7_ddraw.c` / `dd7_device.c` DirectDraw e Direct3D 7, `gpu9.c` Direct3D 9, `game.c` le patch del gioco (risoluzioni, widescreen, tempi, finestra) |
| `wrapper\AirXonixRevived.ini` | le impostazioni predefinite |
| `tools\` | `build.py`, `make_dist.ps1`, `run_test.ps1` (prove automatiche), `disasm.py`, script di esportazione `ghidra\` |
| `NOTES.md` | come funzionano il gioco e il port, e le scoperte dietro ogni correzione (in inglese) |

## Prove

`tools\run_test.ps1` avvia il gioco, invia tasti ai secondi indicati, salva i fotogrammi del renderer, lo chiude e
stampa cosa è successo. Di norma la prova resta in background e il computer si può usare: la finestra del gioco non viene mai attivata e
resta dietro alle altre, il gioco è muto e non sposta il puntatore, le finestre di dialogo vengono accettate e i
tasti arrivano alla finestra come messaggi. `-Foreground` avvia il gioco come lo vede un giocatore, con input reale
(non usare il computer nel frattempo); servono così gli screenshot (`-Shots`) e i clic del mouse. Dall'avvio fino a un livello:

```
powershell -File tools/run_test.ps1 -Seconds 35 -Frames 4 -Keys "6:ENTER 11:ENTER 16:ENTER"
```

Variabili d'ambiente lette da `ddraw.dll`:

| Variabile | Effetto |
| --- | --- |
| `AXR_TEST_BACKGROUND=1` | la modalità di prova in background descritta sopra (`wrapper\src\background.c`) |
| `AXR_LOG_LEVEL=n` | livello del log, sostituisce `[port] log` (2 registra anche i fotogrammi al secondo) |
| `AXR_FRAMES=s`, `AXR_FRAMES_DIR=cartella` | salva l'immagine mostrata dal gioco ogni s secondi |
| `AXR_TRACE_AT=ms` | registra ogni disegno del fotogramma a quel tempo: riquadro sullo schermo, blending, indirizzi di ritorno del gioco |

## Licenza

Il codice di questo repository è sotto [licenza MIT](LICENSE). AirXonix e i suoi dati appartengono ai rispettivi
titolari dei diritti.

## Supporto

Questo progetto è gratuito. Se ti è utile, puoi [offrirmi un caffè su Ko-fi](https://ko-fi.com/xsauroxplayer).
