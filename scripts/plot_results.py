#!/usr/bin/env python3
"""Generate figures from CSV results (no seaborn; matplotlib only)."""
import argparse
import csv
import os
from pathlib import Path
import matplotlib.pyplot as plt

p = argparse.ArgumentParser()
p.add_argument('--dir', default=os.getenv('FLIGHT_PLANNER_RESULTS_DIR', 'results'))
a = p.parse_args()
folder = Path(a.dir)

def read_rows(path):
    with path.open(newline='') as file:
        return list(csv.DictReader(file))

metrics = {r['metrica']: float(r['valor']) for r in read_rows(folder / 'resumo.csv')}
plt.figure(figsize=(7,4))
plt.bar(['Atendidos', 'Não atendidos'],
        [metrics['passageiros_atendidos'], metrics['passageiros_nao_atendidos']])
plt.ylabel('Passageiros')
plt.title('Cobertura da demanda diária')
plt.tight_layout()
plt.savefig(folder / 'demanda.png', dpi=170)
plt.close()

flights = read_rows(folder / 'TAB_AV.csv')
plt.figure(figsize=(7,4))
plt.hist([int(r['passageiros']) for r in flights], bins=20, range=(0,200))
plt.xlabel('Assentos ocupados por voo')
plt.ylabel('Quantidade de voos')
plt.title('Distribuição de ocupação')
plt.tight_layout()
plt.savefig(folder / 'ocupacao.png', dpi=170)
plt.close()


# Tempo total que cada aeronave permaneceu em voo (inclui voos vazios).
minutes_per_aircraft = [0] * 400
flights_per_aircraft = [0] * 400
for flight in flights:
    idx = int(flight['aeronave_id'])
    if 0 <= idx < 400:
        minutes_per_aircraft[idx] += 10*(int(flight['chegada_slot'])-int(flight['partida_slot']))
        flights_per_aircraft[idx] += 1
plt.figure(figsize=(7,4))
plt.hist([x/60 for x in minutes_per_aircraft if x > 0], bins=18)
plt.xlabel('Horas em voo por aeronave')
plt.ylabel('Número de aeronaves')
plt.title('Utilização temporal da frota')
plt.tight_layout()
plt.savefig(folder / 'tempo_voo_aeronaves.png', dpi=170)
plt.close()

plt.figure(figsize=(7,4))
plt.hist(flights_per_aircraft, bins=range(max(flights_per_aircraft)+2), align='left')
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
        plt.figure(figsize=(7,4))
        plt.plot(gen, [float(r['fitness_max']) for r in rows], label='Melhor')
        plt.plot(gen, [float(r['fitness_medio']) for r in rows], label='Médio')
        plt.xlabel('Geração')
        plt.ylabel('Fitness')
        plt.legend()
        plt.title('Evolução do algoritmo genético')
        plt.tight_layout()
        plt.savefig(folder / 'evolucao.png', dpi=170)
        plt.close()
print('Figuras salvas em',folder)
