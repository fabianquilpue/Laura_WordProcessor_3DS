#pragma once
#include "text_style.hpp"
#include <cstddef>
#include <vector>

namespace laura {
struct FormatRun {
    std::size_t begin,end; // half-open byte range, at UTF-8 character boundaries
    TextStyle style;
};

bool equalStyle(const TextStyle& a,const TextStyle& b) noexcept;

// Sparse, canonical runs. Uncovered bytes have no explicit style.
// All edits use byte offsets. The caller supplies valid UTF-8 boundaries.
// No hardware dependency, no global document state, no file I/O.
class FormatRuns {
public:
    const std::vector<FormatRun>& runs() const noexcept { return runs_; }
    // Index of the first run ending strictly after offset, or runs().size().
    std::size_t firstAffected(std::size_t offset) const noexcept;
    const TextStyle* find(std::size_t offset) const noexcept;
    void clear() noexcept { runs_.clear(); }
    void assign(std::size_t begin,std::size_t end,const TextStyle& style);
    void clearRange(std::size_t begin,std::size_t end);
    // Insert an unstyled gap; existing runs shift right. Caller assigns its style.
    void insert(std::size_t position,std::size_t length);
    // Erase bytes and shift the suffix left.
    void erase(std::size_t begin,std::size_t end);
    bool invariant() const noexcept;
private:
    std::vector<FormatRun> runs_;
    static void append(std::vector<FormatRun>& out,FormatRun run);
};
}
