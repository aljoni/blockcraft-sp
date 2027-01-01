# Estuary

This original 48-bar piece uses six eighths per bar, one eighth every 18 vertical blanks. With 280,896 cycles per refresh at 16,777,216 Hz, a loop takes approximately **86.79 seconds**. That duration is calculated. Music time pauses while the music switch is off.

The opening tune leaves little gaps for a softer answering voice. A change to F natural colours the middle, the high phrase returns an octave above parts of the earlier accompaniment, and the last few bars leave room for the landscape. The last bar has no lead. Cave and night settings alter the density and timbre at note boundaries. The soundtrack and effect patterns are original register sequences written for this project.

## Voice allocation

| Hardware voice | Job |
| --- | --- |
| Pulse 1 | Lead with a longer decay on each group of three eighths |
| Pulse 2 | Broken chords when free. Brief interaction sounds, bird calls, crickets and cave drops take priority |
| Wave 3 | Rounded 32-sample bass with a second harmonic to help the handheld speaker. Two volume steps and a gate shape each note |
| Noise 4 | Wind gusts, intermittent water washes, ground contacts and debris |

[Audio code](../src/audio.c) stores chord voicings, the melody and period constants in cartridge ROM. Oscillators run between interrupts. No PCM mixer, DMA, hardware timer or cartridge streaming is required. The 16-byte bass wave is loaded once into the opposite wave RAM bank before selecting it for playback, following the [GBA audio register description](https://gbadev.net/gbadoc/audio/registers.html).

The foreground can change `musicOn`, `sfxOn`, `byWater`, `inCave` and `isNight`. It queues a material and an event in one of two halfword mailboxes. Each VBlank consumes at most one new command, prioritising actions over footsteps. Repeated events of the same class can merge. Short, relatively pitched noise colours wood. Longer noise sequences distinguish brush, grit, soil and water, and the two feet alternate dividers. A local random sequence drives incidental sounds independently of terrain generation and the world save.

The handler owns all audio register writes after initialisation. Enabling just the effects still allows chimes and wildlife on pulse 2, and enabling just music restores the accompaniment. Turning both switches off clears all four output routes on the next audio update. The mixer and speaker may have a brief settling transient. The score cursor and ambient phase restart on a fresh boot.

## Listening checks for a physical SP

- Try walking from a grass bank over a wooden bridge and into shallow water with music muted. Listen for a change in texture.
- With effects muted, leave the view stationary for at least 90 seconds. Listen across the return of the opening phrase.
- Rotate and open the controls while the tune plays. Check for tempo skips, excessive transients or bass notes disappearing through the speaker.
- Try all four switch combinations and save the preferred combination. Check the switches again on reload.

Actual speaker balance and handling of transients need the physical test. Capturing digital mixer samples in an emulator cannot establish those qualities.
