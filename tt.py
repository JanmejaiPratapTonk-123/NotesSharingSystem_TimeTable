import tkinter as tk
from tkinter import ttk, filedialog, messagebox
import csv

# ----------------- Load CSV -----------------
def load_timetable(file_path):
    timetable = []
    try:
        with open(file_path, newline='', encoding='utf-8') as csvfile:
            reader = csv.reader(csvfile)
            for row in reader:
                timetable.append(row)
    except Exception as e:
        messagebox.showerror("Error", f"Failed to load CSV:\n{e}")
    return timetable

# ----------------- Display Table -----------------
def display_table(timetable):
    for widget in frame_table.winfo_children():
        widget.destroy()
    
    if not timetable:
        return

    rows = len(timetable)
    cols = len(timetable[0])

    for r in range(rows):
        for c in range(cols):
            text = timetable[r][c]
            label = tk.Label(frame_table, text=text, borderwidth=1, relief="solid", padx=5, pady=5,
                             bg="#f0f0f0" if r==0 or c==0 else "#ffffff", wraplength=150)
            label.grid(row=r, column=c, sticky="nsew")
    
    # Make columns expandable
    for c in range(cols):
        frame_table.grid_columnconfigure(c, weight=1)
    for r in range(rows):
        frame_table.grid_rowconfigure(r, weight=1)

# ----------------- GUI Setup -----------------
root = tk.Tk()
root.title("Smart Timetable Viewer")
root.geometry("1200x600")

frame_controls = tk.Frame(root)
frame_controls.pack(fill="x", padx=10, pady=5)

btn_load = tk.Button(frame_controls, text="Load Timetable CSV", command=lambda: display_table(load_timetable(filedialog.askopenfilename(filetypes=[("CSV files","*.csv")]))))
btn_load.pack(side="left")

frame_table = tk.Frame(root)
frame_table.pack(fill="both", expand=True, padx=10, pady=5)

root.mainloop()