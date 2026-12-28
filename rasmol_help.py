#!/usr/bin/env python3
import os
import sys
import tkinter as tk
from tkinter import ttk, filedialog

BASE_DIR = os.path.dirname(os.path.abspath(__file__))

def load_lang_dict(lang_filename):
    strings = {}
    if not lang_filename:
        return strings
    candidates = [
        os.path.join(BASE_DIR, "Languages", lang_filename),
        os.path.join(os.getcwd(), "Languages", lang_filename),
    ]
    for path in candidates:
        if os.path.isfile(path):
            with open(path, "r", encoding="utf-8", errors="replace") as f:
                for raw in f:
                    line = raw.strip()
                    if not line or line.startswith("#") or "=" not in line:
                        continue
                    k, v = line.split("=", 1)
                    if k.isdigit():
                        strings[int(k)] = v
            break
    return strings

def tr(lang, idx, fallback):
    return lang.get(idx, fallback)

def build_quick_guide(lang):
    header = tr(lang, 78, "Quick Guide (SDL2)").upper()
    lines = [
        header,
        "=" * len(header),
        "",
        f"  * {tr(lang, 81, 'Left mouse button + drag: Rotate molecule')}",
        f"  * {tr(lang, 82, 'Right/middle button + drag: Pan molecule')}",
        f"  * {tr(lang, 83, 'Mouse wheel up / down: Zoom in and out')}",
        f"  * {tr(lang, 84, 'Click on molecule: Pause / resume auto-rotation')}",
        "",
        f"  * {tr(lang, 85, 'Type directly on keyboard: Enter RasMol commands')}",
        f"  * {tr(lang, 86, 'Up / Down arrows: Browse command history')}",
        f"  * {tr(lang, 87, 'Tab: Hide / show bottom command console')}",
        f"  * {tr(lang, 88, 'Ctrl + O: Open PDB / molecular file')}",
        f"  * {tr(lang, 89, 'Esc: Close menu or return from atom / nucleus view')}",
    ]
    return "\n".join(lines)

def find_help_file():
    candidates = [
        os.path.join(BASE_DIR, "rasmol.hlp"),
        os.path.join(BASE_DIR, "doc", "rasmol.hlp"),
        os.path.join(os.getcwd(), "rasmol.hlp"),
    ]
    for path in candidates:
        if os.path.isfile(path):
            return path
    return None

def parse_rasmol_hlp(filepath, lang):
    topics = [(tr(lang, 78, "Quick Guide (SDL2)"), build_quick_guide(lang))]
    if not filepath:
        return topics

    with open(filepath, "r", encoding="latin-1", errors="replace") as f:
        lines = f.readlines()

    current_titles = []
    current_body = []

    def flush():
        if current_titles:
            body_text = "".join(current_body).strip()
            if not body_text:
                body_text = "(...)"
            topics.append((" / ".join(current_titles), body_text))

    for raw in lines:
        line = raw.rstrip("\r\n")
        if line.startswith("?"):
            topic_name = line[1:].strip()
            if not topic_name:
                continue
            if current_body and any(l.strip() for l in current_body):
                flush()
                current_titles = [topic_name]
                current_body = []
            else:
                current_titles.append(topic_name)
        else:
            if current_titles:
                current_body.append(raw)

    flush()
    return topics

def run_file_dialog(lang):
    root = tk.Tk()
    root.withdraw()
    root.attributes("-topmost", True)
    path = filedialog.askopenfilename(
        parent=root,
        title=tr(lang, 2, "Open PDB..."),
        initialdir=os.getcwd(),
        filetypes=[
            ("Molecular files", "*.pdb *.ent *.cif *.mol *.xyz *.mol2"),
            ("PDB files", "*.pdb *.ent"),
            ("All files", "*.*"),
        ],
    )
    root.destroy()
    if path:
        print(path)

class RasMolHelpApp:
    def __init__(self, root, topics, lang):
        self.root = root
        self.topics = topics
        self.filtered = []

        self.root.title(tr(lang, 75, "RasMol 2.6 - Help and Documentation"))
        self.root.geometry("920x620")
        self.root.attributes("-topmost", True)
        self.root.after(200, lambda: self.root.attributes("-topmost", False))

        style = ttk.Style()
        if "clam" in style.theme_names():
            style.theme_use("clam")

        paned = ttk.PanedWindow(root, orient=tk.HORIZONTAL)
        paned.pack(fill=tk.BOTH, expand=True, padx=8, pady=8)

        left_frame = ttk.Frame(paned, width=280)
        paned.add(left_frame, weight=0)

        self.search_var = tk.StringVar()
        self.search_var.trace_add("write", lambda *_: self.update_list())

        search_box = ttk.Entry(left_frame, textvariable=self.search_var)
        search_box.pack(fill=tk.X, pady=(0, 6))
        search_box.focus_set()

        list_frame = ttk.Frame(left_frame)
        list_frame.pack(fill=tk.BOTH, expand=True)

        self.listbox = tk.Listbox(
            list_frame,
            activestyle="none",
            selectmode=tk.SINGLE,
            font=("Sans", 10),
            bd=1,
            relief=tk.SOLID,
        )
        list_scroll = ttk.Scrollbar(list_frame, orient=tk.VERTICAL, command=self.listbox.yview)
        self.listbox.configure(yscrollcommand=list_scroll.set)

        self.listbox.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
        list_scroll.pack(side=tk.RIGHT, fill=tk.Y)
        self.listbox.bind("<<ListboxSelect>>", self.on_select)

        right_frame = ttk.Frame(paned)
        paned.add(right_frame, weight=1)

        self.header_var = tk.StringVar(value=tr(lang, 77, "Select a topic on the left"))
        header_lbl = ttk.Label(right_frame, textvariable=self.header_var, font=("Sans", 13, "bold"))
        header_lbl.pack(anchor=tk.W, pady=(0, 6))

        text_frame = ttk.Frame(right_frame)
        text_frame.pack(fill=tk.BOTH, expand=True)

        self.text = tk.Text(
            text_frame,
            wrap=tk.WORD,
            font=("Courier", 10),
            padx=12,
            pady=10,
            bd=1,
            relief=tk.SOLID,
            state=tk.DISABLED,
        )
        text_scroll = ttk.Scrollbar(text_frame, orient=tk.VERTICAL, command=self.text.yview)
        self.text.configure(yscrollcommand=text_scroll.set)

        self.text.pack(side=tk.LEFT, fill=tk.BOTH, expand=True)
        text_scroll.pack(side=tk.RIGHT, fill=tk.Y)

        self.update_list()

    def update_list(self):
        q = self.search_var.get().lower().strip()
        self.listbox.delete(0, tk.END)
        self.filtered = []

        for title, body in self.topics:
            if not q or q in title.lower() or q in body.lower():
                self.filtered.append((title, body))
                self.listbox.insert(tk.END, " " + title)

        if self.filtered:
            self.listbox.selection_set(0)
            self.show_topic(0)

    def on_select(self, _event):
        sel = self.listbox.curselection()
        if sel:
            self.show_topic(sel[0])

    def show_topic(self, index):
        title, body = self.filtered[index]
        self.header_var.set(title)
        self.text.configure(state=tk.NORMAL)
        self.text.delete("1.0", tk.END)
        self.text.insert("1.0", body)
        self.text.configure(state=tk.DISABLED)

ELEMENTS_118 = [
    (1,"H","Hydrogen",1,1,"nonmetal"),(2,"He","Helium",1,18,"noble"),
    (3,"Li","Litium",2,1,"alkali"),(4,"Be","Beryllium",2,2,"alkaline"),
    (5,"B","Bor",2,13,"metalloid"),(6,"C","Karbon",2,14,"nonmetal"),
    (7,"N","Nitrogen",2,15,"nonmetal"),(8,"O","Oksygen",2,16,"nonmetal"),
    (9,"F","Fluor",2,17,"halogen"),(10,"Ne","Neon",2,18,"noble"),
    (11,"Na","Natrium",3,1,"alkali"),(12,"Mg","Magnesium",3,2,"alkaline"),
    (13,"Al","Aluminium",3,13,"post"),(14,"Si","Silisium",3,14,"metalloid"),
    (15,"P","Fosfor",3,15,"nonmetal"),(16,"S","Svovel",3,16,"nonmetal"),
    (17,"Cl","Klor",3,17,"halogen"),(18,"Ar","Argon",3,18,"noble"),
    (19,"K","Kalium",4,1,"alkali"),(20,"Ca","Kalsium",4,2,"alkaline"),
    (21,"Sc","Scandium",4,3,"trans"),(22,"Ti","Titan",4,4,"trans"),
    (23,"V","Vanadium",4,5,"trans"),(24,"Cr","Krom",4,6,"trans"),
    (25,"Mn","Mangan",4,7,"trans"),(26,"Fe","Jern",4,8,"trans"),
    (27,"Co","Kobolt",4,9,"trans"),(28,"Ni","Nikkel",4,10,"trans"),
    (29,"Cu","Kobber",4,11,"trans"),(30,"Zn","Sink",4,12,"trans"),
    (31,"Ga","Gallium",4,13,"post"),(32,"Ge","Germanium",4,14,"metalloid"),
    (33,"As","Arsen",4,15,"metalloid"),(34,"Se","Selen",4,16,"nonmetal"),
    (35,"Br","Brom",4,17,"halogen"),(36,"Kr","Krypton",4,18,"noble"),
    (37,"Rb","Rubidium",5,1,"alkali"),(38,"Sr","Strontium",5,2,"alkaline"),
    (39,"Y","Yttrium",5,3,"trans"),(40,"Zr","Zirkonium",5,4,"trans"),
    (41,"Nb","Niob",5,5,"trans"),(42,"Mo","Molybden",5,6,"trans"),
    (43,"Tc","Technetium",5,7,"trans"),(44,"Ru","Ruthenium",5,8,"trans"),
    (45,"Rh","Rhodium",5,9,"trans"),(46,"Pd","Palladium",5,10,"trans"),
    (47,"Ag","Solv",5,11,"trans"),(48,"Cd","Kadmium",5,12,"trans"),
    (49,"In","Indium",5,13,"post"),(50,"Sn","Tinn",5,14,"post"),
    (51,"Sb","Antimon",5,15,"metalloid"),(52,"Te","Tellur",5,16,"metalloid"),
    (53,"I","Jod",5,17,"halogen"),(54,"Xe","Xenon",5,18,"noble"),
    (55,"Cs","Cesium",6,1,"alkali"),(56,"Ba","Barium",6,2,"alkaline"),
    (57,"La","Lantan",9,4,"lanth"),(58,"Ce","Cerium",9,5,"lanth"),
    (59,"Pr","Praseodym",9,6,"lanth"),(60,"Nd","Neodym",9,7,"lanth"),
    (61,"Pm","Promethium",9,8,"lanth"),(62,"Sm","Samarium",9,9,"lanth"),
    (63,"Eu","Europium",9,10,"lanth"),(64,"Gd","Gadolinium",9,11,"lanth"),
    (65,"Tb","Terbium",9,12,"lanth"),(66,"Dy","Dysprosium",9,13,"lanth"),
    (67,"Ho","Holmium",9,14,"lanth"),(68,"Er","Erbium",9,15,"lanth"),
    (69,"Tm","Thulium",9,16,"lanth"),(70,"Yb","Ytterbium",9,17,"lanth"),
    (71,"Lu","Lutetium",9,18,"lanth"),
    (72,"Hf","Hafnium",6,4,"trans"),(73,"Ta","Tantal",6,5,"trans"),
    (74,"W","Wolfram",6,6,"trans"),(75,"Re","Rhenium",6,7,"trans"),
    (76,"Os","Osmium",6,8,"trans"),(77,"Ir","Iridium",6,9,"trans"),
    (78,"Pt","Platina",6,10,"trans"),(79,"Au","Gull",6,11,"trans"),
    (80,"Hg","Kvikksolv",6,12,"trans"),(81,"Tl","Thallium",6,13,"post"),
    (82,"Pb","Bly",6,14,"post"),(83,"Bi","Vismut",6,15,"post"),
    (84,"Po","Polonium",6,16,"metalloid"),(85,"At","Astat",6,17,"halogen"),
    (86,"Rn","Radon",6,18,"noble"),
    (87,"Fr","Francium",7,1,"alkali"),(88,"Ra","Radium",7,2,"alkaline"),
    (89,"Ac","Actinium",10,4,"actin"),(90,"Th","Thorium",10,5,"actin"),
    (91,"Pa","Protactinium",10,6,"actin"),(92,"U","Uran",10,7,"actin"),
    (93,"Np","Neptunium",10,8,"actin"),(94,"Pu","Plutonium",10,9,"actin"),
    (95,"Am","Americium",10,10,"actin"),(96,"Cm","Curium",10,11,"actin"),
    (97,"Bk","Berkelium",10,12,"actin"),(98,"Cf","Californium",10,13,"actin"),
    (99,"Es","Einsteinium",10,14,"actin"),(100,"Fm","Fermium",10,15,"actin"),
    (101,"Md","Mendelevium",10,16,"actin"),(102,"No","Nobelium",10,17,"actin"),
    (103,"Lr","Lawrencium",10,18,"actin"),
    (104,"Rf","Rutherfordium",7,4,"trans"),(105,"Db","Dubnium",7,5,"trans"),
    (106,"Sg","Seaborgium",7,6,"trans"),(107,"Bh","Bohrium",7,7,"trans"),
    (108,"Hs","Hassium",7,8,"trans"),(109,"Mt","Meitnerium",7,9,"trans"),
    (110,"Ds","Darmstadtium",7,10,"trans"),(111,"Rg","Roentgenium",7,11,"trans"),
    (112,"Cn","Copernicium",7,12,"trans"),(113,"Nh","Nihonium",7,13,"post"),
    (114,"Fl","Flerovium",7,14,"post"),(115,"Mc","Moscovium",7,15,"post"),
    (116,"Lv","Livermorium",7,16,"post"),(117,"Ts","Tenness",7,17,"halogen"),
    (118,"Og","Oganesson",7,18,"noble"),
]

CAT_COLORS = {
    "alkali": "#f87171", "alkaline": "#fb923c", "trans": "#facc15",
    "post": "#4ade80", "metalloid": "#2dd4bf", "nonmetal": "#60a5fa",
    "halogen": "#818cf8", "noble": "#c084fc", "lanth": "#f472b6", "actin": "#fb7185"
}

def run_periodic_table(lang):
    root = tk.Tk()
    root.title(tr(lang, 79, "Periodic Table - Select element for 3D view"))
    root.configure(bg="#141820")
    root.attributes("-topmost", True)

    selected_z = [0]
    prompt = tr(lang, 80, "Click an element to open 3D atom and 3D nucleus view")
    info_var = tk.StringVar(value=prompt)

    top_lbl = tk.Label(root, textvariable=info_var, bg="#141820", fg="#e2e8f0", font=("Sans", 11, "bold"))
    top_lbl.pack(pady=(10, 6))

    grid = tk.Frame(root, bg="#141820")
    grid.pack(padx=10, pady=(0, 10))

    def choose(z):
        selected_z[0] = z
        root.destroy()

    for z, sym, name, r, c, cat in ELEMENTS_118:
        btn = tk.Button(
            grid,
            text=f"{z}\n{sym}",
            width=4,
            height=2,
            bg=CAT_COLORS.get(cat, "#94a3b8"),
            fg="#0f172a",
            activebackground="#ffffff",
            font=("Sans", 8, "bold"),
            relief=tk.RAISED,
            bd=1,
            command=lambda zz=z: choose(zz),
        )
        btn.grid(row=r, column=c, padx=1, pady=1)
        btn.bind("<Enter>", lambda _e, zz=z, ss=sym, nn=name: info_var.set(f"Z = {zz}: {nn} ({ss})"))

    tk.Label(grid, text="57-71", bg="#141820", fg="#94a3b8", font=("Sans", 8)).grid(row=6, column=3)
    tk.Label(grid, text="89-103", bg="#141820", fg="#94a3b8", font=("Sans", 8)).grid(row=7, column=3)
    tk.Label(grid, text="", bg="#141820").grid(row=8, column=1)

    root.mainloop()
    if selected_z[0] > 0:
        print(selected_z[0])


def run_fetch_pdb_dialog(lang):
    import urllib.request
    from tkinter import simpledialog, messagebox
    root = tk.Tk()
    root.withdraw()
    root.attributes("-topmost", True)
    pdb_id = simpledialog.askstring(
        tr(lang, 94, "Fetch PDB ID..."),
        tr(lang, 95, "Enter 4-character PDB ID (e.g. 4HHB, 4V5D, 1DWN):"),
        parent=root,
    )
    if not pdb_id:
        root.destroy()
        return

    clean = "".join(ch for ch in pdb_id.strip().upper() if ch.isalnum())[:8]
    if len(clean) < 4:
        root.destroy()
        return

    mol_dir = os.path.join(BASE_DIR, "Molecules")
    os.makedirs(mol_dir, exist_ok=True)
    out_file = os.path.join(mol_dir, f"{clean}.cif")

    s = chr(47)
    url = "https:" + s + s + "files.rcsb.org" + s + "download" + s + f"{clean}.cif"

    try:
        req = urllib.request.Request(url, headers={"User-Agent": "RasMol-SDL2/2.6"})
        with urllib.request.urlopen(req, timeout=30) as resp, open(out_file, "wb") as out:
            out.write(resp.read())
        root.destroy()
        print(f"Molecules/{clean}.cif")
    except Exception as exc:
        if os.path.exists(out_file):
            os.remove(out_file)
        messagebox.showerror(tr(lang, 94, "Fetch PDB ID..."), f"{tr(lang, 97, 'Failed to download PDB ID')}: {clean}\n{exc}", parent=root)
        root.destroy()


def run_reaction_builder(lang):
    from tkinter import ttk
    root = tk.Tk()
    root.title(tr(lang, 104, "3D Chemical Reaction Simulator"))
    root.geometry("680x440")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    selected = []
    eq_var = tk.StringVar(value="2H + O -> H2O")

    def sync_entry():
        if not selected:
            return
        from collections import Counter
        counts = Counter(selected)
        parts = [f"{cnt if cnt > 1 else ''}{sym}" for sym, cnt in counts.items()]
        eq_var.set(" + ".join(parts))

    def add_atom(sym):
        if len(selected) < 12:
            selected.append(sym)
            sync_entry()

    def clear_atoms():
        selected.clear()
        eq_var.set("")

    def submit():
        val = eq_var.get().strip()
        if val:
            print(val)
        root.destroy()

    tk.Label(
        root,
        text=tr(lang, 105, "Enter chemical equation or pick atoms from Periodic Table:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 6), padx=16, anchor="w")

    entry_frame = tk.Frame(root, bg="#0f172a")
    entry_frame.pack(fill="x", padx=16, pady=4)

    ent = tk.Entry(entry_frame, textvariable=eq_var, font=("Monospace", 13, "bold"),
                   bg="#1e293b", fg="#38bdf8", insertbackground="#ffffff")
    ent.pack(side="left", fill="x", expand=True, ipady=6)
    ent.bind("<Return>", lambda e: submit())

    tk.Button(entry_frame, text=tr(lang, 107, "Clear"), command=clear_atoms,
              bg="#334155", fg="#f8fafc", padx=10).pack(side="left", padx=(8, 0), ipady=4)

    # Ferdige reaksjonseksempler
    preset_frame = tk.Frame(root, bg="#0f172a")
    preset_frame.pack(fill="x", padx=16, pady=(8, 6))
    tk.Label(preset_frame, text=tr(lang, 114, "Presets:"), bg="#0f172a", fg="#94a3b8").pack(side="left")

    presets = [
        ("H2O (Water)", "2H + O -> H2O"),
        ("NaCl (Ionic)", "Na + Cl -> NaCl"),
        ("CO2 (Linear)", "C + 2O -> CO2"),
        ("NH3 (Ammonia)", "N + 3H -> NH3"),
        ("CH4 (Methane)", "C + 4H -> CH4"),
        ("HCl", "H + Cl -> HCl"),
        ("MgO", "Mg + O -> MgO"),
        ("O2", "2O -> O2"),
    ]
    for label, formula in presets:
        tk.Button(
            preset_frame, text=label,
            command=lambda f=formula: (selected.clear(), eq_var.set(f)),
            bg="#1e293b", fg="#e2e8f0", relief="flat", padx=6, pady=2
        ).pack(side="left", padx=3)

    # Klikkbart mini-periodesystem for a bygge reaksjoner fra bunnen av
    tk.Label(root, text=tr(lang, 113, "Click elements to add atoms:"),
             bg="#0f172a", fg="#94a3b8").pack(padx=16, pady=(8, 4), anchor="w")

    grid_frame = tk.Frame(root, bg="#0f172a")
    grid_frame.pack(padx=16, pady=4, fill="both", expand=True)

    elems = [
        ("H", 0, 0, "#3b82f6"), ("He", 0, 11, "#64748b"),
        ("Li", 1, 0, "#8b5cf6"), ("Be", 1, 1, "#a855f7"), ("B", 1, 6, "#14b8a6"),
        ("C", 1, 7, "#10b981"), ("N", 1, 8, "#2563eb"), ("O", 1, 9, "#ef4444"),
        ("F", 1, 10, "#22c55e"), ("Ne", 1, 11, "#64748b"),
        ("Na", 2, 0, "#8b5cf6"), ("Mg", 2, 1, "#a855f7"), ("Al", 2, 6, "#06b6d4"),
        ("Si", 2, 7, "#14b8a6"), ("P", 2, 8, "#f97316"), ("S", 2, 9, "#eab308"),
        ("Cl", 2, 10, "#22c55e"), ("K", 3, 0, "#8b5cf6"), ("Ca", 3, 1, "#a855f7"),
        ("Fe", 3, 4, "#d97706"), ("Cu", 3, 5, "#d97706"), ("Zn", 3, 6, "#06b6d4"),
        ("Br", 3, 10, "#b91c1c"), ("I", 4, 10, "#7e22ce"),
    ]
    for sym, r, c, col in elems:
        tk.Button(
            grid_frame, text=sym, width=4, bg=col, fg="#ffffff",
            font=("Sans", 10, "bold"), command=lambda s=sym: add_atom(s)
        ).grid(row=r, column=c, padx=2, pady=2)

    tk.Button(
        root, text=tr(lang, 106, "Start 3D Reaction"), command=submit,
        bg="#0284c7", fg="#ffffff", font=("Sans", 12, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=14)

    root.mainloop()


def run_enzyme_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 117, "3D Enzyme Catalysis Simulator"))
    root.geometry("540x360")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="current")

    tk.Label(
        root,
        text=tr(lang, 118, "Choose an enzyme model or use loaded PDB/CIF enzyme:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        (tr(lang, 125, "Use loaded PDB/CIF enzyme (auto active site)"), "current"),
        (tr(lang, 126, "Sucrase (Hydrolysis: disaccharide + H2O)"), "sucrase"),
        (tr(lang, 127, "Carbonic Anhydrase (Zn2+: CO2 + H2O -> HCO3-)"), "carbonic"),
        (tr(lang, 128, "Catalase (Fe-heme: 2 H2O2 -> 2 H2O + O2)"), "catalase"),
        ("Synthase (Condensation: A + B -> A-B + H2O)", "synthase"),
        (tr(lang, 124, "Competitive Inhibitor blocking active site"), "inhibitor"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=4)

    custom_var = tk.StringVar(value="")
    cf = tk.Frame(root, bg="#0f172a")
    cf.pack(fill="x", padx=24, pady=(8, 2))
    tk.Label(cf, text="Or enter custom molecule (e.g. H2O, NH3, BF3, CO2, CCl4):",
             bg="#0f172a", fg="#94a3b8", font=("Sans", 9)).pack(anchor="w")
    tk.Entry(cf, textvariable=custom_var, bg="#1e293b", fg="#38bdf8",
             insertbackground="#ffffff", font=("Monospace", 10)).pack(fill="x", pady=3)

    def submit():
        val = custom_var.get().strip()
        print(val if val else choice_var.get())
        root.destroy()

    tk.Button(
        root, text=tr(lang, 119, "Start 3D Enzyme Simulation"), command=submit,
        bg="#d97706", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=16)

    root.mainloop()


def run_orbital_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 142, "3D Orbital & Hybridization Simulator"))
    root.geometry("560x375")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="sp3")

    tk.Label(
        root,
        text=tr(lang, 143, "Choose hybridization or molecule:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        ("sp3 — Methane (CH4, Tetrahedral 109.5 deg, 4 sigma)", "sp3"),
        ("sp2 — Ethene (C2H4, Trigonal Planar 120 deg, 5 sigma + 1 pi)", "sp2"),
        ("sp — Ethyne (C2H2, Linear 180 deg, 3 sigma + 2 pi)", "sp"),
        ("Aromatic Ring — Benzene (C6H6, Delocalized Pi Cloud)", "benzene"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=5)

    custom_var = tk.StringVar(value="")
    cf = tk.Frame(root, bg="#0f172a")
    cf.pack(fill="x", padx=24, pady=(8, 2))
    tk.Label(cf, text="Or enter any chemical formula (e.g. CH3COOH, C2H4, NH3, CH3NH2, HCl):",
             bg="#0f172a", fg="#94a3b8", font=("Sans", 9)).pack(anchor="w")
    tk.Entry(cf, textvariable=custom_var, bg="#1e293b", fg="#38bdf8",
             insertbackground="#ffffff", font=("Monospace", 10)).pack(fill="x", pady=3)

    def submit():
        val = custom_var.get().strip()
        print(val if val else choice_var.get())
        root.destroy()

    tk.Button(
        root, text=tr(lang, 144, "Start 3D Orbital View"), command=submit,
        bg="#10b981", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=16)

    root.mainloop()


def run_electro_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 163, "3D Electrochemistry & Redox Cell Simulator"))
    root.geometry("580x415")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="daniell")

    tk.Label(
        root,
        text=tr(lang, 164, "Choose electrochemical cell:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        ("Galvanic Cell (Daniell): Zn(s) + Cu2+(aq) -> Zn2+(aq) + Cu(s) [+1.10 V]", "daniell"),
        ("Water Electrolysis: 2 H2O(l) -> 2 H2(g) + O2(g) [External DC > 1.23 V]", "electrolysis"),
        ("Lithium-Ion Battery (Discharge): LiC6 + CoO2 -> C6 + LiCoO2 [3.70 V]", "liion"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=6)

    el_custom = tk.StringVar(value="")
    ecf = tk.Frame(root, bg="#0f172a")
    ecf.pack(fill="x", padx=24, pady=(6, 2))
    tk.Label(ecf, text="Or enter custom redox cell (e.g. Mg | Mg2+ || Ag+ | Ag  or  Fe Cu):",
             bg="#0f172a", fg="#94a3b8", font=("Sans", 9)).pack(anchor="w")
    tk.Entry(ecf, textvariable=el_custom, bg="#1e293b", fg="#facc15",
             insertbackground="#ffffff", font=("Monospace", 10)).pack(fill="x", pady=3)

    def submit():
        val = el_custom.get().strip()
        print(val if val else choice_var.get())
        root.destroy()

    tk.Button(
        root, text=tr(lang, 165, "Start 3D Electrochemistry"), command=submit,
        bg="#eab308", fg="#0f172a", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=16)

    root.mainloop()


def run_crystal_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 174, "3D Crystal Lattice & Unit Cell Simulator"))
    root.geometry("580x375")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="nacl")

    tk.Label(
        root,
        text=tr(lang, 175, "Choose crystal structure:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        ("Ionic Crystal — Sodium Chloride (NaCl, FCC 6:6 Coordination)", "nacl"),
        ("Covalent Network — Diamond (sp3 Tetrahedral Carbon, 109.5 deg)", "diamond"),
        ("Layered Crystal — Graphite (sp2 Hexagonal Sheets + Pi Electrons)", "graphite"),
        ("Molecular Crystal — Hexagonal Ice Ih (Open H-Bonded H2O Lattice)", "ice"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=5)

    cr_custom = tk.StringVar(value="")
    ccf = tk.Frame(root, bg="#0f172a")
    ccf.pack(fill="x", padx=24, pady=(6, 2))
    tk.Label(ccf, text="Or enter custom crystal (e.g. KBr, MgO, LiF, Si, Ge):",
             bg="#0f172a", fg="#94a3b8", font=("Sans", 9)).pack(anchor="w")
    tk.Entry(ccf, textvariable=cr_custom, bg="#1e293b", fg="#38bdf8",
             insertbackground="#ffffff", font=("Monospace", 10)).pack(fill="x", pady=3)

    def submit():
        val = cr_custom.get().strip()
        print(val if val else choice_var.get())
        root.destroy()

    tk.Button(
        root, text=tr(lang, 176, "Start 3D Crystal Lattice"), command=submit,
        bg="#0284c7", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=16)

    root.mainloop()


def run_predict_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 184, "Dynamic Chemical Reaction Predictor"))
    root.geometry("580x310")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    tk.Label(
        root,
        text=tr(lang, 185, "Enter reactants only (without -> arrow):"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 6), padx=16, anchor="w")

    inp_var = tk.StringVar(value="Na + Cl")
    entry = tk.Entry(root, textvariable=inp_var, bg="#1e293b", fg="#38bdf8",
                     insertbackground="#ffffff", font=("Monospace", 12, "bold"))
    entry.pack(fill="x", padx=16, pady=6)
    entry.focus_set()

    examples = [
        ("Na + Cl  (Metal + Halogen -> Ionic synthesis)", "Na + Cl"),
        ("CH4 + O2  (Hydrocarbon combustion)", "CH4 + O2"),
        ("Zn + HCl  (Metal + Acid single displacement)", "Zn + HCl"),
        ("Au + HCl  (Noble metal test -> Non-spontaneous)", "Au + HCl"),
        ("He + O2   (Noble gas test -> Inert)", "He + O2"),
    ]

    for lbl, ex in examples:
        tk.Button(
            root, text=lbl, anchor="w", command=lambda v=ex: inp_var.set(v),
            bg="#1e293b", fg="#cbd5e1", relief="flat", font=("Sans", 9), padx=10, pady=2
        ).pack(fill="x", padx=24, pady=2)

    def submit():
        val = inp_var.get().strip()
        if val:
            print(val)
        root.destroy()

    tk.Button(
        root, text=tr(lang, 186, "Predict & Simulate in 3D"), command=submit,
        bg="#10b981", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=12)

    root.mainloop()


def run_titration_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 217, "3D Acid-Base Titration Lab & pH Curve"))
    root.geometry("580x415")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="hcl")

    tk.Label(
        root,
        text=tr(lang, 218, "Choose acid-base system (or enter custom):"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        ("Strong Acid + Strong Base: HCl + NaOH (Eq. pH 7.00)", "hcl"),
        ("Weak Acid + Strong Base: CH3COOH + NaOH (Buffer pKa 4.76, Eq. pH 8.72)", "ch3cooh"),
        ("Diprotic Acid + Strong Base: H2SO4 + NaOH (Veq = 50.0 mL)", "h2so4"),
        ("Weak Base + Strong Acid: NH3 + HCl (Buffer pKb 4.75, Eq. pH 5.28)", "nh3"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=4)

    custom_var = tk.StringVar(value="")
    cf = tk.Frame(root, bg="#0f172a")
    cf.pack(fill="x", padx=24, pady=(6, 2))
    tk.Label(cf, text="Or enter custom equation (e.g. HNO3 + KOH):",
             bg="#0f172a", fg="#94a3b8", font=("Sans", 9)).pack(anchor="w")
    tk.Entry(cf, textvariable=custom_var, bg="#1e293b", fg="#ec4899",
             insertbackground="#ffffff", font=("Monospace", 10)).pack(fill="x", pady=3)

    def submit():
        val = custom_var.get().strip()
        print(val if val else choice_var.get())
        root.destroy()

    tk.Button(
        root, text=tr(lang, 219, "Start 3D Titration"), command=submit,
        bg="#ec4899", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=12)

    root.mainloop()


def run_ir_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 229, "3D IR Spectroscopy & Molecular Vibrations"))
    root.geometry("580x415")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="h2o")

    tk.Label(
        root,
        text=tr(lang, 230, "Choose molecule for IR vibrational analysis:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        ("Water (H2O) - Symmetric/Asymmetric O-H Stretch & Bending", "h2o"),
        ("Carbon Dioxide (CO2) - IR-Active vs IR-Inactive Modes", "co2"),
        ("Ethanol (CH3CH2OH) - Broad O-H Stretch (3350 cm-1) & C-O", "ethanol"),
        ("Acetone (CH3COCH3) - Sharp C=O Carbonyl Peak (1715 cm-1)", "acetone"),
        (tr(lang, 238, "Loaded Molecule (PDB Functional Groups)"), "pdb"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=4)

    custom_var = tk.StringVar(value="")
    cf = tk.Frame(root, bg="#0f172a")
    cf.pack(fill="x", padx=24, pady=(8, 2))
    tk.Label(cf, text="Or enter any chemical formula (e.g. CH3COOH, C2H4, NH3, CH3NH2, HCl):",
             bg="#0f172a", fg="#94a3b8", font=("Sans", 9)).pack(anchor="w")
    entry = tk.Entry(cf, textvariable=custom_var, bg="#1e293b", fg="#38bdf8",
                     insertbackground="#ffffff", font=("Monospace", 10))
    entry.pack(fill="x", pady=3)
    entry.bind("<Return>", lambda e: submit())

    def submit():
        val = custom_var.get().strip()
        print(val if val else choice_var.get())
        root.destroy()

    tk.Button(
        root, text=tr(lang, 231, "Start 3D IR Spectroscopy"), command=submit,
        bg="#0284c7", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=14)

    root.mainloop()


def run_nmr_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 251, "3D NMR Spectroscopy & Chemical Shift (ppm)"))
    root.geometry("600x420")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="ethanol")

    tk.Label(
        root,
        text=tr(lang, 252, "Choose molecule for 1H / 13C NMR analysis:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        ("Ethanol (CH3CH2OH) - Quartet (2H), Singlet (1H), Triplet (3H)", "ethanol"),
        ("Ethyl Acetate (CH3COOCH2CH3) - Quartet, Singlet & Triplet", "ethyl_acetate"),
        ("Bromoethane (CH3CH2Br) - Inductive Deshielding", "bromoethane"),
        ("Benzene (C6H6) - Aromatic Ring Current (7.34 ppm Singlet)", "benzene"),
        (tr(lang, 259, "Loaded Molecule (PDB 1H/13C Environments)"), "pdb"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=4)

    custom_var = tk.StringVar(value="")
    cf = tk.Frame(root, bg="#0f172a")
    cf.pack(fill="x", padx=24, pady=(8, 2))
    tk.Label(cf, text=tr(lang, 260, "Or enter any chemical formula (e.g. CH3COOH, CH3CH2Cl, C6H5CH3, CH3CHO):"),
             bg="#0f172a", fg="#94a3b8", font=("Sans", 9)).pack(anchor="w")
    entry = tk.Entry(cf, textvariable=custom_var, bg="#1e293b", fg="#38bdf8",
                     insertbackground="#ffffff", font=("Monospace", 10))
    entry.pack(fill="x", pady=3)

    def submit():
        val = custom_var.get().strip()
        print(val if val else choice_var.get())
        root.destroy()

    entry.bind("<Return>", lambda e: submit())

    tk.Button(
        root, text=tr(lang, 253, "Start 3D NMR Spectroscopy"), command=submit,
        bg="#059669", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=14)

    root.mainloop()


def run_ms_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 263, "3D Mass Spectrometry (70 eV EI-MS) & Bond Cleavage"))
    root.geometry("600x420")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="ethanol")

    tk.Label(
        root,
        text=tr(lang, 264, "Choose molecule for mass spectrometric fragmentation:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        ("Ethanol (C2H5OH, M=46) - Oxocarbenium Base Peak (m/z 31)", "ethanol"),
        ("Toluene (C7H8, M=92) - Tropylium Cation Base Peak (m/z 91)", "toluene"),
        ("Acetone (CH3COCH3, M=58) - Acylium Ion Base Peak (m/z 43)", "acetone"),
        ("Pentane (C5H12, M=72) - Alkane Chain Cleavage (m/z 43, 29)", "pentane"),
        (tr(lang, 270, "Loaded Molecule (PDB Peptide/Ligand MS Profile)"), "pdb"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=4)

    custom_var = tk.StringVar(value="")
    cf = tk.Frame(root, bg="#0f172a")
    cf.pack(fill="x", padx=24, pady=(8, 2))
    tk.Label(cf, text=tr(lang, 271, "Or enter any chemical formula (e.g. CH3COOH, C4H10, CH3CH2Cl, C6H6):"),
             bg="#0f172a", fg="#94a3b8", font=("Sans", 9)).pack(anchor="w")
    entry = tk.Entry(cf, textvariable=custom_var, bg="#1e293b", fg="#38bdf8",
                     insertbackground="#ffffff", font=("Monospace", 10))
    entry.pack(fill="x", pady=3)

    def submit():
        val = custom_var.get().strip()
        print(val if val else choice_var.get())
        root.destroy()

    entry.bind("<Return>", lambda e: submit())

    tk.Button(
        root, text=tr(lang, 265, "Start 3D Mass Spectrometry"), command=submit,
        bg="#d97706", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=14)

    root.mainloop()


def run_conform_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 274, "3D Conformational Analysis: Torsion Angle & Ring-Flip"))
    root.geometry("610x420")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="butane")

    tk.Label(
        root,
        text=tr(lang, 275, "Choose molecule for conformational analysis:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        ("Butane (CH3-CH2-CH2-CH3) - Anti, Gauche & Syn-Periplanar", "butane"),
        ("Ethane (CH3-CH3) - Staggered vs Eclipsed (12.1 kJ/mol)", "ethane"),
        ("1,2-Dichloroethane (ClCH2-CH2Cl) - Steric & Dipole Barrier", "dichloroethane"),
        (tr(lang, 282, "Cyclohexane (C6H12) - Chair <-> Twist-Boat <-> Flipped Chair"), "cyclohexane"),
        (tr(lang, 283, "Methylcyclohexane - Axial vs Equatorial (1,3-Diaxial Strain)"), "methylcyclohexane"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=4)

    custom_var = tk.StringVar(value="")
    cf = tk.Frame(root, bg="#0f172a")
    cf.pack(fill="x", padx=24, pady=(8, 2))
    tk.Label(cf, text=tr(lang, 284, "Or enter custom C-C substituted chain (e.g. C2H4Cl2, C4H10, C3H8, C2H6):"),
             bg="#0f172a", fg="#94a3b8", font=("Sans", 9)).pack(anchor="w")
    entry = tk.Entry(cf, textvariable=custom_var, bg="#1e293b", fg="#38bdf8",
                     insertbackground="#ffffff", font=("Monospace", 10))
    entry.pack(fill="x", pady=3)

    def submit():
        val = custom_var.get().strip()
        print(val if val else choice_var.get())
        root.destroy()

    entry.bind("<Return>", lambda e: submit())

    tk.Button(
        root, text=tr(lang, 276, "Start 3D Conformational Analysis"), command=submit,
        bg="#0284c7", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=14)

    root.mainloop()


def run_phase_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 286, "3D Phase Diagram (P/T) & Molecular Motion"))
    root.geometry("610x340")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="h2o")

    tk.Label(
        root,
        text=tr(lang, 287, "Choose substance for 3D phase diagram & state transitions:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        (tr(lang, 294, "Water (H2O) - Triple Point (0.01 C, 0.006 atm) & Negative Melting Slope"), "h2o"),
        (tr(lang, 295, "Carbon Dioxide (CO2) - Sublimes at 1 atm, Liquid above 5.1 atm"), "co2"),
        (tr(lang, 296, "Nitrogen (N2) - Cryogenic Boiling (-195.8 C) & Critical Point"), "n2"),
        (tr(lang, 297, "Ethanol (C2H5OH) - Volatile Liquid (Boiling Point 78.4 C)"), "ethanol"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=5)

    def submit():
        print(choice_var.get())
        root.destroy()

    tk.Button(
        root, text=tr(lang, 288, "Start 3D Phase Diagram"), command=submit,
        bg="#0284c7", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=16)

    root.mainloop()


def run_decay_builder(lang):
    root = tk.Tk()
    root.title(tr(lang, 299, "3D Radioactive Decay (alpha, beta-, beta+, gamma) & Half-Life"))
    root.geometry("620x360")
    root.configure(bg="#0f172a")
    root.attributes("-topmost", True)

    choice_var = tk.StringVar(value="u238")

    tk.Label(
        root,
        text=tr(lang, 300, "Choose radioactive isotope and decay mode:"),
        bg="#0f172a", fg="#f8fafc", font=("Sans", 11, "bold")
    ).pack(pady=(14, 8), padx=16, anchor="w")

    options = [
        (tr(lang, 302, "Uranium-238 (238U -> 234Th + alpha) - Alpha Decay (T1/2 = 4.47 Gyr)"), "u238"),
        (tr(lang, 303, "Carbon-14 (14C -> 14N + beta-) - Beta-Minus & Radiocarbon Dating (T1/2 = 5730 yr)"), "c14"),
        (tr(lang, 304, "Fluorine-18 (18F -> 18O + beta+) - Positron Emission / PET Scan (T1/2 = 109.8 min)"), "f18"),
        (tr(lang, 305, "Technetium-99m (99mTc -> 99Tc + gamma) - Gamma Emission (T1/2 = 6.01 hr)"), "tc99m"),
        (tr(lang, 306, "Iodine-131 (131I -> 131Xe + beta- + gamma) - Medical Isotope (T1/2 = 8.02 days)"), "i131"),
    ]

    for label, val in options:
        tk.Radiobutton(
            root, text=label, variable=choice_var, value=val,
            bg="#0f172a", fg="#e2e8f0", selectcolor="#1e293b",
            activebackground="#0f172a", activeforeground="#38bdf8",
            font=("Sans", 10)
        ).pack(anchor="w", padx=24, pady=4)

    def submit():
        print(choice_var.get())
        root.destroy()

    tk.Button(
        root, text=tr(lang, 301, "Start 3D Radioactive Decay"), command=submit,
        bg="#dc2626", fg="#ffffff", font=("Sans", 11, "bold"), pady=8
    ).pack(fill="x", padx=16, pady=16)

    root.mainloop()

if __name__ == "__main__":
    lang_file = "english.lang"
    if "--lang" in sys.argv:
        idx = sys.argv.index("--lang")
        if idx + 1 < len(sys.argv):
            lang_file = sys.argv[idx + 1]

    lang_dict = load_lang_dict(lang_file)

    if "--open-pdb" in sys.argv:
        run_file_dialog(lang_dict)
    elif "--fetch-pdb" in sys.argv:
        run_fetch_pdb_dialog(lang_dict)
    elif "--periodic-table" in sys.argv:
        run_periodic_table(lang_dict)
    elif "--reaction-builder" in sys.argv:
        run_reaction_builder(lang_dict)
    elif "--enzyme-builder" in sys.argv:
        run_enzyme_builder(lang_dict)
    elif "--orbital-builder" in sys.argv:
        run_orbital_builder(lang_dict)
    elif "--electro-builder" in sys.argv:
        run_electro_builder(lang_dict)
    elif "--crystal-builder" in sys.argv:
        run_crystal_builder(lang_dict)
    elif "--predict-builder" in sys.argv:
        run_predict_builder(lang_dict)
    elif "--titration-builder" in sys.argv:
        run_titration_builder(lang_dict)
    elif "--ir-builder" in sys.argv:
        run_ir_builder(lang_dict)
    elif "--nmr-builder" in sys.argv:
        run_nmr_builder(lang_dict)
    elif "--ms-builder" in sys.argv:
        run_ms_builder(lang_dict)
    elif "--conform-builder" in sys.argv:
        run_conform_builder(lang_dict)
    elif "--phase-builder" in sys.argv:
        run_phase_builder(lang_dict)
    elif "--decay-builder" in sys.argv:
        run_decay_builder(lang_dict)
    else:
        topics = parse_rasmol_hlp(find_help_file(), lang_dict)
        root = tk.Tk()
        RasMolHelpApp(root, topics, lang_dict)
        root.mainloop()
