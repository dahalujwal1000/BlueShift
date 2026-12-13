# BlueShift

BlueShift offers warmer display profiles for GNOME and Windows.

## Windows

Install Python 3 with Tcl/Tk. From the repository folder run `py -3 Windows/blueshift.py`. Choose Gentle, Balanced or Reading for a constant tint. Evening applies a tint from 6 pm to 7 am local time.

Keep the picker open or minimized. Off or normal close restores the original gamma ramp. Use one instance with Windows Night Light disabled. HDR and some drivers may ignore the filter. If a forced exit leaves a tint, sign out. Windows hardware testing is pending.

## Linux with GNOME

Open BlueShift from GNOME Activities or run `blueshift` to pick a Night Light profile. GNOME handles the display after the picker exits. Settings persist across logins.

| Command | Effect |
|---|---|
| `blueshift gentle` | 5700 K all day, least tint |
| `blueshift balanced` | 5000 K all day |
| `blueshift reading` | 4000 K all day |
| `blueshift evening` | 4500 K from sunset to sunrise |
| `blueshift off` | Disable Night Light for color work |
| `blueshift restore` | Reapply the first snapshot from ~/.config/blueshift/original |
| `blueshift status` | Show the configured target and schedule |

GNOME Settings and BlueShift edit the same five settings. GNOME may fade between temperatures. The temporary Night Light pause in Quick Settings can override the profile. A lower target gives a warmer white point. Actual spectral output depends on the panel and brightness.

## Rebuild on Fedora

Requires GCC and GLib development files. The menu uses Zenity.

```sh
gcc -Os -Wall -Wextra -Werror -s blueshift.c -o blueshift $(pkg-config --cflags --libs gio-2.0)
install -m755 blueshift ~/.local/bin/
```
