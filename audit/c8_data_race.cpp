// C8 : data race sur un objet partagé. Compiler avec -fsanitize=thread.
#include <cstring>
#include <iostream>
#include <mutex>
#include <thread>

int main(int argc, char** argv) {
    const bool bad = argc > 1 && std::strcmp(argv[1], "bad") == 0;
    long counter = 0;
    std::mutex mutex;
    auto work = [&] {
        for (int i = 0; i < 100000; ++i) {
            if (bad) {
                ++counter;  // FAUX : accès concurrent non protégé
            } else {
                std::lock_guard<std::mutex> lock(mutex);  // RAII
                ++counter;
            }
        }
    };
    std::thread first(work);
    std::thread second(work);
    first.join();
    second.join();
    std::cout << "compteur = " << counter << " (attendu 200000)\n";
}
