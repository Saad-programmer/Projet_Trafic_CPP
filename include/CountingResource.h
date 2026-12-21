#pragma once
#include <cstddef>
#include <memory_resource>

struct MemoryStats {
    std::size_t allocations = 0;
    std::size_t deallocations = 0;
    std::size_t totalBytes = 0;  // octets demandés, cumulés
    std::size_t bytesInUse = 0;  // octets demandés et pas encore rendus
};

// Ressource pmr instrumentée : compte, puis transmet à la ressource "amont".
// Elle ne possède pas upstream, qui doit vivre plus longtemps qu'elle.
class CountingResource : public std::pmr::memory_resource {
public:
    explicit CountingResource(std::pmr::memory_resource* upstream = std::pmr::new_delete_resource());
    MemoryStats stats() const;

private:
    void* do_allocate(std::size_t bytes, std::size_t alignment) override;
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override;
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override;

    std::pmr::memory_resource* upstream_;
    MemoryStats stats_;
};
