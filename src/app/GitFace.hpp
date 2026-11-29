// GATE 4 car I5: the IDE's git face — the READ half of the change gutter.
//
// WHY THIS LIVES IN THE APP AND READS PLAIN STRINGS (Design A, PLAN's I5
// opening record): the VIEW never talks to a VCS. It is handed the BASE TEXT of
// the file it shows (`CodeEditor::setBaseText`) and computes its own marks with
// the diff layer it already PRIVATE-links. So the app's whole git job is THREE
// read-only subprocess calls that return strings: resolve the repository
// (`rev-parse --show-toplevel`), read the HEAD blob (`show HEAD:<relpath>`), and
// read the status map (`status --porcelain -z --ignored`). That is the entire
// dependency bar — no libgit2, nothing CI does not already ship.
//
// THE READ-ONLY LAW (the I4 runner's shape, turned the other way): this face
// ONLY READS. It never runs `add`, `checkout`, `restore`, `stash` — nothing that
// could touch the user's repository — and it never auto-runs: every call lands
// at a defined moment the window decides (project open, file open, the manual
// door, after a task run). There is no per-keystroke path here at all: the marks
// move on typing INSIDE the view, from the cached base string, with no spawn.
//
// THE COSTS, MEASURED AT THE CAR'S OPENING (git 2.56.1, a real 5604-file repo,
// PLAN's I5 record): rev-parse 1.9-2.3 ms, status --porcelain 3.7-5.0 ms, show
// 2.7-4.3 ms. Those numbers are why a SYNCHRONOUS bounded wait is honest here:
// the blocking window is single-digit ms at defined moments (the same shape as
// the window's own file read), and the two caps below + the timeout bound the
// pathological case instead of hiding it.
//
// QtCore ONLY (QProcess): no widget, no view type, no protocol type.

#pragma once

#include <QObject>
#include <QHash>
#include <QString>
#include <QStringList>

namespace qmn {
namespace app {

class GitFace : public QObject {
    Q_OBJECT
public:
    // THE CAPS AND THE WAIT, as named constants a test can NAME (I4's law).
    // THE LIMITS ARE THE WINDOW'S, NOT THIS CLASS'S: IdeWindow::kGitBlobMaxBytes
    // / kGitStatusMaxEntries / kGitWaitTimeoutMs are the literals a test can
    // name, and setLimits() hands them HERE (a second set of numbers inside the
    // face would be a second truth to keep honest, and the WHEN-and-HOW-MUCH
    // policy belongs with the moments the window chooses).
    struct Blob { // one HEAD read
        bool ok = false;
        QString text;  // the blob, verbatim (this face does NOT normalize —
                       // the window owns the loader's line-ending law)
        QString face;  // "" on success, else one NAME below. The NAME is the
                       // machine currency tst_ide pins; the Russian sentence is
                       // made from it in ONE place (window-side).
        QString detail; // git's own stderr, trimmed — the witness, never a guess

        bool isClean() const { return face.isEmpty(); }
    };

    struct Status { // one status read
        bool ok = false;
        int entries = 0;   // entries the map KEPT
        int skipped = 0;   // the cap's honest face (I2's skip law)
        QString face;      // "" | "no-project" | "no-git" | "no-repo" | "timeout" | "failed"
        QString detail;
    };

    // THE FACE NAMES, one vocabulary for every refusal this face can produce.
    // A name, not a sentence: the test pins the name, the user reads the
    // sentence, and neither drifts with the other's wording.
    inline static const QString kFaceNoProject = QStringLiteral("no-project");
    inline static const QString kFaceNoGit = QStringLiteral("no-git");         // git not runnable
    inline static const QString kFaceNoRepo = QStringLiteral("no-repo");       // not a working tree
    inline static const QString kFaceNoBlob = QStringLiteral("no-blob");       // untracked / new / renamed / deleted-in-HEAD
    inline static const QString kFaceIgnored = QStringLiteral("ignored");
    inline static const QString kFaceUntracked = QStringLiteral("untracked");
    inline static const QString kFaceBinary = QStringLiteral("binary");
    inline static const QString kFaceTooLarge = QStringLiteral("too-large");
    inline static const QString kFaceOutside = QStringLiteral("outside-repo");
    inline static const QString kFaceTimeout = QStringLiteral("timeout");
    inline static const QString kFaceFailed = QStringLiteral("failed");

    explicit GitFace(QObject* parent = nullptr);

    // THE LIMITS, handed IN by the window (the defaults below are the face's own
    // backstop; the literals a test can NAME are `IdeWindow::kGitBlobMaxBytes` /
    // `kGitStatusMaxEntries` / `kGitWaitTimeoutMs`, I4's class-constant law). A
    // test that wants to see a cap fire sets a small one through the window's
    // `setGitCapsForTest` door — the same shape car I4 used to pin the 500-row
    // panel cap with a mutation control.
    void setLimits(int blobMaxBytes, int statusMaxEntries, int waitTimeoutMs);

    // The window's project root. Clearing it clears EVERY git truth (the
    // project-switch law: a repo from the old root never poses as this one's).
    void setProjectRoot(const QString& root);
    QString projectRoot() const { return projectRoot_; }

    // THE REPOSITORY, resolved on demand and CACHED (the measured 2 ms call is
    // cheap, but it is a spawn, and a door that spawns per ask needs a reason to
    // spawn). A failed resolution is CACHED TOO — a non-repo does not re-ask per
    // file open; the manual door (refreshRepo) re-resolves.
    bool resolveRepo();
    void forgetRepo(); // the project-switch face: re-resolve at the next ask
    QString repoRoot() const { return repoRoot_; } // "" = not resolved / no repo
    QString probeFace() const { return probeFace_; } // "" = a repo is live

    // THE STATUS MAP — one read, the whole project's truth, the tree's color
    // source AND the untracked/ignored faces' source. `entries` are repo-relative
    // as git lists them; lookups are absolute-path with the collapsed-directory
    // rule spelled at statusCode().
    Status refreshStatus();
    QString statusCode(const QString& absPath) const; // the XY pair ("M ", "??",
                                                      // "!!", "A ", "D ", "R ",
                                                      // ..); "" = not in the map
    QString statusFace(const QString& absPath) const; // statusCode mapped to the
                                                      // no-base vocabulary
                                                      // ("untracked"/"ignored"),
                                                      // "" = a normal tracked file
    int statusCount() const { return statusCodes_.size(); }
    int statusSkipped() const { return statusSkipped_; }
    QStringList statusPaths() const; // repo-relative, map order (the read door)
    QStringList statusPathsAbsolute() const; // the SAME map, map order, cleaned
                                             // absolute paths — one home for the
                                             // repo-root math, so no consumer
                                             // re-derives it and gets a slightly
                                             // different answer (car I5's law)
    Status lastStatus() const { return lastStatus_; }

    // THE RENAMES GIT ITSELF NAMED — car I6 machine J2, and NO fourth git call:
    // `--porcelain -z` ALREADY carries the pair, an `R ` row followed by a
    // NUL-separated ORIGINAL path. Car I5 parsed that second field and threw it
    // away ("the map keys on the path the user sees now", GitFace.cpp:262-264)
    // because I5 had no use for it; J2 reads it back. A rename git declared is a
    // FACT of the read, and the app repeats it — the similarity arithmetic runs
    // ONLY where git stayed silent (the working-tree pair ` D x` + `?? x2`, which
    // NOTHING on the wire links). PLAN's J2 opening record is the find.
    QString renameOrigin(const QString& absPath) const; // "" = git named no pair
    QStringList renameNewPaths() const; // map order, cleaned absolute (parallel
    QStringList renameOldPaths() const; // to renameNewPaths)
    int renamePairCount() const { return renameNew_.size(); }

    // THE BASE — the only route to a base text, and a READ, never a mutation.
    // The blob comes back verbatim: line endings, trailing newline, all of it.
    // The WINDOW normalizes it the same way its loader normalizes a file into
    // the buffer (readTextFile folds CRLF/CR to LF), because a base that stripes
    // every line of a CRLF checkout is a LIE, not a truth — PLAN's I5 record.
    Blob headBlob(const QString& absPath);

    // The blob was read for this path and cached (the re-arm door asks for a
    // cache-only re-read so a HEAD move does not need a fresh status pass).
    void putCachedBase(const QString& absPath, const QString& text);
    QString cachedBase(const QString& absPath) const;
    void clearBaseCache();

    // THE LIMITS, read back (car I6 J2): the face is the ONE home of the numbers,
    // so a consumer that must apply the SAME gate to a file it reads from DISK
    // asks here instead of keeping a copy — the disk side of a rename pair gets
    // the byte cap and the NUL test the HEAD side always had, and a test that
    // lowers the cap (`setGitCapsForTest`) lowers it for BOTH sides at once.
    int blobMaxBytes() const { return blobMaxBytes_; }

Q_SIGNALS:
    // The window repaints its tree chrome / tab faces on these; the test reads
    // the doors instead and never needs the signal.
    void statusChanged();
    void probeChanged();

private:
    // ONE spawn site (the I4 runner's discipline moved to the read side): the
    // face names, the timeout kill and the byte cap all live in this function,
    // so no call site can forget them.
    //   maxOutBytes < 0  = no cap
    // returns: true = the process ran and exited 0 with a complete stdout
    //          false = face/detail filled, nothing half-read is returned
    bool runGit(const QStringList& args, int maxOutBytes, QByteArray* out,
                QString* face, QString* detail);

    QString relativeToRepo(const QString& absPath, QString* face) const;

    QString projectRoot_;
    QString repoRoot_;
    QString probeFace_;
    bool probed_ = false;

    // THE LIMITS, as state (setLimits moves the window's constants here). The
    // initializers are the face's OWN backstop so a face never used through the
    // window still bounds itself; the window always hands in its own numbers.
    int blobMaxBytes_ = 4 * 1024 * 1024;
    int statusMaxEntries_ = 20000;
    int waitTimeoutMs_ = 5000;

    QHash<QString, QString> statusCodes_; // absolute path -> the XY pair
    QHash<QString, QString> renameFrom_;  // git-declared rename: new abs -> old abs
    QStringList renameNew_, renameOld_;   // map order, cleaned absolute, parallel
    QStringList statusRel_;               // the map's order, repo-relative (the
                                          // read door: exactly what git listed)
    QStringList statusDirs_;              // collapsed-dir entries ("newdir/")
    int statusSkipped_ = 0;
    Status lastStatus_;
    QHash<QString, QString> baseCache_;
};

} // namespace app
} // namespace qmn
