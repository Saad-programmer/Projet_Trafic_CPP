<div align="center">

```
 ╔═══════════════════════════════════════════════════════════════╗
 ║  ▀█▀ █▀▄ ▄▀▄ █▀ █▀ █ ▄▀▀     █▀▀ █▄ █ ▄▀▀ █ █▄ █ █▀▀         ║
 ║   █  █▀▄ █▀█ █▀ █▀ █ █       █▀▀ █ ▀█ █ ▄ █ █ ▀█ █▀▀         ║
 ║   ▀  ▀ ▀ ▀ ▀ ▀  ▀  ▀ ▀▀▀     ▀▀▀ ▀  ▀ ▀▀▀ ▀ ▀  ▀ ▀▀▀         ║
 ║          T R A F F I C   S T O R A G E   E N G I N E          ║
 ╚═══════════════════════════════════════════════════════════════╝
```

# 🚦 TRAFFIC STORAGE ENGINE

### Moteur clé-valeur en mémoire, sûr, extensible et mesurable, C++20

![C++20](https://img.shields.io/badge/C%2B%2B-20-00b8d4?style=for-the-badge&logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-3.16%2B-7c4dff?style=for-the-badge&logo=cmake&logoColor=white)
![Tests](https://img.shields.io/badge/tests-3964%20checks%20%C2%B7%200%20fail-00e676?style=for-the-badge)
![Audit](https://img.shields.io/badge/audit-C1%E2%86%92C8%20%E2%9C%94-00e676?style=for-the-badge)
![Sanitizers](https://img.shields.io/badge/ASan%20%C2%B7%20UBSan%20%C2%B7%20TSan-used-ff4081?style=for-the-badge)
![PMR](https://img.shields.io/badge/std%3A%3Apmr-pool%20%C2%B7%20monotonic-ffab00?style=for-the-badge)

**🌳 Tree · #️⃣ Hash · 🧬 Hybrid** : trois moteurs, un même contrat, des invariants vérifiés et des mesures réelles jusqu'à **1 000 000** d'enregistrements.

[Démarrage rapide](#-démarrage-rapide) · [Architecture](#-architecture) · [Hybrid](#-le-moteur-hybride) · [Audit C1→C8](#-audit-mémoire-c1--c8) · [Benchmarks](#-benchmarks) · [Mémoire](#-mémoire-et-allocateurs-pmr)

</div>

---

## 🛰️ Vue d'ensemble

Une plateforme reçoit des mesures de trafic (**vitesse**, **débit**, **occupation**). Elle doit conserver les dernières valeurs en mémoire, faire des **recherches exactes rapides**, des **mises à jour fréquentes** et des **consultations ordonnées par intervalle**. Aucun conteneur standard ne fait tout bien : ce projet les compare et les combine.

| | |
|---|---|
| 🌳 **TreeStorage** | `std::map`, trié, O(log n) |
| #️⃣ **HashStorage** | `std::unordered_map`, O(1) moyen, sans ordre |
| 🧬 **HybridStorage** | **deux index sur les mêmes objets**, sans duplication, avec **rollback** |
| 🧱 **Allocateurs** | `std::allocator`, `pmr::unsynchronized_pool_resource`, `pmr::monotonic_buffer_resource` |
| 🔬 **Instrumentation** | latences par opération (Decorator) et ressource pmr comptant allocations et octets |
| 🕵️ **Audit** | 8 incidents mémoire reproduits (version fautive isolée, puis corrigée) avec sanitizers |

---

## 🚀 Démarrage rapide

**Prérequis :** g++ 13 (testé) ou compilateur C++20 récent, CMake 3.16+. Python 3 et matplotlib pour les graphiques. Testé sous Linux uniquement.

```bash
cmake -S . -B build
cmake --build build
./build/app        # 🎮 console interactive
./build/tests      # ✅ suite complète
```

### 🧪 Robustesse (instrumentée)

```bash
cmake -S . -B build-asan -DENABLE_ASAN=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-asan
./build-asan/tests
./scripts/run_audit.sh        # 🕵️ cas C1 à C8
```

### ⚡ Performances (optimisées, **sans** sanitizers)

```bash
./scripts/run_bench.sh        # ≈ 7 minutes sur 2 processeurs
python3 scripts/analyse.py    # resume.csv + graphiques
```

> Les tests de robustesse (instrumentés) et les mesures de performance (Release) sont **deux chaînes séparées** : les sanitizers faussent les temps.

---

## 🧩 Architecture

```mermaid
flowchart TB
    CLI["🖥️ app/main.cpp"]
    ENG["🎛️ StorageEngine<br/><b>Facade</b> · possède les ressources mémoire"]
    FAC["🏭 StorageFactory<br/><b>Factory</b> · unique_ptr"]
    DEC["📊 InstrumentedStorage<br/><b>Decorator</b> · latences"]
    IS(["🔌 IStorage<br/><b>Strategy</b>"])
    T["🌳 TreeStorage"]
    H["#️⃣ HashStorage"]
    Y["🧬 HybridStorage"]
    CR["🔢 CountingResource<br/>pmr · allocations / octets"]
    POOL["🧱 pool / monotonic<br/>pmr"]

    CLI --> ENG
    ENG --> FAC
    ENG --> DEC
    DEC --> IS
    IS --- T
    IS --- H
    IS --- Y
    ENG --> CR
    CR --> POOL
    T -.alloue via.-> CR
    H -.alloue via.-> CR
    Y -.alloue via.-> CR
```

| Pattern | Réalisation | Compromis assumé |
|---|---|---|
| **Facade** | `StorageEngine` : API unique + propriété des ressources pmr | ni copie ni déplacement (les conteneurs pointent vers les ressources membres) |
| **Strategy** | `IStorage` : Tree / Hash / Hybrid | un appel virtuel par opération |
| **Factory** | `StorageFactory` : propriété explicite via `unique_ptr` | un seul point à modifier pour ajouter une stratégie |
| **Decorator** | `InstrumentedStorage` : compteur + chronomètre RAII | surcoût par appel, mesuré plus bas |

### Contrat commun (`IStorage`)

| Code | Opération | Sémantique |
|:--:|---|---|
| F01 | `put(id, data)` | insère ou remplace ; `true` si la clé est nouvelle |
| F02 | `get(id)` | `optional<SensorData>` (une **copie**) |
| F03 | `erase(id)` | `false` si absente (ce n'est pas une erreur) |
| F04 | `range(low, high)` | clés de `[low, high]` triées ; `StorageError` si intervalle inversé |
| F05 | `forEachOrdered` | parcours croissant |
| F06 | `size` / `clear` | taille, libération des données |
| F07 | `validate` | vérifie la cohérence des index |
| F08 | `metrics` / `memoryReport` | latences et allocations |

### Modèle et validation

```cpp
struct SensorData { double speed; double flow; double occupancy; };
// speed ∈ [0, 300] km/h · flow ∈ [0, 20000] véh/h · occupancy ∈ [0, 100] %
// id > 0 · NaN et infini refusés
```

Toutes les lectures renvoient des **copies** : l'appelant ne détient jamais de pointeur vers l'intérieur d'un conteneur.

---

## 🧬 Le moteur hybride

Le cœur du projet : **deux index sur les mêmes objets**, sans jamais dupliquer un `SensorData`.

```mermaid
flowchart LR
    subgraph H["🧬 HybridStorage"]
        direction LR
        P["#️⃣ primary_<br/>unordered_map&lt;int, SensorData&gt;<br/><b>PROPRIÉTAIRE</b>"]
        O["🌳 ordered_<br/>map&lt;int, const SensorData*&gt;<br/><i>observateur, non propriétaire</i>"]
    end
    O -- "pointe vers l'adresse stable" --> P
    GET["get(id) · O(1)"] --> P
    RNG["range(low, high) · O(log n + k)"] --> O
```

| Besoin | Index utilisé | Complexité |
|---|---|---|
| Recherche exacte | `primary_` (hachage) | O(1) moyen |
| Intervalle, parcours ordonné | `ordered_` (arbre) | O(log n + k) |

### 🔐 Pourquoi c'est sûr

- **Adresses stables :** dans un `unordered_map`, un `rehash` invalide les **itérateurs** mais **pas les pointeurs** vers les éléments. `ordered_` peut donc stocker `&primary_[k]`.
- **Ordre de destruction :** `ordered_` est déclaré **après** `primary_` : il est détruit **avant** les objets qu'il désigne.
- **Invariant** (vérifié par `validate()`) : mêmes clés dans les deux index et `ordered_[k] == &primary_[k]`.

### ↩️ Garantie forte d'exception (rollback)

```mermaid
sequenceDiagram
    actor C as Client
    participant H as HybridStorage
    participant P as primary_ (hachage)
    participant O as ordered_ (arbre)
    C->>H: put(id, data)
    H->>H: checkKey, checkData
    H->>P: find(id)
    alt clé existante
        H->>P: remplace sur place (aucune allocation)
        H-->>C: false
    else nouvelle clé
        H->>P: emplace(id, data)
        H->>O: emplace(id, adresse)
        alt succès
            H-->>C: true
        else exception (mémoire)
            H->>P: erase(it) : ROLLBACK
            H-->>C: exception relancée
        end
    end
```

Cette garantie est **testée par injection de pannes** : une `FailingResource` accepte *N* allocations puis lève `std::bad_alloc`. Le test fait échouer la 1ʳᵉ, la 2ᵉ, la 3ᵉ allocation de chaque insertion, et vérifie après chaque échec que la taille, la recherche et `validate()` sont inchangés, et qu'aucun bloc ne fuit.

---

## 🕵️ Audit mémoire C1 → C8

Huit incidents reproduits dans des **programmes isolés** (jamais liés au moteur) : une version fautive (`bad`) et une version corrigée (`fix`). `./scripts/run_audit.sh` exécute tout.

| Cas | Incident | Outil | Verdict `bad` | Correction |
|:--:|---|---|---|---|
| **C1** | itérateur utilisé après `erase` | ASan | `heap-use-after-free` | `it = erase(it)` |
| **C2** | itérateur d'`unordered_map` invalidé par `rehash` | `-D_GLIBCXX_DEBUG` | itérateur *singular* | redemander `find()` |
| **C3** | pointeur observateur après destruction | ASan | `heap-use-after-free` | `weak_ptr` + `lock()` |
| **C4** | cycle de propriété `shared_ptr` | ASan/LSan | fuite de 2 blocs | `weak_ptr` pour le lien retour |
| **C5** | ressource pmr détruite avant le conteneur | ASan | `heap-use-after-free` | déclarer la ressource **avant** |
| **C6** | exception entre deux index | invariant | `hache=1, ordonne=0 (INCOHERENT)` | rollback |
| **C7** | destruction récursive profonde | ASan | `stack-overflow` | destruction itérative |
| **C8** | data race | TSan | `data race` | `std::mutex` + `lock_guard` |

```text
c1_iterator_erase      bad: code 1    fix: code 0   OK
c2_rehash              bad: code 134  fix: code 0   OK
c3_observer            bad: code 1    fix: code 0   OK
c4_cycle               bad: code 1    fix: code 0   OK
c5_pmr_lifetime        bad: code 1    fix: code 0   OK
c6_two_indexes         bad: code 1    fix: code 0   OK
c7_deep_destruction    bad: code 1    fix: code 0   OK
c8_data_race           bad: code 66   fix: code 0   OK
```

Les sorties complètes des sanitizers sont dans [`docs/resultats/audit/`](docs/resultats/audit/).

---

## ✅ Tests

```text
[ OK ] moteur vide
[ OK ] insertion, mise a jour, suppression
[ OK ] intervalles et ordre
[ OK ] donnees invalides
[ OK ] operations aleatoires + invariants
[ OK ] injection d'exceptions (tree)
[ OK ] injection d'exceptions (hash)
[ OK ] injection d'exceptions (hybrid)
[ OK ] remplacement sans memoire
[ OK ] hybride apres rehash
[ OK ] metriques et memoire
3964 verifications, 0 echec(s)
```

- Chaque test fonctionnel tourne sur **3 stratégies × 3 allocateurs × avec/sans options**.
- Les opérations aléatoires sont comparées à un `std::map` de référence, avec `validate()` après **chaque** modification.
- Compilation avec `-fno-sanitize-recover=all` : toute erreur détectée arrête le programme.

---

## ⏱️ Benchmarks

> **Méthode :** Release, **sans sanitizers**, jeux de données préparés hors des zones chronométrées (graine fixe), **7 répétitions**, médiane et quartiles conservés, résultats bruts fournis (`brut_*.csv`), chaque mesure vérifie son résultat. Un processus séparé par mesure de mémoire.
>
> **Machine :** Linux 6.18, g++ 13.3, Intel Xeon @ 2.10 GHz, 2 cœurs, L2 4 Mio, 7.8 Gio de RAM.

### Médianes pour n = 1 000 000 (ms)

| Expérience | 🌳 Tree | #️⃣ Hash | 🧬 Hybrid |
|---|--:|--:|--:|
| Insertion (aléatoire) | 950.5 | **404.1** | 1257.3 |
| Insertion (croissant) | 269.4 | **57.6** | 271.5 |
| Recherche (succès) | 1179.5 | **52.0** | 68.8 |
| Recherche (échec) | 1164.2 | **51.4** | 72.4 |
| Suppression (aléatoire) | 996.7 | **174.9** | 1140.3 |
| Intervalle étroit (20 requêtes) | **0.062** | 1044.7 | 0.083 |
| Intervalle large (20 requêtes) | **342.4** | 1268.8 | 352.6 |

```text
Recherche exacte (succès), n = 1 000 000        Intervalle étroit, n = 1 000 000
tree   ████████████████████████  1179.5 ms      tree   ▏                         0.06 ms
hash   █                           52.0 ms      hash   ████████████████████████ 1044.7 ms
hybrid █▍                          68.8 ms      hybrid ▏                         0.08 ms
```

### 🏆 Ce que montrent les mesures

- **Hybrid** obtient **le meilleur des deux mondes en lecture** : recherche ≈ **17×** plus rapide que l'arbre (68.8 contre 1179.5 ms) et intervalles étroits à la vitesse de l'arbre (0.083 contre 0.062 ms), alors que le hachage met 1044.7 ms.
- Le **prix** est l'écriture : insertion aléatoire ≈ **+32 %** par rapport à l'arbre seul (1257 contre 951 ms), car il faut maintenir deux index.
- Le **hachage seul** est le plus rapide pour insérer, chercher et supprimer, mais il est **inutilisable pour les intervalles** (balayage complet, O(n)).
- L'arbre est lent en accès exact à grande taille : la profondeur de l'arbre et les **sauts de pointeurs** (mauvaise localité cache) dominent, d'où un écart bien supérieur à la seule différence de complexité.

### 🎛️ Coût du Decorator (n = 1 000 000, ms)

| Opération | Stratégie | Sans | Avec | Rapport |
|---|---|--:|--:|--:|
| Insertion | tree | 1167.8 | 1358.4 | ×1.16 |
| Insertion | hash | 245.4 | 360.5 | ×1.47 |
| Recherche | tree | 1178.1 | 1353.5 | ×1.15 |
| Recherche | hash | 51.3 | 496.2 | ×9.7 |
| Recherche | hybrid | 61.8 | 502.5 | ×8.1 |

Le Decorator coûte un chronométrage par appel : négligeable devant une opération lente (arbre), **dominant** devant une opération très rapide (hachage). Il se mesure, il ne se suppose pas.

### Graphiques

<div align="center">

![Insertion](docs/resultats/graphique_insertion.png)

![Accès](docs/resultats/graphique_acces.png)

![Intervalle](docs/resultats/graphique_intervalle.png)

![Allocateurs](docs/resultats/graphique_allocateurs.png)

</div>

Résultats complets : [`resume.csv`](docs/resultats/resume.csv) (médiane, Q1, Q3, min, max) et les trois fichiers `brut_*.csv`.

---

## 🧱 Mémoire et allocateurs pmr

Une `CountingResource` (ressource pmr instrumentée) compte **allocations, désallocations, octets cumulés et octets en cours**, à **deux niveaux** :

```mermaid
flowchart LR
    C["📦 Conteneur"] --> R1["🔢 containerCounter_<br/>ce que le conteneur demande"]
    R1 --> P["🧱 pool / monotonic"]
    P --> R2["🔢 upstreamCounter_<br/>ce qui part vers new/delete"]
    R2 --> OS["🖥️ new / delete"]
```

### Empreinte mémoire (n = 1 000 000)

| Stratégie | Octets demandés | RSS (allocateur standard) | Allocations conteneur |
|---|--:|--:|--:|
| 🌳 Tree | 64 000 000 | 74 084 Kio | 1 000 000 |
| #️⃣ Hash | 51 577 224 | 54 140 Kio | 1 000 017 |
| 🧬 Hybrid | 99 577 224 | 116 640 Kio | 2 000 017 |

**Surcoût du second index :** Hybrid demande ≈ **1.56×** les octets de l'arbre (≈ 1.57× en RSS). C'est le prix mesuré de l'accès en O(1) **et** de l'ordre.

### Allocateurs (n = 1 000 000, ms)

| Expérience | Stratégie | `standard` | `pool` | `monotonic` |
|---|---|--:|--:|--:|
| Insertion | tree | 1175.5 | 975.9 | **805.7** |
| Insertion | hash | 222.7 | 195.3 | **177.6** |
| Destruction | tree | 120.6 | 177.7 | **47.5** |
| Destruction | hybrid | 481.0 | 272.0 | **109.2** |

- **`monotonic`** est le plus rapide (allocation par simple avancement de pointeur, libération globale), mais **ne rend pas la mémoire** avant sa propre destruction.
- **`pool`** réduit fortement le nombre d'appels amont (ex. 1 000 000 d'allocations conteneur pour 79 allocations amont sur l'arbre), mais conserve sa mémoire après `erase`.
- L'ordre de déclaration des membres de `StorageEngine` garantit que le conteneur disparaît **avant** sa ressource (cas **C5**).

---

## 🎮 Démo console

```text
=== Moteur trafic [hybrid] 20 capteur(s) ===
1.put 2.get 3.erase 4.range 5.liste ordonnee 6.clear
7.validate 8.metriques 9.changer de moteur 10.demo 0.quitter
Choix : 8
put   : 20 appels, 18014.8 ns en moyenne
range : 1 appels, 65022 ns
Conteneurs : 42 allocations, 1 liberations, 1992 octets en cours
Amont      : 42 allocations, 1992 octets en cours
```

Le menu permet de **changer de moteur à chaud** (stratégie × allocateur), de lancer `validate`, et d'afficher métriques et empreinte mémoire.

---

## 🗂️ Organisation du dépôt

```text
trafic/
├── include/ src/   🧠 moteur           ├── audit/    🕵️ incidents C1 à C8
├── app/            🖥️ console           ├── scripts/  🔧 audit, mesures, analyse
├── tests/          ✅ tests, pannes     ├── bench/    ⏱️ mesures
└── docs/           📚 rapport, UML, résultats
```

### 📦 Résultats fournis (`docs/resultats`)

`brut_*.csv` (toutes les répétitions) · `resume.csv` · `memoire.csv` · `machine.txt` · `tests_asan.txt` · `session_demo.txt` · `audit/*.txt` · graphiques `.png`

---

## ⚠️ Limites assumées

- **Non thread-safe** : le moteur n'est pas protégé pour la concurrence (le cas C8 illustre le problème ; `shared_mutex` serait la piste naturelle).
- Mesures réalisées sur **une seule machine** (2 cœurs, Linux) : les valeurs absolues varient, les tendances sont ce qui compte.
- Testé uniquement sous **Linux / g++ 13** ; la mesure RSS lit `/proc/self/status`.

---

<div align="center">

**Projet C++ avancé · 4ᵉ année Génie Logiciel**
*Strategy · Factory · Facade · Decorator · RAII · pmr · Sanitizers* 🚦

</div>
