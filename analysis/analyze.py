#!/usr/bin/env python3
"""
analyze.py — обработка результатов моделирования и заполнение таблиц задания.

Читает CSV-файлы, которые пишет программа calo (каталог out/), и строит:
  * пункт 1: максимальное энерговыделение по слоям среди всех событий и гистограммы;
  * пункт 2: гауссовы пики полного сигнала и разрешение sigma/E*;
  * пункт 3: зависимость центра гауссианы E* от энергии пучка.
Результат: RESULTS.html (отчёт с таблицами), RESULTS.md, task1_table.png —
task3_table.png (таблицы), task1_layers.png, task1_all_layers.png,
task2_spectra.png и task3_linearity.png (графики).

Запуск (из каталога сборки, где лежит out/):
    python3 ../analysis/analyze.py            # данные из ./out, результат в ./results
    python3 ../analysis/analyze.py --data out --res results
"""
import argparse
import glob
import os
import html
import re
import json

import matplotlib

matplotlib.use("Agg")  # рисуем в файлы, без окна
import matplotlib.pyplot as plt
import numpy as np
from scipy.optimize import curve_fit

NLAYERS = 10
PARTICLES = {"e-": "e^-", "pi-": r"\pi^-"}
ENERGIES = [10, 15, 20, 25, 30, 35]


# ----------------------------------------------------------------------------
# Чтение данных
# ----------------------------------------------------------------------------
def load(data_dir, name):
    """Склеивает файлы всех потоков: out/<name>_nt_calo_t0.csv, _t1, ...
    Возвращает словарь {имя столбца: массив значений}."""
    files = sorted(glob.glob(os.path.join(data_dir, f"{name}_nt_calo*.csv")))
    cols, rows = None, []
    for f in files:
        with open(f) as fh:
            names = [l.split()[2] for l in fh if l.startswith("#column")]
        cols = cols or names
        arr = np.loadtxt(f, comments="#", delimiter=",", ndmin=2)
        if arr.size:
            rows.append(arr)
    if not rows:
        raise FileNotFoundError(f"нет данных для {name} в {data_dir}")
    data = np.vstack(rows)
    return {c: data[:, i] for i, c in enumerate(cols)}


# ----------------------------------------------------------------------------
def gauss(energy, area, mean, sigma):
    return area / (np.sqrt(2*np.pi)*sigma) * np.exp(-0.5*((energy-mean)/sigma)**2)


def fit_peak(values, particle):
    """Local Gaussian shower-peak fit. The histogram always retains all events.

    For pi-, retain the previous empirical lower fit bound 3*Q3% to separate
    the narrow MIP peak. It defines a fit region, not a truth classification.
    """
    values = np.asarray(values)
    lower = float(3*np.percentile(values, 3)) if particle == "pi-" else 0.0
    selected = values[values > lower] if particle == "pi-" else values
    if len(selected) < 20 or not np.isfinite(selected).all():
        raise ValueError(f"Недостаточно корректных событий для фита {particle}: {len(selected)}")
    lo, hi = np.percentile(selected, [0.5, 99.5])
    if hi <= lo:
        raise ValueError(f"Нулевой диапазон распределения {particle}")
    counts, edges = np.histogram(selected, bins=80, range=(lo, hi))
    centers = (edges[1:]+edges[:-1])/2
    width = float(edges[1]-edges[0])
    initial_mean = float(centers[np.argmax(np.convolve(counts, np.ones(5)/5, mode="same"))])
    min_sigma = max(width/10, 1e-9)
    parameters = np.array([len(selected)*width, initial_mean,
                           np.clip(np.std(selected), min_sigma*2, hi-lo)])
    for _ in range(5):
        mask = ((centers > parameters[1]-2*parameters[2]) &
                (centers < parameters[1]+2*parameters[2]) & (counts > 0))
        if mask.sum() < 4:
            raise ValueError(f"Недостаточно заполненных бинов для гауссова фита {particle}")
        parameters, covariance = curve_fit(
            gauss, centers[mask], counts[mask], p0=parameters,
            sigma=np.sqrt(counts[mask]), absolute_sigma=True,
            bounds=([0, lo, min_sigma], [np.inf, hi, hi-lo]),
            maxfev=20000, x_scale="jac")
    area, mean, sigma = map(float, parameters)
    if not np.isfinite(covariance).all():
        raise ValueError(f"Не определена ковариация гауссова фита {particle}")
    return dict(mean=mean, sigma=sigma, resolution=sigma/mean, area=area,
                mean_error=float(np.sqrt(covariance[1, 1])), bin_width=width,
                lower_fit_bound=lower, fit_low=float(max(lo, mean-2*sigma)),
                fit_high=float(min(hi, mean+2*sigma)), events_total=len(values),
                events_above_fit_bound=len(selected))


def write_visual_report(markdown, result_dir):
    """HTML с настоящими таблицами и отдельные PNG для вставки в отчёт."""
    lines = "\n".join(markdown).splitlines()
    body = []
    table_number = 0
    i = 0
    while i < len(lines):
        line = lines[i].strip()
        if line.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].strip().startswith("|"):
                cells = [c.strip() for c in lines[i].strip().strip("|").split("|")]
                if not all(re.fullmatch(r":?-+:?", c) for c in cells):
                    rows.append(cells)
                i += 1
            header, *data = rows
            body.append("<div class='table-wrap'><table><thead><tr>" +
                        "".join(f"<th>{html.escape(c)}</th>" for c in header) +
                        "</tr></thead><tbody>")
            for row in data:
                body.append("<tr>" + "".join(f"<td>{html.escape(c)}</td>" for c in row) + "</tr>")
            body.append("</tbody></table></div>")

            table_number += 1
            # Ширина зависит от заголовков; кириллица поддерживается DejaVu Sans.
            widths = [max(len(row[j]) for row in rows) + 3 for j in range(len(header))]
            fig, ax = plt.subplots(figsize=(max(5, sum(widths) * .10), (len(data) + 1) * .36 + .3))
            ax.axis("off")
            table = ax.table(cellText=data, colLabels=header, cellLoc="center",
                             colWidths=np.array(widths) / sum(widths), loc="center")
            table.auto_set_font_size(False)
            table.set_fontsize(10)
            table.scale(1, 1.65)
            for (row, col), cell in table.get_celld().items():
                cell.set_edgecolor("#b8c4d0")
                if row == 0:
                    cell.set_facecolor("#e5edf5")
                    cell.set_text_props(weight="bold")
                elif row % 2 == 0:
                    cell.set_facecolor("#f4f7fa")
            fig.savefig(os.path.join(result_dir, f"task{table_number}_table.png"),
                        dpi=180, bbox_inches="tight", facecolor="white")
            plt.close(fig)
            continue
        image_match = re.fullmatch(r"!\[(.*?)\]\((.*?)\)", line)
        if image_match:
            alt, src = image_match.groups()
            body.append(f'<img src="{html.escape(src, quote=True)}" alt="{html.escape(alt, quote=True)}">')
        elif line.startswith("#"):
            level = len(line) - len(line.lstrip("#"))
            body.append(f"<h{level}>{html.escape(line[level:].strip())}</h{level}>")
        elif line:
            body.append(f"<p>{html.escape(line)}</p>")
        i += 1
    document = """<!doctype html>
<html lang="ru"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Результаты моделирования калориметра</title>
<style>
body{font:16px/1.5 Arial,sans-serif;color:#172536;max-width:1200px;margin:32px auto;padding:0 20px}
h1{font-size:26px}h2{font-size:21px;margin-top:32px}p{max-width:1050px}
.table-wrap{overflow-x:auto}table{border-collapse:collapse;margin:16px 0;font-variant-numeric:tabular-nums}
th,td{border:1px solid #b8c4d0;padding:9px 13px;text-align:center;white-space:nowrap}
th{background:#e5edf5}tbody tr:nth-child(even){background:#f4f7fa}img{max-width:100%;height:auto}
@media print{body{margin:0;font-size:11px}th,td{padding:5px}tr,img{break-inside:avoid}}
</style><body>""" + "\n".join(body) + "</body></html>\n"
    with open(os.path.join(result_dir, "RESULTS.html"), "w", encoding="utf-8") as f:
        f.write(document)


def save_report(markdown, result_dir):
    out = os.path.join(result_dir, "RESULTS.md")
    with open(out, "w", encoding="utf-8") as stream:
        stream.write("\n".join(markdown) + "\n")
    write_visual_report(markdown, result_dir)
    print(f"Готово: {os.path.join(result_dir, 'RESULTS.html')} (отчёт), {out}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--data", default="out")
    ap.add_argument("--res", default="results")
    ap.add_argument("--task1-only", action="store_true", help="Только пункт 1: геометрия 1, 15 ГэВ")
    a = ap.parse_args()
    os.makedirs(a.res, exist_ok=True)
    md = ["# Результаты моделирования сэмплинг-калориметра\n"]
    md.append("Сигнал калориметра = энергия, выделенная в сцинтилляторах (PbWO4). "
              "Все энергии в ГэВ. В пункте 1 E_max — максимальное энерговыделение "
              "среди событий. " + ("" if a.task1_only else
              "В пунктах 2 и 3 E* — среднее значение гауссианы (центр фита), "
              "σ — её ширина. Разрешение R = σ/E*: в формуле задания принято ΔE = σ. ") + "\n")

    # ======================= Пункт 1 =======================================
    md.append("## 1. Энерговыделение в слоях (геометрия 1, 15 ГэВ)\n")
    md.append("Геометрия 1: 10 слоёв × (2 см Fe + 5 мм PbWO4).\n")
    t1 = {}
    for p in PARTICLES:
        d = load(a.data, f"g1_{p}_15GeV")
        t1[p] = d
    md.append("E_max — максимальная энергия, выделенная в PbWO4 данного слоя за одно событие, "
              "среди всех событий соответствующей частицы. Фит и отбор событий не применяются.\n")
    md.append("| № слоя | E_max_e, ГэВ | E_max_π, ГэВ |")
    md.append("|---|---|---|")
    for i in range(NLAYERS):
        row = [str(i)]
        for p in PARTICLES:
            maximum = np.max(t1[p][f"Esci{i}"])
            row.append(f"{maximum:.4f}")
        md.append("| " + " | ".join(row) + " |")
    md.append("")

    # Общие бины для e- и pi- в каждом слое; полный диапазон, включая нули и максимум.
    fig, axes = plt.subplots(2, 5, figsize=(19, 7.5))
    for i, ax in enumerate(axes.flat):
        upper = max(float(np.max(t1[p][f"Esci{i}"])) for p in PARTICLES)
        bins = np.linspace(0, upper if upper > 0 else 1, 101)
        for p, lab in PARTICLES.items():
            ax.hist(t1[p][f"Esci{i}"], bins=bins, histtype="step", linewidth=1.2,
                    label=f"${lab}$")
        ax.set(title=f"Слой {i}", xlabel="Энерговыделение в PbWO₄, ГэВ",
               ylabel="Число событий", yscale="log")
        ax.grid(alpha=.25)
        ax.legend(fontsize=9)
    counts = "; ".join(f"{p}: {len(t1[p]['Esci'])} событий" for p in PARTICLES)
    fig.suptitle(f"Геометрия 1, 15 ГэВ. Все события без отбора и фита\n{counts}")
    fig.tight_layout()
    fig.savefig(os.path.join(a.res, "task1_layers.png"), dpi=160)
    plt.close(fig)
    md.append("Гистограммы показывают все события, включая нулевое энерговыделение, "
              "отдельно для каждого слоя и типа частицы. По оси Y — число событий "
              "в логарифмическом масштабе; для каждой пары распределений используются "
              "100 общих бинов от нуля до максимума обеих выборок.\n")
    md.append("![Распределения энерговыделения по слоям](task1_layers.png)\n")

    # Одна общая выборка значений «событие — слой» для каждого типа частицы.
    pooled = {p: np.concatenate([t1[p][f"Esci{i}"] for i in range(NLAYERS)])
              for p in PARTICLES}
    upper = max(float(np.max(values)) for values in pooled.values())
    bins = np.linspace(0, upper if upper > 0 else 1, 101)
    fig, ax = plt.subplots(figsize=(10, 5.5))
    for p, lab in PARTICLES.items():
        ax.hist(pooled[p], bins=bins, histtype="step", linewidth=1.4,
                label=f"${lab}$: {len(pooled[p])} значений")
    ax.set(title="Геометрия 1, 15 ГэВ. Все события и все активные слои",
           xlabel="Энерговыделение в одной пластине PbWO₄, ГэВ",
           ylabel="Число значений «событие — слой»", yscale="log")
    ax.grid(alpha=.25)
    ax.legend()
    fig.tight_layout()
    fig.savefig(os.path.join(a.res, "task1_all_layers.png"), dpi=160)
    plt.close(fig)
    md.append("Общая гистограмма объединяет энерговыделения во всех 10 активных слоях "
              "для всех событий отдельно для электронов и пионов. Каждое событие "
              "даёт 10 значений «событие — слой»; нулевые значения также включены.\n")
    md.append("![Общее распределение по всем активным слоям](task1_all_layers.png)\n")

    if a.task1_only:
        save_report(md, a.res)
        return

    # ======================= Пункт 2 =======================================
    md.append("## 2. Сигналы в калориметре и разрешение\n")
    md.append("Геометрия 1: 2 см Fe + 5 мм PbWO4; геометрия 2: 5 см Fe + 1 см PbWO4 "
              "(в обоих случаях 10 слоёв). Сигнал — сумма по всем сцинтилляторам. "
              "E* и σ определяются гауссовым фитом пика; R = σ/E*. "
              "На гистограммах показаны все события. Фит выполняется локально в окне "
              "E* ± 2σ. Для пионной ливневой части применяется прежняя эмпирическая "
              "нижняя граница области фита 3 × Q3%, отмеченная на графиках. "
              "Это выбранная методика выделения области фита, не заданный в PDF "
              "критерий отсутствия ядерного взаимодействия.\n")
    md.append("| Геометрия | E пучка, ГэВ | E*_e, ГэВ | E*_π, ГэВ | R_e | R_π | σ_e, ГэВ | σ_π, ГэВ |")
    md.append("|---|---|---|---|---|---|---|---|")
    samples_cache = {("g1", p, 15): t1[p]["Esci"] for p in PARTICLES}
    fits = {}

    def get_sample_and_fit(g, p, energy):
        key = (g, p, energy)
        if key not in samples_cache:
            samples_cache[key] = load(a.data, f"{g}_{p}_{energy}GeV")["Esci"]
        if key not in fits:
            fits[key] = fit_peak(samples_cache[key], p)
        return samples_cache[key], fits[key]
    fig, axs = plt.subplots(2, 4, figsize=(18, 7.5))
    k = 0
    for g in ("g1", "g2"):
        for E in (15, 30):
            samples = {p: get_sample_and_fit(g, p, E) for p in PARTICLES}
            upper = max(float(np.max(x)) for x, _ in samples.values())
            bins = np.linspace(0, upper if upper > 0 else 1, 81)
            for j, (p, lab) in enumerate(PARTICLES.items()):
                x, fitted = samples[p]
                ax = axs[j, k]
                ax.hist(x, bins=bins, histtype="step", label=f"Все события: {len(x)}")
                xx = np.linspace(fitted["fit_low"], fitted["fit_high"], 250)
                yy = gauss(xx, fitted["area"], fitted["mean"], fitted["sigma"])
                # Fit and displayed histogram use different bin widths.
                yy *= (bins[1]-bins[0])/fitted["bin_width"]
                ax.plot(xx, yy, "r-", label=f"E*={fitted['mean']:.3f}\nσ={fitted['sigma']:.3f}\nR={fitted['resolution']:.4f}")
                if p == "pi-":
                    ax.axvline(fitted["lower_fit_bound"], color="gray", ls=":", label="Нижняя граница фита")
                ax.set_title(f"Геом. {g[1]}, ${lab}$, {E} ГэВ")
                ax.set(xlabel="Суммарное энерговыделение в PbWO₄, ГэВ",
                       ylabel="Число событий", yscale="log")
                ax.grid(alpha=.25)
                ax.legend(fontsize=8)
            k += 1
            e_fit, pi_fit = samples["e-"][1], samples["pi-"][1]
            md.append(f"| {g[1]} | {E} | {e_fit['mean']:.3f} | {pi_fit['mean']:.3f} "
                      f"| {e_fit['resolution']:.4f} | {pi_fit['resolution']:.4f} "
                      f"| {e_fit['sigma']:.3f} | {pi_fit['sigma']:.3f} |")
    fig.tight_layout(); fig.savefig(os.path.join(a.res, "task2_spectra.png"), dpi=110); plt.close(fig)
    md.append("")
    md.append("![Спектры](task2_spectra.png)\n")

    # ======================= Пункт 3 =======================================
    md.append("## 3. Линейность отклика (геометрия 1)\n")
    md.append("Для каждой энергии пучка показано среднее гауссианы E*, "
              "полученное тем же методом, что в пункте 2. Для 15 и 30 ГэВ "
              "используются те же результаты фитов. Точки соединены для наглядности.\n")
    md.append("| Энергия E, ГэВ | E*_e, ГэВ | E*_π, ГэВ |")
    md.append("|---|---|---|")
    lin = {p: [] for p in PARTICLES}
    for E in ENERGIES:
        r = []
        for p in PARTICLES:
            _, fitted = get_sample_and_fit("g1", p, E)
            lin[p].append(fitted["mean"])
            r.append(fitted["mean"])
        md.append(f"| {E} | {r[0]:.3f} | {r[1]:.3f} |")
    md.append("")
    fig, ax = plt.subplots(1, 2, figsize=(11, 4))
    Earr = np.array(ENERGIES, float)
    for p, lab in PARTICLES.items():
        y = np.array(lin[p])
        ax[0].plot(Earr, y, "o-", label=f"${lab}$")
        ax[1].plot(Earr, y / Earr, "o-", label=f"${lab}$")
    ax[0].set(xlabel="E пучка, ГэВ", ylabel="E*, ГэВ", title="Линейность отклика: центр гауссианы")
    ax[1].set(xlabel="E пучка, ГэВ", ylabel="E* / E", title="Относительный отклик")
    for x in ax:
        x.legend(); x.grid(alpha=.3)
    fig.tight_layout(); fig.savefig(os.path.join(a.res, "task3_linearity.png"), dpi=120); plt.close(fig)
    md.append("\n![Линейность отклика](task3_linearity.png)\n")

    with open(os.path.join(a.res, "fit_results.json"), "w", encoding="utf-8") as stream:
        json.dump({f"{g}_{p}_{energy}GeV": fitted for (g, p, energy), fitted in fits.items()},
                  stream, ensure_ascii=False, indent=2, allow_nan=False)

    save_report(md, a.res)


if __name__ == "__main__":
    main()
