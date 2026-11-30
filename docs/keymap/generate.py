#!/usr/bin/env python3
"""Draw docs/keymap/*.svg from the keymap and the board's physical layout.

Run after editing the keymap: python3 docs/keymap/generate.py
"""
import re
from html import escape
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = Path(__file__).resolve().parent
KEYMAP = (ROOT / "config/corne_choc_pro.keymap").read_text()
LAYOUT = (ROOT / "boards/arm/corne_choc_pro/corne_choc_pro-layouts.dtsi").read_text()

LABELS = {
    "SPACE": "Space", "RET": "Return", "BSPC": "Bksp", "DEL": "Fwd Del", "TAB": "Tab", "ESC": "Esc",
    "CAPS": "Caps", "LCTRL": "⌃ Ctrl", "LSHFT": "⇧ Shift", "RSHFT": "⇧ Shift", "LALT": "⌥ Opt",
    "LGUI": "⌘ Cmd", "RGUI": "⌘ Cmd", "SEMI": ";", "SQT": "'", "COMMA": ",", "DOT": ".", "FSLH": "/",
    "MINUS": "-", "EQUAL": "=", "LBKT": "[", "RBKT": "]", "BSLH": "\\", "GRAVE": "`", "UNDER": "_",
    "PLUS": "+", "LBRC": "{", "RBRC": "}", "PIPE": "|", "LEFT": "←", "DOWN": "↓", "UP": "↑",
    "RIGHT": "→", "HOME": "Home", "END": "End", "PG_UP": "PgUp", "PG_DN": "PgDn", "C_VOL_DN": "Vol −",
    "C_VOL_UP": "Vol +", "C_MUTE": "Mute", "C_PP": "Play",
}
SHIFTED = dict(zip("1234567890-=[]\\`;',./", "!@#$%^&*()_+{}|~:\"<>?"))
ACTIONS = {
    "&bt BT_CLR": ("Clear BT", "danger"), "&bootloader": ("Boot", "danger"),
    "&sys_reset": ("Restart", "danger"), "&rgb_ug RGB_TOG": ("Lights", ""),
    "&studio_unlock": ("Studio", ""), "&none": ("", "off"),
}
FILES = {"BASE": "base", "NUM": "num", "FN": "fn", "ADJUST": "adjust"}


def parse_layers():
    found = re.findall(r'display-name = "([^"]+)";.*?\n\s+bindings = <(.*?)>;', KEYMAP, re.S)
    return [(name, ["&" + b.strip() for b in body.split("&")[1:]]) for name, body in found]


def parse_keys():
    body = LAYOUT[LAYOUT.index("default_layout: default_layout {"):]
    body = body[:body.index(";\n    };")]
    rows = re.findall(r"&key_physical_attrs\s+([^>]+)>", body)
    return [[int(n) for n in re.findall(r"-?\d+", row)] for row in rows]


def describe(binding, names):
    """Return (label, style class, shifted label)."""
    if binding in ACTIONS:
        return (*ACTIONS[binding], "")
    kind, *args = binding.split()
    if kind == "&mo":
        return names[int(args[0])], "layer", ""
    if kind == "&bt":
        return f"BT {int(args[1]) + 1}", "", ""
    if kind != "&kp":
        raise ValueError(f"no label for {binding}")
    code = args[0]
    label = LABELS.get(code) or (code if re.fullmatch(r"[A-Z]|F\d+", code) else
                                 code[1:] if re.fullmatch(r"N\d", code) else None)
    if label is None:
        raise ValueError(f"no label for {binding}")
    style = "mod" if re.match(r"[LR](CTRL|SHFT|ALT|GUI)$", code) else ""
    return label, style, SHIFTED.get(label, "")


STYLE = """
.b{fill:#f6f7f9}.k{fill:#fff;stroke:#c9ced6;stroke-width:1.2}.t{fill:#1f2328;font:600 15px system-ui,-apple-system,sans-serif;text-anchor:middle}
.s{fill:#6b7480;font:12px system-ui,sans-serif;text-anchor:middle}.m{font-size:12px}.n{font-size:10.5px}.h{fill:#1f2328;font:700 20px system-ui,sans-serif}
.mod .k{fill:#e8edf5}.layer .k{fill:#dbe8ff;stroke:#6a9bf0}.held .k{fill:#2563d9;stroke:#2563d9}.held .t{fill:#fff}
.danger .k{fill:#ffe3e0;stroke:#dd6a60}.ghost .t{fill:#a6adb8;font-weight:400}.off .k{fill:none;stroke-dasharray:3 4}
@media (prefers-color-scheme:dark){.b{fill:#161b22}.k{fill:#22272e;stroke:#444c56}.t,.h{fill:#e6edf3}.s{fill:#9aa4b0}
.mod .k{fill:#2d3542}.layer .k{fill:#1c3358;stroke:#4c82dc}.held .k{fill:#3b78e7;stroke:#3b78e7}.danger .k{fill:#4b2523;stroke:#c25b52}
.ghost .t{fill:#6b7480}.off .k{fill:none}}
"""


def draw(name, bindings, layers, keys, held):
    names = [layer for layer, _ in layers]
    scale, pad, top = 0.56, 24, 56
    width = round(1500 * scale + 2 * pad)
    height = round(max(k[3] + k[1] for k in keys) * scale + top + 60)
    title = name if not held else f"{name}: hold {' + '.join(h for h, _ in held)}"
    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" role="img" '
           f'aria-label="{escape(title)} layer"><style>{STYLE}</style>',
           f'<rect class="b" width="{width}" height="{height}" rx="14"/>',
           f'<text class="h" x="{pad}" y="36">{escape(title)}</text>']
    held_keys = {pos: label for label, pos in held}
    for i, (w, h, x, y, rot, rx, ry) in enumerate(keys):
        binding = bindings[i]
        if i in held_keys:
            label, style, shifted = held_keys[i], "held", ""
        elif binding == "&trans":
            # Show what the key falls through to on the base layer.
            base = layers[0][1][i]
            label, style, shifted = ("", "off", "") if base == "&trans" else describe(base, names)
            style = style if style in ("mod", "off") else "ghost"
            shifted = ""
        else:
            label, style, shifted = describe(binding, names)
        x, y, w, h = x * scale + pad, y * scale + top, w * scale, h * scale
        cx, cy = x + w / 2, y + h / 2
        turn = f' transform="rotate({rot / 100:g} {rx * scale + pad:.1f} {ry * scale + top:.1f})"' if rot else ""
        small = " n" if len(label) > 6 and label[0].isalpha() else " m" if len(label) > 3 else ""
        svg.append(f'<g class="{style}"{turn}><rect class="k" x="{x + 2:.1f}" y="{y + 2:.1f}" '
                   f'width="{w - 4:.1f}" height="{h - 4:.1f}" rx="7"/>')
        if label:
            dy = 12 if shifted else 5
            svg.append(f'<text class="t{small}" x="{cx:.1f}" y="{cy + dy:.1f}">{escape(label)}</text>')
        if shifted:
            svg.append(f'<text class="s" x="{cx:.1f}" y="{cy - 8:.1f}">{escape(shifted)}</text>')
        svg.append("</g>")
    svg.append("</svg>\n")
    (OUT / f"{FILES[name]}.svg").write_text("\n".join(svg))


def main():
    layers, keys = parse_layers(), parse_keys()
    base = layers[0][1]
    holds = {int(b.split()[1]): i for i, b in enumerate(base) if b.startswith("&mo ")}
    tri = re.search(r"if-layers = <([\d ]+)>;\s*then-layer = <(\d+)>", KEYMAP)
    for index, (name, bindings) in enumerate(layers):
        if name not in FILES:
            continue
        assert len(bindings) == len(keys) == 46, (name, len(bindings), len(keys))
        need = [int(n) for n in tri[1].split()] if index == int(tri[2]) else [index] if index else []
        draw(name, bindings, layers, keys, [(layers[n][0], holds[n]) for n in need])


if __name__ == "__main__":
    main()
