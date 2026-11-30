# Corne Choc Pro keymap

A [ZMK](https://zmk.dev) config for the Keebart Corne Choc Pro, laid out for a Mac user coming from an HHKB. There are no home-row mods or tap-hold keys, and Ctrl sits beside A.

Blue keys are held to reach the layer. Grey letters fall through to the base layer. Red keys restart, erase or flash something. Small symbols above a key need Shift.

## Base

![Base layer](docs/keymap/base.svg)

Press <kbd>J</kbd> and <kbd>K</kbd> together for Esc. Encoders, if fitted: volume, page, track, volume.

## NUM: numbers and symbols

![NUM layer](docs/keymap/num.svg)

The HHKB number row. For Cmd + number, hold NUM first, then Cmd on the right thumb. While NUM is held, Return sends Cmd.

## FN: navigation and volume

![FN layer](docs/keymap/fn.svg)

Arrows on HJKL, and in an HHKB-style diamond on P ; ' /.

## ADJUST: function keys and settings

![ADJUST layer](docs/keymap/adjust.svg)

- **BT 1–5** choose a Bluetooth profile. **Clear BT** erases the current profile's pairing.
- **Boot** opens the bootloader on the half whose key you press.
- **Studio** unlocks ZMK Studio. Edits saved there override this keymap until you use Restore Stock Settings.

## Build and flash

Every push builds firmware with GitHub Actions. Download the `firmware` artifact from the run, then:

1. Connect one half by USB and double-tap its reset button (two quick presses). A drive appears.
2. Drag the `.uf2` for that half onto it: the file with `left` or `right` in its name, and **not** `settings_reset`.
3. An error saying the file can't be written is harmless if the drive disappeared by itself.

Keymap changes only need the **left** half flashed.

> [!WARNING]
> `settings_reset` files erase pairings and settings. Use them only to recover halves that won't pair: flash `settings_reset` to both, then the normal firmware to both, press both reset buttons together, and forget and re-pair the keyboard on your Mac.

## Update the images

The images are generated from `config/corne_choc_pro.keymap`. After changing it, run:

```sh
python3 docs/keymap/generate.py
```
