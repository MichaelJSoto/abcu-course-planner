"""Draw the benchmark charts in docs/images from the CSV files in docs/evidence.

Programmer: Michael Soto
Date: November 22, 2026
Version: 2.4.4
Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)

Intent:
    Turn the measured numbers into two charts a reader can take in at a glance: how the four
    data structures compare as the catalog grows, and whether the graph algorithms keep a flat
    cost per unit of work, which is what their Big-O claims predict.

Decision:
    Both axes are logarithmic, because the catalog grows 100 times and the costs span four
    orders of magnitude; on linear axes the small catalogs and the fast structures would sit
    flat on the floor. Each line has its own color, marker shape and end label, so no reader
    has to match colors to a legend. The colors are a palette checked for color-vision
    deficiency in light and dark, and each chart is drawn twice, once per mode, so GitHub can
    show the one matching the reader's theme. PNG files carry no software name in their
    metadata.

Usage (from the repository root): python scripts/plot_benchmarks.py
"""

import csv
import math
from pathlib import Path

import matplotlib

# Draw to files only; Agg needs no display.
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402  (the backend must be chosen first)
from matplotlib.ticker import FuncFormatter, LogLocator  # noqa: E402

# Paths from the repository root, wherever the script is run from.
ROOT = Path(__file__).resolve().parent.parent
EVIDENCE = ROOT / "docs" / "evidence"
IMAGES = ROOT / "docs" / "images"

# One palette for GitHub's light theme and one for its dark theme; series colors run in line order.
THEMES = {
    "light": {
        "surface": "#fcfcfb", "ink": "#0b0b0b", "secondary": "#52514e", "muted": "#898781",
        "grid": "#e1e0d9", "axis": "#c3c2b7",
        "series": ["#2a78d6", "#eb6834", "#1baf7a", "#eda100"],
    },
    "dark": {
        "surface": "#1a1a19", "ink": "#f0efec", "secondary": "#c3c2b7", "muted": "#898781",
        "grid": "#2c2c2a", "axis": "#383835",
        "series": ["#3987e5", "#d95926", "#199e70", "#c98500"],
    },
}
# A different marker shape per line, so the lines differ by more than color.
MARKERS = ["o", "s", "^", "D"]

# (CSV key, label on the chart) for each structure, operation and graph algorithm.
STRUCTURES = [
    ("avl_tree", "AVL tree (mine)"),
    ("std_map", "std::map"),
    ("std_unordered_map", "std::unordered_map"),
    ("sorted_vector", "sorted vector"),
]
OPERATIONS = [
    ("load", "Load the catalog"),
    ("lookup", "Look up a course"),
    ("sorted_list", "List in course-number order"),
    ("insert_one", "Add one course to a loaded catalog"),
]
GRAPH_OPERATIONS = [
    ("build_graph", "build graph, per V+E"),
    ("find_cycle", "find a loop, per V+E"),
    ("chain_depths", "chain depths, per V+E"),
    ("semester_plan_5_per_term", "semester plan, per V log V+E"),
]


def read_rows(name):
    """Rows of a benchmark CSV, skipping the '#' comment lines."""
    with open(EVIDENCE / name, newline="", encoding="utf-8") as handle:
        return list(csv.DictReader(line for line in handle if not line.startswith("#")))


def style_axes(ax, theme):
    """Recessive grid and axes in the theme's chrome colors."""
    # Both axes are logarithmic, with a light grid under the data.
    ax.set_facecolor(theme["surface"])
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.grid(True, which="major", color=theme["grid"], linewidth=0.6)
    ax.set_axisbelow(True)
    # Keep only the left and bottom axis lines, in a quiet color.
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(theme["axis"])
    ax.tick_params(colors=theme["muted"], labelsize=8, which="both")
    # The catalog sizes are labeled 1k, 10k and 100k.
    ax.set_xticks([1000, 10000, 100000])
    ax.set_xticklabels(["1k", "10k", "100k"])
    ax.minorticks_off()
    # Ticks at 1, 2 and 5 of every power of ten, written as plain numbers (200, 1,000, 50,000),
    # so even a panel that spans less than one power of ten has labeled ticks.
    ax.yaxis.set_major_locator(LogLocator(base=10, subs=(1.0, 2.0, 5.0)))
    ax.yaxis.set_major_formatter(FuncFormatter(lambda value, _: f"{value:,.0f}" if value >= 1 else f"{value:g}"))


def label_line_ends(ax, ends, theme):
    """Direct labels just right of each line's last point, spread apart so none overlap.

    Positions are worked out as fractions of the panel height on the log scale, so the same
    minimum gap works in a panel that spans one power of ten or four.
    """
    # Where each label would sit, as a fraction of the panel height, lowest line first.
    low, high = (math.log10(v) for v in ax.get_ylim())
    entries = sorted(ends, key=lambda item: item[1])
    spots = [(math.log10(y) - low) / (high - low) for _, y, _, _ in entries]
    gap = 0.075  # the smallest space between two labels
    for i in range(1, len(spots)):  # push up to keep the gap
        spots[i] = max(spots[i], spots[i - 1] + gap)
    overflow = spots[-1] - 0.97
    if overflow > 0:  # then slide everything down if the top label left the panel
        spots = [spot - overflow for spot in spots]
        for i in range(len(spots) - 2, -1, -1):
            spots[i] = min(spots[i], spots[i + 1] - gap)
    # Draw each label to the right of its line, joined to the last point by a thin leader line.
    for (x, y, text, color), spot in zip(entries, spots):
        ax.annotate(text, xy=(x, y), xycoords="data", xytext=(x * 1.3, spot),
                    textcoords=("data", "axes fraction"), color=theme["secondary"], fontsize=7.5,
                    va="center", ha="left",
                    arrowprops={"arrowstyle": "-", "color": color, "linewidth": 0.8})


def draw_structures(mode):
    """Four panels, one per operation, each with a line per data structure.

    Reads benchmark_structures.csv and saves benchmark-structures-<mode>.png, where mode
    is "light" or "dark".
    """
    theme = THEMES[mode]
    rows = read_rows("benchmark_structures.csv")
    # A 2 x 2 grid of panels, one per operation.
    fig, axes = plt.subplots(2, 2, figsize=(10, 7.2), facecolor=theme["surface"])
    for ax, (operation, title) in zip(axes.flat, OPERATIONS):
        style_axes(ax, theme)
        ends = []
        for index, (key, label) in enumerate(STRUCTURES):
            # This structure's cost per course at each catalog size.
            points = [(int(r["courses"]), float(r["ns_per_operation"]))
                      for r in rows if r["structure"] == key and r["operation"] == operation]
            xs, ys = zip(*points)
            color = theme["series"][index]
            ax.plot(xs, ys, color=color, linewidth=2, marker=MARKERS[index], markersize=5,
                    markeredgecolor=theme["surface"], markeredgewidth=1)
            ends.append((xs[-1], ys[-1], label, color))
        # Room on the right for the end labels, then the panel title and axis names.
        label_line_ends(ax, ends, theme)
        ax.set_xlim(800, 900000)
        ax.set_title(title, color=theme["ink"], fontsize=10, loc="left", pad=8)
        ax.set_ylabel("nanoseconds per course (log)", color=theme["muted"], fontsize=8)
        ax.set_xlabel("courses in the catalog (log)", color=theme["muted"], fontsize=8)
    # One title over all four panels, then save without a software name in the PNG.
    fig.suptitle("Four data structures on catalogs of 1,000 to 100,000 courses (lower is faster)",
                 color=theme["ink"], fontsize=12, x=0.02, ha="left")
    fig.tight_layout(rect=(0, 0, 1, 0.96))
    fig.savefig(IMAGES / f"benchmark-structures-{mode}.png", dpi=160,
                facecolor=theme["surface"], metadata={"Software": None})
    plt.close(fig)


def draw_graph(mode):
    """One panel with a line per graph algorithm: time per unit of its Big-O work.

    A line that stays flat as the catalog grows means the Big-O claim holds. Reads
    benchmark_graph.csv and saves benchmark-graph-<mode>.png.
    """
    theme = THEMES[mode]
    rows = read_rows("benchmark_graph.csv")
    # One panel; each algorithm's line is its time divided by the work its Big-O names.
    fig, ax = plt.subplots(figsize=(8, 4.6), facecolor=theme["surface"])
    style_axes(ax, theme)
    ends = []
    for index, (key, label) in enumerate(GRAPH_OPERATIONS):
        points = [(int(r["courses"]), float(r["ns_per_unit"])) for r in rows if r["operation"] == key]
        xs, ys = zip(*points)
        color = theme["series"][index]
        ax.plot(xs, ys, color=color, linewidth=2, marker=MARKERS[index], markersize=5,
                markeredgecolor=theme["surface"], markeredgewidth=1)
        ends.append((xs[-1], ys[-1], label, color))
    # End labels, axis names and the title, then save without a software name in the PNG.
    label_line_ends(ax, ends, theme)
    ax.set_xlim(800, 1500000)
    ax.set_ylabel("nanoseconds per unit of work (log)", color=theme["muted"], fontsize=8)
    ax.set_xlabel("courses in the catalog (log)", color=theme["muted"], fontsize=8)
    ax.set_title("Time per unit of claimed work as the catalog grows 100 times",
                 color=theme["ink"], fontsize=10.5, loc="left", pad=10)
    fig.tight_layout()
    fig.savefig(IMAGES / f"benchmark-graph-{mode}.png", dpi=160, facecolor=theme["surface"],
                metadata={"Software": None})
    plt.close(fig)


def main():
    """Draw both charts in both themes into docs/images."""
    # Each chart is drawn once per theme, so GitHub can show the one that matches the reader.
    IMAGES.mkdir(parents=True, exist_ok=True)
    for mode in THEMES:
        draw_structures(mode)
        draw_graph(mode)
    print(f"Charts saved to {IMAGES}")


if __name__ == "__main__":
    main()
