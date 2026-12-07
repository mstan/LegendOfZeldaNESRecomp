# Retail image and header compatibility

The launcher validates the original PRG+CHR payload. The runtime also validates
the cartridge metadata required by its compiled program. Equivalent iNES and
NES 2.0 headers are accepted after resolving supported legacy board details;
different board wiring, RAM geometry or console timing does not bypass them.

## Two original USA revisions in one program

| Original image | Payload CRC32 | Source-build input |
|---|---|---|
| USA original revision | `3fe272fb` | `NESRECOMP_ROM` |
| USA Revision A / Rev 1 | `eaf7ed72` | `ZELDA_USA_REV1_ROM` |

Revision A's 128 KiB NES-ZL-1 PRG identity is documented by the physical-cartridge
dump in [NesCartDB profile 173](https://nescartdb.com/profile/view/173/the-legend-of-zelda).
Its payload SHA256 is
`ec0d4ebf6d2fcecd1d95fef7329954efe79676959bc281ea908b226459bc6dc2`.
The source build verifies the revision before generating it.

The engine's `nesrecomp_add_cycle_image` generates each supplied retail image's
own compiled program. The launcher accepts both payloads; the runtime selects
the corresponding program before checking cartridge identity or dispatching
code. Omitting the optional revision input omits its compiled program.

No ROM or extracted retail assets are shipped. The player selects the original
image in the normal launcher; no generation or build flow runs on their machine.

## Legacy compatibility and mods

`config/cartridges/accepted-images.txt` retains historical accepted identities.
In particular, `397b56a6` is a translated/relocalized image, **not** retail USA
Rev 1. The Russian and Redux identities are also modified images. An accepted
legacy image without its own compiled program uses the counted interpreter;
an acceptance-table entry never makes another image's compiled code valid.

New translations and content changes are runtime mods over the original retail
image. Enhancement packages declare their supported payloads through
`[[target]] rom_crc32`; hooks independently validate their instruction bytes.
An enhancement qualified only for the original USA revision does not silently
become available for Revision A. Native dispatch also validates affected code
blocks after guarded in-memory cartridge writes; the on-disk original is kept
unchanged.

Revision A currently uses its original presentation and sound. The existing
remastered-audio, quick-item and seamless-world function hooks are not qualified
for its changed code layout and are omitted from that program's hook binding.
The original revision's hook map and existing enhancements are unchanged.
