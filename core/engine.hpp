// hft-core/core/engine.hpp
#pragma once
#include "orderbook/include/orderbook.hpp"
#include "queues/spsc.hpp"
#include "queues/mpmc.hpp"
#include "types.hpp"

class HftCore {
    Orderbook book;
    SPSCQueue<Message> input_queue;
    MPMCQueue<Signal> output_queue;

public:
    void run(); // обрабатывает input_queue → обновляет book → генерирует сигналы
};