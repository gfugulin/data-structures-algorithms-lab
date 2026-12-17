"""Summarize valid benchmark CSV rows using only the Python standard library."""
import argparse
import csv
import html
import math
import statistics
from collections import defaultdict
from pathlib import Path

KEYS = ("commit", "dirty", "build_type", "provenance", "algorithm", "distribution", "n", "seed", "scenario", "reservation")
METRICS = ("comparisons", "writes", "shifts", "auxiliary_writes", "partitions", "max_recursion_depth", "iterations", "swaps", "recursive_calls", "capacity_changes", "final_capacity")
REQUIRED = set(KEYS) | {"dataset_checksum", "query_set_checksum", "search_data_checksum", "provenance", "elapsed_ns", "operations", "valid", "status"}


def percentile(values, fraction):
    ordered = sorted(values)
    position = (len(ordered) - 1) * fraction
    lower = int(position)
    upper = min(lower + 1, len(ordered) - 1)
    return ordered[lower] + (ordered[upper] - ordered[lower]) * (position - lower)


def summarize(rows):
    groups = defaultdict(lambda: {"values": [], "skipped": 0, "failed": 0, "invalid": 0, "metrics": defaultdict(list), "datasets": set(), "queries": set(), "search_data": set()})
    for row in rows:
        if not REQUIRED.issubset(row):
            raise ValueError("CSV is missing required columns")
        key = tuple(row.get(k, "") or "" for k in KEYS)
        group = groups[key]
        if row.get("status") == "skipped":
            group["skipped"] += 1
            continue
        if row.get("status") == "failed":
            group["failed"] += 1
            continue
        try:
            elapsed = int(row["elapsed_ns"])
            operations = int(row["operations"])
            if row["status"] != "measured" or row["valid"] != "true" or elapsed < 0 or operations <= 0:
                raise ValueError
        except (ValueError, TypeError, KeyError):
            group["invalid"] += 1
            continue
        group["values"].append(elapsed / operations)
        if not row.get("dataset_checksum"):
            raise ValueError("measured sample lacks a dataset checksum")
        group["datasets"].add(row["dataset_checksum"])
        if row.get("scenario"):
            if not row.get("query_set_checksum"):
                raise ValueError("measured search lacks a query-set checksum")
            group["queries"].add(row["query_set_checksum"])
            if not row.get("search_data_checksum"):
                raise ValueError("measured search lacks a searched-data checksum")
            group["search_data"].add(row["search_data_checksum"])
        for metric in METRICS:
            raw = row.get(metric, "")
            if raw not in ("", None):
                try:
                    number = int(raw)
                    if number >= 0:
                        # Search counts aggregate over the query batch; other counts describe one run.
                        group["metrics"][metric].append(number / operations if row["scenario"] else number)
                except ValueError:
                    pass
    result = []
    for key, group in sorted(groups.items()):
        if len(group["datasets"]) > 1 or len(group["queries"]) > 1 or len(group["search_data"]) > 1:
            raise ValueError("different datasets or query sets share one workload identity")
        values = group["values"]
        item = dict(zip(KEYS, key))
        item["dataset_checksum"] = next(iter(group["datasets"]), "")
        item["query_set_checksum"] = next(iter(group["queries"]), "")
        item["search_data_checksum"] = next(iter(group["search_data"]), "")
        item.update(samples=len(values), skipped=group["skipped"], failed=group["failed"], invalid=group["invalid"])
        if values:
            q1, q3 = percentile(values, .25), percentile(values, .75)
            item.update(median_ns_per_op=statistics.median(values), q1_ns_per_op=q1, q3_ns_per_op=q3, iqr_ns_per_op=q3 - q1)
        else:
            item.update(median_ns_per_op="", q1_ns_per_op="", q3_ns_per_op="", iqr_ns_per_op="")
        for metric in METRICS:
            data = group["metrics"].get(metric, [])
            item[f"median_{metric}"] = statistics.median(data) if data else ""
        result.append(item)
    return result


def svg_chart(rows, output, metric, title, unit):
    points = []
    for row in rows:
        try:
            x, y = int(row["n"]), float(row[metric])
            if x > 0 and y > 0 and math.isfinite(y):
                points.append((x, y, row))
        except (ValueError, TypeError):
            continue
    if not points:
        return False
    # Log scales allow the protocol's size range; each condition is a separate series.
    xmin, xmax = min(math.log10(p[0]) for p in points), max(math.log10(p[0]) for p in points)
    ymin, ymax = min(math.log10(p[1]) for p in points), max(math.log10(p[1]) for p in points)
    if xmin == xmax: xmax += 1
    if ymin == ymax: ymax += 1
    series = defaultdict(list)
    for n, value, row in points:
        identity = tuple(row.get(x, "") for x in ("commit", "dirty", "build_type", "seed", "algorithm", "distribution", "scenario", "reservation", "provenance"))
        series[identity].append((n, value, row["samples"]))
    colors = ("#1664a6", "#b94b31", "#22805e", "#8d58a5", "#b28518", "#545b73", "#c34d80")
    lines = ['<svg xmlns="http://www.w3.org/2000/svg" width="1100" height="700" viewBox="0 0 1100 700">',
             '<rect width="1100" height="700" fill="white"/>',
             f'<text x="55" y="35" font-size="20">{html.escape(title)}</text>',
             f'<text x="55" y="62" font-size="13">log10(n) vs log10({html.escape(unit)}); labels include sample counts</text>',
             '<path d="M80 90 V590 H750" fill="none" stroke="black"/>']
    for i, (identity, values) in enumerate(sorted(series.items())):
        label = " / ".join(x for x in (identity[4], identity[5], identity[6], identity[7], identity[0][:8], "seed=" + identity[3]) if x)
        color = colors[i % len(colors)]
        coords = []
        for n, value, count in sorted(values):
            x = 80 + 670 * (math.log10(n) - xmin) / (xmax - xmin)
            y = 590 - 500 * (math.log10(value) - ymin) / (ymax - ymin)
            coords.append(f"{x:.1f},{y:.1f}")
            lines.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3" fill="{color}"><title>n={n}, {html.escape(unit)}={value:.3g}, samples={count}</title></circle>')
        lines.append(f'<polyline points="{" ".join(coords)}" fill="none" stroke="{color}"/>')
        if i < 26:
            lines.append(f'<text x="770" y="{100 + i * 20}" font-size="11" fill="{color}">{html.escape(label[:48])}</text>')
    lines.append(f'<text x="80" y="620" font-size="12">n: {10**xmin:.0f}–{10**xmax:.0f}</text>')
    lines.append(f'<text x="80" y="640" font-size="12">{html.escape(unit)}: {10**ymin:.3g}–{10**ymax:.3g}</text></svg>')
    output.write_text("\n".join(lines), encoding="utf-8")
    return True


def validate_cross_workloads(rows):
    datasets = defaultdict(set)
    queries = defaultdict(set)
    search_data = defaultdict(set)
    for row in rows:
        identity = tuple(row.get(k, "") for k in ("commit", "dirty", "build_type", "provenance", "seed", "distribution", "n"))
        if row.get("dataset_checksum"):
            datasets[identity].add(row["dataset_checksum"])
        if row.get("scenario") and row.get("query_set_checksum"):
            queries[identity + (row["scenario"],)].add(row["query_set_checksum"])
        if row.get("scenario") and row.get("search_data_checksum"):
            search_data[identity].add(row["search_data_checksum"])
    if any(len(values) > 1 for values in datasets.values()) or any(len(values) > 1 for values in queries.values()) or any(len(values) > 1 for values in search_data.values()):
        raise ValueError("algorithms have mismatched datasets or query sets for the same workload")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input_csv", type=Path)
    parser.add_argument("output_dir", type=Path)
    args = parser.parse_args()
    with args.input_csv.open(encoding="utf-8", newline="") as stream:
        reader = csv.DictReader(stream)
        if reader.fieldnames is None or not REQUIRED.issubset(reader.fieldnames):
            parser.error("CSV is missing required columns")
        summary = summarize(reader)
    validate_cross_workloads(summary)
    args.output_dir.mkdir(parents=True, exist_ok=True)
    fields = list(KEYS) + ["dataset_checksum", "query_set_checksum", "search_data_checksum", "samples", "skipped", "failed", "invalid", "median_ns_per_op", "q1_ns_per_op", "q3_ns_per_op", "iqr_ns_per_op"] + [f"median_{m}" for m in METRICS]
    with (args.output_dir / "summary.csv").open("w", encoding="utf-8", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields)
        writer.writeheader()
        writer.writerows(summary)
    charts = defaultdict(list)
    distribution_charts = defaultdict(list)
    for row in summary:
        algorithm = row["algorithm"]
        family = "append" if algorithm in ("intvector", "std-vector") else ("search" if algorithm in ("linear", "binary", "std-find", "std-lower-bound") else "sort")
        identity = (row["commit"], row["dirty"], row["build_type"], row["seed"], row["distribution"], family, row["scenario"], row["reservation"], row["provenance"])
        charts[identity].append(row)
        distribution_identity = (row["commit"], row["dirty"], row["build_type"], row["seed"], algorithm, family, row["scenario"], row["reservation"], row["provenance"])
        distribution_charts[distribution_identity].append(row)
    for i, (identity, chart_rows) in enumerate(sorted(charts.items())):
        family = identity[5]
        unit = {"append": "nanoseconds per append", "search": "nanoseconds per query", "sort": "nanoseconds per sort"}[family]
        label = " / ".join(value for value in identity if value)
        svg_chart(chart_rows, args.output_dir / f"scaling-{i:03d}.svg", "median_ns_per_op", label, unit)
        if family != "append":
            count_unit = "comparisons per query" if family == "search" else "comparisons per sort"
            svg_chart(chart_rows, args.output_dir / f"comparisons-{i:03d}.svg", "median_comparisons", label, count_unit)
        if family == "append":
            svg_chart(chart_rows, args.output_dir / f"capacity-changes-{i:03d}.svg", "median_capacity_changes", label, "capacity changes per append run")
        if family == "sort":
            svg_chart(chart_rows, args.output_dir / f"depth-{i:03d}.svg", "median_max_recursion_depth", label, "observed helper depth")
    for i, (identity, chart_rows) in enumerate(sorted(distribution_charts.items())):
        family = identity[5]
        unit = {"append": "nanoseconds per append", "search": "nanoseconds per query", "sort": "nanoseconds per sort"}[family]
        label = "Distributions / " + " / ".join(value for value in identity if value)
        svg_chart(chart_rows, args.output_dir / f"distributions-{i:03d}.svg", "median_ns_per_op", label, unit)
    print(f"Summarized {len(summary)} workload groups; skipped, failed and invalid rows are not treated as timings.")


if __name__ == "__main__":
    main()
