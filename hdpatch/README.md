# Zelda Remastered attribution

Cycle builds use the shared modern HD-pack Mods runtime in the stock executable.
Run `python tools/import_hdpack.py --pack <folder> --rom <stock-rom> --out
Zelda-Remastered.nesmod`, then install and enable it through **Mods**. The
framework verifies the pack's IPS and applies it in memory; the original ROM
stays untouched. This directory preserves the creator notice and the pack's
IPS for independent comparisons.

## What's here

- `ZeldaHD.ips` — the patch declared by the *Zelda: Remastered* HD pack. It adds
  the detailed/HD heart CHR, re-scripted text, audio hooks, and palette tweaks
  the pack was authored against.
- `ZeldaRemasteredReadme.txt` — the pack authors' readme, kept here as the
  required **license + attribution** (see the `#Legal#` and `#Credits#`
  sections). The pack is freeware for **non-commercial / personal use**, may be
  redistributed *with this notice*, and is the work of **Aclectico, KYA**,
  ShadowOne333 (Zelda 1 Redux), Snarfblam (⅛-heart code), the artists/fonts
  credited within, and **Sour** (Mesen). The underlying game is © Nintendo.

## What is NOT here (you supply it)

- **The ROM** — supply your own legitimate North-American *The Legend of Zelda*
  PRG0 ROM (clean SHA-1 `DAB79C84934F9AA5DB4E7DAD390E5D0C12443FA2`). Never
  bundled.
- **The HD texture pack** — supply *Zelda: Remastered* yourself and import its
  folder with `tools/import_hdpack.py`. Its art is not bundled in the game.

