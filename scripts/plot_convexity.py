import os
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

RESULTS_DIR = "results/assignment8"
PLOTS_DIR = os.path.join(RESULTS_DIR, "plots")
os.makedirs(PLOTS_DIR, exist_ok=True)

CONFIGS = [
    ("avg_nodes", "Average similarity (common nodes)", "avg", "nodes", False),
    ("avg_edges", "Average similarity (common edges)", "avg", "edges", False),
    ("best1000_nodes", "Similarity to best of 1000 (common nodes)", "best1000", "nodes", True),
    ("best1000_edges", "Similarity to best of 1000 (common edges)", "best1000", "edges", True),
    ("best_ils_nodes", "Similarity to best ILS (common nodes)", "best_ils", "nodes", False),
    ("best_ils_edges", "Similarity to best ILS (common edges)", "best_ils", "edges", False),
]

rows = []

for inst in ["TSPA", "TSPB"]:
    csv_path = os.path.join(RESULTS_DIR, f"convexity_{inst}.csv")
    df = pd.read_csv(csv_path)

    for col, ylabel, sim_type, measure, exclude_best in CONFIGS:
        sub = df[df["is_best_1000"] == 0] if exclude_best else df
        x = sub["objective"].to_numpy()
        y = sub[col].to_numpy()

        r = np.corrcoef(x, y)[0, 1]
        rows.append({
            "instance": inst,
            "similarity_type": sim_type,
            "measure": measure,
            "pearson_r": round(r, 4),
        })

        # Plot scatter + linear trend line
        plt.figure(figsize=(6.5, 4.5))
        plt.scatter(x, y, s=12, alpha=0.5, edgecolors="none")
        m, b = np.polyfit(x, y, 1)
        xs = np.linspace(x.min(), x.max(), 200)
        plt.plot(xs, m * xs + b, color="crimson", linewidth=1.8, label=f"r = {r:.4f}")

        plt.title(f"{inst} — {ylabel}")
        plt.xlabel("Objective value")
        plt.ylabel(ylabel)
        plt.grid(True, linestyle="--", alpha=0.35)
        plt.legend()
        plt.tight_layout()

        out_path = os.path.join(PLOTS_DIR, f"{inst}_{sim_type}_{measure}.png")
        plt.savefig(out_path, dpi=180)
        plt.close()

summary = pd.DataFrame(rows)
summary.to_csv(os.path.join(RESULTS_DIR, "correlations.csv"), index=False)
print(summary.to_string(index=False))