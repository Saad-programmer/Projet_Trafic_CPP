// C1 : itérateur utilisé après erase.   Usage : ./c1 bad | fix
#include <cstring>
#include <iostream>
#include <map>

int main(int argc, char** argv) {
    const bool bad = argc > 1 && std::strcmp(argv[1], "bad") == 0;
    std::map<int, double> speeds{{1, 50.0}, {2, 60.0}, {3, 70.0}};
    if (bad) {
        auto it = speeds.find(2);
        speeds.erase(it);
        std::cout << it->second << '\n';  // FAUX : le nœud est détruit
    } else {
        auto next = speeds.erase(speeds.find(2));  // erase renvoie le suivant
        std::cout << "suivant : " << next->first << '\n';
    }
}
