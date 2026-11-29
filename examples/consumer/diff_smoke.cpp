// The diff-layer consumer smoke (GATE 4 car I6 machine J1). Built by
// examples/consumer against the INSTALLED package only (find_package(qmn) +
// target_link_libraries(qmn::diff)), so it proves what a promotion to a REAL
// export has to prove and nothing else: the headers INSTALL and COMPILE outside
// this repository, the symbols LINK without the consumer also linking the view,
// and the CONTRACTS the public headers state hold for a caller who never saw
// the implementation. Headless (QtCore only, no widgets). Exit 0 = all passed.
//
// WHY THIS TU EXISTS AT ALL: PLAN's I6 opening record names the promotion's
// honest face — an app that lives ONLY on the exported surface must be able to
// ask the layer. The layer's arithmetic was pinned from INSIDE the repo by
// tst_diff for four cars; a promotion whose only witness is an in-repo test has
// proven the CMake edit, not the export. So every CHECK below reads a sentence
// the PUBLIC header states, and none of them reaches for anything the header
// keeps internal (the Myers kernel, MyersCore.hpp, is deliberately NOT
// installed — a consumer who could include it would be reading a second,
// uncontracted face).
//
// A FACE THE FIRST DRAFT OF THIS TU GOT WRONG, AND WHAT THE FIX TEACHES: the
// drafts' hand-picked expectations ("inserting one line costs 2 edits", "one
// changed word costs 1 token") were WRONG, and the shipped code was RIGHT —
// inserting one line is ONE edit (a pure hunk: one 0 on one side, a 1 on the
// other), and replacing one word is TWO token edits (a delete plus an insert).
// A consumer that reads Σ-counts as a RATIO must count in the layer's units,
// so the pins below state the layer's numbers, not the intuitive ones.

#include <QStringList>
#include <QVector>

#include <cstdio>

#include "diff/LineDiff.hpp"
#include "diff/WordDiff.hpp"

namespace {
int failures = 0;
} // namespace

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::fprintf(stderr, "FAILED: %s (line %d)\n", #cond, __LINE__); \
            ++failures;                                                      \
        }                                                                    \
    } while (false)

// The public header states the auto budget as the trace-memory guard for
// editBudget < 0; a consumer sizing a compute reads THESE numbers, so they are
// part of the installed face (compile-time, so a rename cannot hide).
static_assert(qmn::diff::LineDiff::kAutoEditBudget == 2048,
              "the installed LineDiff auto budget moved: a consumer sizing its "
              "compute reads this constant, so its value is public contract");
static_assert(qmn::diff::WordDiff::kAutoEditBudget == 256,
              "the installed WordDiff auto budget moved (same law)");

namespace {

// THE IDENTITY THE PROMOTION PUTS ON THE PUBLIC FACE. `Result` carries no edit
// distance, and the app-side consumer of THIS car (the rename arithmetic) reads
// one: D = Σ(originalCount + modifiedCount) over the hunks — deletions plus
// insertions, the header's own vocabulary. Pinned OUTSIDE the repository, next
// to the header that promises minimality, so the derivation is not an in-repo
// rumour.
int editsOf(const qmn::diff::LineDiff::Result& r)
{
    int d = 0;
    for (const qmn::diff::LineDiff::Hunk& h : r.hunks)
        d += h.originalCount + h.modifiedCount;
    return d;
}

// The row-table laws a reader outside the library can actually verify: the
// rows project onto the COMPLETE line sequence on each side once the -1 cells
// are skipped, and the hunks stay maximal, non-overlapping and increasing.
void checkRowsProject(const qmn::diff::LineDiff::Result& r,
                      const QStringList& a, const QStringList& b)
{
    QStringList pa, pb;
    for (const qmn::diff::LineDiff::Row& row : r.rows) {
        if (row.originalLine >= 0)
            pa << a.at(row.originalLine);
        if (row.modifiedLine >= 0)
            pb << b.at(row.modifiedLine);
    }
    CHECK(pa == a);
    CHECK(pb == b);
}

void checkHunksOrdered(const qmn::diff::LineDiff::Result& r,
                       const QStringList& a, const QStringList& b)
{
    int prevAEnd = 0, prevBEnd = 0;
    for (const qmn::diff::LineDiff::Hunk& h : r.hunks) {
        CHECK(h.originalCount > 0 || h.modifiedCount > 0); // not a fake hunk
        CHECK(h.originalLine >= prevAEnd);
        CHECK(h.modifiedLine >= prevBEnd);
        CHECK(h.originalLine + h.originalCount <= a.size());
        CHECK(h.modifiedLine + h.modifiedCount <= b.size());
        prevAEnd = h.originalLine + h.originalCount;
        prevBEnd = h.modifiedLine + h.modifiedCount;
    }
}

} // namespace

int main()
{
    // --- 1. the pure-insert face: adding ONE line costs ONE edit, and the
    //        0-count side is what makes the hunk pure (the exact law the
    //        view's change marks read, and the law J2's ratio will read) ----
    const QStringList a = {QStringLiteral("alpha"), QStringLiteral("bravo"),
                           QStringLiteral("charlie"), QStringLiteral("delta"),
                           QStringLiteral("echo")};
    const QStringList b = {QStringLiteral("alpha"), QStringLiteral("bravo"),
                           QStringLiteral("xray"),   QStringLiteral("charlie"),
                           QStringLiteral("delta"), QStringLiteral("echo")};
    const auto r = qmn::diff::LineDiff::compute(a, b);
    CHECK(r.hunks.size() == 1);
    if (r.hunks.size() == 1) {
        const auto& h = r.hunks.at(0);
        CHECK(h.originalCount == 0); // PURE insert
        CHECK(h.modifiedCount == 1);
        CHECK(h.originalLine == 2); // the insertion POINT
        CHECK(h.modifiedLine == 2);
    }
    CHECK(!r.budgetExhausted);
    CHECK(r.rows.size() == 6); // 5 aligned rows + the inserted line's row
    const int edits = editsOf(r);
    CHECK(edits == 1); // ONE edit: not two — the unit a ratio must use
    checkRowsProject(r, a, b);
    checkHunksOrdered(r, a, b);

    // --- 2. PAIR SYMMETRY: asking the same PAIR the other way round answers
    //        the SAME number. A distance that depended on which side you
    //        handed first would make every consumer's threshold meaningless.
    const auto rev = qmn::diff::LineDiff::compute(b, a);
    CHECK(rev.hunks.size() == 1);
    if (rev.hunks.size() == 1) {
        CHECK(rev.hunks.at(0).originalCount == 1); // the same story, deleted
        CHECK(rev.hunks.at(0).modifiedCount == 0);
    }
    CHECK(editsOf(rev) == edits); // D is a property of the PAIR
    CHECK(!rev.budgetExhausted);

    // --- 3. a two-edit pure pair, both directions (insert two lines, delete
    //        two lines) --------------------------------------------------
    const QStringList c = {QStringLiteral("one"), QStringLiteral("two")};
    const QStringList d = {QStringLiteral("one"), QStringLiteral("A"),
                           QStringLiteral("B"), QStringLiteral("two")};
    const auto ins = qmn::diff::LineDiff::compute(c, d);
    CHECK(ins.hunks.size() == 1 && editsOf(ins) == 2);
    CHECK(ins.hunks.at(0).originalCount == 0 && ins.hunks.at(0).modifiedCount == 2);
    const auto del = qmn::diff::LineDiff::compute(d, c);
    CHECK(del.hunks.size() == 1 && editsOf(del) == 2);
    CHECK(del.hunks.at(0).originalCount == 2 && del.hunks.at(0).modifiedCount == 0);

    // --- 4. THE BUDGET FACE, read as the header states it: an exhausted
    //        result stays VALID, just coarser — and, a fact the first draft
    //        of this TU missed, the fallback does NOT lie about COST. Here the
    //        optimum happens to equal the fallback's cost (the middle regions
    //        share NO line, so 2 deletes + 2 inserts is the answer either
    //        way), and an exhausted compute says so OUT LOUD via
    //        budgetExhausted rather than silently changing the shape. An app
    //        that divides by D (the rename ratio) needs to know that the
    //        number stays honest when the search gives up. ----------------
    const QStringList x = {QStringLiteral("k1"), QStringLiteral("m1"),
                           QStringLiteral("m2"), QStringLiteral("k2")};
    const QStringList y = {QStringLiteral("k1"), QStringLiteral("n1"),
                           QStringLiteral("n2"), QStringLiteral("k2")};
    const auto capped = qmn::diff::LineDiff::compute(x, y, 0);
    CHECK(capped.budgetExhausted);
    CHECK(capped.hunks.size() == 1); // ONE replace block over the region
    if (capped.hunks.size() == 1) {
        CHECK(capped.hunks.at(0).originalLine == 1
              && capped.hunks.at(0).originalCount == 2);
        CHECK(capped.hunks.at(0).modifiedLine == 1
              && capped.hunks.at(0).modifiedCount == 2);
    }
    const auto autoSolve = qmn::diff::LineDiff::compute(x, y);
    CHECK(editsOf(autoSolve) == editsOf(capped)); // honest cost, same shape
    CHECK(autoSolve.hunks.size() == capped.hunks.size());
    checkRowsProject(capped, x, y); // exhaustion loses NO line

    // --- 5. the degenerate shapes a caller hits first ----------------------
    CHECK(qmn::diff::LineDiff::compute(a, a).hunks.isEmpty());
    CHECK(qmn::diff::LineDiff::compute(a, a).rows.size() == a.size());
    CHECK(editsOf(qmn::diff::LineDiff::compute(a, a)) == 0);
    const auto onlyAdd = qmn::diff::LineDiff::compute({}, b);
    CHECK(onlyAdd.hunks.size() == 1);
    if (onlyAdd.hunks.size() == 1) {
        CHECK(onlyAdd.hunks.at(0).originalLine == 0 // the insertion point
              && onlyAdd.hunks.at(0).originalCount == 0);
        CHECK(onlyAdd.hunks.at(0).modifiedCount == b.size());
    }
    CHECK(editsOf(onlyAdd) == b.size()); // all inserts
    CHECK(qmn::diff::LineDiff::compute({}, {}).hunks.isEmpty());

    // --- 6. WordDiff: token edges TILE the line (every code unit belongs to
    //        exactly one token), spans are line-local/increasing/non-
    //        overlapping, and changedTokens is the token edit distance ------
    const QString wa = QStringLiteral("foo bar baz");
    const QString wb = QStringLiteral("foo qux baz");
    const auto tokens = qmn::diff::WordDiff::tokenize(wa);
    int tiled = 0;
    bool tiledEdges = true;
    for (int i = 0; i < tokens.size(); ++i) {
        tiled += tokens.at(i).end - tokens.at(i).start;
        if (tokens.at(i).start >= tokens.at(i).end)
            tiledEdges = false;
        if (i > 0 && tokens.at(i).start != tokens.at(i - 1).end)
            tiledEdges = false;
    }
    CHECK(tiledEdges);
    CHECK(tiled == wa.size());
    CHECK(tokens.size() == 5); // 3 words + 2 whitespace runs
    const auto w = qmn::diff::WordDiff::compute(wa, wb);
    // ONE changed word is TWO token edits (a delete + an insert) — the unit
    // the header counts in, pinned so no consumer reads it as 1.
    CHECK(w.changedTokens == 2);
    CHECK(!w.budgetExhausted);
    CHECK(w.originalSpans.size() == 1 && w.modifiedSpans.size() == 1);
    if (w.originalSpans.size() == 1 && w.modifiedSpans.size() == 1) {
        CHECK(w.originalSpans.at(0).start == 4 && w.originalSpans.at(0).end == 7);
        CHECK(w.modifiedSpans.at(0).start == 4 && w.modifiedSpans.at(0).end == 7);
    }
    // A ONE-SIDED word change: deleting a word leaves the MODIFIED side with
    // no span at all (the shape a consumer must not mistake for "no change").
    const auto wDel = qmn::diff::WordDiff::compute(
        QStringLiteral("alpha bravo charlie"), QStringLiteral("alpha charlie"));
    CHECK(wDel.originalSpans.size() == 1);
    CHECK(wDel.modifiedSpans.isEmpty());
    CHECK(wDel.changedTokens == 2);

    // --- 7. the word engine's exhaustion face: ONE whole-line span per
    //        non-empty side, changedTokens degenerating to the token counts
    //        summed (the header states this, the installed code must hold) --
    const auto wc = qmn::diff::WordDiff::compute(wa, wb, 0);
    CHECK(wc.budgetExhausted);
    CHECK(wc.originalSpans.size() == 1 && wc.modifiedSpans.size() == 1);
    if (wc.originalSpans.size() == 1)
        CHECK(wc.originalSpans.at(0).start == 0
              && wc.originalSpans.at(0).end == wa.size());
    CHECK(wc.changedTokens == qmn::diff::WordDiff::tokenize(wa).size()
                             + qmn::diff::WordDiff::tokenize(wb).size());
    CHECK(qmn::diff::WordDiff::compute(wa, wa).originalSpans.isEmpty());
    CHECK(qmn::diff::WordDiff::compute(wa, wa).changedTokens == 0);

    // --- 8. THE ONE THING THAT MUST STAY CLOSED: MyersCore.hpp is the shared
    //        internal kernel of the two shipped classes and is deliberately
    //        NOT installed. The line below is a COMMENT, and the build of
    //        this TU against the installed prefix is the proof — uncommenting
    //        it breaks the consumer build, which is the promotion keeping its
    //        seam honest from outside the repository.
    // #include "diff/MyersCore.hpp"

    if (failures) {
        std::fprintf(stderr, "qmn diff consumer smoke: %d check(s) FAILED\n",
                     failures);
        return 1;
    }
    std::printf("qmn diff consumer smoke OK (installed package: D=%d pure "
                "insert, D=%d reversed pair, %d coarse edits pinned honest, "
                "%d token edits for one changed word, no kernel header)\n",
                edits, editsOf(rev), editsOf(capped), w.changedTokens);
    return 0;
}
