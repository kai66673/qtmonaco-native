// GATE 4 car I6 machine J2: the rename PAIRING — the app-side arithmetic that
// decides whether a deleted row and an added row of the status map are the SAME
// file under a different name.
//
// WHY THIS IS A SEPARATE TU (and why it is NOT inside GitFace): GitFace stays what
// car I5 shipped it as — THREE read-only git calls that speak plain strings, a
// client of NO qmn layer. This TU is the app's consumer of the PROMOTED diff layer
// (car I6 machine J1 made `qmn::diff` a real export precisely so an app living on
// the exported surface could ask it), and it holds the POLICY the layer must not
// own: the threshold, the caps, the refusal names. PLAN's I6 opening record says it
// in one line — "a similarity SCORE is app-side policy (threshold, caps, refusals
// are ours), not the layer's business".
//
// THE TWO FACES OF "RENAMED", read off a scratch repo BEFORE the design (PLAN's J2
// opening record), and this class answers them differently ON PURPOSE:
//   1. A STAGED rename arrives from git as the pair ALREADY NAMED — a `R ` row
//      whose NUL-separated second field is the ORIGINAL path. That truth is handed
//      in through `gitDeclaredPairs` and gets NO threshold and NO arithmetic: git
//      named the pair, so the app repeats it. Re-scoring a pair git already named
//      is the invention this gate refuses, wearing a number.
//   2. A rename the user did in the WORKING TREE and never staged arrives as two
//      UNRELATED rows (` D x` and `?? x2`) with nothing linking them. Only here
//      does the similarity arithmetic run, over the blob pair, at the threshold.
//
// THE SIMILARITY, in INTEGER PERMILLE (never a double): `sim = (denom - D) * 1000
// / denom` where `denom = max(lines(old), lines(new))` and `D = Σ(originalCount +
// modifiedCount)` over the hunks — the derivation machine J1 pinned OUTSIDE this
// repository, in the installed headers, which is where this TU reads it from.
// Integers because a pin must be able to NAME the number: a float comparison in a
// threshold is how a test goes quietly true near the edge.
//
// THE BUDGET FACE, read, not assumed: car J1's record names the fact — an exhausted
// compute reports the SHAPE and the search giving up, it does not rewrite the cost,
// and Σ from an exhausted run can be COARSER (larger) than the true D, which would
// understate the similarity. So an exhausted pair is NOT a verdict: it answers the
// NAME `rename-coarse`, and the app does not call it a rename.
//
// QtCore ONLY, like GitFace: no widget, no view type, no QProcess here (the texts
// arrive through the two readers the window supplies — the HEAD side through git,
// the WORKING side through a file read — because the caps and the spawn policy
// belong to the window that chose the moments).

#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>

namespace qmn {
namespace app {

class RenameMap {
public:
    // THE REFUSAL NAMES — a vocabulary of its own, all carrying the `rename-`
    // prefix on purpose: the I5 names (`no-blob`, `untracked`, …) answer "why is
    // there no BASE for this file", these answer "why did the pairing refuse to
    // call these two rows ONE file". A face without the prefix would read as if it
    // contradicted car I5's map, and it does not: a refused rename leaves the
    // recorded I5 divergence standing exactly as shipped.
    inline static const QString kFaceAmbiguous = QStringLiteral("rename-ambiguous");
    inline static const QString kFaceCap = QStringLiteral("rename-cap");
    inline static const QString kFaceNoCandidate = QStringLiteral("rename-no-candidate");
    inline static const QString kFaceDissimilar = QStringLiteral("rename-dissimilar");
    inline static const QString kFaceCoarse = QStringLiteral("rename-coarse"); // budgetExhausted
    inline static const QString kFaceUnreadable = QStringLiteral("rename-unreadable");
    inline static const QString kFaceBinary = QStringLiteral("rename-binary");
    inline static const QString kFaceTooLarge = QStringLiteral("rename-too-large");
    inline static const QString kFaceEmptyPair = QStringLiteral("rename-empty-pair");
    // THE HONEST ABSENCE: this path was never part of the pairing's question (an
    // ordinary tracked file, a file that appeared after the last pass, a directory).
    // Without this name, `faceFor` would answer "" — the SAME string a standing pair
    // answers — and a reader could not tell "the app vouches for this pair" from
    // "the app never looked". A door that cannot distinguish those two is a door
    // that lies by silence, which is the one thing this car's vocabulary exists for.
    inline static const QString kFaceUnseen = QStringLiteral("rename-unseen");

    struct Read { // one text, from either reader
        bool ok = false;
        QString text;
        QString face; // "" on success, else the NAME (the window's own gate names)
    };
    using Reader = std::function<Read(const QString& absPath)>;

    struct Pair {
        QString newPath;
        QString oldPath;
        int similarityPermille = 0; // 1000 = the files are line-identical
        bool fromGit = false;       // git NAMED this pair (an `R ` row)
    };

    // THE CAPS AND THE THRESHOLD, handed IN by the window (the I5 posture, kept
    // whole: the face keeps NO second set of numbers, and the literals a test can
    // NAME are `IdeWindow::kRenameCandidateMax` / `kRenamePairMax` /
    // `kRenameMinSimilarityPermille`). `candidateMax` bounds EACH side (deleted
    // rows and added rows), `pairMax` bounds the pair COMPUTES of one build() —
    // the multiplication the opening measurement is about — and the threshold is
    // the owner's 0.70 in permille (700), decided at J2's opening, not borrowed
    // from git's 50 %.
    void setLimits(int candidateMax, int pairMax, int similarityMinPermille);

    // THE ONE PASS. Called at the SAME three triggers the git chrome already has
    // (project open / the manual door / after a task runs) — never per keystroke,
    // never on a timer. `deletedPaths` / `addedPaths` are the status map's rows in
    // git's own order (the window hands them over); `gitDeclaredPairs` maps an
    // added path to the ORIGINAL path git named on the wire.
    //
    // Every refusal is a NAME, and every cap's excess is COUNTED (the I4/I5 skip
    // law: the window shows both numbers, it never drops a row in silence).
    void build(const QStringList& deletedPaths, const QStringList& addedPaths,
               const QStringList& gitDeclaredNew, const QStringList& gitDeclaredOld,
               const Reader& oldReader, const Reader& newReader);

    // What the pairing decided about ONE path (the added side). "" = a PAIR stands
    // (the base may be armed from the OLD path); one refusal NAME = it refused;
    // `kFaceUnseen` = the path was never asked (the door never answers "" for a
    // question it did not ask — `oldPathFor` is what says a pair stands).
    QString faceFor(const QString& addedAbsPath) const;
    QString oldPathFor(const QString& addedAbsPath) const; // "" = no pair
    int similarityPermilleFor(const QString& addedAbsPath) const; // -1 = no pair

    // The pair table, as DATA (the report's and the pin's read door), in the order
    // the walk accepted them.
    QVector<Pair> pairs() const { return pairs_; }
    QStringList pairsAsText() const; // "new <- old (similarity‰[, git])"
    QStringList refusals() const;    // "addedPath -> name", sorted

    // The counted faces (the skip law): the cap's excess on each side, plus the
    // pair computes the cap refused, plus the pairs actually computed.
    int deletedCandidates() const { return deletedAll_.size(); }
    int addedCandidates() const { return addedAll_.size(); }
    int deletedKept() const { return deleted_.size(); }
    int addedKept() const { return added_.size(); }
    int pairComputes() const { return computes_; }
    int gitNamedPairs() const; // pairs whose fromGit is set (git NAMED them, so
                               // the arithmetic and the threshold never ran)
    int pairSkips() const { return pairSkips_; }
    int ambiguousCount() const { return ambiguous_; }

    // THE SIMILARITY, exposed for a pin that wants the arithmetic itself (the same
    // function the walk uses, so a pin cannot test a different thing than the walk
    // runs). `*coarse` tells the caller the layer gave up searching.
    static int similarityPermille(const QStringList& oldLines,
                                  const QStringList& newLines, bool* coarse);
    // The layer's OWN auto-search budget, read back through this TU so a sentence
    // can name the number that made a pair `rename-coarse` WITHOUT the speaking TU
    // including the diff layer (the number is single-sourced from `qmn::diff`; a
    // copy here would be a second truth to keep honest).
    static int autoEditBudget();

private:
    int candidateMax_ = 20;
    int pairMax_ = 100;
    int similarityMinPermille_ = 700;

    QStringList deletedAll_, addedAll_; // git's order, before the caps
    QStringList deleted_, added_;       // what the caps KEPT
    QVector<Pair> pairs_;
    QHash<QString, QString> faceByPath_; // added path -> "" or a NAME
    QHash<QString, QString> oldByPath_;
    QHash<QString, int> simByPath_;
    int computes_ = 0;
    int pairSkips_ = 0;
    int ambiguous_ = 0;
};

} // namespace app
} // namespace qmn
