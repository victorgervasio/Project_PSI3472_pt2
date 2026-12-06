#!/usr/bin/env python3
"""Generate plots for a single result directory or all six fitness runs."""
from __future__ import annotations

import argparse
import csv
import os
from pathlib import Path

import matplotlib
matplotlib.use("Agg")  # safe when CMake runs on a headless server
import matplotlib.pyplot as plt


def read_rows(path: Path) -> list[dict[str, str]]:
    with path.open(newline="", encoding="utf-8") as stream:
        return list(csv.DictReader(stream))


def plot_one(folder: Path) -> None:
    metrics = {r['metrica']: float(r['valor']) for r in read_rows(folder / 'resumo.csv')}
    plt.figure(figsize=(7, 4))
    plt.bar(['Atendidos', 'Não atendidos'],
            [metrics['passageiros_atendidos'], metrics['passageiros_nao_atendidos']])
    plt.ylabel('Passageiros')
    plt.title('Cobertura da demanda diária')
    plt.tight_layout()
    plt.savefig(folder / 'demanda.png', dpi=170)
    plt.close()

    flights = read_rows(folder / 'TAB_AV.csv')
    plt.figure(figsize=(7, 4))
    plt.hist([int(r['passageiros']) for r in flights], bins=20, range=(0, 200))
    plt.xlabel('Assentos ocupados por voo')
    plt.ylabel('Quantidade de voos')
    plt.title('Distribuição de ocupação')
    plt.tight_layout()
    plt.savefig(folder / 'ocupacao.png', dpi=170)
    plt.close()

    minutes_per_aircraft = [0] * 400
    flights_per_aircraft = [0] * 400
    for flight in flights:
        idx = int(flight['aeronave_id'])
        if 0 <= idx < 400:
            minutes_per_aircraft[idx] += 10 * (int(flight['chegada_slot']) - int(flight['partida_slot']))
            flights_per_aircraft[idx] += 1
    plt.figure(figsize=(7, 4))
    plt.hist([x / 60 for x in minutes_per_aircraft if x > 0], bins=18)
    plt.xlabel('Horas em voo por aeronave')
    plt.ylabel('Número de aeronaves')
    plt.title('Utilização temporal da frota')
    plt.tight_layout()
    plt.savefig(folder / 'tempo_voo_aeronaves.png', dpi=170)
    plt.close()

    plt.figure(figsize=(7, 4))
    plt.hist(flights_per_aircraft, bins=range(max(flights_per_aircraft) + 2), align='left')
    plt.xlabel('Voos por aeronave')
    plt.ylabel('Número de aeronaves')
    plt.title('Distribuição do número de voos por aeronave')
    plt.tight_layout()
    plt.savefig(folder / 'voos_por_aeronave.png', dpi=170)
    plt.close()

    hist = folder / 'evolucao.csv'
    if hist.exists():
        rows = read_rows(hist)
        if rows:
            gen = [int(r['geracao']) for r in rows]
            plt.figure(figsize=(7, 4))
            plt.plot(gen, [float(r['fitness_max']) for r in rows], label='Melhor')
            plt.plot(gen, [float(r['fitness_medio']) for r in rows], label='Médio')
            plt.xlabel('Geração')
            plt.ylabel('Fitness')
            plt.legend()
            plt.title('Evolução do algoritmo genético')
            plt.tight_layout()
            plt.savefig(folder / 'evolucao.png', dpi=170)
            plt.close()
    print(f'Figuras salvas em {folder}', flush=True)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dir', type=Path,
                        default=Path(os.getenv('FLIGHT_PLANNER_RESULTS_DIR', 'results')))
    args = parser.parse_args()
    root = args.dir
    directories: list[Path] = []
    if (root / 'resumo.csv').exists():
        directories.append(root)  # preserve compatibility with legacy results/
    directories.extend(sorted(
        directory for directory in root.glob('fitness_[1-6]')
        if directory.is_dir() and (directory / 'resumo.csv').exists()
    ))
    if not directories:
        parser.error(f'no resumo.csv found in {root} or fitness_1..fitness_6')
    for directory in directories:
        plot_one(directory)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
