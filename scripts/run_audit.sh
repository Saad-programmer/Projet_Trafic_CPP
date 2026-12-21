#!/usr/bin/env bash
# Compile et exécute chaque cas d'audit : version fautive (bad) puis corrigée (fix).
# Les exemples fautifs sont des programmes isolés, jamais liés au moteur.
cd "$(dirname "$0")/.." || exit 1
mkdir -p build-audit docs/resultats/audit
ASAN="-fsanitize=address,undefined"
status=0
run() {  # nom  options-de-compilation...
    local name=$1; shift
    local log=docs/resultats/audit/$name
    g++ -std=c++20 -g -O0 "$@" "audit/$name.cpp" -o "build-audit/$name" -pthread || { status=1; return; }
    ./build-audit/"$name" bad > "${log}_bad.txt" 2>&1; local bad=$?
    ./build-audit/"$name" fix > "${log}_fix.txt" 2>&1; local fix=$?
    local verdict=OK
    if [ "$bad" -eq 0 ] || [ "$fix" -ne 0 ]; then verdict=ECHEC; status=1; fi
    printf '%-22s bad: code %-4s fix: code %-3s %s\n' "$name" "$bad" "$fix" "$verdict"
}
run c1_iterator_erase   $ASAN
run c2_rehash           -D_GLIBCXX_DEBUG
run c3_observer         $ASAN
run c4_cycle            $ASAN
run c5_pmr_lifetime     $ASAN
run c6_two_indexes      $ASAN
run c7_deep_destruction $ASAN
run c8_data_race        -fsanitize=thread
exit $status
