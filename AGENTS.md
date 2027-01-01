# OpenSP maintenance

- Read README.md, CONTRIBUTING.md, SECURITY.md and docs/Verification.md before editing. Check the branch, working tree and target milestone. Respect existing edits and historical tags.
- Use a clean checkout for release verification. Use one Make job, synthetic SRAM and the pinned tools. Never access physical media or personal saves for automation.
- Keep `cinema/ticks.bin`, the authored reel inputs, pack sources and replay fixtures intact. Compare release SHA-256 values and explain discrepancies. Keep measured, simulated and estimated performance separate.
- Keep CI bounded. Do not schedule production, render videos or publish releases without explicit authorisation. Never stage local tools, secrets, commercial assets, cartridges, private captures or archive files. Documentation screenshots need provenance and review.
- Avoid changes to engine behavior in documentation and infrastructure work. Update the test or guide with any supported workflow change. Report failed checks, scope limits and pending hardware work.
