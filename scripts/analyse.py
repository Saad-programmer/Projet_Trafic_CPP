"""Résume les résultats bruts (médiane, dispersion) et trace les graphiques."""
import csv
import statistics
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

root = Path(__file__).resolve().parent.parent / "docs" / "resultats"
raw = defaultdict(list)
for path in sorted(root.glob("brut_*.csv")):
    with open(path, newline="") as f:
        for r in csv.DictReader(f):
            raw[(r["experience"], r["variante"], r["strategie"], int(r["taille"]))].append(float(r["ms"]))

summary = {}
with open(root / "resume.csv", "w", newline="") as f:
    out = csv.writer(f)
    out.writerow(["experience", "variante", "strategie", "taille", "repetitions",
                  "mediane_ms", "q1_ms", "q3_ms", "min_ms", "max_ms"])
    for key, values in sorted(raw.items()):
        q1, median, q3 = statistics.quantiles(values, n=4, method="inclusive")
        summary[key] = median
        out.writerow([*key, len(values), f"{median:.5f}", f"{q1:.5f}", f"{q3:.5f}",
                      f"{min(values):.5f}", f"{max(values):.5f}"])

sizes = sorted({k[3] for k in summary})
colors = {"tree": "tab:blue", "hash": "tab:orange", "hybrid": "tab:green"}


def figure(filename, panels):
    rows = (len(panels) + 1) // 2
    fig, axes = plt.subplots(rows, 2, figsize=(8, 2.7 * rows), squeeze=False)
    for ax, (experiment, variant) in zip(axes.flat, panels):
        for strategy, color in colors.items():
            ax.plot(sizes, [summary[(experiment, variant, strategy, n)] for n in sizes],
                    "o-", color=color, label=strategy)
        ax.set(title=f"{experiment} ({variant})", xscale="log", yscale="log",
               xlabel="taille n", ylabel="médiane (ms)")
        ax.grid(True, which="both", alpha=0.3)
        ax.legend(fontsize=7)
    for ax in list(axes.flat)[len(panels):]:
        ax.axis("off")
    fig.tight_layout()
    fig.savefig(root / filename, dpi=170)
    plt.close(fig)


figure("graphique_insertion.png", [("insertion", v) for v in ("aleatoire", "croissant", "decroissant")])
figure("graphique_acces.png", [("recherche", "succes"), ("recherche", "echec"),
                              ("suppression", "aleatoire"), ("suppression", "sequentiel")])
figure("graphique_intervalle.png", [("intervalle", "etroit"), ("intervalle", "large")])

fig, axes = plt.subplots(1, 3, figsize=(8, 3), sharey=True)
n = 1000000
for ax, experiment in zip(axes, ["allocateur_insertion", "allocateur_rotation", "allocateur_destruction"]):
    for i, allocator in enumerate(["standard", "pool", "monotonic"]):
        ax.bar([x + (i - 1) * 0.27 for x in range(3)],
               [summary[(experiment, allocator, s, n)] for s in colors], 0.27, label=allocator)
    ax.set_xticks(range(3), list(colors))
    ax.set_title(experiment.replace("allocateur_", ""))
axes[0].set_ylabel("médiane (ms), n = 1 000 000")
axes[0].legend(fontsize=7)
fig.tight_layout()
fig.savefig(root / "graphique_allocateurs.png", dpi=170)
