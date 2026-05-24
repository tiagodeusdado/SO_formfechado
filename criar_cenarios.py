import os
import shutil

base_dir = r"d:\Ficheiros\UBI\SO\Projeto"
orig_dir = os.path.join(base_dir, "5_Escalonamento_Completo")
test_dir = os.path.join(base_dir, "Cenarios_de_Teste")

scenarios = {
    "Cenario_1_RoundRobin": {
        "plan.txt": "procA.prg 0\nprocB.prg 0\nprocC.prg 0\n",
        "control.txt": "R\nE\nE\nE\nE\nE\nR\nE\nE\nE\nE\nE\nR\nE\nE\nE\nE\nE\nE\nE\nT\n",
        "procA.prg": "M 1\nA 1\nA 1\nA 1\nA 1\nT\n",
        "procB.prg": "M 2\nA 2\nA 2\nA 2\nA 2\nT\n",
        "procC.prg": "M 3\nA 3\nA 3\nA 3\nA 3\nT\n"
    },
    "Cenario_2_Bloqueio": {
        "plan.txt": "vitima.prg 0\n",
        "control.txt": "E\nE\nE\nR\nI\nR\nE\nE\nR\nD\nR\nE\nE\nE\nE\nE\nT\n",
        "vitima.prg": "M 50\nA 10\nA 10\nA 10\nA 10\nA 10\nT\n"
    },
    "Cenario_3_Processos_Dinamicos": {
        "plan.txt": "pai.prg 0\n",
        "control.txt": "E\nE\nR\nE\nE\nR\nE\nE\nE\nE\nE\nE\nT\n",
        "pai.prg": "M 10\nC 2\nL filho.prg\nT\nA 50\nT\n",
        "filho.prg": "M 999\nA 1\nT\n"
    }
}

os.makedirs(test_dir, exist_ok=True)

for sc_name, files in scenarios.items():
    sc_path = os.path.join(test_dir, sc_name)
    os.makedirs(sc_path, exist_ok=True)
    
    # Copiar o simulador e o Makefile para poderem compilar e testar independentemente
    shutil.copy2(os.path.join(orig_dir, "simulator.c"), os.path.join(sc_path, "simulator.c"))
    shutil.copy2(os.path.join(orig_dir, "Makefile"), os.path.join(sc_path, "Makefile"))
    
    # Criar os ficheiros do cenário
    for fname, fcontent in files.items():
        with open(os.path.join(sc_path, fname), "w") as f:
            f.write(fcontent)

print("Cenarios gerados com sucesso.")
