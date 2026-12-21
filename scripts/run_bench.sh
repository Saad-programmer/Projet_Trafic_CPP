#!/usr/bin/env bash
# Lance toutes les mesures (build Release). Résultats dans docs/resultats.
set -e
cd "$(dirname "$0")/.."
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release >/dev/null
cmake --build build >/dev/null
for n in 10000 100000 1000000; do
    ./build/benchmark perf "$n" 7 "docs/resultats/brut_$n.csv"
done
memory=docs/resultats/memoire.csv
echo "strategie,allocateur,taille,alloc,octets,alloc_amont,octets_amont,rss_kio,desalloc,octets_apres,amont_apres" > $memory
for n in 10000 100000 1000000; do
    for s in tree hash hybrid; do
        for a in standard pool monotonic; do
            ./build/benchmark memory "$n" "$s" "$a" >> $memory   # un processus par mesure
        done
    done
done
{ uname -sr; g++ --version | head -1; lscpu | grep -E "Model name|^CPU\(s\)|L1d|L2|L3"; free -h; } > docs/resultats/machine.txt
