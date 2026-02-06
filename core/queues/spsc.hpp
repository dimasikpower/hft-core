
#include <atomic>
#include <cstddef>

constexpr size_t CACHE_LINE_SIZE = 64;

template <typename T, size_t Capacity>
class spsc_queue_cached {
    static_assert(Capacity > 0, "Capacity must be greater than 0");
    static_assert((Capacity & (Capacity - 1)) == 0, "Capacity must be a power of two");

public:
    spsc_queue_cached() = default;
    spsc_queue_cached(const spsc_queue_cached&) = delete;
    spsc_queue_cached& operator=(const spsc_queue_cached&) = delete;

    bool push(const T& item) {
        const size_t current_write = write_pos_.load(std::memory_order_relaxed);
        
        // Check if full using cached read position
        if (current_write - cached_read_pos_ >= Capacity) {
            // Might be full - reload consumer's position
            cached_read_pos_ = read_pos_.load(std::memory_order_acquire);
            if (current_write - cached_read_pos_ >= Capacity) {
                return false; // Actually full
            }
        }

        // Write to buffer at wrapped position
        buffer_[current_write & (Capacity - 1)] = item;
        
        // Increment write position (monotonically increasing)
        write_pos_.store(current_write + 1, std::memory_order_release);
        return true;
    }

    bool pop(T& item) {
        const size_t current_read = read_pos_.load(std::memory_order_relaxed);
        
        // Check if empty using cached write position
        if (current_read >= cached_write_pos_) {
            // Might be empty - reload producer's position
            cached_write_pos_ = write_pos_.load(std::memory_order_acquire);
            if (current_read >= cached_write_pos_) {
                return false; // Actually empty
            }
        }

        // Read from buffer at wrapped position
        item = std::move(buffer_[current_read & (Capacity - 1)]);
        
        // Increment read position (monotonically increasing)
        read_pos_.store(current_read + 1, std::memory_order_release);
        return true;
    }

    [[nodiscard]] bool empty() const {
        return read_pos_.load(std::memory_order_relaxed) ==
               write_pos_.load(std::memory_order_acquire);
    }

    [[nodiscard]] bool full() const {
        const size_t w = write_pos_.load(std::memory_order_relaxed);
        const size_t r = read_pos_.load(std::memory_order_acquire);
        return w - r >= Capacity;
    }
    
    // Bonus: можем легко узнать сколько элементов в очереди!
    [[nodiscard]] size_t size() const {
        const size_t w = write_pos_.load(std::memory_order_relaxed);
        const size_t r = read_pos_.load(std::memory_order_acquire);
        return w - r;
    }

private:
    // Producer's cache line
    alignas(CACHE_LINE_SIZE) 
    std::atomic<size_t> write_pos_{0};    // Monotonically increasing
    size_t cached_read_pos_{0};           // Cached copy of read_pos_
    
    // Consumer's cache line
    alignas(CACHE_LINE_SIZE) 
    std::atomic<size_t> read_pos_{0};     // Monotonically increasing
    size_t cached_write_pos_{0};          // Cached copy of write_pos_
    
    // Buffer
    alignas(CACHE_LINE_SIZE) 
    T buffer_[Capacity];
};
