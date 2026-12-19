#include "memory.h"

// TEMPORARY placeholders, replaced step by step
MemResult simulatePages(PageAlgo algo, const std::vector<int> &refs, int frameCount) {
    MemResult res;
    if (frameCount <= 0) {
        return res;
    }
    
    // FIFO for now; LRU, Clock and Optimal come in later steps
    std::vector<int> frames(frameCount, -1); // -1 means the frame is empty
    int nextReplacementIndex = 0; // FIFO: Rotating index
    std::vector<int> lastUsed(frameCount, -1); // LRU: Last used time for each frame
    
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
            lastUsed[hitIdx] = i;
            step.fault = false;
            step.replacedIndex = -1;
            ++res.hits;
        } else {
            int replacementIndex = 0;
            if (algo == PageAlgo::FIFO) {
                replacementIndex = nextReplacementIndex;
                nextReplacementIndex = (nextReplacementIndex + 1) % frameCount;
            } else if (algo == PageAlgo::LRU) {
                // Smallest last = Used longest ago (empty frames are -1)
                for (int f = 1; f < frameCount; f++) {
                    if (lastUsed[f] < lastUsed[replacementIndex]) {
                        replacementIndex = f;
                    }
                }
            } else {
                // Optimal: Replace the page used farthest in the future
                int farthest = -1;
                for (int f = 0; f < frameCount; f++) {
                    if (frames[f] == -1) {
                        replacementIndex = f; // Empty frame found, use it
                        break;
                    }
                    int next = static_cast<int>(refs.size());
                    for (int j = i + 1; j < static_cast<int>(refs.size()); j++) {
                        if (refs[j] == frames[f]) {
                            next = j;
                            break;
                        }
                    }
                    if (next > farthest) {
                        farthest = next;
                        replacementIndex = f;
                    }
                }
            }
            frames[replacementIndex] = ref;
            lastUsed[replacementIndex] = i;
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