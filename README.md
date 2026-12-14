# O.R.C.H.I.D. — Outrageously Repurposed Calculator Human Interface Device

ORCHID turns a TI-84 Plus CE graphing calculator into a USB input device. Plug the calculator into a computer and it can act as a keyboard, a mouse or a game controller.

Most calculator programs only ever run on the calculator itself, but the TI-84 Plus CE has a USB port that can talk to a computer using the USB HID (Human Interface Device) protocol, the same one keyboards, mice and controllers use. That means a calculator can pretend to be any HID device, from a mouse to a [magic carpet](https://usb.org/sites/default/files/hut1_6.pdf#page=71).

Contributors: Peter Lilley and Eric Butcher

## Devices

| Device | Status |
|---|---|
| Keyboard / Mouse | Working. Switch between the two at any time. |
| DualShock 4 controller | Working. Appears to the computer as a Sony DualShock 4 (made for Windows), so games and Steam can recognize it. No rumble, light bar or motion sensors. |
| Xbox One controller | Not yet implemented. |
| Buttons Board | Not yet implemented. |

## Controls

Start ORCHID and pick a device with the arrow keys and enter, or by pressing its number. Press __on__ at any time to quit.

![ORCHID's menu: "Select Which Device to Simulate", listing 1: Keyboard/Mouse, 2: DualShock 4 Controller, 3: Xbox One Controller and 4: Buttons Board](images/screenshots/menu.png)

### Keyboard

Press **y=** to switch to the mouse. **zoom**, **trace** and **graph** choose which layer of keys to type with. The tabs along the bottom of the screen show the current layer.

![The keyboard screen, listing the modifier keys (2nd: Shift, alpha: Ctrl, mode: Alt, X,T,θ,n: Meta) and special keys (vars: Tab, clear: Esc), with tabs for MOUSE and the Face, 2nd and Alpha layers along the bottom](images/screenshots/keyboard.png)

| Layer | Key | Types |
|---|---|---|
| Face | zoom | The numbers and symbols printed on the keys: digits, `,` `(` `)` `^` `/` `*` `-` `+` `.` |
| 2nd | trace | The blue 2nd symbols: `{` `}` `[` `]` |
| Alpha (default) | graph | The green letters A–Z, plus space (0), `:` (.), `?` ((-)) and `"` (+) |

These keys work in every layer:

| Calculator key | Keyboard key |
|---|---|
| 2nd | Shift |
| alpha | Ctrl |
| mode | Alt |
| X,T,θ,n | Windows / Command |
| vars | Tab |
| clear | Esc |
| del | Backspace |
| enter | Enter |
| Arrow keys | Arrow keys |

### Mouse

Press **y=** to switch to the keyboard. The Fast, Left and Right tabs along the bottom of the screen light up while those keys are held.

![The mouse screen, listing the wheel keys (del: Scroll Up, stat: Scroll Down), with tabs for KEYPAD, Fast, Left and Right along the bottom](images/screenshots/mouse.png)

| Calculator key | Mouse |
|---|---|
| Arrow keys | Move the pointer |
| trace / graph | Left / right click |
| del / stat | Scroll up / down |
| zoom (hold) | Move and scroll faster |

### DualShock 4 controller

Hold the calculator sideways, rotated 90° clockwise, so the 2nd/alpha column is along the top edge. The controller screen shows the same key map, and the tabs along its bottom show the selected axis intensity.

![The DualShock 4 key map screen: a picture of the calculator's keys with lines labelling which keys act as each controller button, stick and the D-pad, and axis intensity tabs from 100% to 20% along the bottom](images/screenshots/ds4.png)

| Calculator keys | Controller |
|---|---|
| Number pad | Left stick (including diagonals); 5 is L3 |
| prgm/vars/clear, cos/tan/^, (/)/÷ | D-pad (including diagonals) |
| Arrow keys | Right stick |
| X,T,θ,n / mode / del / stat | Triangle / Circle / Cross / Square |
| 2nd / alpha | R2 / R1 |
| ln / sto→ | L1 / L2 |
| math / x² | Options / Share |
| x⁻¹ / sin | PS button / touchpad click |
| y=, window, zoom, trace, graph | How far the sticks and triggers move: 100%, 80%, 60%, 40% or 20% |

### Xbox One controller (in progress)

The Xbox One mode isn't implemented yet, but its key map screen is in place. It uses the same layout as the DualShock 4, with the Xbox names: A/B/X/Y, LB/RB/LT/RT, Back, Start and the Xbox button.

![The Xbox One key map screen: the same calculator key layout as the DualShock 4 screen, labelled with Xbox button names](images/screenshots/xbox.png)

## Building

ORCHID is built with the [CE C/C++ Toolchain](https://ce-programming.github.io/toolchain/index.html), version 15.0 or later. Install it and make sure its `bin` folder is on your `PATH` (the build runs `cedev-config` to find the toolchain).

From the repository root:

```sh
make gfx   # Convert the sprites in src/gfx into C source
make       # Build bin/ORCHID.8xp
```

`make gfx` generates the sprite files in `src/gfx` from the PNGs and `src/gfx/convimg.yaml`. Those generated files aren't committed, so run it after cloning and again whenever you change an image or `convimg.yaml`. `make clean` removes the build output.

## Installing and Running

1. Install the CE C libraries (`clibs.8xg`) on the calculator, from the [CE libraries releases](https://github.com/CE-Programming/libraries/releases). Use a version at least as new as your toolchain. ORCHID loads the graphx, keypadc and usbdrvce libraries from it when it starts.
2. Send `bin/ORCHID.8xp` to the calculator with TI Connect CE (or TILP).
3. Archive ORCHID (2nd, mem, **2: Mem Management/Delete**, **Prgm**, select ORCHID, enter) so it's kept in flash. To start, the program is copied into RAM, which needs about 32 KB of free RAM.
4. Run `prgmORCHID` from the home screen.
5. Connect the calculator to the computer with a USB cable and pick a device from the menu.

### Calculators with OS 5.5 or later

TI removed the ability to run assembly programs, which ORCHID is, in OS 5.5 and later. To run ORCHID on those calculators, use the [arTIfiCE](https://yvantt.github.io/arTIfiCE/) jailbreak, which restores access to assembly programs. Follow the instructions on its site to install it, then launch ORCHID through it (for example from the Cesium shell that is commonly installed alongside it).

You can check your OS version with 2nd, mem, **1: About**.

## How It Works

The calculator's USB port is driven by the toolchain's usbdrvce library, with the calculator acting as a USB device. Each mode tells the computer what kind of device it is with a set of USB descriptors, the most important being the HID report descriptor, which describes the layout of the reports (packets of button and axis states) the calculator sends.

Source layout:

- `src/orchid/main.c` — main loop: reads the keypad and dispatches to the current mode.
- `src/orchid/modes/` — one file per device: reads keys and builds that device's reports.
- `src/orchid/hid/` — USB setup and report sending (`hid.c`), and a report descriptor header for each device.
- `src/orchid/graphics/` — the screens.
- `src/gfx/` — sprites, converted by convimg.

The report descriptors are edited by hand. The USB configuration descriptor is built as a raw byte array instead of from usbdrvce's structs: this toolchain aligns 16-bit fields, which pads those structs so their sizes no longer match the descriptor sizes the USB spec requires.

## Credits

- DualShock 4 report descriptor from [GP2040-CE](https://github.com/OpenStickCommunity/GP2040-CE) (MIT License).

## License

MIT License. See [LICENSE](LICENSE).
