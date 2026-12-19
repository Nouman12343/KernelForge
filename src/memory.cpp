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
    std::vector<int> refBit(frameCount, 0); // Clock: One second-chance bit per frame
    int hand = 0; // Clock: The hand position
    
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
            refBit[hitIdx] = 1;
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
            } else if (algo == PageAlgo::Clock) {
                // Skip frames with bit 1 set, clearing them.
                while (refBit[hand] == 1) {
                    refBit[hand] = 0;
                    hand = (hand + 1) % frameCount;
                }
                replacementIndex = hand;
                hand = (hand + 1) % frameCount;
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
            refBit[replacementIndex] = 1;
            step.fault = true;
            step.replacedIndex = replacementIndex;
            ++res.faults;
        }

        step.frames = frames;
        res.steps.push_back(step);

    }
    return res;
}

std::vector<int> beladyCurve(const std::vector<int> &refs, int maxFrames) {
    std::vector<int> curve;
    for (int f = 1; f <= maxFrames; f++) {
        curve.push_back(simulatePages(PageAlgo::FIFO, refs, f).faults);
    }
    return curve;
}