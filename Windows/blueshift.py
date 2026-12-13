"""BlueShift for Windows. Leave the picker open while filtering."""
import ctypes as c
from datetime import datetime
import tkinter as tk
from tkinter import messagebox

Ramp = c.c_ushort * 768
# Approximate relative white points, scaled against the user's calibration.
profiles = {"Gentle": (1, .94, .87), "Balanced": (1, .89, .79),
            "Reading": (1, .81, .65), "Evening": (1, .85, .72)}


def target(original, mode, hour):
    if mode == "Off" or (mode == "Evening" and 7 <= hour < 18):
        return original
    return Ramp(*(round(value * profiles[mode][i // 256])
                  for i, value in enumerate(original)))


def main():
    root = tk.Tk()
    root.title("BlueShift")
    user, gdi = c.windll.user32, c.windll.gdi32
    user.GetDC.restype = c.c_void_p
    dc = c.c_void_p(user.GetDC(None))
    original = Ramp()
    if not dc or not gdi.GetDeviceGammaRamp(dc, original):
        user.ReleaseDC(None, dc)
        messagebox.showerror("BlueShift", "Cannot read display calibration.")
        return
    mode = tk.StringVar(value="Off")
    status = tk.StringVar()
    applied = bytes(original)

    def update():
        nonlocal applied
        ramp = target(original, mode.get(), datetime.now().hour)
        if bytes(ramp) != applied:
            if not gdi.SetDeviceGammaRamp(dc, ramp):
                status.set("Display rejected this profile")
                return False
            applied = bytes(ramp)
        status.set("Original colors" if applied == bytes(original) else mode.get())
        return True

    def tick():
        if mode.get() == "Evening":
            update()
        root.after(30000, tick)

    def close():
        mode.set("Off")
        if update() or messagebox.askyesno("Restore failed", "Exit anyway?"):
            root.destroy()

    for name in [*profiles, "Off"]:
        tk.Radiobutton(root, text=name if name != "Evening" else "Evening (18:00-07:00)",
                       variable=mode, value=name, command=update).pack(anchor="w", padx=24, pady=4)
    tk.Label(root, textvariable=status).pack(pady=10)
    root.protocol("WM_DELETE_WINDOW", close)
    update()
    tick()
    try:
        root.mainloop()
    finally:
        if applied != bytes(original):
            gdi.SetDeviceGammaRamp(dc, original)
        user.ReleaseDC(None, dc)


if __name__ == "__main__":
    main()
