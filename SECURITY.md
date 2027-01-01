# Reporting a security issue

For issues affecting save integrity, malformed packs, desktop tools or CI, contact [the maintainer](https://github.com/aljoni) privately. Use GitHub’s private vulnerability reporting option if available. If no private channel is listed, request a contact route in a public issue without disclosing sensitive details. Do not post credentials, personal saves, device dumps or private material.

Include the affected commit, tool versions, minimal synthetic reproduction, expected outcome and impact. A maintainer can then reproduce it in an isolated checkout, assess affected versions and coordinate a fix. There is no guaranteed response time or long-term support branch for experimental builds.

## Working safely

Download releases from this repository and verify the published digest. A matching digest confirms file identity only. Review mod and tool sources, keep external tools pinned and avoid running unreviewed build scripts with privileges. Use disposable SRAM during tests. Keep backups before using a new cartridge build. Leave unknown saves write-protected. Never include a private key, token or personal configuration in a bug report.
