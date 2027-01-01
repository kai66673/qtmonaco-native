#include "view/CharWidth.hpp"

namespace qmn::view {

// The generated table: sorted non-overlapping {lo, hi, w} ranges for w in
// {0, 2}; any code point outside them is width 1. Internal to this TU — the
// two functions below are the whole door.
#include "view/CharWidthData.inc"

int codePointCellWidth(char32_t cp)
{
    if (cp > 0x10FFFFu)
        return 1; // defensive: an out-of-Unicode char32 is nobody's cell
    constexpr int n = int(sizeof(kCharWidthRanges) / sizeof(kCharWidthRanges[0]));
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        const int mid = lo + (hi - lo) / 2;
        const auto& r = kCharWidthRanges[mid];
        if (cp < r.lo)
            hi = mid - 1;
        else if (cp > r.hi)
            lo = mid + 1;
        else
            return r.w;
    }
    return 1;
}

int clusterCellWidth(const QString& text, int start, int end)
{
    int width = 0;
    bool vs16 = false;
    bool vs15 = false;
    for (int i = start; i < end; ) {
        const QChar u = text.at(i);
        char32_t cp = u.unicode();
        if (u.isHighSurrogate() && i + 1 < end && text.at(i + 1).isLowSurrogate()) {
            cp = QChar::surrogateToUcs4(u, text.at(i + 1));
            i += 2;
        } else {
            ++i;
        }
        if (cp == 0xFE0Fu)
            vs16 = true;
        else if (cp == 0xFE0Eu)
            vs15 = true;
        width = width > codePointCellWidth(cp) ? width : codePointCellWidth(cp);
    }
    if (vs16 && !vs15) // VS15 wins if both ride one cluster (degenerate)
        width = 2;     // emoji presentation forced (owner rule, W1 opening)
    return width > 1 ? 2 : width;
}

} // namespace qmn::view
