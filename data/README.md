# Input data

Keep source data in this folder (e.g. `TAB_TV.csv` and `TAB_OD.csv`).
The source tables must be carefully transcribed and validated against
`doc/Projeto_PlanejamentoVoosNacionais.pdf` before they are used in optimization.

CMake passes this directory to registered application targets through the
`FLIGHT_PLANNER_DATA_DIR` environment variable.
