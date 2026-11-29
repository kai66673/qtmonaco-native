// The rename pairing pass (car I6 machine J2). See RenameMap.hpp for the laws;
// this file is the walk, the caps and the refusal names.

#include "RenameMap.hpp" // the app layer's own include style (a bare name inside
                         // src/app, like IdeWindow.cpp does — `src/` is also on
                         // the path, so "app/RenameMap.hpp" works too; one style)

#include "GitFace.hpp"   // the reader's refusal NAMES (the same vocabulary the HEAD
                         // side always used), mapped onto this TU's `rename-` faces
#include "diff/LineDiff.hpp" // THE PROMOTED LAYER, car I6 J1: this TU and this TU
                             // ONLY is where the app consumes `qmn::diff`; no diff
                             // type reaches IdeWindow.hpp

#include <QDir> // pairs are paths, and the text form of a pair is printed clean

#include <algorithm>

namespace qmn {
namespace app {

namespace {

// THE LINE SPLIT, spelled ONCE and used on BOTH sides: the window's readers already
// folded CRLF/CR to LF (the loader's law, pinned in car I5), so this split is on
// '\n' alone, and ONE trailing empty piece is dropped — a file that ends with a
// newline must not pose as having an extra line against a file that does not. A pin
// that fed the two sides through different splits would measure its own split, not
// the pairing.
QStringList linesOf(const QString& text)
{
    QStringList lines = text.split(QLatin1Char('\n'));
    if (lines.size() > 1 && lines.last().isEmpty())
        lines.removeLast();
    return lines;
}

// A reader's refusal name (the window's OWN gate names, the same vocabulary car I5
// pinned for a base read) mapped onto this TU's `rename-` prefixed names: the face
// a reader sees here always says which QUESTION it answers.
QString pairRefusalFor(const QString& readerFace)
{
    if (readerFace == GitFace::kFaceTooLarge)
        return RenameMap::kFaceTooLarge;
    if (readerFace == GitFace::kFaceBinary)
        return RenameMap::kFaceBinary;
    return RenameMap::kFaceUnreadable;
}

} // namespace

void RenameMap::setLimits(int candidateMax, int pairMax, int similarityMinPermille)
{
    candidateMax_ = qMax(0, candidateMax);
    pairMax_ = qMax(0, pairMax);
    similarityMinPermille_ = qBound(0, similarityMinPermille, 1000);
}

int RenameMap::similarityPermille(const QStringList& oldLines, const QStringList& newLines,
                                  bool* coarse)
{
    if (coarse)
        *coarse = false;
    const int denom = qMax(oldLines.size(), newLines.size());
    if (denom == 0)
        return -1; // THE EMPTY PAIR: no denominator, no verdict. Answering 1000
                   // ("identical") or 0 ("different") would both be an invention.
    // THE DERIVATION machine J1 pinned from the INSTALLED headers, applied here in
    // the open: the layer answers NO edit count of its own, so the app sums the
    // hunk counts (deletions plus insertions) — and the arithmetic stays in
    // INTEGER permille so a pin can NAME the number a threshold compared.
    const qmn::diff::LineDiff::Result r = qmn::diff::LineDiff::compute(oldLines, newLines);
    int d = 0;
    for (const qmn::diff::LineDiff::Hunk& h : r.hunks)
        d += h.originalCount + h.modifiedCount;
    if (coarse)
        *coarse = r.budgetExhausted;
    return int((qMax(0, denom - d) * 1000LL) / denom);
}

int RenameMap::autoEditBudget()
{
    return int(qmn::diff::LineDiff::kAutoEditBudget); // READ from the layer, not
}                                                    // re-declared here

void RenameMap::build(const QStringList& deletedPaths, const QStringList& addedPaths,
                      const QStringList& gitDeclaredNew, const QStringList& gitDeclaredOld,
                      const Reader& oldReader, const Reader& newReader)
{
    pairs_.clear();
    faceByPath_.clear();
    oldByPath_.clear();
    simByPath_.clear();
    deletedAll_ = deletedPaths;
    addedAll_ = addedPaths;
    deleted_.clear();
    added_.clear();
    computes_ = 0;
    pairSkips_ = 0;
    ambiguous_ = 0;

    // 1. GIT'S OWN PAIRS — first, and with NO arithmetic, NO threshold and NO text
    //    read. An `R ` row carries its ORIGINAL path on the wire (a field the I5
    //    parser used to skip), and the app REPEATS a truth git already paid for;
    //    re-scoring it would be the invention this gate refuses, wearing a number.
    QHash<QString, bool> pairedAlready;
    const int declared = qMin(gitDeclaredNew.size(), gitDeclaredOld.size());
    for (int i = 0; i < declared; ++i) {
        const QString added = gitDeclaredNew.at(i);
        const QString oldPath = gitDeclaredOld.at(i);
        if (added.isEmpty() || oldPath.isEmpty())
            continue;
        Pair p;
        p.newPath = added;
        p.oldPath = oldPath;
        p.similarityPermille = 1000; // the number is a formality; the `fromGit`
                                     // flag is what tells a reader this pair was
                                     // never computed
        p.fromGit = true;
        pairs_.push_back(p);
        faceByPath_.insert(added, QString()); // "" = a pair stands
        oldByPath_.insert(added, oldPath);
        simByPath_.insert(added, p.similarityPermille);
        pairedAlready.insert(added, true);
    }

    // 2. THE CANDIDATE POOLS, each side capped and the excess COUNTED. A path git
    //    already paired is not a candidate at all — including its ORIGINAL: a repo
    //    with twenty staged renames must not refuse the twenty-first UNSTAGED pair
    //    on a number it never had to look at.
    for (const QString& p : addedAll_) {
        if (pairedAlready.value(p, false))
            continue;
        if (added_.size() < candidateMax_)
            added_.push_back(p);
    }
    QHash<QString, bool> claimedOld;
    for (const Pair& p : pairs_)
        claimedOld.insert(p.oldPath, true);
    for (const QString& p : deletedAll_) {
        if (claimedOld.value(p, false))
            continue;
        if (deleted_.size() < candidateMax_)
            deleted_.push_back(p);
    }

    // 3. THE WALK, in git's own order — a deterministic order is what makes the
    //    cap face reproducible, so "which pairs the cap never reached" is a fact a
    //    pin can read rather than an accident of iteration.
    struct Best {
        int sim = -1;      // the best score seen at all (threshold or not)
        int reached = 0;   // candidates that REACHED the threshold
        QString pick;      // the best-scoring candidate's path
        QString refusal;   // a per-pair refusal name seen along the way
        bool sawCoarse = false;
        bool attempted = false; // the NEW side was readable and the walk ran
    };
    QVector<Best> bestForAdded(added_.size());
    for (int a = 0; a < added_.size(); ++a) {
        const QString newPath = added_.at(a);
        const Read newText = newReader(newPath);
        if (!newText.ok) {
            bestForAdded[a].refusal = pairRefusalFor(newText.face);
            continue; // the NEW side is refused: no pair is even attempted, and the
                      // NAME says why (the working side now carries the SAME two
                      // gates the HEAD side always had)
        }
        const QStringList newLines = linesOf(newText.text);
        bestForAdded[a].attempted = true;
        for (int d = 0; d < deleted_.size(); ++d) {
            if (computes_ >= pairMax_) {
                ++pairSkips_; // counted, shown, and it never reads a byte
                continue;
            }
            const QString oldPath = deleted_.at(d);
            const Read oldText = oldReader(oldPath);
            if (!oldText.ok) {
                if (bestForAdded[a].refusal.isEmpty())
                    bestForAdded[a].refusal = pairRefusalFor(oldText.face);
                continue; // a refused side is a NAME, and the hunt keeps going: one
                          // unreadable candidate must not blind the whole search
            }
            bool coarse = false;
            const int sim = similarityPermille(linesOf(oldText.text), newLines, &coarse);
            ++computes_;
            if (sim < 0) {
                if (bestForAdded[a].refusal.isEmpty())
                    bestForAdded[a].refusal = kFaceEmptyPair;
                continue;
            }
            if (coarse) {
                // CAR J1'S FACT, READ AND NOT ASSUMED: an exhausted compute reports
                // the search giving up, and its Σ can be COARSER than the true D,
                // which UNDERSTATES the similarity. A number the layer gave up on is
                // not a verdict, so this pair is not called a rename — and the face
                // says which pairs were given up on rather than hiding them.
                bestForAdded[a].sawCoarse = true;
                continue;
            }
            if (sim > bestForAdded[a].sim) {
                bestForAdded[a].sim = sim;
                bestForAdded[a].pick = oldPath;
            }
            if (sim >= similarityMinPermille_)
                ++bestForAdded[a].reached;
        }
    }

    // 4. THE DECISION per added path, in the order of the names' HONESTY: an
    //    ambiguity is refused BEFORE a best score is accepted, because "the best"
    //    of two candidates that both clear the threshold is a guess.
    QHash<QString, int> wantedOld; // old path -> how many added paths want it
    QVector<bool> ambiguousFlag(added_.size(), false);
    for (int a = 0; a < added_.size(); ++a) {
        const Best& b = bestForAdded.at(a);
        if (b.reached > 1) { // two DIFFERENT old paths both clear the threshold for
                             // this one new path: a guess, refused by NAME
            ambiguousFlag[a] = true;
            ++ambiguous_;
            continue;
        }
        if (b.reached == 1)
            ++wantedOld[b.pick];
    }
    for (int a = 0; a < added_.size(); ++a) {
        const QString newPath = added_.at(a);
        const Best& b = bestForAdded.at(a);
        if (ambiguousFlag.at(a)) {
            faceByPath_.insert(newPath, kFaceAmbiguous);
            continue; // named above
        }
        if (b.reached == 1 && wantedOld.value(b.pick, 0) > 1) {
            // THE REVERSE AMBIGUITY, the same law read from the other side: ONE
            // deleted path wanted by TWO added paths is just as much a guess, and it
            // is the likelier one in a real tree (one old file, two new files that
            // both look like it — a split). Both sides refuse BY NAME; the pairing
            // never plays favorites.
            faceByPath_.insert(newPath, kFaceAmbiguous);
            ++ambiguous_;
            continue;
        }
        if (b.reached == 1) {
            Pair p;
            p.newPath = newPath;
            p.oldPath = b.pick;
            p.similarityPermille = b.sim;
            pairs_.push_back(p);
            faceByPath_.insert(newPath, QString());
            oldByPath_.insert(newPath, b.pick);
            simByPath_.insert(newPath, b.sim);
            continue;
        }
        if (b.sawCoarse)
            faceByPath_.insert(newPath, kFaceCoarse);
        else if (!b.refusal.isEmpty())
            faceByPath_.insert(newPath, b.refusal);
        else if (deleted_.isEmpty())
            faceByPath_.insert(newPath, kFaceNoCandidate);
        else if (b.attempted)
            faceByPath_.insert(newPath, kFaceDissimilar);
        else
            faceByPath_.insert(newPath, kFaceCap);
    }
    // An added path the caps never let the walk reach still gets a NAME: "not looked
    // at" is the honest face, and it is the cap's excess made VISIBLE.
    for (const QString& p : addedAll_) {
        if (pairedAlready.value(p, false))
            continue;
        if (!added_.contains(p) && !faceByPath_.contains(p))
            faceByPath_.insert(p, kFaceCap);
    }
}

QString RenameMap::faceFor(const QString& addedAbsPath) const
{
    const auto found = faceByPath_.find(addedAbsPath);
    // THE UNSEEN FACE, not silence: an absent entry means this path was never part
    // of the pass at all, and answering "" would wear the same face as a standing
    // pair. Callers that want the pair itself ask `oldPathFor`.
    return found == faceByPath_.end() ? kFaceUnseen : found.value();
}

QString RenameMap::oldPathFor(const QString& addedAbsPath) const
{
    const auto found = oldByPath_.find(addedAbsPath);
    return found == oldByPath_.end() ? QString() : found.value();
}

int RenameMap::similarityPermilleFor(const QString& addedAbsPath) const
{
    const auto found = simByPath_.find(addedAbsPath);
    return found == simByPath_.end() ? -1 : found.value();
}

int RenameMap::gitNamedPairs() const
{
    int n = 0;
    for (const Pair& p : pairs_)
        if (p.fromGit)
            ++n;
    return n;
}

QStringList RenameMap::pairsAsText() const
{
    QStringList out;
    for (const Pair& p : pairs_) {
        out << QStringLiteral("%1 <- %2 (%3‰%4)")
                   .arg(QDir::cleanPath(p.newPath), QDir::cleanPath(p.oldPath))
                   .arg(p.similarityPermille)
                   .arg(p.fromGit ? QStringLiteral(", git") : QString());
    }
    return out;
}

QStringList RenameMap::refusals() const
{
    QStringList out;
    for (auto it = faceByPath_.cbegin(); it != faceByPath_.cend(); ++it)
        if (!it.value().isEmpty())
            out << it.key() + QStringLiteral(" -> ") + it.value();
    std::sort(out.begin(), out.end());
    return out;
}

} // namespace app
} // namespace qmn
