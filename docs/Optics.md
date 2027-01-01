# OpenSP still camera

> Earlier milestone reference. For 0.3.0 use the [current guide](../README.md), [world API](WorldAPI.md), [ABI 3 and OSVM 2](Wire03.md) and [optics updates](Optics03.md). The current packager targets the 1 MiB ROM.

[tracer.c](../src/tracer.c) traces one RGB555 sample at a time through the current editable voxel cache. [camera.c](../src/camera.c) freezes the scene, handles the viewfinder, runs exposures and combines the results in Mode 3. Both use the GBA CPU. The ROM provides sine, reciprocal and small material-pattern tables. There are no stored scene photographs, reflection maps or prerecorded views.

## Taking a photograph

At the initial bridge overlook, try lifting the lens about three blocks and moving right two blocks. A yaw near 48, pitch −21, focal length 144 pixels and light phase 64 put the sun between the two ridges. A low view from beside the bridge is a useful place to watch the supporting piles and bank reflected on the water. Move out of solid terrain if the free camera clips into a wall.

Select the settings in the viewfinder, compose, then shoot with A. B interrupts development. SELECT hides or restores the progress display. The finished image stays on screen for inspection. Leaving the view discards the photograph. The camera never opens a file or writes a photograph to cartridge RAM.

| Exposure | Primary samples per pixel | Main additions |
| --- | ---: | --- |
| Preview | 1 | Centre ray, materials, unshadowed diffuse approximation for ordinary surfaces, simple sky |
| Photo | 1 | Direct visibility, contact shading, lamps, clouds, reflected and transmitted water rays |
| Fine | 4 | Rotated subpixel positions, pupil sampling, small angular variation of sunlight |
| Ultra | 16 | 4×4 subpixel grid and a cosine-weighted hemisphere test to four blocks |
| Experiment | 64 | 8×8 subpixel grid and a diffuse colour-transfer ray to nine blocks |

At native resolution these settings range from 38,400 to 2,457,600 primary samples. Shadow, reflection, transmission and indirect rays are additional work, so the progress bar counts completed primary samples. The moving viewfinder samples a coarser grid first. At rest it can fill finer squares. A print uses all 240 × 160 display locations even in Preview.

## Ray path

1. The initial direction passes through the selected point on a virtual sensor. A yaw rotation and a vertical lens shift match the walking view. This is a pinhole projection with an off-centre principal point. At 144 pixels focal length the horizontal field of view is about 79.6 degrees, from twice the arctangent of 120/144.
2. Aperture zero keeps the camera at a single point. Fine and higher can move the origin on a disk in the lens plane and correct the direction toward the same point on the chosen focus plane. Radius is approximately 3/64 of a block per aperture step. Rotated angles and stratified disk area keep the result repeatable. A wide aperture at four samples can look grainy. Focus is forward distance in blocks. Aperture changes blur independently of brightness.
3. A three-axis DDA walks the voxel faces from the lens. Traversal selects the next minimum crossing distance, with Y, X, Z tie order. The crossed axis lands exactly on the block boundary, and the other two coordinates are clamped to the hit cell. Secondary rays begin slightly away from the surface to reduce self-shadowing.
4. A surface receives material pigment, a procedural texture lookup, position-dependent variation, directional illumination and a sky contribution. The nearest edge neighbours on the exposed side darken corners. A sun or moon visibility ray can span 36 blocks. Higher qualities perturb that ray for penumbra. A warm local lamp checks for blockers toward its centre. Leaf illumination includes a weak wrap term.
5. Ultra and Experiment also project a sampled disk onto the hemisphere around the surface normal. An occluding block attenuates local light. Experiment returns some of the hit material’s directly lit colour to the first surface, including visible lamp illumination. This single bounce is deliberately bounded and approximate.
6. A water hit reflects the view vector about a ripple normal. The reflected ray checks the live field for up to 29 blocks. A miss looks into the sky. Through the top of the water, a second ray uses a flat-interface approximation to Snell’s law with an air-to-water index ratio of 3/4. It can reach the bed through up to six blocks. The water mix uses view angle and path length. There is no recursive mirror tree.
7. Haze increases with distance. A procedural sky uses the direction of the ray, a sun or moon disk, a coloured halo, two scales of projected cloud noise and night stars. Changing the selected light phase changes illumination without advancing the game. The frozen game clock supplies cloud drift and ripple phase.
8. Exposure applies an approximate one-third-stop multiplier per step, a highlight shoulder and deterministic small dither before RGB555 quantisation. The controller sums each colour channel separately and rounds once for each displayed resolution stage.

## Resource limits

The lens can move eight blocks along each horizontal axis from the player. All voxel reads from the tracer are restricted to a square extending 40 columns per axis from the lens, including secondary rays and contact samples. A primary ray also stops after 56 blocks of travel. Surface detail beyond that window cannot be recovered by a longer exposure. Lamps are collected at setup in cache scan order, with up to 24 represented as local lights. More lamp blocks still have luminous material. On the GBA a latched B press can interrupt that scan between rows.

Coordinates use Q8 block units, direction and travel use Q12. Camera normalisation uses integer square root and a reciprocal table or integer division. No recursive ray calls, floating-point software routines or image-sized auxiliary depth buffer are needed. The lens context is 464 bytes in the measured ARM build. A 240 × 4 strip of three 16-bit running sums occupies 5,760 bytes. The maximum per-channel sum of 64 × 31 is 1,984. The first image occupies 76,800 bytes in video RAM. Later samples improve four rows at a time while the previous result remains visible.

Light values and colours operate in display-code space. Exposure is an artistic control. The implementation does not represent calibrated radiometry, physical sensor response or energy-conserving global illumination. Weather, water volume scattering, underwater interfaces, lens aberrations and atmospheric multiple scattering are outside its scope. Finite windows, light limits, quantisation, sampling noise and stepping across hard voxel edges can be visible.

## Repeatable checks

Run `make optics` for the native [sanitizer and scene tests](../tests/tracer.c). These are controlled synthetic fixtures and testing of the real seeded map, separate from cartridge performance measurements.

- On seed 4217, repeating a sample across all qualities, light phases and extreme camera positions gives identical values. Inserting and removing a lamp must change and restore the original sample sweep.
- In an empty test cache, the same pixel on a stone wall has an RGB555 channel sum of 59. An off-axis blocker reduces it to 21. An off-axis lamp raises it to 48.
- A wall visible only in the water reflection changes the central sample from 0x5e6a to 0x3589. Replacing the submerged floor then gives 0x39aa. The simple Preview ray is unchanged by the reflected wall.
- Changing a hidden side wall from clay to snow leaves the direct sample unchanged and increases the sum of 64 Experiment sample energies from 2,028 to 2,097. These numbers are unweighted sums of RGB555 codes.
- Filling columns outside the lens window with lamp blocks leaves the tested Experiment sweep unchanged.

These interventions verify the intended paths in the shader. They cannot establish optical accuracy or physical hardware performance.
