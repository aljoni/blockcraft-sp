"""Prepare the verified public 0.4 cartridge for the existing modpack and reel tools."""
from hashlib import sha256
from pathlib import Path
import argparse

RELEASE = "2ea2a4ba66f99878ad076087b3559e65f1b505b7c4aacb0beed676fbb5d31827"

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("rom", type=Path)
    parser.add_argument("-o", "--out", type=Path, required=True,
                        help="new directory to receive base.gba and reel.oscn")
    args = parser.parse_args()
    try:
        if args.rom.stat().st_size != 2097152:
            parser.error("Expected the original 2 MiB Cinema 0.4.0 ROM")
        image = args.rom.read_bytes()
        if sha256(image).hexdigest() != RELEASE:
            parser.error("ROM checksum mismatch. Use an unchanged Cinema 0.4.0 release.")
        args.out.mkdir(parents=True, exist_ok=False)
        (args.out / "base.gba").write_bytes(image[:1048576])
        (args.out / "reel.oscn").write_bytes(image[1048576:])
    except FileExistsError:
        parser.error("Choose a new output directory. Existing files are protected.")
    except OSError as exc:
        parser.error(str(exc))
    print("Verified Cinema 0.4.0 and extracted the game and reel to", args.out)

if __name__ == "__main__":
    main()
