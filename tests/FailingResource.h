#pragma once
#include <cstddef>
#include <memory_resource>
#include <new>

// Injection de pannes : accepte "budget" allocations, puis lève std::bad_alloc.
// Le moteur n'a besoin d'aucun code de test : il croit manquer de mémoire.
class FailingResource : public std::pmr::memory_resource {
public:
    void allow(long budget) { budget_ = budget; }  // -1 : illimité
    long liveBlocks() const { return live_; }

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        if (budget_ == 0) throw std::bad_alloc();
        void* pointer = std::pmr::new_delete_resource()->allocate(bytes, alignment);
        if (budget_ > 0) --budget_;
        ++live_;
        return pointer;
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        std::pmr::new_delete_resource()->deallocate(pointer, bytes, alignment);
        --live_;
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }

    long budget_ = -1;
    long live_ = 0;
};
