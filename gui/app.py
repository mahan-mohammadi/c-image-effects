#!/usr/bin/env python3
"""Modern dark-theme Tkinter + ttk GUI for c-image-effects.

Shares the existing C binary backend (`build/image-effects` or `image-effects`
on PATH) with zero filter duplication.
"""

from __future__ import annotations

import argparse
import atexit
import os
import re
import shutil
import subprocess
import tempfile
import threading
import time
import tkinter as tk
from dataclasses import dataclass
from pathlib import Path
from tkinter import filedialog, messagebox, ttk
from typing import Dict, List, Optional, Tuple

try:
    from PIL import Image, ImageTk
except ImportError as exc:  # pragma: no cover
    raise SystemExit(
        "Pillow is required for the GUI. Install it with: pip install pillow"
    ) from exc

# ---------------------------------------------------------------------------
# Theme palette (Catppuccin / Tokyo Night inspired dark theme)
# ---------------------------------------------------------------------------
BG = "#1e1e2e"
SURFACE = "#252536"
CARD = "#2e2e42"
CARD_ALT = "#35354d"
BORDER = "#3f3f5a"
ACCENT = "#7aa2f7"
ACCENT_HOVER = "#89b4fa"
ACCENT_DARK = "#1a2238"
SUCCESS = "#9ece6a"
WARNING = "#e0af68"
ERROR = "#f7768e"
TEXT = "#cdd6f4"
MUTED = "#8c92ac"

PREVIEW_MAX_WIDTH = 420
SUPPORTED_IMAGE_TYPES = [
    ("Image files", "*.png *.jpg *.jpeg *.bmp *.tga *.ppm *.pgm *.gif *.webp *.tiff *.tif"),
    ("PNG images", "*.png"),
    ("JPEG images", "*.jpg *.jpeg"),
    ("PPM/PGM images", "*.ppm *.pgm"),
    ("All files", "*.*"),
]

FILTER_LINE_RE = re.compile(
    r"^\s*([a-zA-Z0-9_.-]+)\s+\[([^\]]+?)\s*\]\s*(.*)$"
)


@dataclass(frozen=True)
class FilterInfo:
    name: str
    category: str
    description: str


def _resample_lanczos() -> int:
    """Return the Pillow LANCZOS resampling constant across Pillow versions."""
    if hasattr(Image, "Resampling"):
        return Image.Resampling.LANCZOS
    return Image.LANCZOS  # type: ignore[attr-defined]


def find_backend_binary() -> Optional[str]:
    """Locate the c-image-effects binary in build/ or on PATH."""
    repo_root = Path(__file__).resolve().parent.parent
    candidates = [
        repo_root / "build" / "image-effects",
        Path.cwd() / "build" / "image-effects",
    ]
    for candidate in candidates:
        if candidate.is_file() and os.access(candidate, os.X_OK):
            return str(candidate)

    on_path = shutil.which("image-effects")
    if on_path:
        return on_path
    return None


def load_filters_from_binary(binary: str) -> Tuple[List[FilterInfo], Optional[str]]:
    """Query `image-effects --list` and parse available filters."""
    try:
        proc = subprocess.run(
            [binary, "--list"],
            capture_output=True,
            text=True,
            timeout=10,
            check=False,
        )
    except OSError as exc:
        return [], f"Failed to execute backend binary: {exc}"
    except subprocess.TimeoutExpired:
        return [], "Timed out querying filter list from backend binary."

    if proc.returncode != 0:
        msg = (proc.stderr or proc.stdout or "").strip()
        return [], msg or f"Backend exited with code {proc.returncode}."

    filters: List[FilterInfo] = []
    for line in proc.stdout.splitlines():
        match = FILTER_LINE_RE.match(line)
        if match:
            filters.append(
                FilterInfo(
                    name=match.group(1).strip(),
                    category=match.group(2).strip(),
                    description=match.group(3).strip(),
                )
            )
    if not filters:
        return [], "No filters found in `image-effects --list` output."
    return filters, None


class ImageEffectsApp:
    """Main application controller and Tkinter UI."""

    def __init__(
        self,
        root: tk.Tk,
        initial_image: Optional[str] = None,
        initial_filter: Optional[str] = None,
    ) -> None:
        self.root = root
        self.root.title("c-image-effects")
        self.root.geometry("1280x780")
        self.root.minsize(960, 620)
        self.root.configure(bg=BG)

        self._temp_dir = tempfile.TemporaryDirectory(prefix="c_image_effects_gui_")
        atexit.register(self._cleanup_temp)

        self.binary: Optional[str] = find_backend_binary()
        self.filters: List[FilterInfo] = []
        self.filtered_filters: List[FilterInfo] = []
        self.filter_by_name: Dict[str, FilterInfo] = {}

        # Image state
        self.image_path: Optional[str] = None
        self.image_mtime: float = 0.0
        self.original_pil: Optional[Image.Image] = None
        self.preview_input_path: Optional[str] = None
        self.preview_size: Tuple[int, int] = (0, 0)
        self.current_output_pil: Optional[Image.Image] = None
        self.current_output_path: Optional[str] = None
        self.current_output_is_full: bool = False
        self.selected_filter: Optional[str] = None

        # PhotoImage references (kept alive to prevent GC)
        self._orig_photo: Optional[ImageTk.PhotoImage] = None
        self._out_photo: Optional[ImageTk.PhotoImage] = None

        # In-memory preview cache: (image_path, mtime, filter_name, preview_size) -> Image
        self._preview_cache: Dict[
            Tuple[str, float, str, Tuple[int, int]], Image.Image
        ] = {}

        # Thread coordination
        self._request_id = 0
        self._busy = False
        self._job_start_time = 0.0

        # Tk variables
        self.search_var = tk.StringVar()
        self.category_var = tk.StringVar(value="All Categories")
        self.status_var = tk.StringVar(value="Ready.")
        self.filter_desc_var = tk.StringVar(
            value="Select a filter from the sidebar to preview."
        )
        self.image_info_var = tk.StringVar(value="No image loaded")

        self._configure_styles()
        self._build_layout()
        self._bind_events()

        self._init_backend()

        if initial_image:
            self.root.after(50, lambda: self.load_image(initial_image, initial_filter))
        elif initial_filter and initial_filter in self.filter_by_name:
            self._select_filter_in_list(initial_filter)

    # ------------------------------------------------------------------
    # Styling & UI construction
    # ------------------------------------------------------------------
    def _configure_styles(self) -> None:
        style = ttk.Style(self.root)
        try:
            style.theme_use("clam")
        except tk.TclError:
            pass

        style.configure(".", background=BG, foreground=TEXT, fieldbackground=CARD)
        style.configure("TFrame", background=BG)
        style.configure("Surface.TFrame", background=SURFACE)
        style.configure("Card.TFrame", background=CARD)

        style.configure("TLabel", background=BG, foreground=TEXT, font=("Sans", 10))
        style.configure("Surface.TLabel", background=SURFACE, foreground=TEXT)
        style.configure(
            "Muted.TLabel", background=SURFACE, foreground=MUTED, font=("Sans", 9)
        )
        style.configure(
            "Title.TLabel",
            background=SURFACE,
            foreground=TEXT,
            font=("Sans", 14, "bold"),
        )
        style.configure(
            "Section.TLabel",
            background=SURFACE,
            foreground=MUTED,
            font=("Sans", 8, "bold"),
        )

        style.configure(
            "TButton",
            background=CARD,
            foreground=TEXT,
            borderwidth=0,
            focusthickness=0,
            padding=(12, 7),
            font=("Sans", 9, "bold"),
        )
        style.map(
            "TButton",
            background=[("active", CARD_ALT), ("disabled", SURFACE)],
            foreground=[("disabled", MUTED)],
        )

        style.configure(
            "Accent.TButton",
            background=ACCENT,
            foreground=ACCENT_DARK,
            borderwidth=0,
            focusthickness=0,
            padding=(14, 8),
            font=("Sans", 9, "bold"),
        )
        style.map(
            "Accent.TButton",
            background=[("active", ACCENT_HOVER), ("disabled", CARD)],
            foreground=[("disabled", MUTED)],
        )

        style.configure(
            "TEntry",
            fieldbackground=CARD,
            foreground=TEXT,
            insertcolor=TEXT,
            borderwidth=1,
            relief="flat",
            padding=(8, 6),
        )

        style.configure(
            "TCombobox",
            fieldbackground=CARD,
            background=CARD,
            foreground=TEXT,
            arrowcolor=TEXT,
            borderwidth=1,
            padding=(6, 5),
        )
        style.map(
            "TCombobox",
            fieldbackground=[("readonly", CARD)],
            selectbackground=[("readonly", CARD)],
            selectforeground=[("readonly", TEXT)],
        )

        style.configure(
            "Filter.Treeview",
            background=CARD,
            fieldbackground=CARD,
            foreground=TEXT,
            borderwidth=0,
            rowheight=26,
            font=("Sans", 9),
        )
        style.configure(
            "Filter.Treeview.Heading",
            background=SURFACE,
            foreground=MUTED,
            borderwidth=0,
            font=("Sans", 8, "bold"),
            padding=(6, 5),
        )
        style.map(
            "Filter.Treeview",
            background=[("selected", ACCENT)],
            foreground=[("selected", ACCENT_DARK)],
        )

        style.configure(
            "Dark.Vertical.TScrollbar",
            background=CARD_ALT,
            troughcolor=SURFACE,
            borderwidth=0,
            arrowcolor=MUTED,
        )

        style.configure(
            "Accent.Horizontal.TProgressbar",
            troughcolor=CARD,
            background=ACCENT,
            borderwidth=0,
            thickness=6,
        )

    def _build_layout(self) -> None:
        self.root.columnconfigure(1, weight=1)
        self.root.rowconfigure(0, weight=1)

        # ---- Left sidebar ----
        sidebar = tk.Frame(self.root, bg=SURFACE, width=300)
        sidebar.grid(row=0, column=0, sticky="nsew")
        sidebar.grid_propagate(False)
        sidebar.columnconfigure(0, weight=1)
        sidebar.rowconfigure(5, weight=1)

        header = tk.Frame(sidebar, bg=SURFACE, padx=16, pady=14)
        header.grid(row=0, column=0, sticky="ew")
        ttk.Label(header, text="c-image-effects", style="Title.TLabel").pack(anchor="w")
        ttk.Label(
            header,
            text="C backend • fast preview GUI",
            style="Muted.TLabel",
        ).pack(anchor="w", pady=(2, 0))

        open_wrap = tk.Frame(sidebar, bg=SURFACE, padx=16)
        open_wrap.grid(row=1, column=0, sticky="ew", pady=(0, 10))
        self.open_btn = ttk.Button(
            open_wrap,
            text="Open Image…",
            style="Accent.TButton",
            command=self.on_open_image,
        )
        self.open_btn.pack(fill="x")
        ttk.Label(
            open_wrap, textvariable=self.image_info_var, style="Muted.TLabel"
        ).pack(anchor="w", pady=(6, 0))

        sep = tk.Frame(sidebar, bg=BORDER, height=1)
        sep.grid(row=2, column=0, sticky="ew", padx=16, pady=6)

        search_frame = tk.Frame(sidebar, bg=SURFACE, padx=16)
        search_frame.grid(row=3, column=0, sticky="ew", pady=(4, 6))
        ttk.Label(search_frame, text="SEARCH FILTERS", style="Section.TLabel").pack(
            anchor="w", pady=(0, 4)
        )
        self.search_entry = ttk.Entry(search_frame, textvariable=self.search_var)
        self.search_entry.pack(fill="x")

        cat_frame = tk.Frame(sidebar, bg=SURFACE, padx=16)
        cat_frame.grid(row=4, column=0, sticky="ew", pady=(2, 8))
        ttk.Label(cat_frame, text="CATEGORY", style="Section.TLabel").pack(
            anchor="w", pady=(0, 4)
        )
        self.category_combo = ttk.Combobox(
            cat_frame,
            textvariable=self.category_var,
            state="readonly",
            values=["All Categories"],
        )
        self.category_combo.pack(fill="x")

        list_frame = tk.Frame(sidebar, bg=SURFACE, padx=16)
        list_frame.grid(row=5, column=0, sticky="nsew", pady=(0, 8))
        list_frame.columnconfigure(0, weight=1)
        list_frame.rowconfigure(1, weight=1)

        self.filter_count_lbl = ttk.Label(
            list_frame, text="FILTERS (0)", style="Section.TLabel"
        )
        self.filter_count_lbl.grid(row=0, column=0, columnspan=2, sticky="w", pady=(0, 4))

        self.filter_tree = ttk.Treeview(
            list_frame,
            columns=("name", "category"),
            show="headings",
            selectmode="browse",
            style="Filter.Treeview",
        )
        self.filter_tree.heading("name", text="Filter")
        self.filter_tree.heading("category", text="Category")
        self.filter_tree.column("name", width=155, anchor="w")
        self.filter_tree.column("category", width=95, anchor="w")
        self.filter_tree.grid(row=1, column=0, sticky="nsew")

        scrollbar = ttk.Scrollbar(
            list_frame,
            orient="vertical",
            command=self.filter_tree.yview,
            style="Dark.Vertical.TScrollbar",
        )
        scrollbar.grid(row=1, column=1, sticky="ns")
        self.filter_tree.configure(yscrollcommand=scrollbar.set)

        desc_frame = tk.Frame(sidebar, bg=CARD, padx=12, pady=10)
        desc_frame.grid(row=6, column=0, sticky="ew", padx=16, pady=(0, 14))
        self.filter_desc_lbl = tk.Label(
            desc_frame,
            textvariable=self.filter_desc_var,
            bg=CARD,
            fg=MUTED,
            wraplength=240,
            justify="left",
            anchor="w",
            font=("Sans", 8),
        )
        self.filter_desc_lbl.pack(fill="x")

        # ---- Main workspace ----
        main = tk.Frame(self.root, bg=BG, padx=18, pady=14)
        main.grid(row=0, column=1, sticky="nsew")
        main.columnconfigure(0, weight=1)
        main.rowconfigure(0, weight=1)

        # Side-by-side image canvases
        canvases = tk.Frame(main, bg=BG)
        canvases.grid(row=0, column=0, sticky="nsew")
        canvases.columnconfigure(0, weight=1)
        canvases.columnconfigure(1, weight=1)
        canvases.rowconfigure(0, weight=1)

        # Original card
        orig_card = tk.Frame(canvases, bg=SURFACE, padx=12, pady=12, highlightthickness=1, highlightbackground=BORDER)
        orig_card.grid(row=0, column=0, sticky="nsew", padx=(0, 8))
        orig_card.columnconfigure(0, weight=1)
        orig_card.rowconfigure(1, weight=1)

        orig_hdr = tk.Frame(orig_card, bg=SURFACE)
        orig_hdr.grid(row=0, column=0, sticky="ew", pady=(0, 8))
        self.orig_badge = tk.Label(
            orig_hdr,
            text="Original",
            bg=CARD_ALT,
            fg=TEXT,
            font=("Sans", 9, "bold"),
            padx=10,
            pady=3,
        )
        self.orig_badge.pack(side="left")
        self.orig_res_lbl = tk.Label(
            orig_hdr, text="", bg=SURFACE, fg=MUTED, font=("Sans", 9)
        )
        self.orig_res_lbl.pack(side="right")

        self.orig_canvas = tk.Canvas(
            orig_card, bg=CARD, highlightthickness=0, bd=0
        )
        self.orig_canvas.grid(row=1, column=0, sticky="nsew")

        # Output / Preview card
        out_card = tk.Frame(canvases, bg=SURFACE, padx=12, pady=12, highlightthickness=1, highlightbackground=BORDER)
        out_card.grid(row=0, column=1, sticky="nsew", padx=(8, 0))
        out_card.columnconfigure(0, weight=1)
        out_card.rowconfigure(1, weight=1)

        out_hdr = tk.Frame(out_card, bg=SURFACE)
        out_hdr.grid(row=0, column=0, sticky="ew", pady=(0, 8))
        self.out_badge = tk.Label(
            out_hdr,
            text="Preview (fast, reduced-res)",
            bg=ACCENT_DARK,
            fg=ACCENT,
            font=("Sans", 9, "bold"),
            padx=10,
            pady=3,
        )
        self.out_badge.pack(side="left")
        self.out_res_lbl = tk.Label(
            out_hdr, text="", bg=SURFACE, fg=MUTED, font=("Sans", 9)
        )
        self.out_res_lbl.pack(side="right")

        self.out_canvas = tk.Canvas(
            out_card, bg=CARD, highlightthickness=0, bd=0
        )
        self.out_canvas.grid(row=1, column=0, sticky="nsew")

        # ---- Controls bar ----
        controls = tk.Frame(main, bg=SURFACE, padx=14, pady=12, highlightthickness=1, highlightbackground=BORDER)
        controls.grid(row=1, column=0, sticky="ew", pady=(14, 0))
        controls.columnconfigure(3, weight=1)

        self.apply_btn = ttk.Button(
            controls,
            text="Apply Full Resolution & Save",
            style="Accent.TButton",
            command=self.on_apply_full_and_save,
        )
        self.apply_btn.grid(row=0, column=0, padx=(0, 8))

        self.save_as_btn = ttk.Button(
            controls,
            text="Save As…",
            command=self.on_save_as,
        )
        self.save_as_btn.grid(row=0, column=1, padx=(0, 8))

        self.reset_btn = ttk.Button(
            controls,
            text="Reset Preview",
            command=self.on_reset_preview,
        )
        self.reset_btn.grid(row=0, column=2, padx=(0, 14))

        status_box = tk.Frame(controls, bg=SURFACE)
        status_box.grid(row=0, column=3, sticky="ew")
        status_box.columnconfigure(0, weight=1)

        self.status_lbl = tk.Label(
            status_box,
            textvariable=self.status_var,
            bg=SURFACE,
            fg=MUTED,
            font=("Sans", 9),
            anchor="e",
        )
        self.status_lbl.grid(row=0, column=0, sticky="ew", pady=(0, 4))

        self.progress = ttk.Progressbar(
            status_box,
            mode="indeterminate",
            style="Accent.Horizontal.TProgressbar",
        )
        self.progress.grid(row=1, column=0, sticky="ew")

        self._draw_placeholder(self.orig_canvas, "Open an image to get started")
        self._draw_placeholder(self.out_canvas, "Select a filter to preview")

    def _bind_events(self) -> None:
        self.search_var.trace_add("write", lambda *_: self._apply_filter_list())
        self.category_combo.bind("<<ComboboxSelected>>", lambda *_: self._apply_filter_list())
        self.filter_tree.bind("<<TreeviewSelect>>", self._on_filter_selected)
        self.orig_canvas.bind("<Configure>", lambda *_: self._render_canvases())
        self.out_canvas.bind("<Configure>", lambda *_: self._render_canvases())

    # ------------------------------------------------------------------
    # Backend initialization & filter list
    # ------------------------------------------------------------------
    def _init_backend(self) -> None:
        if not self.binary:
            self._set_status(
                "Error: `image-effects` binary not found in build/ or PATH.",
                color=ERROR,
            )
            self.filter_desc_var.set(
                "Build the C binary first (cmake -S . -B build && cmake --build build)."
            )
            messagebox.showerror(
                "Backend Binary Missing",
                "Could not find `build/image-effects` or `image-effects` on PATH.\n\n"
                "Build the project first with:\n"
                "  cmake -S . -B build && cmake --build build",
            )
            return

        filters, err = load_filters_from_binary(self.binary)
        if err:
            self._set_status(f"Error loading filters: {err}", color=ERROR)
            messagebox.showerror("Filter List Error", err)
            return

        self.filters = filters
        self.filter_by_name = {f.name: f for f in filters}
        categories = sorted({f.category for f in filters})
        self.category_combo["values"] = ["All Categories"] + categories
        self._apply_filter_list()
        self._set_status(f"Loaded {len(filters)} filters from {Path(self.binary).name}.")

    def _apply_filter_list(self) -> None:
        query = self.search_var.get().strip().lower()
        category = self.category_var.get()

        self.filtered_filters = [
            f
            for f in self.filters
            if (category == "All Categories" or f.category == category)
            and (
                not query
                or query in f.name.lower()
                or query in f.category.lower()
                or query in f.description.lower()
            )
        ]

        self.filter_tree.delete(*self.filter_tree.get_children())
        for f in self.filtered_filters:
            self.filter_tree.insert("", "end", iid=f.name, values=(f.name, f.category))

        self.filter_count_lbl.configure(
            text=f"FILTERS ({len(self.filtered_filters)} / {len(self.filters)})"
        )

    def _select_filter_in_list(self, filter_name: str) -> None:
        if self.filter_tree.exists(filter_name):
            self.filter_tree.selection_set(filter_name)
            self.filter_tree.focus(filter_name)
            self.filter_tree.see(filter_name)

    # ------------------------------------------------------------------
    # Image loading & preview generation
    # ------------------------------------------------------------------
    def on_open_image(self) -> None:
        path = filedialog.askopenfilename(
            title="Select Input Image",
            filetypes=SUPPORTED_IMAGE_TYPES,
        )
        if path:
            self.load_image(path)

    def load_image(self, path: str, initial_filter: Optional[str] = None) -> None:
        resolved = str(Path(path).expanduser().resolve())
        if not os.path.isfile(resolved):
            messagebox.showerror("File Not Found", f"Image file does not exist:\n{resolved}")
            self._set_status("Image file not found.", color=ERROR)
            return

        try:
            with Image.open(resolved) as img:
                img.load()
                orig = img.convert("RGB")
        except Exception as exc:
            messagebox.showerror(
                "Unsupported Image",
                f"Could not open image:\n{resolved}\n\n{exc}",
            )
            self._set_status(f"Failed to open image: {exc}", color=ERROR)
            return

        self.image_path = resolved
        try:
            self.image_mtime = os.path.getmtime(resolved)
        except OSError:
            self.image_mtime = 0.0

        self.original_pil = orig
        self.current_output_pil = None
        self.current_output_path = None
        self.current_output_is_full = False

        # Build reduced-resolution preview input (max ~420px wide)
        w, h = orig.size
        if w > PREVIEW_MAX_WIDTH:
            scale = PREVIEW_MAX_WIDTH / float(w)
            pw = PREVIEW_MAX_WIDTH
            ph = max(1, int(round(h * scale)))
            preview_img = orig.resize((pw, ph), _resample_lanczos())
        else:
            pw, ph = w, h
            preview_img = orig

        self.preview_size = (pw, ph)
        preview_in = os.path.join(self._temp_dir.name, "preview_input.png")
        preview_img.save(preview_in, format="PNG")
        self.preview_input_path = preview_in

        name = os.path.basename(resolved)
        self.image_info_var.set(f"{name}  ({w}×{h})")
        self.orig_res_lbl.configure(text=f"{w}×{h} px")
        self._set_output_badge(is_full=False)
        self.out_res_lbl.configure(text="")

        self._render_canvases()
        self._set_status(f"Loaded {name} ({w}×{h}). Preview scaled to {pw}×{ph}.")

        if initial_filter and initial_filter in self.filter_by_name:
            self.selected_filter = initial_filter
            self._select_filter_in_list(initial_filter)
            self._run_preview(initial_filter)
        elif self.selected_filter:
            self._run_preview(self.selected_filter)

    def _on_filter_selected(self, _event: object) -> None:
        selection = self.filter_tree.selection()
        if not selection:
            return
        filter_name = selection[0]
        self.selected_filter = filter_name
        info = self.filter_by_name.get(filter_name)
        if info:
            self.filter_desc_var.set(f"{info.name} [{info.category}]\n{info.description}")

        if self.original_pil and self.preview_input_path:
            self._run_preview(filter_name)

    def _run_preview(self, filter_name: str) -> None:
        if not self.binary:
            self._set_status("Backend binary missing.", color=ERROR)
            return
        if not self.image_path or not self.preview_input_path:
            return

        cache_key = (self.image_path, self.image_mtime, filter_name, self.preview_size)
        cached = self._preview_cache.get(cache_key)
        if cached is not None:
            self.current_output_pil = cached
            self.current_output_path = None
            self.current_output_is_full = False
            self._set_output_badge(is_full=False)
            self.out_res_lbl.configure(text=f"{cached.width}×{cached.height} px (cached)")
            self._render_canvases()
            self._set_status(f"Preview '{filter_name}' loaded from cache (0 ms).", color=SUCCESS)
            return

        self._request_id += 1
        req_id = self._request_id
        self._set_busy(True, f"Rendering preview '{filter_name}'…")
        self._job_start_time = time.perf_counter()

        preview_in = self.preview_input_path
        preview_out = os.path.join(self._temp_dir.name, f"preview_out_{req_id}.png")
        binary = self.binary

        def worker() -> None:
            err_msg: Optional[str] = None
            result_img: Optional[Image.Image] = None
            try:
                proc = subprocess.run(
                    [binary, preview_in, preview_out, filter_name],
                    capture_output=True,
                    text=True,
                    timeout=60,
                    check=False,
                )
                if proc.returncode != 0:
                    detail = (proc.stderr or proc.stdout or "").strip()
                    err_msg = detail or f"Filter '{filter_name}' failed (exit {proc.returncode})."
                elif not os.path.isfile(preview_out):
                    err_msg = f"Filter '{filter_name}' did not produce an output file."
                else:
                    with Image.open(preview_out) as img:
                        img.load()
                        result_img = img.convert("RGB")
            except subprocess.TimeoutExpired:
                err_msg = f"Preview '{filter_name}' timed out."
            except OSError as exc:
                err_msg = f"Failed to run backend: {exc}"
            except Exception as exc:
                err_msg = f"Failed to read preview output: {exc}"
            finally:
                try:
                    if os.path.isfile(preview_out):
                        os.remove(preview_out)
                except OSError:
                    pass

            elapsed = time.perf_counter() - self._job_start_time
            self.root.after(
                0,
                lambda: self._on_preview_done(
                    req_id, cache_key, filter_name, result_img, err_msg, elapsed
                ),
            )

        threading.Thread(target=worker, daemon=True).start()

    def _on_preview_done(
        self,
        req_id: int,
        cache_key: Tuple[str, float, str, Tuple[int, int]],
        filter_name: str,
        result_img: Optional[Image.Image],
        err_msg: Optional[str],
        elapsed: float,
    ) -> None:
        if req_id != self._request_id:
            return  # Stale result from an earlier selection

        self._set_busy(False)
        if err_msg or result_img is None:
            self._set_status(err_msg or "Preview failed.", color=ERROR)
            return

        self._preview_cache[cache_key] = result_img
        self.current_output_pil = result_img
        self.current_output_path = None
        self.current_output_is_full = False
        self._set_output_badge(is_full=False)
        self.out_res_lbl.configure(
            text=f"{result_img.width}×{result_img.height} px"
        )
        self._render_canvases()
        self._set_status(
            f"Preview '{filter_name}' ready in {elapsed:.2f}s.", color=SUCCESS
        )

    # ------------------------------------------------------------------
    # Full resolution processing & saving
    # ------------------------------------------------------------------
    def on_apply_full_and_save(self) -> None:
        if not self.binary:
            messagebox.showerror("Backend Missing", "The `image-effects` binary is not available.")
            return
        if not self.image_path:
            messagebox.showinfo("No Image", "Please open an image first.")
            return
        if not self.selected_filter:
            messagebox.showinfo("No Filter", "Please select a filter from the sidebar.")
            return

        base = Path(self.image_path).stem
        default_name = f"{base}_{self.selected_filter}.png"
        dest = filedialog.asksaveasfilename(
            title="Apply Full Resolution & Save",
            initialfile=default_name,
            defaultextension=".png",
            filetypes=[
                ("PNG image", "*.png"),
                ("JPEG image", "*.jpg *.jpeg"),
                ("All files", "*.*"),
            ],
        )
        if not dest:
            return

        self._request_id += 1
        req_id = self._request_id
        filter_name = self.selected_filter
        src = self.image_path
        binary = self.binary

        self._set_busy(True, f"Processing full-resolution '{filter_name}'…")
        self._job_start_time = time.perf_counter()

        def worker() -> None:
            err_msg: Optional[str] = None
            result_img: Optional[Image.Image] = None
            try:
                proc = subprocess.run(
                    [binary, src, dest, filter_name],
                    capture_output=True,
                    text=True,
                    timeout=300,
                    check=False,
                )
                if proc.returncode != 0:
                    detail = (proc.stderr or proc.stdout or "").strip()
                    err_msg = detail or f"Full-res filter failed (exit {proc.returncode})."
                elif not os.path.isfile(dest):
                    err_msg = "Backend did not produce the output file."
                else:
                    with Image.open(dest) as img:
                        img.load()
                        result_img = img.convert("RGB")
            except subprocess.TimeoutExpired:
                err_msg = "Full-resolution processing timed out."
            except Exception as exc:
                err_msg = f"Failed to process full resolution: {exc}"

            elapsed = time.perf_counter() - self._job_start_time
            self.root.after(
                0,
                lambda: self._on_full_done(
                    req_id, filter_name, dest, result_img, err_msg, elapsed
                ),
            )

        threading.Thread(target=worker, daemon=True).start()

    def _on_full_done(
        self,
        req_id: int,
        filter_name: str,
        dest: str,
        result_img: Optional[Image.Image],
        err_msg: Optional[str],
        elapsed: float,
    ) -> None:
        if req_id != self._request_id:
            return
        self._set_busy(False)
        if err_msg or result_img is None:
            self._set_status(err_msg or "Full-resolution render failed.", color=ERROR)
            messagebox.showerror("Render Failed", err_msg or "Unknown error.")
            return

        self.current_output_pil = result_img
        self.current_output_path = dest
        self.current_output_is_full = True
        self._set_output_badge(is_full=True)
        self.out_res_lbl.configure(
            text=f"{result_img.width}×{result_img.height} px"
        )
        self._render_canvases()
        self._set_status(
            f"Saved full-res '{filter_name}' to {os.path.basename(dest)} ({elapsed:.2f}s).",
            color=SUCCESS,
        )

    def on_save_as(self) -> None:
        if self.current_output_pil is None:
            messagebox.showinfo(
                "Nothing to Save",
                "Select a filter to generate a preview or full-resolution output first.",
            )
            return

        base = Path(self.image_path).stem if self.image_path else "output"
        flt = self.selected_filter or "effect"
        suffix = "" if self.current_output_is_full else "_preview"
        dest = filedialog.asksaveasfilename(
            title="Save Output Image As",
            initialfile=f"{base}_{flt}{suffix}.png",
            defaultextension=".png",
            filetypes=[
                ("PNG image", "*.png"),
                ("JPEG image", "*.jpg *.jpeg"),
                ("BMP image", "*.bmp"),
                ("All files", "*.*"),
            ],
        )
        if not dest:
            return

        try:
            self.current_output_pil.save(dest)
            self._set_status(f"Saved {os.path.basename(dest)}.", color=SUCCESS)
        except Exception as exc:
            messagebox.showerror("Save Error", f"Could not save image:\n{exc}")
            self._set_status(f"Save failed: {exc}", color=ERROR)

    def on_reset_preview(self) -> None:
        self._request_id += 1
        self._set_busy(False)
        self.current_output_pil = None
        self.current_output_path = None
        self.current_output_is_full = False
        self.selected_filter = None
        self.filter_tree.selection_remove(self.filter_tree.selection())
        self.filter_desc_var.set("Select a filter from the sidebar to preview.")
        self._set_output_badge(is_full=False)
        self.out_res_lbl.configure(text="")
        self._render_canvases()
        self._set_status("Preview reset.")

    # ------------------------------------------------------------------
    # Canvas rendering & helpers
    # ------------------------------------------------------------------
    def _set_output_badge(self, is_full: bool) -> None:
        if is_full:
            self.out_badge.configure(
                text="Full-Resolution Output",
                bg="#243322",
                fg=SUCCESS,
            )
        else:
            self.out_badge.configure(
                text="Preview (fast, reduced-res)",
                bg=ACCENT_DARK,
                fg=ACCENT,
            )

    def _set_busy(self, busy: bool, message: Optional[str] = None) -> None:
        self._busy = busy
        state = "disabled" if busy else "normal"
        self.apply_btn.configure(state=state)
        self.open_btn.configure(state=state)
        if busy:
            self.progress.start(12)
            if message:
                self._set_status(message, color=WARNING)
        else:
            self.progress.stop()

    def _set_status(self, text: str, color: str = MUTED) -> None:
        self.status_var.set(text)
        self.status_lbl.configure(fg=color)

    def _draw_placeholder(self, canvas: tk.Canvas, text: str) -> None:
        canvas.delete("all")
        w = max(canvas.winfo_width(), 200)
        h = max(canvas.winfo_height(), 200)
        canvas.create_text(
            w // 2,
            h // 2,
            text=text,
            fill=MUTED,
            font=("Sans", 11),
            anchor="center",
        )

    def _render_image_on_canvas(
        self, canvas: tk.Canvas, pil_img: Optional[Image.Image], placeholder: str
    ) -> Optional[ImageTk.PhotoImage]:
        if pil_img is None:
            self._draw_placeholder(canvas, placeholder)
            return None

        cw = canvas.winfo_width()
        ch = canvas.winfo_height()
        if cw < 20 or ch < 20:
            return None

        iw, ih = pil_img.size
        scale = min(cw / float(iw), ch / float(ih))
        nw = max(1, int(round(iw * scale)))
        nh = max(1, int(round(ih * scale)))
        resized = pil_img.resize((nw, nh), _resample_lanczos())
        photo = ImageTk.PhotoImage(resized)

        canvas.delete("all")
        canvas.create_image(cw // 2, ch // 2, image=photo, anchor="center")
        return photo

    def _render_canvases(self) -> None:
        self._orig_photo = self._render_image_on_canvas(
            self.orig_canvas,
            self.original_pil,
            "Open an image to get started",
        )
        self._out_photo = self._render_image_on_canvas(
            self.out_canvas,
            self.current_output_pil,
            "Select a filter to preview" if self.original_pil else "No preview yet",
        )

    def _cleanup_temp(self) -> None:
        try:
            self._temp_dir.cleanup()
        except Exception:
            pass


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Modern dark-theme Tkinter GUI for c-image-effects."
    )
    parser.add_argument(
        "--image",
        type=str,
        default=None,
        help="Optional path to an input image to open on launch.",
    )
    parser.add_argument(
        "--filter",
        type=str,
        default=None,
        help="Optional filter name to select and preview on launch.",
    )
    return parser.parse_args()


def main() -> None:
    args = parse_args()
    root = tk.Tk()
    ImageEffectsApp(root, initial_image=args.image, initial_filter=args.filter)
    root.mainloop()


if __name__ == "__main__":
    main()
