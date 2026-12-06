#!/usr/bin/env python3
"""Run ALL six single-objective fitness variants in independent OS processes.

A process-per-criterion avoids shared GAPP PRNG and global state; the ThreadPool
is used only to await those processes. Every invocation uses the same GA seed.
"""
from __future__ import annotations

import argparse
import csv
import os
import shlex
import subprocess
import sys
import time
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path

CRITERIA = (
    (1, "num_passageiro__tempo_passageiro"),
    (2, "tempo_passageiro__num_passageiro"),
    (3, "num_passageiro__tempo_aeronave"),
    (4, "tempo_aeronave__num_passageiro"),
    (5, "tempo_aeronave__tempo_passageiro"),
    (6, "tempo_passageiro__tempo_aeronave"),
)

FIELDS = (
    "criterio", "nome", "status", "fitness", "passageiros_atendidos",
    "taxa_de_atendimento", "tempo_medio_viagem_minutos",
    "tempo_medio_voo_minutos_por_aeronave", "aeronaves_utilizadas",
    "numero_de_voos", "geracoes_executadas", "segundos", "semente", "pasta",
)


def read_metrics(directory: Path) -> dict[str, str]:
    path = directory / "resumo.csv"
    with path.open(newline="", encoding="utf-8") as stream:
        return {row["metrica"]: row["valor"] for row in csv.DictReader(stream)}


def run_one(criterion: tuple[int, str], args: argparse.Namespace) -> dict[str, str]:
    number, name = criterion
    output = args.results_dir / f"fitness_{name}"
    output.mkdir(parents=True, exist_ok=True)
    # Prevent a previous successful run from masking a failure on rerun.
    for previous in ("resumo.csv", "evolucao.csv", "execucao.csv"):
        (output / previous).unlink(missing_ok=True)
    command = [
        str(args.executable), str(args.population), str(args.generations),
        str(args.seed), str(output), f"--fitness={number}",
    ]
    if args.individual:
        command.append("individual")
    start = time.monotonic()
    with (output / "execucao.log").open("w", encoding="utf-8") as log:
        log.write("command=" + shlex.join(command) + "\n")
        log.flush()
        completed = subprocess.run(
            command, stdout=log, stderr=subprocess.STDOUT, check=False,
            cwd=args.project_dir,
            env={**os.environ, "FLIGHT_PLANNER_RESULTS_DIR": str(output)},
        )
    elapsed = time.monotonic() - start
    row = {
        "criterio": str(number), "nome": name,
        "status": "ok" if completed.returncode == 0 else f"erro_{completed.returncode}",
        "segundos": f"{elapsed:.3f}", "semente": str(args.seed), "pasta": str(output),
    }
    if completed.returncode == 0:
        try:
            row.update(read_metrics(output))
            with (output / "execucao.log").open(encoding="utf-8") as log:
                for line in log:
                    if line.startswith("fitness,"):
                        row["fitness"] = line.strip().split(",", 1)[1]
                    elif line.startswith("geracoes_executadas,"):
                        row["geracoes_executadas"] = line.strip().split(",", 1)[1]
            for required in ("fitness", "passageiros_atendidos", "taxa_de_atendimento"):
                if required not in row:
                    raise ValueError(f"missing {required}")
        except (OSError, KeyError, ValueError) as exc:
            row["status"] = f"erro_saida_{type(exc).__name__}"
    return row


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--executable", required=True, type=Path)
    parser.add_argument("--results-dir", required=True, type=Path)
    parser.add_argument("--population", type=int, default=64)
    parser.add_argument("--generations", type=int, default=200)
    parser.add_argument("--seed", type=int, default=42)
    parser.add_argument("--jobs", type=int, default=6)
    parser.add_argument("--individual", default="OFF")
    parser.add_argument("--run-args", default="")
    parser.add_argument("--python", default=sys.executable)
    parser.add_argument("--plot-script", type=Path)
    args = parser.parse_args()
    args.project_dir = Path(__file__).resolve().parent.parent
    args.executable = args.executable.resolve()
    args.results_dir = args.results_dir.resolve()
    args.individual = args.individual.lower() in {"1", "yes", "true", "on"}

    # Keep compatibility with the old make RUN_ARGS="64 200 42 [dir] [individual]".
    if args.run_args.strip():
        values = shlex.split(args.run_args)
        if len(values) > 5:
            parser.error("RUN_ARGS accepts: population generations seed [results_dir] [individual]")
        try:
            for idx, attribute in enumerate(("population", "generations", "seed")):
                if idx < len(values):
                    setattr(args, attribute, int(values[idx]))
        except ValueError:
            parser.error("first three RUN_ARGS values must be integers")
        if len(values) >= 4:
            if values[3] == "individual":
                args.individual = True
            else:
                args.results_dir = Path(values[3]).resolve()
        if len(values) == 5:
            if values[4] != "individual":
                parser.error("fifth RUN_ARGS value must be 'individual'")
            args.individual = True

    if not args.executable.is_file():
        parser.error(f"executable not found: {args.executable}")
    if args.population < 2 or args.generations < 1 or not 1 <= args.jobs <= 6:
        parser.error("population >=2; generations >=1; 1 <= jobs <= 6")
    args.results_dir.mkdir(parents=True, exist_ok=True)
    print(f"==> Six fitness runs: population={args.population}, "
          f"generations={args.generations}, seed={args.seed}, processes={args.jobs}", flush=True)
    print(f"==> Output root: {args.results_dir}", flush=True)
    results: list[dict[str, str]] = []
    with ThreadPoolExecutor(max_workers=args.jobs) as executor:
        futures = {executor.submit(run_one, criterion, args): criterion for criterion in CRITERIA}
        for future in as_completed(futures):
            num, name = futures[future]
            try:
                row = future.result()
            except Exception as exc:
                row = {"criterio": str(num), "nome": name,
                       "status": f"erro_interno_{type(exc).__name__}", "pasta": str(args.results_dir / f"fitness_{name}")}
                print(f"    {num}/6 {name}: internal error: {exc}", flush=True)
            results.append(row)
            print(f"    {num}/6 {name}: {row['status']} "
                  f"({row.get('segundos', '?')} s)", flush=True)

    results.sort(key=lambda row: int(row["criterio"]))
    comparison = args.results_dir / "comparacao.csv"
    with comparison.open("w", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=FIELDS, extrasaction="ignore")
        writer.writeheader()
        writer.writerows(results)
    print(f"==> Consolidated CSV: {comparison}", flush=True)

    failures = [row for row in results if row.get("status") != "ok"]
    if failures:
        print("ERROR: one or more runs failed; see fitness_<criterion>/execucao.log", file=sys.stderr)
        return 1

    if args.plot_script:
        for num, name in CRITERIA:
            output = args.results_dir / f"fitness_{name}"
            print(f"==> Plotting {name}", flush=True)
            completed = subprocess.run(
                [args.python, str(args.plot_script), "--dir", str(output)],
                cwd=args.project_dir, check=False,
            )
            if completed.returncode != 0:
                print(f"ERROR: plot generation failed for criterion {num}", file=sys.stderr)
                return completed.returncode
    print("==> All six fitness runs completed successfully.", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
