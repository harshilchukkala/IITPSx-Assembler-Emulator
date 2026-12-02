#!/usr/bin/env python3
"""Tiny MARS-style GUI for IITPSx: edit assembly, press Run, see the output."""
import os, subprocess, tempfile
import tkinter as tk
from tkinter import scrolledtext

HERE = os.path.dirname(os.path.abspath(__file__))
root = tk.Tk()
root.title("IITPSx - MARS-lite")
root.geometry("900x700")

def run():
    """Assemble the editor contents with asm, then execute with emu."""
    code = src.get("1.0", "end")
    with tempfile.TemporaryDirectory() as d:
        asm_file = os.path.join(d, "prog.asm")
        with open(asm_file, "w", encoding="utf-8") as f:
            f.write(code)
        try:
            a = subprocess.run([os.path.join(HERE, "asm"), asm_file],
                               capture_output=True, text=True)
            text = a.stdout + a.stderr
            obj = os.path.join(d, "prog.o")
            if os.path.exists(obj):
                e = subprocess.run([os.path.join(HERE, "emu"), "-after", obj],
                                   capture_output=True, text=True)
                text += "=== Run output ===\n" + e.stdout + e.stderr
        except OSError as exc:
            text = f"Error: {exc}\nBuild first with: make"
    out.config(state="normal")
    out.delete("1.0", "end")
    out.insert("end", text)
    out.config(state="disabled")

src = scrolledtext.ScrolledText(root, height=20, font=("Courier", 10))
out = scrolledtext.ScrolledText(root, height=12, state="disabled", font=("Courier", 9))
src.pack(fill="both", expand=True)
tk.Button(root, text="Run", command=run).pack(fill="x", padx=4, pady=4)
out.pack(fill="both", expand=True)

try:
    with open(os.path.join(HERE, "bubble.asm"), encoding="utf-8") as f:
        src.insert("1.0", f.read())
except OSError:
    pass

root.mainloop()
