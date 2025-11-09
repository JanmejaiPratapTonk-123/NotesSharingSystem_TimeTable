import tkinter as tk
from tkinter import ttk
import os, subprocess, csv, sys, shlex
from tkinter import filedialog, messagebox

import os, sys
BASE_DIR = os.path.dirname(os.path.abspath(__file__))
EXE = os.path.join(BASE_DIR, "notes_app.exe")

# ---------- Notes System ----------
def run_cmd(args):
    p = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    return p.returncode, p.stdout.strip(), p.stderr.strip()

class NotesTab:
    def __init__(self, parent):
        frame = ttk.Frame(parent)
        parent.add(frame, text="Notes Manager")

        ttk.Label(frame, text="Title").grid(row=0, column=0, sticky='w', padx=5, pady=5)
        self.title_e = ttk.Entry(frame, width=40)
        self.title_e.grid(row=0, column=1, padx=5, pady=5)

        ttk.Label(frame, text="Subject").grid(row=1, column=0, sticky='w', padx=5, pady=5)
        self.sub_e = ttk.Entry(frame, width=40)
        self.sub_e.grid(row=1, column=1, padx=5, pady=5)

        ttk.Label(frame, text="Uploader").grid(row=2, column=0, sticky='w', padx=5, pady=5)
        self.upl_e = ttk.Entry(frame, width=40)
        self.upl_e.grid(row=2, column=1, padx=5, pady=5)

        self.file_label = ttk.Label(frame, text="No file selected")
        self.file_label.grid(row=3, column=1, sticky='w', padx=5, pady=5)
        ttk.Button(frame, text="Choose File", command=self.choose_file).grid(row=3, column=2, padx=5, pady=5)
        ttk.Button(frame, text="Upload", command=self.upload).grid(row=4, column=1, padx=5, pady=5)

        # List/Search area
        self.out_text = tk.Text(frame, wrap='none', height=15)
        self.out_text.grid(row=5, column=0, columnspan=3, sticky='nsew', padx=5, pady=5)
        frame.rowconfigure(5, weight=1)
        frame.columnconfigure(1, weight=1)

        btns = ttk.Frame(frame)
        btns.grid(row=6, column=0, columnspan=3, sticky='ew')
        ttk.Button(btns, text="List Notes", command=self.list_notes).pack(side='left', padx=5)
        ttk.Label(btns, text="Search").pack(side='left')
        self.search_e = ttk.Entry(btns, width=30)
        self.search_e.pack(side='left')
        ttk.Button(btns, text="Go", command=self.search_notes).pack(side='left', padx=5)

        ttk.Label(btns, text="Download ID:").pack(side='left', padx=5)
        self.dl_e = ttk.Entry(btns, width=5)
        self.dl_e.pack(side='left')
        ttk.Button(btns, text="Download", command=self.download_note).pack(side='left', padx=5)

        self.selected_file = None
        self.list_notes()

    # ---------- Helper Methods ----------
    def choose_file(self):
        f = filedialog.askopenfilename()
        if f:
            self.selected_file = f
            self.file_label.config(text=os.path.basename(f))

    def upload(self):
        if not self.selected_file:
            messagebox.showwarning("No file", "Select a file to upload")
            return
        title = self.title_e.get() or "untitled"
        subject = self.sub_e.get() or "general"
        uploader = self.upl_e.get() or "anonymous"
        code, out, err = run_cmd([EXE, "add", title, subject, uploader, self.selected_file])
        messagebox.showinfo("Upload", out if code == 0 else err)
        self.list_notes()

    def list_notes(self):
        code, out, err = run_cmd([EXE, "list"])
        self.out_text.delete('1.0', tk.END)
        self.out_text.insert(tk.END, out if code == 0 else err)

    def search_notes(self):
        q = self.search_e.get()
        if not q:
            return self.list_notes()
        code, out, err = run_cmd([EXE, "search", q])
        self.out_text.delete('1.0', tk.END)
        self.out_text.insert(tk.END, out if code == 0 else err)

    def download_note(self):
        tid = self.dl_e.get().strip()
        if not tid.isdigit():
            return
        dest = filedialog.askdirectory()
        if not dest:
            return
        run_cmd([EXE, "download", tid, dest])
        messagebox.showinfo("Downloaded", f"Note ID {tid} saved to {dest}")



# ---------- Timetable Tab ----------
class TimetableTab:
    def __init__(self, parent):
        frame = ttk.Frame(parent)
        parent.add(frame, text="Timetable Viewer")

        # Button to load timetable
        ttk.Button(frame, text="Load Timetable CSV", command=self.load_timetable).pack(pady=10)

        # Table container
        self.table_frame = ttk.Frame(frame)
        self.table_frame.pack(fill='both', expand=True, padx=20, pady=10)

        # Allow frame to expand
        frame.rowconfigure(1, weight=1)
        frame.columnconfigure(0, weight=1)

    def load_timetable(self):
        path = filedialog.askopenfilename(filetypes=[("CSV files", "*.csv")])
        if not path:
            return

        with open(path, newline='', encoding='utf-8') as f:
            data = list(csv.reader(f))

        for w in self.table_frame.winfo_children():
            w.destroy()

        rows = len(data)
        cols = len(data[0]) if rows else 0

        for r, row in enumerate(data):
            for c, val in enumerate(row):
                lbl = tk.Label(
                    self.table_frame,
                    text=val,
                    borderwidth=1,
                    relief='solid',
                    bg="#e0e0e0" if r == 0 or c == 0 else "#ffffff",
                    font=("Segoe UI", 10),
                    padx=8,
                    pady=6,
                    anchor="center",
                    wraplength=150,
                )
                lbl.grid(row=r, column=c, sticky='nsew')

        for c in range(cols):
            self.table_frame.columnconfigure(c, weight=1)
        for r in range(rows):
            self.table_frame.rowconfigure(r, weight=1)



# ---------- Main Window ----------
root = tk.Tk()
root.title("Smart Campus Manager - Timetable & Notes")
root.geometry("1200x700")  # bigger default window

# Optional: improve font and UI feel
style = ttk.Style()
root.option_add("*Font", ("Segoe UI", 10))
style.configure("TButton", font=("Segoe UI", 10))
style.configure("TLabel", font=("Segoe UI", 10))

# Create notebook
nb = ttk.Notebook(root)
nb.pack(fill='both', expand=True, padx=10, pady=10)

# Add tabs
TimetableTab(nb)
NotesTab(nb)

# Allow window resizing behavior
root.rowconfigure(0, weight=1)
root.columnconfigure(0, weight=1)

root.mainloop()

