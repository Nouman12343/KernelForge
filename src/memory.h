#pragma once
#include <vector>

enum class PageAlgo {
    FIFO,
    LRU,
    Optimal,
    Clock
};

struct  PageStep {
    int ref;
    bool fault;
    std::vector<int> frames;
    int replacedIndex;
};

struct MemResult {
    std::vector<PageStep> steps;
    int faults = 0;
    int hits = 0;
};

MemResult simulatePages(PageAlgo algo, const std::vector<int> &refs, int frameCount);

// FIFO fault count for 1..maxFrames frames (used for the Belady check)
std::vector<int> beladyCurve(const std::vector<int> &refs, int maxFrames = 10);
