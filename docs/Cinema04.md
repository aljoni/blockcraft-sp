# Directing a reel

Cinema is an offline instrument with a playable exit. The GPU budget is zero. Touch **Select** at the title, pick a shot, then pick a frame. Press **A** to replay the world up to the selected instant. Only once the world passes its tick checks does the camera get to expose it.

## Start with a shot

[The production timeline](../cinema/awakens.json) is declarative JSON. The two builders are independently authored [Lua-subset programs](WorldAPI.md). JSON keeps seconds, rational rates, cue lists and easing easy to retime without extending OSVM or running an author's code on the desktop. Each shot ends at the next cut. The last shot ends at duration.

```json
{"at":"+20","name":"Closer","keys":[
 [0,[1014,13,1043],[1031,11,1040],16,1,144,0],
 [4,[1015,14,1042],[1030,11,1039],10,2,144,0],
 [8,[1018,14,1041],[1029,10,1037],6,3,144,0]
]}
```

* **at** is absolute seconds or a quoted plus offset from the previous start. Fractions like "1/3" are allowed in time fields. Set fps to a numerator and a denominator. Frame n samples time n × denominator / numerator. A boundary belongs to the new shot. Starts use ceilings. Event starts quantise down to ticks, and chapter markers round to the nearest frame.
* Keys are local seconds, XYZ eye, XYZ target, focus in blocks, aperture 0–4, horizontal focal length 100–240 pixels, and exposure in thirds of a stop from −3 to +3. Defaults for the last four are 10, 0, 144, 0. For direct orientation replace **all** targets in the shot with objects like `{"yaw":0,"pitch":-6}`. A turn is 1024 yaw units. Positive Z is forward, positive X is right. Pitch moves the horizon in pixels and cannot roll the sensor. Looking straight down is outside the supported projection.
* The default curve is cubic Hermite with time-weighted interior tangents, zero end velocity and independent cuts. With **ease** set to **linear** endpoints use their segment slopes. Two keys then create a constant-speed dolly. Interpolating a moving target gives authored tracking. An orbit uses centre, degrees, radius and absolute height as in the reveal. The compiler samples geometry, computes headings, clips focus and iris overshoot and writes quantised poses. Identical packed poses are portable. Recompiling transcendental functions at rounding boundaries on another math library is a separate reproducibility test.
* **phase** is a piecewise linear day curve in units of 1/128 day. Zero means 06:00. Use unwrapped values across midnight or sunrise. The light table wraps modulo 128. The current sun direction has a discontinuity at the table wrap. The film places this near a change of shot. The water and cloud clock is the monotonic simulation tick. The time override also controls script time queries. Edge events in the stock VM rely on exact phase values, so a retimed curve may skip or repeat a threshold.
* **buttons** describes half-open intervals of recorded held keys. Specify a start, end and a plus-separated list of A B L R LEFT RIGHT UP DOWN. A relative end starts at its own interval. The next tick derives rising edges. Start and Select remain transport controls. The stock player begins at X 1030.5, Z 1029.5 on the terrace. Keep the player in the resident bounds. Water is allowed, solid camera centres abort with group 7. There is no swept lens or whole-aperture clearance guarantee.
* The **builders** field lists two activation times and compiled script basenames in build/. Span raises cedar supports in the river, lays the deck, then lights it. Hamlet builds two timber cottages, connects them with a path and seeds a small patch of leaves. These are small solid voxel models. The vegetation is scripted construction. The lamps use the existing shading model. Turning on an early preset cannot pre-build the rest of the scene.
* **sections**, **markers** and the rational **beats** grid are exported to build/timing.json. They carry no audio. The 96 BPM grid is an editable placeholder. Change the grid without changing any light or geometry. Global --scale 3/2 stretches the timeline and cues. It does not rewrite time constants inside Lua, so check construction sync and recalibrate after retiming. [The edit list](../cinema/edit.json) independently selects source frames and output cadences. End indices are exclusive.

## Make your own pack

Use a disposable extraction with the [build prerequisites](../README.md). Edit the JSON and Lua. Keep proofs and calibration separate from the previous reel. The first stage is a scout ROM with no trusted tick table. It can be used for framing but the production scheduler refuses it.

```sh
make -j1 build/scout.gba build/capture
mkdir -p build/recce
# Use the last frame number of your new timeline. For this film it is 12599.
(cd build/recce && echo 12599 | TRACE=1 ../capture ../scout.gba 0)
# Require zero collisions, no refusals, and the expected tick count.
python3 -IB tools/cinema.py compile cinema/awakens.json --rom OpenSP.gba \
  --ticks build/recce/ticks.bin --pack build/custom.oscn -o build/custom.gba
python3 -IB tools/cinema.py attach build/custom.oscn --rom OpenSP.gba -o build/repacked.gba
cmp build/custom.gba build/repacked.gba
```

The trace worker samples the ROM's circular digest journal after each emulated refresh, checking for overrun. Use one ascending scout excursion. The final requested frame must cover the last tick. At rates below 60 this may leave trailing ticks. In that case author the calibration pass at 60 FPS with the same duration and inputs, then compile the lower rate against those ticks and inspect its camera poses separately. Archive a clean scout log with the timeline. For every desired print record the worker's numeric image_id under a key such as `"9390/2"` in a JSON object. Use --proofs with that file on the second compile. Re-expose the reference frames after sealing. A changed proof bank changes the ROM hash. Never relabel a pilot capture as final.

One sequence per cartridge is intentional. The sequence selector is the choice of mounted reel. A new sequence or pair of builders can replace the second MiB without linking any C. The first MiB can be repacked separately using tools/modpack.py before attaching the reel. The original ten packs are not activated in the cinematic stage.

## Sensor presets

| Selector | Work per pixel | Use |
|---|---|---|
| Preview | Mode 4, full column draw | Inspect motion with the interactive renderer and palette |
| Draft | one centre sample, quality 0 | Fast Mode 3 material pass with simplified water and lighting |
| Film | one centre sample, quality 1 | Native lit production, no thin lens |
| Ultra | four stratified samples, quality 2 | Aperture and depth of field |
| Experiment+ | 128 samples, quality 5 | Two interleaved sample sets with the existing soft-light and indirect paths |
| Depth and Normals | one pinhole ray each | First-interface geometric analysis |
| Gameplay | Mode 4, 80 × 54 active draw | Ordinary moving view with hardware nearest sampling and 26-block range |

All exports are 240 × 160. Preview and Gameplay use the stock fixed 144-pixel projection. They use the same independent cinematic pose as the photograph. Neither invokes the variable desktop clock. Press Start on a finished image to actually release the player. This moves the eye back to the player, unless the director deliberately matched it as in the last shot. Exposure and aperture are photographic controls. The [optical reference](Optics03.md) explains the artistic water, illumination and fog approximations. [Tracer experiments](Tracer04.md) cover temporal sampling. The measured sensor-locked pattern is preferable to randomising each frame. Motion blur, adaptive stopping and cross-frame reprojection remain experiments for later. Each would either mix instants or require a new reproducibility contract. Slow pans can still reveal quantisation, hard shadow changes and specular shimmer.
