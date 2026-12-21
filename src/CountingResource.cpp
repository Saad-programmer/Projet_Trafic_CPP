#include "CountingResource.h"

CountingResource::CountingResource(std::pmr::memory_resource* upstream) : upstream_(upstream) {}

MemoryStats CountingResource::stats() const { return stats_; }

void* CountingResource::do_allocate(std::size_t bytes, std::size_t alignment) {
    void* pointer = upstream_->allocate(bytes, alignment);  // peut lever bad_alloc
    ++stats_.allocations;  // compté seulement si l'allocation a réussi
    stats_.totalBytes += bytes;
    stats_.bytesInUse += bytes;
    return pointer;
}

void CountingResource::do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) {
    upstream_->deallocate(pointer, bytes, alignment);
    ++stats_.deallocations;
    stats_.bytesInUse -= bytes;
}

bool CountingResource::do_is_equal(const std::pmr::memory_resource& other) const noexcept {
    return this == &other;
}
