// GitFace — see GitFace.hpp for the contract (the read-only git face of the
// IDE, GATE 4 car I5). Every refusal is a NAME; the sentences are made from the
// names on the window side so a test pins one vocabulary, not two.

#include "GitFace.hpp"

#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>

namespace qmn {
namespace app {

namespace {

// git's OWN vocabulary, made stable on purpose. Two env pins, both load-bearing:
//   LC_ALL=C            — the refusal SENTENCES we quote back ("does not exist
//                         in 'HEAD'") are git's, and they are localized unless
//                         the locale is pinned. The classification below reads
//                         git's words; a localized git would turn a
//                         "no-blob" into a "failed" (recorded, never silent).
//   GIT_OPTIONAL_LOCKS=0 — this face must never touch the repository's index or
//                         acquire an optional lock (the READ-ONLY law: a gutter
//                         that dirties a status cache is worse than no gutter).
// core.quotepath is irrelevant here because every read is the -z form: paths
// arrive as raw bytes, never "C-quoted".
QProcessEnvironment gitEnvironment()
{
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    env.insert(QStringLiteral("LANG"), QStringLiteral("C"));
    env.insert(QStringLiteral("GIT_OPTIONAL_LOCKS"), QStringLiteral("0"));
    return env;
}

QString firstLine(const QString& text)
{
    const int nl = text.indexOf(QLatin1Char('\n'));
    QString line = nl < 0 ? text : text.left(nl);
    line = line.trimmed();
    while (line.startsWith(QStringLiteral("fatal: "), Qt::CaseInsensitive)
           || line.startsWith(QStringLiteral("error: "), Qt::CaseInsensitive))
        line = line.mid(7).trimmed();
    return line;
}

} // namespace

GitFace::GitFace(QObject* parent) : QObject(parent) {}

void GitFace::setLimits(int blobMaxBytes, int statusMaxEntries, int waitTimeoutMs)
{
    blobMaxBytes_ = qMax(0, blobMaxBytes);
    statusMaxEntries_ = qMax(0, statusMaxEntries);
    waitTimeoutMs_ = qMax(1, waitTimeoutMs); // a 0 wait would report "timeout" for
                                             // every read; a small one is the test
                                             // face, a zero one is a bug
}

void GitFace::setProjectRoot(const QString& root)
{
    projectRoot_ = root.isEmpty() ? QString() : QDir(root).absolutePath();
    forgetRepo();
}

void GitFace::forgetRepo()
{
    probed_ = false;
    repoRoot_.clear();
    probeFace_.clear();
    statusCodes_.clear();
    statusRel_.clear();
    statusDirs_.clear();
    renameFrom_.clear(); // J2: the git-named pairs are THIS root's truth too —
    renameNew_.clear();  // a pair from the old project never poses as the new
    renameOld_.clear();  // one (the project-switch law, same clearing site)
    statusSkipped_ = 0;
    lastStatus_ = Status{};
    baseCache_.clear();
}

bool GitFace::runGit(const QStringList& args, int maxOutBytes, QByteArray* out,
                     QString* face, QString* detail)
{
    if (projectRoot_.isEmpty()) {
        *face = kFaceNoProject;
        return false;
    }
    QProcess proc;
    proc.setProgram(QStringLiteral("git"));
    proc.setArguments(args);
    proc.setWorkingDirectory(projectRoot_);
    proc.setProcessEnvironment(gitEnvironment());
    proc.setProcessChannelMode(QProcess::SeparateChannels);
    proc.start(QIODevice::ReadOnly);

    if (!proc.waitForStarted(waitTimeoutMs_)) {
        // FailedToStart is the git-absent face — the same class the ctest spawn
        // law names: a missing tool is a NAME, never an invented "no repo".
        *face = proc.error() == QProcess::FailedToStart ? kFaceNoGit : kFaceTimeout;
        *detail = firstLine(proc.errorString());
        proc.kill();
        proc.waitForFinished(500);
        return false;
    }

    // THE READ LOOP, bounded on BYTES and on TIME, with ONE wait per pass and
    // that wait asking the ONLY question that decides the loop: HAS THE PROCESS
    // FINISHED (`waitForFinished`). A `waitForReadyRead` loop is the shape this
    // replaces, and it failed LIVE at the car's drill: a child that has exited
    // after everything it printed was already drained emits no further
    // readyRead, so every `waitForReadyRead` returns false AT ONCE (EOF is not a
    // wait), `state()` still says Running because only a finish-wait reaps it,
    // and the loop BUSY-SPINS through the whole 5000 ms budget and reports
    // "timeout" for a 33-byte answer that had already been read. `waitForFinished
    // (slice)` returns true the moment the child is reaped — including for one
    // that finished three slices ago — so the drain-after-finish is exact and a
    // stall is the only thing that can burn the budget.
    QElapsedTimer clock;
    clock.start();
    QByteArray bytes;
    bool overCap = false, timedOut = false;
    while (true) {
        const int left = waitTimeoutMs_ - int(clock.elapsed());
        if (left <= 0) {
            timedOut = true;
            break;
        }
        const bool finished = proc.waitForFinished(qMin(50, left));
        bytes += proc.readAllStandardOutput(); // EVERY pass drains: the cap fires
        if (maxOutBytes >= 0 && bytes.size() > maxOutBytes) { // MID-READ, so a
            overCap = true;                                  // monster blob is
            break;                                           // refused without
        }                                                   // ever being held
        if (finished)                                        // whole in memory
            break;
    }
    if (overCap) {
        proc.kill();
        proc.waitForFinished(1000);
        *face = kFaceTooLarge;
        *detail = QStringLiteral("output > %1 bytes").arg(maxOutBytes);
        return false;
    }
    if (timedOut) {
        proc.kill();
        proc.waitForFinished(1000);
        *face = kFaceTimeout;
        *detail = args.join(QLatin1Char(' '));
        return false;
    }
    const QString errText = QString::fromUtf8(proc.readAllStandardError());
    if (proc.exitStatus() != QProcess::NormalExit) {
        *face = kFaceFailed;
        *detail = QStringLiteral("git died on a signal");
        return false;
    }
    if (proc.exitCode() != 0) {
        // The exit code alone does not classify: `git show` exits 128 for a
        // path with no blob AND for a broken repository. git's own (locale-
        // pinned) words do the distinguishing, so a missing blob is the
        // NAME "no-blob" and not a shrug.
        *face = kFaceFailed;
        *detail = firstLine(errText);
        return false;
    }
    *out = bytes;
    return true;
}

bool GitFace::resolveRepo()
{
    if (probed_)
        return !repoRoot_.isEmpty();
    probed_ = true;
    if (projectRoot_.isEmpty()) {
        probeFace_ = kFaceNoProject;
        return false;
    }
    QByteArray out;
    QString face, detail;
    if (!runGit({QStringLiteral("rev-parse"), QStringLiteral("--show-toplevel")},
                4096, &out, &face, &detail)) {
        // THE NON-REPOSITORY FACE, classified from git's OWN words: rev-parse
        // exits 128 for a dozen reasons, and "this is not a repository" is the
        // common one. Inventing a probe face from the exit code alone would
        // eventually call a broken repository "clean"; the (locale-pinned)
        // message is what makes "no-repo" a NAME and not a guess.
        probeFace_ = (face == kFaceFailed
                      && detail.contains(QStringLiteral("not a git repository"),
                                         Qt::CaseInsensitive))
                         ? kFaceNoRepo
                         : face;
        return false;
    }
    repoRoot_ = QString::fromLocal8Bit(out.trimmed());
    if (repoRoot_.isEmpty()) {
        // THE IMPOSTOR FACE, and it is NOT "no-repo": real git prints a PATH when
        // the tree IS a repository and prints WORDS (exit 128) when it is not, so
        // an exit-0 answer with an EMPTY toplevel is not a repository verdict at
        // all — it is an unusable answer from something that is not behaving like
        // git. Naming it "no-repo" would be the car's forbidden invention: a
        // verdict about the user's tree, earned by nothing. The NAME is "failed",
        // and the scratch-repo drill is what found the difference (a fake `git`
        // that exits at once made the app report a repository verdict it had never
        // asked for); tst_ide pins both impostor faces below.
        probeFace_ = kFaceFailed;
        return false;
    }
    probeFace_ = QString();
    return true;
}

GitFace::Status GitFace::refreshStatus()
{
    Status st;
    if (projectRoot_.isEmpty()) {
        st.face = kFaceNoProject;
        lastStatus_ = st;
        emit statusChanged();
        return st;
    }
    if (!resolveRepo()) {
        st.face = probeFace_;
        lastStatus_ = st;
        emit statusChanged();
        return st;
    }
    // ONE project-level read for the whole map (the measured 3.7-5.0 ms leg):
    // -z for the byte-exact paths, --ignored so the tree can GRAY what git
    // itself refuses to track (the untracked/ignored pair of "no base" faces
    // needs both, PLAN's opening record). No --untracked-files=all: the
    // collapsed-directory form is what the color lookup below is built for.
    QByteArray out;
    QString face, detail;
    if (!runGit({QStringLiteral("status"), QStringLiteral("--porcelain"),
                 QStringLiteral("-z"), QStringLiteral("--ignored")},
                -1, &out, &face, &detail)) {
        st.face = face;
        lastStatus_ = st;
        emit statusChanged();
        return st;
    }

    const QList<QByteArray> fields = out.split('\0');
    QHash<QString, QString> codes;
    QHash<QString, QString> renameFrom; // J2: the pair git NAMED on the wire
    QStringList rel, dirs, renNew, renOld;
    int skipped = 0;
    for (qsizetype i = 0; i < fields.size(); ++i) {
        const QByteArray& field = fields.at(i);
        if (field.size() < 4)
            continue; // the trailing empty field of a -z list, or noise
        const QByteArray xy = field.left(2);
        if (field.at(2) != ' ')
            continue; // not an entry we understand: refuse IN SILENCE would be
                      // wrong, so it counts as skipped below
        QByteArray pathBytes = field.mid(3);
        const bool rename = xy.startsWith('R') || xy.startsWith('C');
        QByteArray origBytes; // car I6 J2: the ORIGINAL path of a git-declared
                              // rename, kept instead of skipped (see the header)
        if (rename && i + 1 < fields.size()) {
            origBytes = fields.at(i + 1);
            ++i; // the -z rename form carries it as the next field; the MAP still
                 // keys on the path the user sees now — car I5's law is untouched
        }
        const QString relPath = QString::fromUtf8(pathBytes);
        if (codes.size() >= statusMaxEntries_) {
            ++skipped; // THE CAP IS COUNTED AND SHOWN (I2's skip law, moved to
            continue;  // the status map: a map that lies about its size colors
        }             // a tree wrongly)
        // THE KEY IS CLEANED (a live defect the real-repo report caught: git
        // writes a collapsed directory entry WITH a trailing slash — "build/" —
        // and every lookup on the disk side arrives without one, so an ignored
        // or untracked DIRECTORY missed its own entry and the tree painted it
        // with no color at all. One cleanPath on the way IN, the same cleanPath
        // the lookups use, and the pair meets):
        const QString abs = QDir::cleanPath(QDir(repoRoot_).absoluteFilePath(relPath));
        codes.insert(abs, QString::fromUtf8(xy));
        rel.push_back(relPath);
        if (!origBytes.isEmpty()) {
            // THE PAIR, KEPT AND NOT RE-DERIVED (J2): the original path is the
            // NEXT field of the -z entry, and it arrives in the same repo-relative
            // currency as every other row, so it goes through the SAME cleanPath +
            // absoluteFilePath math — one currency for both sides of a pair, or a
            // lookup misses by a slash and the gutter arms from the wrong blob.
            const QString oldAbs = QDir::cleanPath(QDir(repoRoot_)
                .absoluteFilePath(QString::fromUtf8(origBytes)));
            renameFrom.insert(abs, oldAbs);
            renNew.push_back(abs);
            renOld.push_back(oldAbs);
        }
        if (relPath.endsWith(QLatin1Char('/')))
            dirs.push_back(abs); // a collapsed dir entry: the files inside it
    }                            // are NOT listed, hence the prefix rule below
    statusCodes_ = codes;
    statusRel_ = rel;
    statusDirs_ = dirs;
    statusSkipped_ = skipped;
    renameFrom_ = renameFrom;
    renameNew_ = renNew;
    renameOld_ = renOld;
    st.ok = true;
    st.entries = codes.size();
    st.skipped = skipped;
    lastStatus_ = st;
    emit statusChanged();
    return st;
}

QString GitFace::relativeToRepo(const QString& absPath, QString* face) const
{
    *face = QString();
    if (repoRoot_.isEmpty()) {
        *face = kFaceNoRepo;
        return {};
    }
    const QString clean = QDir::cleanPath(absPath);
    const QFileInfo repoInfo(repoRoot_);
    const QFileInfo pathInfo(clean);
    // THE OUTSIDE face, both ways. Lexically first (the common case, and the
    // one that survives an unresolvable symlink); if the lexical test says
    // outside, the CANONICAL test is asked before the refusal, because a repo
    // reached through a symlink has two spellings of the same tree and
    // "outside-repo" would be a lie about a file that is plainly in it.
    // THE OUTSIDE TEST, CORRECTED AT THIS MACHINE'S DRILL (GATE 5 car U2 machine U2-4),
    // and the correction is a REAL SHIPPED DEFECT that a pin caught, not a review catch.
    // The guard shipped with car I5 read `!rel.startsWith(QLatin1Char('.'))` — "a leading
    // dot means the path climbed out of the repository". It does not. `QDir::relativeFilePath`
    // spells a CHILD of the current directory with a leading dot whenever the path's FIRST
    // COMPONENT starts with one: `.qmn/session.json`, `.gitignore`, `.clangd`,
    // `.editorconfig`, `.qmn/lsp.json` are all plainly INSIDE the tree, and every one of
    // them was answered `outside-repo` — the impostor face car I5 named for exactly this
    // class («an unearned repository verdict about the user's tree is exactly the invention
    // this car refuses»). The defect sat unnoticed since car I5 because nothing in this
    // project ever armed a base for a root-level dot-path: machine U2-4 is the first car
    // that makes the app WRITE `<root>/.qmn/session.json`, and `u2AA`'s base-arming leg
    // asked the question for the first time and got a LIE.
    // Qt spells a REAL escape as `../…` or a bare `..`, so THAT is the test, and the
    // canonical (symlink) half of the pair gets the SAME reading — half a fix would leave
    // the second reading wrong. A bare `.` (the repository root itself, or a path that
    // cleans to it) is not an escape and gets no face of its own: no call site in this app
    // asks about a directory, and a name with no producer is the class of name this
    // project refuses, so the vocabulary does NOT grow here.
    auto escapes = [](const QString& r) {
        return r == QLatin1String("..") || r.startsWith(QLatin1String("../"));
    };
    QString rel = QDir(repoRoot_).relativeFilePath(clean);
    if (!escapes(rel))
        return rel;
    if (repoInfo.exists() && pathInfo.exists()) {
        const QString canonical =
            QDir(repoInfo.canonicalFilePath())
                .relativeFilePath(pathInfo.canonicalFilePath());
        if (!escapes(canonical))
            return canonical;
    }
    *face = kFaceOutside;
    return {};
}

QString GitFace::statusCode(const QString& absPath) const
{
    if (repoRoot_.isEmpty())
        return {};
    const QString clean = QDir::cleanPath(absPath);
    const auto found = statusCodes_.find(clean);
    if (found != statusCodes_.end())
        return found.value();
    // THE COLLAPSED-DIRECTORY RULE (pinned in tst_ide): with -u normal git
    // lists a new directory ONCE ("newdir/"), so a file inside it is not in the
    // map. The inheritance is a prefix walk, never an invention: the file
    // carries its directory's XY, because that is exactly what git said.
    for (const QString& dir : statusDirs_) {
        if (clean.startsWith(dir + QLatin1Char('/')))
            return statusCodes_.value(QDir::cleanPath(dir));
    }
    return {};
}

QString GitFace::statusFace(const QString& absPath) const
{
    const QString xy = statusCode(absPath);
    if (xy == QStringLiteral("??"))
        return kFaceUntracked;
    if (xy == QStringLiteral("!!"))
        return kFaceIgnored;
    return {};
}

QStringList GitFace::statusPaths() const { return statusRel_; }

QStringList GitFace::statusPathsAbsolute() const
{
    if (repoRoot_.isEmpty())
        return {};
    QStringList out;
    out.reserve(statusRel_.size());
    for (const QString& rel : statusRel_)
        out << QDir::cleanPath(QDir(repoRoot_).absoluteFilePath(rel));
    return out;
}

QStringList GitFace::renameNewPaths() const { return renameNew_; }

QStringList GitFace::renameOldPaths() const { return renameOld_; }

QString GitFace::renameOrigin(const QString& absNewPath) const
{
    return renameFrom_.value(QDir::cleanPath(absNewPath));
}

GitFace::Blob GitFace::headBlob(const QString& absPath)
{
    Blob blob;
    if (projectRoot_.isEmpty()) {
        blob.face = kFaceNoProject;
        return blob;
    }
    if (!resolveRepo()) {
        blob.face = probeFace_;
        return blob;
    }
    // The status map's cheap faces come FIRST: an ignored or untracked file has
    // no HEAD blob, and answering that from the map is zero spawns (and it does
    // not depend on the map being fresh — the blob read below would give the
    // same answer with the same NAME, "no-blob").
    const QString mapFace = statusFace(absPath);
    if (!mapFace.isEmpty()) {
        blob.face = mapFace;
        return blob;
    }
    QString face;
    const QString rel = relativeToRepo(absPath, &face);
    if (rel.isEmpty()) {
        blob.face = face;
        return blob;
    }
    QByteArray out;
    QString detail;
    if (!runGit({QStringLiteral("show"),
                 QStringLiteral("HEAD:") + rel}, // rev:PATH — a blob read, and
                                                 // git's own path frame is the
                                                 // repo root, hence `rel`
                blobMaxBytes_, &out, &face, &detail)) {
        if (face == kFaceFailed
            && (detail.contains(QStringLiteral("does not exist in"), Qt::CaseInsensitive)
                || detail.contains(QStringLiteral("exists on disk, but not in"),
                                   Qt::CaseInsensitive)))
            face = kFaceNoBlob; // git prints TWO wordings for the same fact, and
                                // the drill caught the classifier knowing only one
                                // (a brand-new file the status map had never seen
                                // came back as "failed"): `does not exist in
                                // 'HEAD'` for a path git cannot see at all, and
                                // `exists on disk, but not in 'HEAD'` for a path
                                // that IS on disk but is untracked OR staged-new —
                                // both mean "HEAD has no blob here", which is
                                // precisely this face. Mapping the second wording
                                // to "untracked" instead would be a LIE for a
                                // staged-new file, which is tracked; the map's own
                                // "??" entry is the only honest source of the
                                // "untracked" NAME, and statusFace() above already
                                // answers it when the map knows the path (a
                                // RENAME's new side is the third case, and rename
                                // detection stays OUT of I5).
        blob.face = face;
        blob.detail = detail;
        return blob;
    }
    if (out.contains('\0')) { // the binary face: NUL bytes are the honest test,
        blob.face = kFaceBinary; // not an extension guess
        blob.detail = QStringLiteral("NUL byte in the blob");
        return blob;
    }
    blob.ok = true;
    blob.text = QString::fromUtf8(out); // VERBATIM: this face does not fold line
                                        // endings — the window owns that law
    return blob;
}

void GitFace::putCachedBase(const QString& absPath, const QString& text)
{
    baseCache_.insert(QDir::cleanPath(absPath), text);
}

QString GitFace::cachedBase(const QString& absPath) const
{
    return baseCache_.value(QDir::cleanPath(absPath));
}

void GitFace::clearBaseCache() { baseCache_.clear(); }

} // namespace app
} // namespace qmn
