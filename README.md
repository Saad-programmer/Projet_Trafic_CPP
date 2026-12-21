# Moteur de stockage en mémoire — mesures de trafic (C++20)

## Prérequis
g++ 13 (testé) ou compilateur C++20 récent, CMake 3.16+. Pour les graphiques :
python3 et matplotlib. Testé sous Linux uniquement.

## Compiler, exécuter, tester
    cmake -S . -B build
    cmake --build build
    ./build/app
    ./build/tests

## Robustesse (instrumentée)
    cmake -S . -B build-asan -DENABLE_ASAN=ON -DCMAKE_BUILD_TYPE=Debug
    cmake --build build-asan
    ./build-asan/tests
    ./scripts/run_audit.sh          # cas C1 à C8

## Performances (optimisées, sans sanitizers)
    ./scripts/run_bench.sh          # environ 7 minutes sur 2 processeurs
    python3 scripts/analyse.py      # resume.csv et graphiques

## Organisation
    include/ src/   moteur            audit/    incidents C1 à C8
    app/            console           scripts/  audit, mesures, analyse
    tests/          tests, pannes     docs/     rapport, UML, résultats
    bench/          mesures

## Résultats fournis (docs/resultats)
brut_*.csv (toutes les répétitions), resume.csv, memoire.csv, machine.txt,
tests_asan.txt, session_demo.txt, audit/*.txt
