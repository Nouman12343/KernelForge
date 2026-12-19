#include "memory.h"

// TEMPORARY placeholders, replaced step by step
MemResult simulatePages(PageAlgo, const std::vector<int> &refs, int frameCount) {
    MemResult res;
    if (frameCount <= 0) {
        return res;
    }
    
    // FIFO for now; LRU, Clock and Optimal come in later steps
    std::vector<int> frames(frameCount, -1); // -1 means the frame is empty
    int nextReplacementIndex = 0; // FIFO: Rotating index
    
    for (int i = 0; i < static_cast<int>(refs.size()); i++) {
        int ref = refs[i];
        PageStep step;
        step.ref = ref;

        int hitIdx = -1;
        for (int f = 0; f < frameCount; f++) {
            if (frames[f] == ref) {
                hitIdx = f;
                break;
            }
        }

        if (hitIdx != -1) {
            step.fault = false;
            step.replacedIndex = -1;
            ++res.hits;
        } else {
            int replacementIndex = 0;
            if (algo == PageAlgo::FIFO) {
                replacementIndex = nextReplacementIndex;
                nextReplacementIndex = (nextReplacementIndex + 1) % frameCount;
            }
            frames[replacementIndex] = ref;
            step.fault = true;
            step.replacedIndex = replacementIndex;
            ++res.faults;
        }

        step.frames = frames;
        res.steps.push_back(step);

    }
    return res;
}

std::vector<int> beladyCurve(const std::vector<int> &, int) {
    return {};
}