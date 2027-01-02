# AI-assisted development of OpenSP

Alex Nicholson conceived OpenSP, chose the Game Boy Advance as its target, defined the engineering objectives and directed the creative work. His decisions include the emphasis on an editable world, the separation between interactive play and patient photographic rendering, and the ambition to reproduce individual cinematic frames on an original console.

OpenAI Codex and ChatGPT have contributed substantially to the work. Their involvement extends from technical research and architectural decisions to writing and revising the engine, fixed-point mathematics, ARM assembly, world generation, scripting compiler and virtual machine, camera, replay infrastructure and production tooling. They have also assisted with shot design, debugging, profiling, optimisation, numerical comparisons, test automation, documentation and release preparation. Some changes and test harnesses were developed together with the same AI systems. Shared assumptions can therefore appear on both sides of a test.

Alex directs evaluation and acceptance, reviews the practical and visual results and carries out physical hardware tests. Results reported for earlier milestones apply only to those builds. Cinema 0.4.0 has undergone independent rebuilds and emulator runs. The [physical Cinema run](Hardware04.md) verified frame 09390 on a GBA SP with an EverDrive GBA Mini. Research R1 has been verified under emulation only. Codex implemented and tested its optical renderer, composed the studies and wrote the research account under Alex’s direction. Independent execution checks reproducibility. It does not constitute a separate human code review.

## How the pictures were made

The Cinema and Research R1 views are framebuffer captures. The separately labelled SP photograph documents the physical Cinema test. OpenSP computes the geometry, intersections, shading and pixel values on the emulated GBA processor. The desktop prepares data, runs the emulator and extracts the framebuffer. AI assistance in programming and directing the shots does not generate or enhance those scene pixels. Their sources and comparisons are recorded in [Cinema screenshots](Screenshots.md) and the [Research register](research/Report.md#exposure-register).

Volumes II and III use a separate numerical renderer on Apple Silicon. Codex contributed substantially to the optical model, implementation, sampling and reconstruction experiments, calibration, gallery design and written accounts under human direction. The scene images come from computed light paths. Temporal reconstruction also estimates colour from neighbouring exposures. The five-position preview plays back calculated poses with GIF palette conversion. No generative image synthesis or frame interpolation supplied these views.

## How to evaluate the claims

AI-generated code and technical explanations can contain errors, including convincing mistakes about hardware timing, bounds, numerical precision and edge cases. Repeated output can reproduce the same bug. Inspect the code, compare against a separate implementation, reproduce the [tests](Verification.md) and check real hardware independently. Report the revision, inputs and first divergence. Treat emulator timings as measurements of the emulated workload until the same test has run on the intended device.
