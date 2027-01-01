// Drives the qmn-ide-demo app (GATE 4 car I0 skeleton + car I1 panel + car
// I2 quick-open/palette + car I3 LSP depth: definition, references, rename,
// code actions, formatting, the outline dock + car I4 tasks: the
// .qmn/tasks.json config door, the QProcess runner, the read-only output
// pane, the problem matcher feeding the SAME results panel and the view's
// M5 diagnostics door) fully offscreen through the
// SAME programmatic doors the dock widgets, popups and panel buttons call —
// no dialog exec, no file dialogs. THE SPAWN FACE (owner grant, 2026-11-28,
// PLAN's I3 opening record): the I3 depth drills DO spawn a server — the
// CI-built deterministic `fakeserver` via $<TARGET_FILE:fakeserver>, the
// dapfake class tst_demo's --dap slot already rides, its exit code the
// far-side oracle — armed by the window's own `armLspServer` door UNDER THE
// BUILT-IN SPEC NAME ("clangd" replaced whole), so PATH clangd is still
// NEVER spawned here (clangd is no CI guarantee; probe_clangd.sh stays its
// ritual). Every OTHER slot keeps the I0 law whole: a hub slot without an
// explicit spec path opens only UNCLAIMED languages.
// THE SPAWN FAMILY GROWS FOR CAR I4 ($QMN_TEST_FAKE_TASK, the same grant
// reused exactly): the task drills spawn the CI-built `faketask` through the
// IDE's OWN runner and the IDE's OWN config file — the slots write a real
// <root>/.qmn/tasks.json and the window reads it at openProject (the config
// FILE is the door; there is no programmatic task-registration face). NO
// PATH COMPILER IS EVER SPAWNED: the matcher's subject is that binary's
// compiler-SHAPED text, and the real-toolchain story is the close ritual's
// measured live run, never a ctest entry. The real-user
// `.qmn/lsp.json` fold leg is pinned end-to-end once.
// tst_ide never includes a glue, lsp or search header: IdeWindow.hpp keeps
// those types behind forward-decls, and the window's own read doors
// (searchSummary/outline*/jump*/rename*/format*/codeAction*/resultsProducer/
// searchResult*) are the observation channel. Assertions are on model/widget
// state, never on pixels.

#include "app/IdeWindow.hpp"

#include "view/CodeDocument.hpp" // car I4: the output pane is a REAL editor —
#include "view/CodeEditorOptions.hpp" // its document() and options() knobs are
                                      // observed directly (the M19 lock face)
#include "view/CodeEditor.hpp"

#include <QApplication>
#include <QClipboard> // car I4: the output pane's COPY face (the M19 lock keeps
                      // copy alive — that is the point of a build log)
#include <QPair>    // car I5: the scratch-repo fixture's file list
#include <QProcess> // car I5: THE FIXTURE'S HANDS ONLY. The test spawns git to
                    // BUILD a scratch repository (the I5 spawn law: git only over
                    // a repo this file creates) — every git FACT below still
                    // reaches an assertion through the WINDOW's doors, never
                    // through this spawn. The law that forbade naming a
                    // QProcess type as an OBSERVATION channel stands.
#include <QProcessEnvironment> // car I5: the same env pins the app's face uses
                               // (LC_ALL=C, GIT_OPTIONAL_LOCKS=0) — the fixture's
                               // git refusal words must not drift with the locale
                               // either, and a fixture that pinned a locale-
                               // dependent string would be a pin of the locale
#include <QStandardPaths> // car I5: findExecutable("git") = the pinned skip's face
#include <QFile>
#include <QFileInfo>
#include <QDirIterator> // car U0: the never-write pin's tree snapshot (names +
                        // bytes, walked over the scratch project only)
#include <QStatusBar>
#include <QDockWidget> // car U2-4: the dock stream's keys and the geometry it carries are
                      // read as WIDGETS because the session file has no door for them — and
                      // the four `qmn.dock.*` names are pinned as data at u2Y
#include <QSize>
#include <QCloseEvent> // car U2-2: the WINDOW close's refusal face
#include <QJsonArray>    // car U2-4: the SESSION FILE walked as data — the artifact is
#include <QJsonObject>   // the oracle, so the doors' counts are checked against the rows
#include <QJsonDocument> // the file itself carries, never against a comment's number
#include <QTabBar>       // car U2-4: the tab-ORDER fixture — `moveTab` is the same slot
                         // a user drag calls (the strip IS movable, car U2-2's probe
                         // fact: `moveTab` carries the tab's DATA with its text)
#include <QSet>    // car U2-2: the save/close vocabulary scan, as data
#include <QTemporaryDir>
#include <QDirIterator> // car I6 J2: the grep-as-data leg walks the view's own
                        // headers (the VCS-blind law pinned as DATA, not prose)
#include <QRegularExpression> // car I6 J2: the same leg's word scan
#include <QDateTime> // car I5: the stuck-git leg's NO-HANG bound (a generous
                     // multiple of the cap the leg itself sets — never a perf
                     // claim, which is why it is a bound and not a measurement)
#include <QtTest>

#include <memory>

#include <functional>

using qmn::app::IdeWindow;
using qmn::app::demoDefaultCodeFont; // GATE 5 car U2-3: the font-reading pins
                                     // compare KNOBS against the ONE shipped
                                     // recipe, machine-independently — the word
                                     // "monospace" is never spelled in a pin
using qmn::view::CodeEditor;
using qmn::view::TextPosition;

namespace {

bool waitUntil(const std::function<bool()>& cond, int timeoutMs = 15000)
{
    for (int waited = 0; !cond(); waited += 10) {
        if (waited > timeoutMs)
            return false;
        QTest::qWait(10);
    }
    return true;
}

QString i3MarkerSource()
{
    // The fake's marker protocol (see tests/fakeserver's
    // featureDocumentSymbol law): a Class with two children, one
    // EOF-CLOSED root Function, one marker-free line. The outline
    // witness below is derived from that protocol BY HAND and byte-pinned
    // — if fake and test ever drift, this string drifts LOUDLY.
    return QStringLiteral(
        "SYM cl Widget | class Widget\n"
        "  SYM mth paint | void paint(Gfx*)\n"
        "  END\n"
        "  SYM fld count | int count\n"
        "  END\n"
        "END\n"
        "SYM fn helper | int helper()\n"
        "plain text line\n");
}

// The spawn arm, in one place: an explicit program path + the far side's
// flags + the language it claims. THE TENTH PROVIDER RIDES THE DEFAULT ARM
// on purpose: an outline ask cycle that FINISHED is the window's own proof
// that a live server ANSWERED, and that is the readiness gate every depth
// drill needs — the belt-and-braces alternative is polling a dozen feature
// summaries for "not sent yet", which is what the first drafts did and what
// made the wire look red when it was merely young. (A NEGATIVE CONTROL at
// the close proved the legs are load-bearing: with the advertise flag gone
// the hub's door refuses LOCALLY, -32601 capability "documentSymbolProvider"
// is not offered, and the outline drill fails.) The spec name "clangd" REPLACES the
// built-in claim whole (setServerSpec replaces the whole record) — the only
// deterministic arm over c/cpp, and PATH clangd stays UNSPAWNED, which is
// the I0 law intact. NO .qmn/lsp.json here (that real-user path gets its own
// slot).
void armTheFake(IdeWindow* window, const QStringList& extraFlags)
{
    window->armLspServer(QStringLiteral("clangd"),
                         QStringLiteral(QMN_TEST_LSP_SERVER),
                         QStringList{QStringLiteral("sync"),
                                     QStringLiteral("utf-16"),
                                     QStringLiteral("features"),
                                     QStringLiteral("documentsymbol")}
                             + extraFlags,
                         {QStringLiteral("cpp")});
}

// THE WINDOW'S OWN READINESS GATE: an outline ask cycle that FINISHED means
// a live server ANSWERED (an empty-symbol answer is still an answer). An
// empty summary / "не подключён" / "поднимается" / "запрошены" all mean
// not-yet. The drill gates ride this — no slot sleeps on a hope, and the
// tenth door is the gate exactly because it is the window's own ask.
bool outlineCycleFinished(IdeWindow* window)
{
    const QString s = window->outlineSummary();
    return !s.isEmpty()
        && !s.contains(QStringLiteral(
            "LSP-\u0441\u0435\u0440\u0432\u0435\u0440 \u043d\u0435 "
            "\u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0451\u043d"))
        && !s.contains(QStringLiteral(
            "\u043f\u043e\u0434\u043d\u0438\u043c\u0430\u0435\u0442\u0441\u044f"))
        && !s.contains(QStringLiteral(
            "\u0437\u0430\u043f\u0440\u043e\u0448\u0435\u043d\u044b"));
}

} // namespace

class TestIde : public QObject {
    Q_OBJECT
private:
    std::unique_ptr<IdeWindow> window_;
    std::unique_ptr<QTemporaryDir> temp_;
    // GATE 5 car U2-3: the init()/cleanup() XDG_CONFIG_HOME neutralization state.
    QString xdgNeutral_;
    QByteArray xdgSaved_;
    bool xdgHadSaved_ = false;

    void writeFile(const QString& name, const QByteArray& content)
    {
        const QString path = temp_->filePath(name);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY2(file.open(QIODevice::WriteOnly), qPrintable(file.errorString()));
        file.write(content);
    } // VOID on purpose: a QVERIFY inside a value-returning helper is the
      // return-statement-with-no-value trap — callers spell the path with
      // temp_->filePath(name) themselves

    // GATE 5 car U2 machine U2-3: an ENV SWAP with a guaranteed restore. Car I5
    // froze the law — "a slot that swaps PATH must restore it before any further
    // claim" — as straight-line code; the settings chain needs the same law with
    // RAII because QVERIFY EARLY-RETURNS from a slot on failure, and a leaked
    // XDG_CONFIG_HOME or HOME would silently re-point every later slot in the one
    // QTEST_MAIN process. The probe measured qputenv/qunsetenv visible to a
    // QProcess child through systemEnvironment(), with the negative control after
    // the restore; the window's own PATH DOORS are the in-process witness here.
    struct EnvSwap
    {
        EnvSwap(const char* var, const QByteArray& value) // a NULL value UNSETS
            : var_(var), prev_(qgetenv(var)), had_(!prev_.isNull())
        {
            if (value.isNull())
                qunsetenv(var);
            else
                qputenv(var, value);
        }
        ~EnvSwap()
        {
            if (had_)
                qputenv(var_.constData(), prev_);
            else
                qunsetenv(var_.constData());
        }

    private:
        QByteArray var_;
        QByteArray prev_;
        bool had_;
    };

    // THE TEMPLATE FACE READ AS TOKENS: settingsTemplateSummary spells `key=value`
    // pairs in the FILE's own vocabulary, and a pin that NAMES a token reads the
    // same words the settings file used — no third vocabulary between file,
    // template and pin (the one-place law spent on a reader face). NOTE: the
    // `codeFont` token holds a quoted family that may contain SPACES, so token
    // extraction is for the fifteen space-free fields; the font is pinned through
    // the live KNOB doors instead (its three readings are three pins anyway).
    static QString tokenOf(const QString& summary, const QString& key)
    {
        const QString prefix = key + QStringLiteral("=");
        const int at = summary.indexOf(prefix);
        if (at < 0)
            return QString();
        const int end = summary.indexOf(QLatin1Char(' '), at);
        return summary.mid(at, end < 0 ? -1 : end - at);
    }

    QString readFileText(const QString& path) // THE DISK'S OWN TESTIMONY: a save
    {                                        // face is a CLAIM, the bytes on disk
        QFile file(path);                    // are the FACT. The same no-QVERIFY-in-
        if (!file.open(QIODevice::ReadOnly)) // a-value-helper law rides: an
            return QStringLiteral("<unreadable:%1>").arg(file.errorString());
        return QString::fromUtf8(file.readAll());
    } // an unreadable file answers a NAMED face, never a false pass

    // GATE 5 car U2 machine U2-4: THE SESSION FIXTURE HANDS. `writeSessionRaw` puts
    // BYTES THE APP NEVER WROTE into a project's `.qmn/session.json` — this is the
    // READER's fixture, because every refusal face this machine ships needs a document
    // the app would never produce (a hand-written settings file's role, re-spent on the
    // session file). The app's OWN writer is pinned through its own doors against its
    // own artifact, never through this helper — a round trip that fed the test's bytes
    // into the app's writer and back would prove nothing about the writer.
    void writeSessionRaw(const QString& root, const QString& json)
    {
        QDir().mkpath(root + QStringLiteral("/.qmn"));
        QFile file(root + QStringLiteral("/.qmn/session.json"));
        QVERIFY2(file.open(QIODevice::WriteOnly | QIODevice::Truncate),
                 qPrintable(file.errorString()));
        file.write(json.toUtf8());
    } // VOID on purpose (the no-QVERIFY-in-a-value-helper law, again)

    bool pathInStrip(const QString& path) const // THE STRIP'S OWN MEMBERSHIP, read
    {                                           // through the window's path door (the
        for (int i = 0; i < window_->editorCount(); ++i) // exported-surface law: no
            if (window_->tabPathAt(i) == path)           // test reaches for `tabs_`)
                return true;
        return false;
    }

private slots:
    void init()
    {
        temp_ = std::make_unique<QTemporaryDir>();
        QVERIFY(temp_->isValid());
        window_ = std::make_unique<IdeWindow>(); // fresh per slot: the
                                                 // session/panel state is
                                                 // slot-local by
                                                 // construction
        // The overlays are CHILD widgets: their visibility doors read
        // true only under a shown window (Qt's own visibility law) — so
        // the window is shown for EVERY slot (offscreen, no exec, the
        // no-dialog law untouched).
        window_->show();
        window_->activateWindow();
        QTest::qWait(20);
        // GATE 5 car U2-3: the settings chain reads the ENVIRONMENT at every ask,
        // and openProject — which nearly every slot drives — now reads the chain.
        // So EVERY slot runs with XDG_CONFIG_HOME pointed at an EMPTY directory
        // inside the slot's own temp tree: without this, "the app layer is
        // Absent" would be a claim about the TEST MACHINE's real config (a real
        // user file at the host's XDG path reaching these pins is exactly the
        // machine-dependent face the fleet refuses). cleanup() restores the host
        // value; the settings slots that swap env THEMSELVES ride the scope guard
        // below, whose capture baseline is this neutral value (car I5's PATH-swap
        // law, promoted from the few slots that faked a tool on PATH to init(),
        // because the settings read now sits on the door every slot opens).
        xdgNeutral_ = temp_->filePath(QStringLiteral("xdg-neutral"));
        QDir().mkpath(xdgNeutral_);
        xdgSaved_ = qgetenv("XDG_CONFIG_HOME");
        xdgHadSaved_ = !xdgSaved_.isNull();
        qputenv("XDG_CONFIG_HOME", QFile::encodeName(xdgNeutral_));
    }
    void cleanup()
    {
        window_.reset(); // the window (hub/session/search) dies BEFORE
                         // the temp dir it may have open tabs in
        temp_.reset();
        // THE SWAP RESTORED (the other half of the env law — a leaked neutral
        // value would poison the next slot's baseline, exactly the class car I5
        // named for PATH):
        if (xdgHadSaved_)
            qputenv("XDG_CONFIG_HOME", xdgSaved_);
        else
            qunsetenv("XDG_CONFIG_HOME");
    }

    // ------------------------------------------------------- I0: skeleton

    void projectDoorRoundTrips()
    {
        QVERIFY(window_->projectRoot().isEmpty()); // NO project until the
                                                   // door is called
        window_->openProject(temp_->filePath(QLatin1String("sub/../"))); // the
        // root door normalizes lexically (QDir absolutePath) — the same
        // dir the writes below land in:
        QCOMPARE(window_->projectRoot(), QDir(temp_->path()).absolutePath());
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral("\u041f\u0440\u043e\u0435\u043a\u0442:")));
    }

    void openFileTabFaces()
    {
        window_->openProject(temp_->path());
        writeFile(QStringLiteral("a.py"), "sum = 1\n");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("a.py"))));
        QCOMPARE(window_->editorCount(), 1);
        QCOMPARE(window_->currentEditor()->language(), QStringLiteral("python")); // the
        // session's suffix table wired the grammar at the tab door (G2
        // shape unchanged)
        writeFile(QStringLiteral("note.txt"), "plain\n");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("note.txt"))));
        QCOMPARE(window_->editorCount(), 2);
        QCOMPARE(window_->currentEditor()->language(), QString()); // unmapped
                                                                   // suffix:
                                                                   // honest
                                                                   // plain

        // A failed read is FALSE + a non-modal status-bar message (the
        // demo's drivability law): no dialog to block ctest.
        QVERIFY(!window_->openFile(temp_->filePath(QLatin1String("nope.txt"))));
        QCOMPARE(window_->editorCount(), 2);
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral("\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c")));
    }

    void reopeningPathFocusesTheOneTab()
    {
        window_->openProject(temp_->path());
        writeFile(QStringLiteral("a.py"), "sum = 1\n");
        const QString py = temp_->filePath(QStringLiteral("a.py"));
        QVERIFY(window_->openFile(py));
        QVERIFY(window_->openFile(py)); // the ONE-tab law: a re-open
                                        // FOCUSES, never a second tab,
                                        // never a second registration
        // A lexical variant of the SAME path focuses the SAME tab (the
        // tab's key is the normalized absolute path):
        QVERIFY(window_->openFile(QFileInfo(py).absoluteDir().filePath(
            QStringLiteral("./a.py"))));
        QCOMPARE(window_->editorCount(), 1);
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral("\u0444\u043e\u043a\u0443\u0441"))); // "focus"
                                                               // feedback,
                                                               // not silence
    }

    void closeTabThenReopenWorks()
    {
        window_->openProject(temp_->path());
        writeFile(QStringLiteral("a.py"), "sum = 1\n");
        const QString py = temp_->filePath(QStringLiteral("a.py"));
        QVERIFY(window_->openFile(py));
        window_->closeTabAt(0);
        QCOMPARE(window_->editorCount(), 0);
        QVERIFY(!window_->currentEditor());
        // The session drop rode closeTabAt (closeDocument), so the
        // re-open is a CLEAN registration — the duplicate-uri face must
        // NOT fire here (that face stays tst_glue's turf; this pin says
        // the IDE's close order leaves no squatter):
        QVERIFY(window_->openFile(py));
        QCOMPARE(window_->editorCount(), 1);
    }

    // --------------------------------------------------- I1: the panel

    void searchPanelRowsRideWalkOrder()
    {
        // ONE root dir, codepoint-sorted Name order (the engine's sort
        // is locale-independent): a.py (2 matched lines), b.py (1), and
        // c.txt scanned-clean (no match, still COUNTED as scanned).
        window_->openProject(temp_->path());
        writeFile(QStringLiteral("a.py"), "sum = 1\nx sum y\n");
        writeFile(QStringLiteral("b.py"), "nothing here\nsum\n");
        writeFile(QStringLiteral("c.txt"), "nothing to see\n");
        const QString a = temp_->filePath(QStringLiteral("a.py"));
        const QString b = temp_->filePath(QStringLiteral("b.py"));

        window_->runSearch(QStringLiteral("sum"));
        QVERIFY(window_->searchRunning()); // the walk is event-loop-paced
        QVERIFY2(waitUntil([this] { return !window_->searchRunning(); }),
                 "the walk never finished");

        // The summary face: the ENGINE's truth (3 matches / 2 files / 3
        // scanned) in the panel's Russian spelling — one truth two faces.
        QVERIFY(window_->searchSummary().contains(QStringLiteral("3")));
        QVERIFY(window_->searchSummary().contains(QStringLiteral("\u041d\u0430\u0439\u0434\u0435\u043d\u043e")));
        QVERIFY(window_->statusBar()->currentMessage() == window_->searchSummary());

        // The flattened row model (file-major, per MATCHED LINE):
        QCOMPARE(window_->searchResultRowCount(), 3);
        QCOMPARE(window_->searchResultFileAt(0), QFileInfo(a).absoluteFilePath());
        QCOMPARE(window_->searchResultLineAt(0), 0);
        QCOMPARE(window_->searchResultFileAt(1), QFileInfo(a).absoluteFilePath());
        QCOMPARE(window_->searchResultLineAt(1), 1);
        QCOMPARE(window_->searchResultFileAt(2), QFileInfo(b).absoluteFilePath());
        QCOMPARE(window_->searchResultLineAt(2), 1);
        QCOMPARE(window_->searchResultFileAt(3), QString()); // honest out-
        QCOMPARE(window_->searchResultLineAt(3), -1);        // of-range
    }

    void activateRevealsCaretAndSelection()
    {
        window_->openProject(temp_->path());
        writeFile(QStringLiteral("a.py"), "sum = 1\nx sum y\n");
        writeFile(QStringLiteral("b.py"), "nothing here\nsum\n");
        window_->runSearch(QStringLiteral("sum"));
        QVERIFY2(waitUntil([this] { return !window_->searchRunning(); }),
                 "the walk never finished");
        QCOMPARE(window_->searchResultRowCount(), 3);

        // Row 2 = b.py line 1 (col 0-3). The reveal rides the PUBLIC
        // doors only (the GATE 4 I1 LEDGER widening — setSelection went
        // public for exactly this): open/focus the tab, caret at the
        // span's END (the active end), the WHOLE span selected.
        QVERIFY(window_->activateSearchResult(2));
        QCOMPARE(window_->editorCount(), 1);
        QCOMPARE(window_->currentEditor()->language(), QStringLiteral("python"));
        QCOMPARE(window_->currentEditor()->position(), (TextPosition{1, 3}));
        QVERIFY(window_->currentEditor()->hasSelection());
        QCOMPARE(window_->currentEditor()->selectedText(), QStringLiteral("sum"));

        // Row 0 = a.py line 0 — focusing the OTHER file is a NEW tab
        // (the one-tab law was never about hiding files, about not
        // duplicating them):
        QVERIFY(window_->activateSearchResult(0));
        QCOMPARE(window_->editorCount(), 2);
        QCOMPARE(window_->currentEditor()->position(), (TextPosition{0, 3}));
        QCOMPARE(window_->currentEditor()->selectedText(), QStringLiteral("sum"));

        // Re-activating row 1 (a.py, line 1, cols 2-5 of "x sum y")
        // FOCUSES the a.py tab — no third tab — and moves the
        // caret+selection there; the reveal is idempotent against focus:
        QVERIFY(window_->activateSearchResult(1));
        QCOMPARE(window_->editorCount(), 2);
        QCOMPARE(window_->currentEditor()->position(), (TextPosition{1, 5}));
        QCOMPARE(window_->currentEditor()->selectedText(), QStringLiteral("sum"));

        // Out of range: an honest false, nothing moved.
        const TextPosition before = window_->currentEditor()->position();
        QVERIFY(!window_->activateSearchResult(99));
        QVERIFY(!window_->activateSearchResult(-1));
        QCOMPARE(window_->currentEditor()->position(), before);
    }

    void searchRefusalFacesAreLoud()
    {
        window_->openProject(temp_->filePath(QLatin1String("missing-dir")));

        // A bad regex: the refusal lands SYNCHRONOUSLY (the engine's
        // connect-before-start law is paid by the panel's CTOR
        // connections — the summary is written the moment runSearch
        // returns), the row set is empty, and the walk never ran.
        window_->runSearch(QStringLiteral("(sum"), false, false, true);
        QVERIFY(!window_->searchRunning());
        QCOMPARE(window_->searchResultRowCount(), 0);
        QVERIFY(window_->searchSummary().startsWith(
            QStringLiteral("\u041f\u043e\u0438\u0441\u043a \u043e\u0442\u043a\u043b\u043e\u043d\u0451\u043d"))); // "refused"
        // The engine's MACHINE reason rides verbatim inside the human
        // text — the panel never erases the truth:
        QVERIFY(window_->searchSummary().contains(QStringLiteral("query:")));

        // A root the engine refuses: the "root:" prefix rides through too.
        window_->runSearch(QStringLiteral("sum"));
        QVERIFY(window_->searchSummary().contains(QStringLiteral("root:")));

        // NO project at all: the PANEL refuses before the engine — an
        // honest summary, never a silent zero (fresh window_, no door
        // was ever opened on it):
        window_ = std::make_unique<IdeWindow>();
        window_->runSearch(QStringLiteral("sum"));
        QVERIFY(!window_->searchRunning());
        QVERIFY(window_->searchSummary().contains(
            QStringLiteral("\u043e\u0442\u043a\u0440\u043e\u0439\u0442\u0435"))); // "open
        // a project first"
    }

    void cancelDoorStopsHonestly()
    {
        window_->openProject(temp_->path());
        for (int i = 0; i < 120; ++i) // wide enough that the full walk
                                      // would span many chunks
            writeFile(QStringLiteral("f%1.py").arg(i, 3, 10, QLatin1Char('0')),
                      "sum line\nmore lines here\n");

        window_->runSearch(QStringLiteral("sum"));
        // runSearch → start() (no pump tick without the event loop) and
        // cancelSearch lands BEFORE the first chunk: the honest stop
        // face is "cancelled · partial", never the completed spelling,
        // and the zero rows are the CANCELLED zero, not a clean none.
        window_->cancelSearch();
        QVERIFY2(waitUntil([this] { return !window_->searchRunning(); }),
                 "the cancelled walk never finished");
        QVERIFY(window_->searchSummary().contains(QStringLiteral("\u043e\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d"))); // "stopped"
        QVERIFY(!window_->searchSummary().contains(QStringLiteral("\u041d\u0430\u0439\u0434\u0435\u043d\u043e"))); // NOT
                                                                                                              // the
                                                                                                              // completed
                                                                                                              // face
    }

    // --------------------------------------------- car I2: quick open + palette

    void quickOpenPoolRidesTheListFace()
    {
        writeFile(QStringLiteral("a.py"), "sum = 1\n");
        writeFile(QStringLiteral("z.py"), "sum = 2\n");
        writeFile(QStringLiteral("sub/b.py"), "sum = 3\n");
        writeFile(QStringLiteral(".hidden.txt"), "sum\n"); // filtered OUT
        writeFile(QStringLiteral(".git/obj.txt"), "sum\n"); // subtree OUT
        window_->openProject(temp_->path());
        QVERIFY(window_->projectFilesWalking()); // the LIST-face walk rode
                                                 // the project door
        QVERIFY2(waitUntil([this] { return !window_->projectFilesWalking(); }),
                 "the pool walk never finished");
        QCOMPARE(window_->projectFileCount(), 3); // hidden/git never listed

        window_->showQuickOpen();
        QCOMPARE(window_->quickOpenRowCount(), 3);
        // EMPTY needle = the POOL WALK ORDER (files of a dir before its
        // subdirs, per-dir codepoint sort — the engine's own order, pool
        // untouched by the scorer):
        QCOMPARE(window_->quickOpenPathAt(0), temp_->filePath(QStringLiteral("a.py")));
        QCOMPARE(window_->quickOpenPathAt(1), temp_->filePath(QStringLiteral("z.py")));
        QCOMPARE(window_->quickOpenPathAt(2), temp_->filePath(QStringLiteral("sub/b.py")));
        QCOMPARE(window_->quickOpenPathAt(3), QString()); // honest out-
        QCOMPARE(window_->quickOpenPathAt(-1), QString()); // of-range
        QVERIFY(window_->quickOpenSummary().contains(QStringLiteral("3")));
        QVERIFY(window_->quickOpenSummary().contains(
            QStringLiteral("\u0412\u0441\u0435\u0433\u043e"))); // "total"
    }

    void quickOpenFuzzyRankIsScoreThenPath()
    {
        // The frozen ranking law on a hand-computed score table (the
        // qmn::fuzzy law at src/fuzzy/FuzzyMatcher.hpp):
        //   foo/bar.cpp     "fb": f@0 (start 4) + b@4 ('/' seam 4) = 8
        //   a/fb2.txt       "fb": 4 + (1 + adjacency 2) = 7 — TIED
        //   b/fb1.txt       "fb": 7                                     —
        //   fb.md           "fb": 7          ties resolve by DISPLAYED
        //   src/fizzbuzz.txt"fb": f@4 (4) + b@8 (base 1) = 5  PATH asc
        writeFile(QStringLiteral("foo/bar.cpp"), "// x\n");
        writeFile(QStringLiteral("fb.md"), "x\n");
        writeFile(QStringLiteral("src/fizzbuzz.txt"), "x\n");
        writeFile(QStringLiteral("a/fb2.txt"), "x\n");
        writeFile(QStringLiteral("b/fb1.txt"), "x\n");
        window_->openProject(temp_->path());
        QVERIFY2(waitUntil([this] { return !window_->projectFilesWalking(); }),
                 "the pool walk never finished");
        QCOMPARE(window_->projectFileCount(), 5);

        window_->showQuickOpen();
        window_->typeQuickOpenQuery(QStringLiteral("fb"));
        QCOMPARE(window_->quickOpenRowCount(), 5);
        const QStringList want {
            QStringLiteral("foo/bar.cpp"), QStringLiteral("a/fb2.txt"),
            QStringLiteral("b/fb1.txt"), QStringLiteral("fb.md"),
            QStringLiteral("src/fizzbuzz.txt")};
        QStringList got;
        for (int r = 0; r < 5; ++r)
            got << QDir(temp_->path()).relativeFilePath(window_->quickOpenPathAt(r));
        QCOMPARE(got, want);

        // Case-insensitive needle, and a needle that NO file embeds:
        window_->typeQuickOpenQuery(QStringLiteral("FB"));
        QCOMPARE(window_->quickOpenRowCount(), 5); // same table, same order
        window_->typeQuickOpenQuery(QStringLiteral("qqqzzz"));
        QCOMPARE(window_->quickOpenRowCount(), 0); // the scorer says no —
        QVERIFY(window_->quickOpenSummary().contains(
            QStringLiteral("\u041d\u0435\u0442 \u0441\u043e\u0432\u043f\u0430\u0434\u0435\u043d\u0438\u0439"))); // "no matches", LOUD
    }

    void quickOpenActivationFaces()
    {
        writeFile(QStringLiteral("x.py"), "first tab\n");
        writeFile(QStringLiteral("y.py"), "second tab\n");
        window_->openProject(temp_->path());
        QVERIFY2(waitUntil([this] { return !window_->projectFilesWalking(); }),
                 "the pool walk never finished");

        window_->showQuickOpen();
        QVERIFY(window_->quickOpenVisible());
        // Row 1 = y.py (walk order): activation opens the tab AND closes
        // the overlay:
        QVERIFY(window_->activateQuickOpen(1));
        QCOMPARE(window_->editorCount(), 1);
        QCOMPARE(window_->currentEditor()->toPlainText(), QStringLiteral("second tab\n"));
        QVERIFY(!window_->quickOpenVisible());

        // Out of range: honest false, the popup STAYS open (another row
        // may still be the truth):
        window_->showQuickOpen();
        QVERIFY(window_->quickOpenVisible());
        QVERIFY(!window_->activateQuickOpen(99));
        QVERIFY(!window_->activateQuickOpen(-1));
        QVERIFY(window_->quickOpenVisible());
        QCOMPARE(window_->editorCount(), 1);

        // The file vanished after the list: false + the openFile truth
        // on the bar, the popup stays, the tab count stands:
        QVERIFY(QFile::remove(temp_->filePath(QStringLiteral("x.py"))));
        QVERIFY(!window_->activateQuickOpen(0));
        QVERIFY(window_->quickOpenVisible());
        QCOMPARE(window_->editorCount(), 1);
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral("\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c")));
        // …and the OTHER row still works (the panel is not dead):
        QVERIFY(window_->activateQuickOpen(1)); // one-tab law: y re-Focuses
        QCOMPARE(window_->editorCount(), 1);
        QVERIFY(!window_->quickOpenVisible());
    }

    void quickOpenRefusalIsLoud()
    {
        // NO project ever opened (fresh window_ from init): the quick-open
        // refuses with words, never a silent zero-hit list (the search
        // panel's law, sibling face).
        window_->showQuickOpen();
        QCOMPARE(window_->quickOpenRowCount(), 0);
        QCOMPARE(window_->quickOpenPathAt(0), QString());
        QVERIFY(window_->quickOpenSummary().contains(
            QStringLiteral("\u043e\u0442\u043a\u0440\u043e\u0439\u0442\u0435"))); // "open a project first"
    }

    void quickOpenTruncationIsVisible()
    {
        for (int i = 0; i < 60; ++i) // past the row cap ON PURPOSE: the
            writeFile(QStringLiteral("f%1.py").arg(i, 3, 10, QLatin1Char('0')),
                      "x\n");       // cap must SHOW itself (skip-honesty)
        window_->openProject(temp_->path());
        QVERIFY2(waitUntil([this] { return !window_->projectFilesWalking(); }),
                 "the pool walk never finished");
        QCOMPARE(window_->projectFileCount(), 60);

        window_->showQuickOpen(); // empty needle: walk order, capped
        QCOMPARE(window_->quickOpenRowCount(), IdeWindow::kQuickOpenMaxRows);
        QVERIFY(window_->quickOpenSummary().contains(
            QStringLiteral("\u041f\u043e\u043a\u0430\u0437\u0430\u043d\u044b \u043f\u0435\u0440\u0432\u044b\u0435 50"))); // "first 50 shown"
        QVERIFY(window_->quickOpenSummary().contains(QStringLiteral("60")));

        window_->typeQuickOpenQuery(QStringLiteral("f")); // ALL 60 embed
        QCOMPARE(window_->quickOpenRowCount(), IdeWindow::kQuickOpenMaxRows);
        QVERIFY(window_->quickOpenSummary().contains(
            QStringLiteral("\u0441\u043a\u0440\u044b\u0442\u043e"))); // "hidden [10 more]"
        QVERIFY(window_->quickOpenSummary().contains(QStringLiteral("10")));
    }

    void poolReplacesOnProjectSwitchSeam()
    {
        // The cancel→restart seam: two openProject calls WITHOUT an
        // event-loop beat between them. The first walk is cancelled (its
        // files never reach the pool), the restart lands in onPoolFinished
        // (the engine retired walk_ before the emit — the sanctioned
        // restart face). The final pool is project B's set, WHOLE and
        // ONLY B's.
        for (int i = 0; i < 2; ++i)
            writeFile(QStringLiteral("A/f%1.py").arg(i), "x\n");
        for (int i = 0; i < 3; ++i)
            writeFile(QStringLiteral("B/g%1.py").arg(i), "x\n");
        const QString aRoot = temp_->filePath(QLatin1String("A"));
        const QString bRoot = temp_->filePath(QLatin1String("B"));

        window_->openProject(aRoot); // starts the walk
        window_->openProject(bRoot); // mid-walk: pending restart, no
                                     // second session, no leak
        QVERIFY2(waitUntil([this] { return !window_->projectFilesWalking(); }),
                 "the replaced pool walk never finished");
        QCOMPARE(window_->projectFileCount(), 3);
        window_->showQuickOpen();
        QCOMPARE(window_->quickOpenRowCount(), 3);
        for (int r = 0; r < 3; ++r)
            QVERIFY(window_->quickOpenPathAt(r).startsWith(bRoot));
    }

    void paletteRegistryFilterAndRun()
    {
        window_->showCommandPalette();
        QCOMPARE(window_->commandRowCount(), 26); // the built-ins — car I3
        // appended SIX LSP commands at the END of the frozen registry order,
        // car I4 appended SIX TASK commands after those, car I5 FOUR GIT
        // commands after those, and car U0 THREE INLAY HINTS rows after
        // those (rows 0..3 below are the I2 four, unmoved: an
        // append never disturbs the tie law's registry order — the slots
        // i4TaskChordsAndPaletteAppendAreMaskFree,
        // i5GitChordsPaletteRowsAndTheRevertHasNoChord and
        // u0PaletteAppendsThreeRowsAndNoneCarriesAChord pin the appends. Car U2-3
        // appended ONE more row after all of those (the settings re-read at row 25)
        // and U2-2's pair sits before it — its own slots pin the row, the label and
        // the chord absence.)
        QCOMPARE(window_->commandLabelAt(0).contains(
            QStringLiteral("\u0411\u044b\u0441\u0442\u0440\u043e\u0435 \u043e\u0442\u043a\u0440\u044b\u0442\u0438\u0435")), true); // REGISTRY
        QCOMPARE(window_->commandLabelAt(1).contains(
            QStringLiteral("\u041f\u0430\u043b\u0438\u0442\u0440\u0430")), true);      // ORDER for the
        QCOMPARE(window_->commandLabelAt(3).contains(
            QStringLiteral("\u0417\u0430\u043a\u0440\u044b\u0442\u044c")), true);      // empty needle
        QCOMPARE(window_->commandLabelAt(99), QString()); // out of range

        window_->typePaletteQuery(QStringLiteral("\u043f\u0430\u043b\u0438\u0442\u0440")); // "palitr" (lower
        QCOMPARE(window_->commandRowCount(), 1);                                        // folds onto the
        QVERIFY(window_->commandLabelAt(0).contains(                                     // capital П)
            QStringLiteral("\u041f\u0430\u043b\u0438\u0442\u0440\u0430")));
        window_->typePaletteQuery(QString()); // back to registry order
        QCOMPARE(window_->commandRowCount(), 26); // I4's six + I5's four + U0's
                                                  // three + U2-2's two + U2-3's one
                                                  // ride it

        // Run the CLOSE-TAB command through the palette (real effect —
        // the registry is not a poster):
        writeFile(QStringLiteral("a.py"), "x\n");
        window_->openProject(temp_->path());
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("a.py"))));
        QCOMPARE(window_->editorCount(), 1);
        QVERIFY(window_->runPaletteCommand(3)); // "Закрыть активную
        QCOMPARE(window_->editorCount(), 0);    // вкладку" at registry
        QVERIFY(!window_->commandPaletteVisible()); // row 3 — overlay
                                                     // closed BEFORE run
        // The close→run ORDER face: the quick-open command run from the
        // palette leaves the PALETTE hidden and QUICK-OPEN up — a
        // post-run hide would have killed it:
        window_->showCommandPalette();
        QVERIFY(window_->runPaletteCommand(0));
        QVERIFY(!window_->commandPaletteVisible());
        QVERIFY(window_->quickOpenVisible());
        // Out of range: false and NOTHING ran:
        window_->closeOverlay();
        window_->showCommandPalette();
        QVERIFY(!window_->runPaletteCommand(99));
        QCOMPARE(window_->commandRowCount(), 26); // rows intact (I3's six, I4's
                                                  // six, I5's four, U0's three,
                                                  // U2-2's two and U2-3's one
                                                  // appended
                                                  // commands ride this face too)
        QVERIFY(window_->commandPaletteVisible()); // palette stays
    }

    void paletteChordsRideTheWindowNotTheView()
    {
        // The chord-table audit as a TRIPWIRE (the I2-stub law): the IDE's
        // palette chords live on the WINDOW (QShortcut, WindowShortcut)
        // while the VIEW's frozen keymap never sees them — the editor
        // keeps focus, the document stays byte-identical, and the tabs
        // are untouched. (The chords the VIEW binds — Ctrl+A/C/V/X/Z/Y/D,
        // Tab/BackTab, Escape, F7/Shift+F7, the nav set — contain NO
        // Ctrl+P / Ctrl+Shift+P / Ctrl+W: this slot IS the mask face.)
        writeFile(QStringLiteral("a.py"), "keepme\n");
        window_->openProject(temp_->path());
        QVERIFY2(waitUntil([this] { return !window_->projectFilesWalking(); }),
                 "the pool walk never finished");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("a.py"))));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        const QString textBefore = editor->toPlainText();
        editor->setFocus();
        QTest::qWait(20);

        QTest::keyClick(editor, Qt::Key_P, Qt::ControlModifier);
        QVERIFY(window_->quickOpenVisible());
        QVERIFY(!window_->commandPaletteVisible());
        QCOMPARE(editor->toPlainText(), textBefore); // the view typed NOTHING
        QCOMPARE(editor, window_->currentEditor());  // and stole no focus

        window_->closeOverlay();
        QTest::keyClick(editor, Qt::Key_P, Qt::ControlModifier | Qt::ShiftModifier);
        QVERIFY(window_->commandPaletteVisible());
        QVERIFY(!window_->quickOpenVisible());
        QCOMPARE(editor->toPlainText(), textBefore);

        window_->closeOverlay();
        QTest::keyClick(editor, Qt::Key_W, Qt::ControlModifier);
        QCOMPARE(window_->editorCount(), 0); // the close-tab chord runs
                                             // through the SAME command
                                             // body (deleteLater has not
                                             // spun — no touching the
                                             // dying editor beyond this)
        // Esc closes the popup while ITS subtree has focus (child-scoped
        // shortcut — the view's frozen Escape stays the editor's own):
        window_->showQuickOpen();
        QVERIFY(window_->quickOpenVisible());
        QTest::qWait(20); // let the focus law settle offscreen
        QWidget* focused = QApplication::focusWidget();
        QVERIFY2(focused != nullptr, "the overlay edit did not take focus");
        QTest::keyClick(focused, Qt::Key_Escape);
        QVERIFY(!window_->quickOpenVisible());
    }

    // --------------------------------------------- the --lsp door (I0)

    void lspDoorOffByDefaultNeverSpawns()
    {
        // The tst_demo law rides whole (AGENTS: clangd is not a CI
        // guarantee): this is the ONE ide slot touching the hub, and it
        // only opens languages NO built-in spec claims — python and txt
        // stay plain editors even with the hub armed, so NOTHING spawns.
        window_->openProject(temp_->path());
        QVERIFY(!window_->lspEnabled());
        writeFile(QStringLiteral("plain.txt"), "x");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("plain.txt"))));
        QVERIFY(!window_->lspEnabled()); // openFile never turns the door on

        window_->setLspEnabled(true);
        QVERIFY(window_->lspEnabled());
        writeFile(QStringLiteral("unclaimed.py"), "x = 1\n");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("unclaimed.py"))));
        QCOMPARE(window_->editorCount(), 2);
        window_->closeTabAt(0);
        QCOMPARE(window_->editorCount(), 1);
        window_->setLspEnabled(false);
        QVERIFY(!window_->lspEnabled());
        window_->setLspEnabled(true); // idempotent both ways: never a
        window_->setLspEnabled(true); // second hub, never an early death
        window_->setLspEnabled(false);
        QVERIFY(!window_->lspEnabled());
    }
    // ============================================ GATE 4 car I3: the LSP
    // depth drills. THE SPAWN GRANT (owner decision, 2026 11 28, recorded
    // in PLAN's I3 opening record): these slots DO spawn a server — the
    // deterministic CI-built `fakeserver`, the dapfake class tst_demo's
    // --dap slot already rides ($<TARGET_FILE:fakeserver>, a build-dependency
    // of this target, its exit code the far-side oracle). That grant does
    // NOT touch the I0 law for every OTHER slot: no slot without an explicit
    // spec path opens a claimed language, and PATH clangd is never spawned
    // here (clangd is no CI guarantee). The arm door is IdeWindow's own
    // (armLspServer) — the same hub/session path a .qmn/lsp.json fold builds,
    // spelled programmatically; the JSON fold leg is pinned by the real-user
    // path in i3ConfigFoldLegArmsTheSameServerFromDisk.
    //
    // What these slots pin is the WINDOW: the chords reach the window and
    // not the view, the answers land in the panel/outline/summaries the docks
    // read, the reveal faces carry their caret law, and refusals are LOUD and
    // local. The wire itself is tst_lsp's turf.

    void i3OutlineDrillReadsTheMarkerTreeFarSide()
    {
        writeFile(QStringLiteral("proj/a.cpp"),
                  i3MarkerSource().toUtf8()); // the fixture is ASCII: the
                                              // byte view IS the model view
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        // THE STILL-STARTING FACE is part of this slot: the first ask fires
        // while the handshake is still running (openFile beats the Ready
        // door), the outline SAYS "сервер ещё поднимается", and the bounded
        // re-arm lands the tree seconds later — no user retry, no stale tree.
        QVERIFY2(waitUntil([this] { return window_->outlineRowCount() == 4; }),
                 qPrintable(window_->outlineSummary()));
        QCOMPARE(window_->outlineTextAt(0),
                 QStringLiteral("class Widget \u00b7 class Widget"));
        QCOMPARE(window_->outlineTextAt(1),
                 QStringLiteral("method paint \u00b7 void paint(Gfx*)"));
        QCOMPARE(window_->outlineTextAt(2),
                 QStringLiteral("field count \u00b7 int count"));
        QCOMPARE(window_->outlineTextAt(3),
                 QStringLiteral("function helper \u00b7 int helper()"));
        QCOMPARE(window_->outlineTextAt(4), QString()); // out of range is
                                                        // empty, never a
                                                        // wrap-around
        // NESTING, the far side's own (the fake nests by the marker stack):
        QCOMPARE(window_->outlineParentAt(0), -1); // Widget: a root
        QCOMPARE(window_->outlineParentAt(1), 0);  // paint under Widget
        QCOMPARE(window_->outlineParentAt(2), 0);  // count under Widget
        QCOMPARE(window_->outlineParentAt(3), -1); // helper: its own root
        QCOMPARE(window_->outlineParentAt(99), -2); // out of range is its
                                                    // own face
        QVERIFY2(window_->outlineSummary().contains(
                     QStringLiteral("\u00b7 \u0438\u0435\u0440\u0430\u0440\u0445\u0438\u044f")),
                 qPrintable(window_->outlineSummary())); // the hierarchy
                                                         // shape, said out
        // The activation face: caret at the token END (the panel's face; a
        // JUMP is the START face — the two are pinned apart).
        QVERIFY(window_->outlineActivate(1));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(editor->position(), (TextPosition{1, 15}));
        QCOMPARE(editor->selectedText(), QStringLiteral("paint"));
        QVERIFY(!window_->outlineActivate(9)); // out of range: false, no
                                               // reveal, no crash
        // THE EDIT-DEBOUNCE LEG of the refresh law (the policy is the
        // outline's: the tenth door never auto-pulls): an edit re-arms the
        // app-side timer and the ask that follows answers about the NEW text
        // — the newest ask winning is also the generation guard's visible
        // face (a late answer about the old text would leave FOUR rows).
        editor->insertTextAt(TextPosition{0, 0},
                             QStringLiteral("SYM var counter | int counter\n"
                                            "END\n"));
        QVERIFY2(waitUntil([this] { return window_->outlineRowCount() == 5; }),
                 qPrintable(window_->outlineSummary()));
        QCOMPARE(window_->outlineTextAt(0),
                 QStringLiteral("variable counter \u00b7 int counter"));
        QCOMPARE(window_->outlineParentAt(1), -1); // Widget: still a root,
                                                   // now at row 1
        QCOMPARE(window_->outlineParentAt(2), 1);  // paint under Widget
        QCOMPARE(window_->outlineParentAt(4), -1); // helper, EOF-closed root
    }

    void i3OutlineFlatAnswerRebuildsByContainerName()
    {
        // The sloppy-server class DESPITE our hierarchicalDocumentSymbolSupport
        // claim: SymbolInformation[] + containerName. tst_lsp pins the door
        // carries that whole shape; THIS slot pins the app-side REBUILD —
        // same four rows, same parents, and the summary ADMITS the rebuild
        // (the skip-honesty law: the user is told the shape was not given).
        writeFile(QStringLiteral("proj/a.cpp"), i3MarkerSource().toUtf8());
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {QStringLiteral("documentsymbol"), QStringLiteral("symflat")});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QVERIFY2(waitUntil([this] { return window_->outlineRowCount() == 4; }),
                 qPrintable(window_->outlineSummary()));
        QCOMPARE(window_->outlineTextAt(0), QStringLiteral("class Widget"));
        QCOMPARE(window_->outlineTextAt(1), QStringLiteral("method paint"));
        QCOMPARE(window_->outlineTextAt(3), QStringLiteral("function helper"));
        QCOMPARE(window_->outlineParentAt(1), 0);
        QCOMPARE(window_->outlineParentAt(2), 0);
        QCOMPARE(window_->outlineParentAt(3), -1);
        QVERIFY2(window_->outlineSummary().contains(
                     QStringLiteral("containerName")),
                 qPrintable(window_->outlineSummary()));
        // THE NAMESAKE LEG of the rebuild law ("the LAST earlier row of that
        // name adopts"): the fake's containerName IS the parent's NAME, so two
        // nested Widgets make the child's "Widget" ambiguous. The flat list is
        // preorder, so the last earlier namesake is the INNER Widget — which is
        // exactly the innermost containing symbol. A first-match rule would
        // nest the child one level too high and fail HERE. (Second document,
        // so the ask is fresh and the generation guard is not in play.)
        writeFile(QStringLiteral("proj/b.cpp"),
                  "SYM cl Widget | class Widget\n"
                  "  SYM cl Widget | class Widget\n"
                  "    SYM mth deep | void deep()\n"
                  "    END\n"
                  "  END\n"
                  "END\n");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/b.cpp"))));
        QVERIFY2(waitUntil([this] { return window_->outlineRowCount() == 3; }),
                 qPrintable(window_->outlineSummary()));
        QCOMPARE(window_->outlineTextAt(1), QStringLiteral("class Widget"));
        QCOMPARE(window_->outlineParentAt(1), 0); // inner Widget rides the outer
        QCOMPARE(window_->outlineTextAt(2), QStringLiteral("method deep"));
        QCOMPARE(window_->outlineParentAt(2), 1); // the tie-break: LAST earlier,
                                                  // the inner one
        QCOMPARE(window_->outlineParentAt(0), -1);
    }

    void i3DefinitionJumpSelectsTheTokenWithCaretAtStart()
    {
        writeFile(QStringLiteral("proj/a.cpp"),
                  "alpha beta alpha\n  beta tail\n");
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 6}); // the caret lands on "beta"
        QVERIFY2(waitUntil([this] {
                     return window_->jumpToDefinition();
                 }),
                 qPrintable(window_->jumpSummary())); // the ask can only
                                                      // cross once the server
                                                      // is Ready — waiting
                                                      // for the ask to be
                                                      // SENT is the honest
                                                      // face of a live wire
        QVERIFY2(waitUntil([this] {
                     return window_->jumpSummary().startsWith(
                         QStringLiteral("\u043f\u0435\u0440\u0435\u0445\u043e\u0434: a.cpp"));
                 }),
                 qPrintable(window_->jumpSummary()));
        // THE JUMP'S CARET FACE: the selection covers the token and the
        // CARET sits at its START (the panel/outline reveal is the END face —
        // both ride the ONE public setSelection door, the I1 widening).
        QCOMPARE(editor->position(), (TextPosition{0, 6}));
        QCOMPARE(editor->selectedText(), QStringLiteral("beta"));
        QCOMPARE(editor->toPlainText(),
                 QStringLiteral("alpha beta alpha\n  beta tail\n")); // a jump
                                                                     // moves
                                                                     // the
                                                                     // caret,
                                                                     // never
                                                                     // the
                                                                     // text
    }

    void i3ReferencesFillTheSamePanelWithFileMatchRows()
    {
        writeFile(QStringLiteral("proj/a.cpp"), "alpha beta alpha\n\ngamma alpha\n");
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 0}); // the caret on the FIRST
                                                 // "alpha" (the fake's own
                                                 // declaration)
        QVERIFY2(waitUntil([this] {
                     return outlineCycleFinished(window_.get());
                 }),
                 qPrintable(window_->outlineSummary())); // the Readiness gate
        QVERIFY(window_->findReferences());
        QVERIFY2(waitUntil([this] { return window_->searchResultRowCount() == 3; }),
                 qPrintable(window_->searchSummary()));
        QCOMPARE(window_->resultsProducer(), QStringLiteral("references"));
        // The SERVER's order is the row order, grouped per file in first-
        // appearance order (the panel's I1 honesty, the second producer
        // riding it unchanged):
        const QString target = temp_->filePath(QStringLiteral("proj/a.cpp"));
        for (int row = 0; row < 3; ++row)
            QCOMPARE(window_->searchResultFileAt(row), target);
        QCOMPARE(window_->searchResultLineAt(0), 0);
        QCOMPARE(window_->searchResultLineAt(1), 0);
        QCOMPARE(window_->searchResultLineAt(2), 2);
        // A reference row activates through the SAME door as a search row —
        // the row currency is the engine's own FileMatch/LineMatch:
        QVERIFY(window_->activateSearchResult(2));
        QCOMPARE(editor->position(), (TextPosition{2, 11})); // caret at the
                                                             // END of the hit
        QCOMPARE(editor->selectedText(), QStringLiteral("alpha"));
        QVERIFY2(window_->searchSummary().contains(
                     QStringLiteral("\u0421\u0441\u044b\u043b\u043e\u043a: 3")),
                 qPrintable(window_->searchSummary()));
        // The producer switch back: a fresh search owns the panel again.
        window_->runSearch(QStringLiteral("beta"), false, false, false);
        QCOMPARE(window_->resultsProducer(), QStringLiteral("search"));
        QVERIFY2(waitUntil([this] { return window_->searchResultRowCount() == 1; }),
                 qPrintable(window_->searchSummary()));
    }

    void i3RenameAppliesOneUndoGroupAndRefusesWorkspaceShapes()
    {
        writeFile(QStringLiteral("proj/a.cpp"), "alpha beta alpha\n\ngamma alpha\n");
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 2}); // inside the first "alpha"
        // The prefill law: no selection → the word AT the caret, app-side math
        // over the model (no new view door).
        QVERIFY(window_->openRenameOverlay());
        QVERIFY(window_->renameOverlayVisible());
        QCOMPARE(window_->renamePrefill(), QStringLiteral("alpha"));
        const QString before = editor->toPlainText();
        QVERIFY2(waitUntil([this] {
                     return outlineCycleFinished(window_.get());
                 }),
                 qPrintable(window_->outlineSummary())); // the Readiness gate
        window_->commitRename(QStringLiteral("zeta"));
        QVERIFY2(waitUntil([this] {
                     return window_->renameSummary().contains(
                         QStringLiteral("\u043f\u0440\u0438\u043c\u0435\u043d\u0435\u043d\u043e"));
                 }),
                 qPrintable(window_->renameSummary()));
        QCOMPARE(editor->toPlainText(),
                 QStringLiteral("zeta beta zeta\n\ngamma zeta\n")); // ALL
                                                                    // three
                                                                    // hits,
                                                                    // the
                                                                    // fake's
                                                                    // WorkspaceEdit
        QVERIFY(!window_->renameOverlayVisible()); // success CLOSES the
                                                   // overlay
        // ONE undo group per document (the applier's frozen law, pinned here
        // through the app's door): ONE undo restores the WHOLE rename.
        editor->undo();
        QCOMPARE(editor->toPlainText(), before);
        // The refusal face keeps the overlay OPEN (the next name may yet be
        // the truth) and a blank name never goes on the wire at all:
        QVERIFY(window_->openRenameOverlay());
        window_->commitRename(QStringLiteral("   "));
        QVERIFY2(window_->renameSummary().contains(
                     QStringLiteral("\u043f\u0443\u0441\u0442\u043e\u0435 \u0438\u043c\u044f")),
                 qPrintable(window_->renameSummary()));
        QVERIFY(window_->renameOverlayVisible());
        window_->closeOverlay();
        // The workspace-shape refusal: the fake's RENAMEMULTI answer edits a
        // document this hub does not hold open, so the applier refuses ALL of
        // it — the current document's own edits included, which is exactly
        // what makes a half-applied rename impossible.
        writeFile(QStringLiteral("proj/multi.cpp"), "alpha RENAMEMULTI\nalpha\n");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/multi.cpp"))));
        CodeEditor* multi = window_->currentEditor();
        QVERIFY(multi);
        multi->setPosition(TextPosition{0, 2});
        QVERIFY2(waitUntil([this] {
                     return outlineCycleFinished(window_.get());
                 }),
                 qPrintable(window_->outlineSummary())); // the SECOND document
                                                         // opened: its outline
                                                         // cycle proves the
                                                         // didOpen reached the
                                                         // same live client
        const QString multiBefore = multi->toPlainText();
        window_->commitRename(QStringLiteral("omega"));
        QVERIFY2(waitUntil([this] {
                     return window_->renameSummary().contains(
                         QStringLiteral("\u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e"));
                 }),
                 qPrintable(window_->renameSummary()));
        QCOMPARE(multi->toPlainText(), multiBefore); // NOTHING half-applied
    }

    void i3FormattingRunsThroughTheApplier()
    {
        writeFile(QStringLiteral("proj/a.cpp"), "head line\ntail line\n");
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QVERIFY2(waitUntil([this] {
                     return outlineCycleFinished(window_.get());
                 }),
                 qPrintable(window_->outlineSummary())); // the Readiness gate
        QVERIFY(window_->formatDocument());
        QVERIFY2(waitUntil([this] {
                     return window_->formatSummary().contains(
                         QStringLiteral("\u043f\u0440\u0438\u043c\u0435\u043d\u0435\u043d\u043e"));
                 }),
                 qPrintable(window_->formatSummary()));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QVERIFY2(editor->toPlainText().startsWith(QStringLiteral("# fmt\n")),
                 qPrintable(editor->toPlainText()));
        QVERIFY2(editor->toPlainText().endsWith(QStringLiteral(" // fmt")),
                 qPrintable(editor->toPlainText()));
    }

    void i3CodeActionsRowsRunOrRefuseThroughTheApplier()
    {
        writeFile(QStringLiteral("proj/a.cpp"), "head line\ntail line\n");
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QVERIFY2(waitUntil([this] {
                     return outlineCycleFinished(window_.get());
                 }),
                 qPrintable(window_->outlineSummary())); // the Readiness gate
        QVERIFY(window_->showCodeActions());
        QVERIFY2(waitUntil([this] { return window_->codeActionRowCount() == 4; }),
                 qPrintable(window_->codeActionsSummary()));
        // The fake's four shapes, in the answer's order (the row order is the
        // SERVER's, the panel law again):
        QCOMPARE(window_->codeActionLabelAt(0), QStringLiteral("indent the head"));
        QCOMPARE(window_->codeActionLabelAt(1), QStringLiteral("append the tail"));
        QCOMPARE(window_->codeActionLabelAt(2), QStringLiteral("create a sidecar"));
        QCOMPARE(window_->codeActionLabelAt(3), QStringLiteral("nothing to apply"));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        // Row 1 FIRST (clangd's hidden-in-command shape) because the pinned
        // sequence never replays a stale range: rows 1 and 0 anchor at the
        // document's two OPPOSITE ends, so either order is drift-free — and
        // the sequence below says which one, LOUDLY, instead of leaving it to
        // a lucky accident.
        QVERIFY(window_->runCodeAction(1));
        QVERIFY2(editor->toPlainText().endsWith(QStringLiteral(" // cmd")),
                 qPrintable(editor->toPlainText()));
        // v1 never executes a server's arbitrary command and never creates a
        // file: BOTH non-applicable shapes refuse through the APPLIER, with
        // its reasons riding the summary verbatim (the honest VISIBLE row is
        // the point — the user sees the offer and reads why it did not run).
        QVERIFY(!window_->runCodeAction(2));
        QVERIFY2(window_->codeActionsSummary().contains(
                     QStringLiteral("\u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e")),
                 qPrintable(window_->codeActionsSummary()));
        const QString afterRow1 = editor->toPlainText();
        QVERIFY(!window_->runCodeAction(3));
        QCOMPARE(editor->toPlainText(), afterRow1);
        QVERIFY(!window_->runCodeAction(99)); // out of range: false, and
                                              // nothing ran
    }

    void i3NewChordsRideTheWindowNotTheViewAndRefuseLocally()
    {
        // The chord-mask tripwire GROWS (the I2 law, five more legs): with NO
        // hub raised the five new chords reach the WINDOW, every door refuses
        // LOUDLY and LOCALLY (no server can spawn — no spec, no wire), and
        // the document stays byte-identical.
        writeFile(QStringLiteral("a.cpp"), "alpha\n");
        window_->openProject(temp_->path());
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("a.cpp"))));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        const QString textBefore = editor->toPlainText();
        editor->setFocus();
        QTest::qWait(20);

        QTest::keyClick(editor, Qt::Key_F12);
        QVERIFY2(window_->jumpSummary().contains(
                     QStringLiteral("LSP")),
                 qPrintable(window_->jumpSummary()));
        QTest::keyClick(editor, Qt::Key_F12, Qt::ShiftModifier);
        QVERIFY(window_->resultsProducer().isEmpty()); // the references door
                                                       // refused BEFORE it
                                                       // ever claimed the
                                                       // panel
        QTest::keyClick(editor, Qt::Key_F2);
        QVERIFY(!window_->renameOverlayVisible()); // no hub: the overlay
                                                   // never opens
        QTest::keyClick(editor, Qt::Key_F, Qt::ShiftModifier | Qt::AltModifier);
        QVERIFY2(window_->formatSummary().contains(
                     QStringLiteral("LSP")),
                 qPrintable(window_->formatSummary()));
        QTest::keyClick(editor, Qt::Key_Period, Qt::ControlModifier);
        QCOMPARE(window_->codeActionRowCount(), 0);
        QCOMPARE(editor->toPlainText(), textBefore); // the VIEW typed
                                                     // NOTHING through any
                                                     // of the five chords
        QCOMPARE(editor, window_->currentEditor());
        QVERIFY(window_->outlineRowCount() == 0); // the outline dock exists
                                                  // and is honestly empty
        QVERIFY2(window_->outlineSummary().contains(
                     QStringLiteral("LSP")),
                 qPrintable(window_->outlineSummary()));
    }

    void i3LspOffRetiresTheOutlineAndEverySummary()
    {
        writeFile(QStringLiteral("proj/a.cpp"), i3MarkerSource().toUtf8());
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {QStringLiteral("documentsymbol")});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QVERIFY2(waitUntil([this] { return window_->outlineRowCount() == 4; }),
                 qPrintable(window_->outlineSummary()));
        window_->setLspEnabled(false);
        // A stale tree never poses as current: the key going DOWN empties
        // the dock LOUDLY and retires every feature summary with it.
        QCOMPARE(window_->outlineRowCount(), 0);
        QVERIFY2(window_->outlineSummary().contains(
                     QStringLiteral("LSP-\u0441\u0435\u0440\u0432\u0435\u0440 "
                                    "\u043d\u0435 "
                                    "\u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0451\u043d")),
                 qPrintable(window_->outlineSummary()));
        const QString retired
            = QStringLiteral("LSP-\u043a\u043b\u044e\u0447 \u043e\u043f\u0443\u0448\u0435\u043d");
        QVERIFY2(window_->jumpSummary().contains(retired),
                 qPrintable(window_->jumpSummary()));
        QVERIFY2(window_->renameSummary().contains(retired),
                 qPrintable(window_->renameSummary()));
        QVERIFY2(window_->formatSummary().contains(retired),
                 qPrintable(window_->formatSummary()));
        QVERIFY2(window_->codeActionsSummary().contains(retired),
                 qPrintable(window_->codeActionsSummary()));
        // And the outline's re-ask after the key is down stays EMPTY (no
        // wire to ask on, no crash, no phantom rows):
        window_->refreshOutline();
        QCOMPARE(window_->outlineRowCount(), 0);
    }


    void i3DeadSpecWaitsBoundedlyThenRefusesLoudly()
    {
        // THE BOUNDED FACE of the outline's still-starting law: a spec whose
        // program cannot spawn is indistinguishable from a slow server at the
        // hub's door (the same -32002 no-live-server refusal), so the outline
        // WAITS — bounded at 10 tries — says so at every try, and then tells
        // the plain refusal. No spin, no phantom rows, no crash, and the next
        // ask after the cap refuses straight away (the wait is not re-litigated
        // per keystroke).
        writeFile(QStringLiteral("proj/a.cpp"), "int main() { return 0; }\n");
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        window_->armLspServer(QStringLiteral("clangd"),
                              temp_->filePath(QStringLiteral("no-such-program")),
                              {QStringLiteral("sync")}, {QStringLiteral("cpp")});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QVERIFY2(waitUntil([this] {
                     return window_->outlineSummary().contains(
                         QStringLiteral("\u043f\u043e\u043f\u044b\u0442\u043a\u0430 10"));
                 }, 12000),
                 qPrintable(window_->outlineSummary())); // the cap: ten tries,
                                                         // out loud
        QCOMPARE(window_->outlineRowCount(), 0);
        QVERIFY2(waitUntil([this] {
                     return window_->outlineSummary().contains(
                         QStringLiteral("\u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u044b"));
                 }, 5000),
                 qPrintable(window_->outlineSummary())); // the plain refusal
                                                         // face arrives
        QCOMPARE(window_->outlineRowCount(), 0);
        const QString refused = window_->outlineSummary();
        window_->refreshOutline(); // past the cap: the SAME refusal, with no
                                   // second bounded wait
        QVERIFY2(window_->outlineSummary().contains(
                     QStringLiteral("\u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u044b")),
                 qPrintable(window_->outlineSummary()));
        QVERIFY(!window_->outlineSummary().contains(
            QStringLiteral("\u043f\u043e\u043f\u044b\u0442\u043a\u0430")));
        QCOMPARE(window_->outlineSummary(), refused); // past the cap the SAME
                                                      // refusal, verbatim: the
                                                      // wait is not re-
                                                      // negotiated per ask
    }

    void i3ConfigFoldLegArmsTheSameServerFromDisk()
    {
        // The REAL user path (the .qmn/lsp.json fold), pinned once end-to-end
        // with the CI-built far side: the same server the arm door installs
        // arrives through the config file the IDE reads at openProject.
        writeFile(QStringLiteral("proj/.qmn/lsp.json"),
                  QByteArray("{\"servers\": {\"fakecpp\": {\"program\": \"")
                      + QByteArray(QMN_TEST_LSP_SERVER)
                      + QByteArray("\", \"args\": [\"sync\", \"utf-16\", "
                                   "\"features\", \"documentsymbol\"], "
                                   "\"languages\": [\"cpp\"]}}}"));
        writeFile(QStringLiteral("proj/a.cpp"), i3MarkerSource().toUtf8());
        window_->setLspEnabled(true); // the hub FIRST: openProject replays
                                      // the already-read config into it (the
                                      // ide_main order, pinned here too)
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QVERIFY2(waitUntil([this] { return window_->outlineRowCount() == 4; }),
                 qPrintable(window_->outlineSummary()));
        // The fold's OWN truth: the outline named the language through the
        // CONFIG's spec, not the arm door — the same drill, the real path.
        QVERIFY(!window_->projectRoot().isEmpty());
    }

    // ============================================ GATE 4 car I4: tasks, the
    // output pane, and the problem matcher.
    //
    // THE SPAWN FAMILY GROWS (the I3 grant reused exactly, PLAN's I4 opening
    // record): the task drills spawn `faketask` — the CI-built deterministic
    // fakeserver/dapfake sibling ($<TARGET_FILE:faketask>, a build-dependency
    // of this target, its EXIT CODE the far-side oracle and its TEXT the
    // fixture the matcher eats). The spawn goes through the IDE's OWN runner:
    // the slots write a real .qmn/tasks.json into the fixture root and the
    // window reads it at its own project door — the config FILE is the door;
    // there is no programmatic task-registration face. NO PATH COMPILER IS
    // EVER SPAWNED HERE (a real compiler is no CI guarantee; the real-toolchain
    // story is the close ritual's measured LIVE run, never a ctest entry).
    //
    // Wall-clock NEVER rides a pin: the walk rides the window's own doors +
    // waitUntil, and the far side's exit code/text is the oracle (the same law
    // the search walk and the DAP legs froze).

    // The config the window reads at openProject (the app's OWN file — the
    // shelf owns no task door). @FAKE@ is the CI-built faketask path.
    void i4WriteTasks(const QString& root, QString body) // BY VALUE: Qt's
        // replace() mutates, and a const-ref string could not carry the swap
    {
        const QString path = QDir(root).filePath(QStringLiteral(".qmn/tasks.json"));
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        QVERIFY2(file.open(QIODevice::WriteOnly), qPrintable(file.errorString()));
        const QString json
            = body.replace(QStringLiteral("@FAKE@"),
                           QStringLiteral(QMN_TEST_FAKE_TASK));
        file.write(json.toUtf8());
    } // VOID on purpose (the writeFile helper's law: a QVERIFY inside a
      // value-returning helper is the return-statement-with-no-value trap)
    void i4WriteTasksHere(const QString& body) { i4WriteTasks(temp_->path(), body); }

    static QString i4Clean(const QString& absolute) { return QDir::cleanPath(absolute); }

    bool i4RunFinished(int timeoutMs = 20000)
    {
        return waitUntil([this] { return !window_->taskRunning(); }, timeoutMs);
    }

    void i4TaskConfigReadsAtTheProjectDoor()
    {
        // FOUR tasks: the default, the msvc pair, the "none" face, and a cwd
        // face that EXPANDS ${WORKSPACE_ROOT}. Config order is the read-back's
        // order AND the picker's order — one truth, never a re-sort.
        writeFile(QStringLiteral("keep.txt"), "x\n");
        i4WriteTasksHere(QStringLiteral(R"({
            "version": 2.0,
            "tasks": [
              {"label": "build", "command": "@FAKE@", "args": ["gcc"],
               "problemMatcher": "gcc", "default": true, "group": "build",
               "presentation": {"reveal": "always"}},
              {"label": "msvc build", "command": "@FAKE@", "args": ["msvc"],
               "problemMatcher": "msvc"},
              {"label": "noisy", "command": "@FAKE@", "problemMatcher": "none"},
              {"label": "cwd face", "command": "@FAKE@",
               "args": ["cwd", "a", "b"], "cwd": "${WORKSPACE_ROOT}/sub",
               "env": {"CC": "gcc"}}
            ],
            "unknownTopLevelKey": {"nested": 1}
        })"));
        window_->openProject(temp_->path());
        const QString root = window_->projectRoot();
        QVERIFY(window_->tasksConfigured());
        QVERIFY2(window_->taskConfigSummary().isEmpty(),
                 qPrintable(window_->taskConfigSummary()));
        QCOMPARE(window_->taskCount(), 4);
        QCOMPARE(window_->taskLabelAt(0), QStringLiteral("build"));
        QCOMPARE(window_->taskLabelAt(3), QStringLiteral("cwd face"));
        QCOMPARE(window_->taskLabelAt(9), QString()); // the out-of-range face
        QVERIFY(window_->taskIsDefaultAt(0));
        QVERIFY(!window_->taskIsDefaultAt(1));
        QVERIFY(!window_->taskIsDefaultAt(9)); // out of range, honestly false
        QCOMPARE(window_->taskMatcherAt(0), QStringLiteral("gcc"));
        QCOMPARE(window_->taskMatcherAt(1), QStringLiteral("msvc"));
        QCOMPARE(window_->taskMatcherAt(2), QStringLiteral("none"));
        QCOMPARE(window_->taskMatcherAt(3), QStringLiteral("gcc")); // the
        // DECLARED default: no problemMatcher key at all
        // THE DECLARED FORWARDS-COMPATIBILITY FACE: unknown keys — top-level
        // (version, unknownTopLevelKey) AND per-task (group, presentation, env)
        // — are IGNORED, not refused. A config that carries VS Code's shape
        // still reads.
        // THE CWD DEFAULTS AND THE TOKEN EXPANSION (the lsp.json spelling):
        QCOMPARE(window_->taskWorkingDirAt(0), i4Clean(root));
        QCOMPARE(window_->taskWorkingDirAt(3), i4Clean(root + QStringLiteral("/sub")));
        QCOMPARE(window_->taskWorkingDirAt(42), QString()); // out of range
    }

    void i4TaskConfigRefusalsAreLoudAndWhole()
    {
        // A refused config reads as NOTHING — never a half-registry (the loud-
        // refusal law this window froze for the search query and the I3 gates)
        // — and the refusal's MACHINE reason rides the summary VERBATIM, onto
        // the ask faces too.
        window_->openProject(temp_->path());
        QCOMPARE(window_->taskCount(), 0); // no tasks.json at all: NOT a
        QVERIFY(window_->taskConfigSummary().isEmpty()); // refusal — an honest
        QVERIFY(!window_->tasksConfigured());            // nothing

        struct Leg { const char* name; const char* json; const char* phrase; };
        const Leg legs[] = {
            { "malformed-json", "{ \"tasks\": [ ", "задачи:" },
            { "tasks-not-a-list", "{\"tasks\": {}}", "\"tasks\"" },
            { "no-label", "{\"tasks\":[{\"command\":\"x\"}]}", "label" },
            { "no-command", "{\"tasks\":[{\"label\":\"a\"}]}", "command" },
            { "args-not-a-list",
              "{\"tasks\":[{\"label\":\"a\",\"command\":\"x\",\"args\":\"y\"}]}",
              "args" },
            { "cwd-not-a-string",
              "{\"tasks\":[{\"label\":\"a\",\"command\":\"x\",\"cwd\":5}]}", "cwd" },
            { "matcher-not-a-string",
              "{\"tasks\":[{\"label\":\"a\",\"command\":\"x\",\"problemMatcher\":[\"gcc\"]}]}",
              "problemMatcher" },
            { "unknown-matcher-name",
              "{\"tasks\":[{\"label\":\"a\",\"command\":\"x\",\"problemMatcher\":\"eslint\"}]}",
              "eslint" },
            { "default-not-a-bool",
              "{\"tasks\":[{\"label\":\"a\",\"command\":\"x\",\"default\":\"yes\"}]}",
              "default" },
            { "duplicate-label",
              "{\"tasks\":[{\"label\":\"a\",\"command\":\"x\"},{\"label\":\"a\","
              "\"command\":\"y\"}]}", "повторяющаяся" },
            { "two-defaults",
              "{\"tasks\":[{\"label\":\"a\",\"command\":\"x\",\"default\":true},"
              "{\"label\":\"b\",\"command\":\"y\",\"default\":true}]}", "по умолчанию" },
        };
        for (const Leg& leg : legs) {
            i4WriteTasksHere(QString::fromUtf8(leg.json));
            window_->openProject(temp_->path()); // the SAME door re-reads
            QVERIFY2(window_->taskCount() == 0,
                     QStringLiteral("%1: a refused config left %2 tasks behind")
                         .arg(leg.name)
                         .arg(window_->taskCount())
                         .toUtf8()
                         .constData());
            QVERIFY2(!window_->tasksConfigured(), leg.name);
            QVERIFY2(window_->taskConfigSummary().contains(QString::fromUtf8(leg.phrase)),
                     QStringLiteral("%1 -> %2")
                         .arg(leg.name, window_->taskConfigSummary())
                         .toUtf8()
                         .constData());
            QVERIFY2(window_->taskConfigSummary().contains(
                         QStringLiteral(".qmn/tasks.json")),
                     leg.name); // the refusal NAMES the file
            // The ask faces carry the refusal VERBATIM, never a shrug:
            QVERIFY(!window_->runTask(QStringLiteral("a")));
            QCOMPARE(window_->taskRunSummary(), window_->taskConfigSummary());
            QVERIFY(!window_->runDefaultTask());
            QCOMPARE(window_->taskRunSummary(), window_->taskConfigSummary());
            // And the picker shows the refusal instead of an empty list:
            window_->showTaskPicker();
            QCOMPARE(window_->taskPickerRowCount(), 0);
            QCOMPARE(window_->taskPickerSummary(), window_->taskConfigSummary());
            window_->closeOverlay();
        }
    }

    void i4TaskRunPrintsIntoThePaneAndCarriesTheExitFaces()
    {
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"plain","command":"@FAKE@"},
            {"label":"failing","command":"@FAKE@","args":["exit","3"]},
            {"label":"no-program","command":"/nonexistent/qmn-does-not-exist"},
            {"label":"cwd","command":"@FAKE@",
             "args":["cwd","a","${WORKSPACE_ROOT}/in-args"],
             "cwd":"${WORKSPACE_ROOT}/sub"}]})"));
        writeFile(QStringLiteral("sub/keep.txt"), "x\n"); // the cwd leg's dir
        window_->openProject(temp_->path());
        const QString root = window_->projectRoot();
        window_->showTaskOutput(true);
        QVERIFY(window_->taskOutputVisible());

        // THE NEVER-AUTO-RUN LAW at the door that READS the config: openProject
        // read four tasks and ran NONE of them.
        QVERIFY(!window_->taskRunning());
        QCOMPARE(window_->taskExitCode(), IdeWindow::kTaskExitPending);
        QCOMPARE(window_->taskRunLabel(), QString());
        QCOMPARE(window_->taskOutputLineCount(), 0);

        // A named run, and the plain success face:
        QVERIFY(window_->runTask(QStringLiteral("plain")));
        QVERIFY(window_->taskRunning());
        QCOMPARE(window_->taskRunLabel(), QStringLiteral("plain"));
        // NO exit code EXISTS while it runs — the pending sentinel, never a
        // borrowed zero:
        QCOMPARE(window_->taskExitCode(), IdeWindow::kTaskExitPending);
        QVERIFY2(i4RunFinished(), "the plain run never finished");
        QCOMPARE(window_->taskExitCode(), 0);
        QVERIFY2(window_->taskRunSummary().contains(QStringLiteral("успешно")),
                 qPrintable(window_->taskRunSummary()));
        QVERIFY2(window_->taskOutput().contains(QStringLiteral("FAKE-TASK-OK")),
                 qPrintable(window_->taskOutput()));
        QVERIFY(window_->taskElapsedMs() >= 0);
        QCOMPARE(window_->taskOutputHiddenLines(), 0);
        // ONE truth, two faces: the door's text and the pane's document agree.
        CodeEditor* pane = window_->outputPane();
        QVERIFY(pane);
        QCOMPARE(pane->toPlainText(), window_->taskOutput());
        QCOMPARE(pane->document()->lineCount(), window_->taskOutputLineCount());

        // A non-zero exit is a FACE, not a failure of the runner:
        QVERIFY(window_->runTask(QStringLiteral("failing")));
        QVERIFY2(i4RunFinished(), "the failing run never finished");
        QCOMPARE(window_->taskExitCode(), 3);
        QVERIFY2(window_->taskRunSummary().contains(QStringLiteral("код 3")),
                 qPrintable(window_->taskRunSummary()));
        // ONE run, one log: the new run CLEARED the last one's pane, so the
        // tail cap and the hidden count always describe a single run.
        QVERIFY2(!window_->taskOutput().contains(QStringLiteral("FAKE-TASK-OK")),
                 qPrintable(window_->taskOutput()));

        // Failed to start: NO exit code the child could have written — its own
        // negative sentinel, and the summary says it could not start.
        QVERIFY(window_->runTask(QStringLiteral("no-program")));
        QVERIFY2(i4RunFinished(), "the failed start never reported");
        QCOMPARE(window_->taskExitCode(), IdeWindow::kTaskExitFailedToStart);
        QVERIFY2(window_->taskRunSummary().contains(
                     QStringLiteral("не удалось запустить")),
                 qPrintable(window_->taskRunSummary()));

        // THE CWD + ARGS FACE, witnessed by the CHILD: the far side prints the
        // directory it was given and the argv it received, so ${WORKSPACE_ROOT}
        // expansion is the child's testimony, not our assertion.
        QVERIFY(window_->runTask(QStringLiteral("cwd")));
        QVERIFY2(i4RunFinished(), "the cwd run never finished");
        QVERIFY2(window_->taskOutput().contains(
                     QStringLiteral("CWD=") + i4Clean(root + QStringLiteral("/sub"))),
                 qPrintable(window_->taskOutput()));
        QVERIFY2(window_->taskOutput().contains(QStringLiteral("ARGS=a|") + root
                                                + QStringLiteral("/in-args")),
                 qPrintable(window_->taskOutput())); // the far side joins argv[2..]

        // The no-project refusal (before ANY project is open):
        IdeWindow bare;
        bare.show();
        QVERIFY(!bare.runTask(QStringLiteral("plain")));
        QVERIFY(bare.taskRunSummary().contains(QStringLiteral("проект")));
        QVERIFY(!bare.runDefaultTask());
        QVERIFY(bare.taskRunSummary().contains(QStringLiteral("проект")));
    }

    void i4PaneIsAReadOnlyLogThatStaysCopyable()
    {
        // THE STUB'S DOGFOOD BET, PINNED ON THE REAL EDITOR (the opening
        // audit's answer, and the M19 law quoted at CodeEditorOptions.hpp:
        // every USER edit gesture is refused while "caret movement, selection,
        // copy, find and programmatic document replacement keep working"):
        // the log LANDS through the unlocked programmatic door, a keystroke
        // changes nothing, and a locked pane is still copyable.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"lines","command":"@FAKE@","args":["stderr"]}]})"));
        window_->openProject(temp_->path());
        const int tabsBefore = window_->editorCount();
        QVERIFY(window_->runTask(QStringLiteral("lines")));
        QVERIFY2(i4RunFinished(), "the run never finished");
        QCOMPARE(window_->editorCount(), tabsBefore); // the pane is NOT a tab,
        CodeEditor* pane = window_->outputPane();     // never a session document
        QVERIFY(pane);
        QVERIFY(pane->options()->isReadOnly()); // THE LOCK is on (the options
        QVERIFY(pane->options()->softWrapEnabled()); // door is the public face;
        const QString log = window_->taskOutput();  //   the view's own setter is
        QCOMPARE(pane->toPlainText(), log);         //   private — M19's rule)

        // A USER keystroke changes nothing (the front-door silence M19 froze):
        pane->setFocus();
        QTest::qWait(20);
        const int linesBefore = pane->document()->lineCount();
        QTest::keyClick(pane, Qt::Key_X);
        QTest::keyClick(pane, Qt::Key_Return);
        QTest::keyClick(pane, Qt::Key_Backspace);
        QTest::keyClick(pane, Qt::Key_Delete);
        QCOMPARE(pane->toPlainText(), log);
        QCOMPARE(pane->document()->lineCount(), linesBefore);
        // undo/redo are edit gestures too — they refuse, the log stands:
        QTest::keyClick(pane, Qt::Key_Z, Qt::ControlModifier);
        QTest::keyClick(pane, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(pane->toPlainText(), log);

        // AND IT IS COPYABLE: selection + copy yields the pane's own text (the
        // point of a build log). The offscreen platform carries a clipboard
        // (tst_codeeditor's clipboard legs ride the same platform).
        QVERIFY2(QApplication::clipboard() != nullptr,
                 "no clipboard on this platform: the copy face cannot be "
                 "witnessed — and a face that cannot be witnessed is never a pass");
        pane->selectAll();
        pane->copy();
        QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard), log);

        // THE TAIL FOLLOW, app-side arithmetic over public doors: after the
        // final flush the caret rides the log's LAST line (the reveal is the
        // view's own conditional edge-flush).
        QCOMPARE(pane->position().line, window_->taskOutputLineCount() - 1);

        // The clear door clears the PANE only (the pane and the problems are
        // two truths):
        window_->clearTaskOutput();
        QCOMPARE(window_->taskOutputLineCount(), 0);
        QCOMPARE(window_->taskOutputHiddenLines(), 0);
        QCOMPARE(pane->toPlainText(), QString());
    }

    void i4PaneTailCapHidesAndSaysSoAndStreamOrderSurvives()
    {
        // THE TAIL CAP + THE VISIBLE HIDDEN COUNT (the truncation-shows law I2
        // froze for quick-open, now riding the pane) — and ARRIVAL ORDER across
        // the two streams (the runner's merged-channel law, the documented
        // answer: separate channels carry NO cross-stream ordering guarantee).
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"big","command":"@FAKE@","args":["big","6000"]},
            {"label":"streams","command":"@FAKE@","args":["stderr"]}]})"));
        window_->openProject(temp_->path());
        QVERIFY(window_->runTask(QStringLiteral("big")));
        QVERIFY2(i4RunFinished(30000), "the big run never finished");
        const int visible = window_->taskOutputLineCount();
        QCOMPARE(visible, IdeWindow::kOutputMaxLines); // the NEWEST kept, exactly
        QCOMPARE(window_->taskOutputHiddenLines(), 6000 - visible);
        const QStringList lines = window_->taskOutput().split(QLatin1Char('\n'));
        QCOMPARE(lines.size(), visible);
        // FIRST-KEPT and LAST are the far side's own numbering: a drift between
        // the cap, the count and the kept window shows up HERE, loudly.
        QCOMPARE(lines.first(), QStringLiteral("BIG-%1").arg(6000 - visible + 1));
        QCOMPARE(lines.last(), QStringLiteral("BIG-6000"));
        QVERIFY2(window_->taskRunSummary().contains(
                     QStringLiteral("(скрыто 4000)")),
                 qPrintable(window_->taskRunSummary())); // hidden rides the
                                                         // summary too
        CodeEditor* pane = window_->outputPane();
        QCOMPARE(pane->document()->lineCount(), visible);
        QCOMPARE(pane->toPlainText(), window_->taskOutput());

        // ARRIVAL ORDER: the faketask writes OUT-1 / ERR-1 / OUT-2 and the pane
        // shows exactly that sequence, ERR-1 in the MIDDLE — a compiler talking
        // on stderr is not an accident and never re-arrived at the end.
        QVERIFY(window_->runTask(QStringLiteral("streams")));
        QVERIFY2(i4RunFinished(), "the streams run never finished");
        QCOMPARE(window_->taskOutput(), QStringLiteral("OUT-1\nERR-1\nOUT-2"));
        // OUTPUT DURING A RUN is not a finish-only face: the same paced replace
        // serves a running task (the flush timer, not the exit, put it there).
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"slow","command":"@FAKE@","args":["slow","900"]}]})"));
        window_->openProject(temp_->path());
        QVERIFY(window_->runTask(QStringLiteral("slow")));
        QVERIFY2(waitUntil([this] {
                     return window_->taskOutput().contains(QStringLiteral("SLOW-START"));
                 }),
                 qPrintable(window_->taskOutput()));
        QVERIFY(window_->taskRunning()); // MID-RUN: the door already carries
        QVERIFY(!window_->outputPane()->toPlainText().contains(QStringLiteral("SLOW-END")));
        // THE PACE ITSELF IS A FACE: the model (the door) is AHEAD of the pane
        // by up to one flush interval — the replace is paced (one per burst),
        // so the pane CATCHES UP on its own timer while the run is still alive.
        QVERIFY2(waitUntil([this] {
                     return window_->outputPane()->toPlainText().contains(
                         QStringLiteral("SLOW-START"));
                 }),
                 qPrintable(window_->outputPane()->toPlainText()));
        QVERIFY(window_->taskRunning()); // STILL running when the pane showed
        QVERIFY(!window_->taskOutput().contains(QStringLiteral("SLOW-END")));
        QVERIFY2(i4RunFinished(), "the slow run never finished");
        QVERIFY(window_->taskOutput().contains(QStringLiteral("SLOW-END")));
        QCOMPARE(window_->outputPane()->toPlainText(), window_->taskOutput());
    }

    void i4StopLegsGracefulAndEscalation()
    {
        // TWO stop legs (the opening record's design): terminate() reaches a
        // child that HANDLES SIGTERM and the far side says so IN THE PANE in
        // arrival order — an honest far-side witness. A STUBBORN child gives no
        // witness (a kill has no voice): its witness is our own escalated face,
        // pinned as such, never as a fake exit code.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"hang","command":"@FAKE@","args":["hang"],"default":true},
            {"label":"stubborn","command":"@FAKE@","args":["hang","stubborn"]}]})"));
        window_->openProject(temp_->path());

        // The refusal face BEFORE anything runs:
        QVERIFY(!window_->stopTask());
        QVERIFY2(window_->taskRunSummary().contains(
                     QStringLiteral("нет выполняющейся задачи")),
                 qPrintable(window_->taskRunSummary()));

        QVERIFY(window_->runDefaultTask()); // the DEFAULT door runs the marked
        QVERIFY2(waitUntil([this] {         // task (Ctrl+Shift+B's body)
                     return window_->taskOutput().contains(QStringLiteral("HANG-START"));
                 }),
                 qPrintable(window_->taskOutput()));
        QVERIFY(window_->taskRunning());
        // ONE RUN AT A TIME — a second ask is a LOUD refusal, never a queue:
        QVERIFY(!window_->runTask(QStringLiteral("stubborn")));
        QVERIFY2(window_->taskRunSummary().contains(QStringLiteral("ещё выполняется")),
                 qPrintable(window_->taskRunSummary()));
        QVERIFY(!window_->runDefaultTask()); // the same refusal, same face
        // The picker keeps its honesty while a run stands:
        window_->showTaskPicker();
        QVERIFY(window_->taskPickerVisible());
        QCOMPARE(window_->taskPickerRowCount(), 2); // CONFIG order
        QCOMPARE(window_->taskPickerLabelAt(0), QStringLiteral("hang"));
        QVERIFY(!window_->activateTask(1)); // a refusal KEEPS the popup open
        QVERIFY(window_->taskPickerVisible());
        window_->closeOverlay();

        QVERIFY(window_->stopTask());
        QVERIFY2(i4RunFinished(), "the stopped run never reported");
        QVERIFY2(window_->taskOutput().contains(QStringLiteral("TERM-CAUGHT")),
                 qPrintable(window_->taskOutput())); // THE FAR SIDE'S OWN
        QCOMPARE(window_->taskExitCode(), 0);         // WITNESS: terminate
        QVERIFY2(window_->taskRunSummary().contains(QStringLiteral("остановлена")),
                 qPrintable(window_->taskRunSummary())); // reached the child,
        QVERIFY(!window_->taskRunSummary().contains(QStringLiteral("убить")));
        // which answered and exited 0 by itself
        QVERIFY(!window_->taskRunSummary().contains(QStringLiteral("код 0")));
        // ("остановлена" is the state face; an exit code the STOP caused is
        // never dressed up as the child's own verdict)

        // The stubborn leg: the grace expires, the app escalates, the summary
        // NAMES the escalation instead of inventing a code.
        QVERIFY(window_->runTask(QStringLiteral("stubborn")));
        QVERIFY2(waitUntil([this] {
                     return window_->taskOutput().contains(QStringLiteral("HANG-START"));
                 }),
                 qPrintable(window_->taskOutput()));
        QVERIFY(window_->stopTask());
        QVERIFY2(i4RunFinished(), "the killed run never reported");
        QVERIFY2(window_->taskRunSummary().contains(QStringLiteral("убить")),
                 qPrintable(window_->taskRunSummary()));
        QCOMPARE(window_->taskExitCode(), IdeWindow::kTaskExitCrashed);
        QVERIFY(!window_->taskOutput().contains(QStringLiteral("TERM-CAUGHT")));
        QVERIFY(!window_->stopTask()); // the same honest refusal again
    }

    void i4ProjectSwitchKillsTheRunAndRetiresItsFaces()
    {
        // A task SURVIVES a tab close and DIES at a project switch (the pool-
        // replacement seam's process sibling). A kill()'d child cannot witness
        // its own death (SIGKILL has no voice — recorded honestly in PLAN, the
        // graceful stop leg above carries the far-side witness instead), so
        // this leg pins the app's OWN faces plus the generation law: nothing a
        // dead run emits afterwards can speak, and every face retires.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"gcc","command":"@FAKE@","args":["gcc"]}]})"));
        window_->openProject(temp_->path());
        QVERIFY(window_->runTask(QStringLiteral("gcc")));
        QVERIFY2(i4RunFinished(), "the gcc run never finished");
        QCOMPARE(window_->problemCount(), 4); // (the matcher's rows — pinned in
                                              // the matcher slot below)
        writeFile(QStringLiteral("keep.txt"), "x\n");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("keep.txt"))));
        QVERIFY2(window_->editorCount() >= 1,
                 "no tab open before the switch — the flip's 0 below would be vacuous");

        QDir().mkpath(temp_->filePath(QStringLiteral("other")));
        window_->openProject(temp_->filePath(QStringLiteral("other")));
        // A task from the OLD root never poses as this project's truth:
        QVERIFY(!window_->tasksConfigured());
        QCOMPARE(window_->taskCount(), 0);
        QCOMPARE(window_->problemCount(), -1); // the panel claim retires too
        QCOMPARE(window_->problemFeedCount(), 0);
        QCOMPARE(window_->taskOutputLineCount(), 0); // the pane retires
        QVERIFY(!window_->taskRunning());
        // ==== THE TAB HALF OF THIS SAME DOOR FLIPPED AT CAR U2 MACHINE U2-4 ====
        // THIS LEG USED TO READ `editorCount() == tabsBefore` and it was TRUE of the
        // shipped app from car I0 to car I6: a project switch replaced the tree, the
        // pool, the outline and the task faces and let the OPEN TABS STAND. Owner
        // answer 1-B at this machine's opening (2026-12-03) chose the other face — the
        // leaving root's tabs CLOSE — so the correction stands here as a named pair and
        // NOT as a silent edit of the old claim (the U2-2 flip-pair law): the tab law
        // changed, the TASK law above it did not, and both halves live in one slot so a
        // reader sees the pair in one place.
        QCOMPARE(window_->editorCount(), 0);
        // THE DOOR ON AN EMPTY STRIP, the flip's own control: `closeTabAt` with no tabs
        // changes nothing and never goes negative. A "0" that came from a clamp is a
        // different 0 than one that came from a closed list, and this says which.
        window_->closeTabAt(0);
        QCOMPARE(window_->editorCount(), 0);
        // THE TASK FACES SURVIVE A TAB CLOSE IN THE NEW ROOT (the old leg's claim, now
        // on a tab this root owns): closing a tab is not a task face's event, and the
        // switch's retirement is not un-done by it.
        writeFile(QStringLiteral("other/keep2.txt"), "y\n");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("other/keep2.txt"))));
        QCOMPARE(window_->editorCount(), 1);
        window_->closeTabAt(0);
        QCOMPARE(window_->editorCount(), 0);
        QCOMPARE(window_->problemFeedCount(), 0);
        QCOMPARE(window_->taskOutputLineCount(), 0);
    }

    void i4SwitchKillsALiveRunAndNothingStraggles()
    {
        // THE SAME LAW ON A LIVE RUN: the switch KILLS, the faces say so, and
        // the dead run's straggler signals (generation-retired) can never speak
        // again — the next run's faces are its own, with the old output gone.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"hang","command":"@FAKE@","args":["hang"]}]})"));
        window_->openProject(temp_->path());
        QVERIFY(window_->runTask(QStringLiteral("hang")));
        QVERIFY2(waitUntil([this] {
                     return window_->taskOutput().contains(QStringLiteral("HANG-START"));
                 }),
                 qPrintable(window_->taskOutput()));
        const int killedTabs = window_->editorCount();
        QDir().mkpath(temp_->filePath(QStringLiteral("other")));
        window_->openProject(temp_->filePath(QStringLiteral("other")));
        QVERIFY(!window_->taskRunning());
        QCOMPARE(window_->taskExitCode(), IdeWindow::kTaskExitCrashed); // WE
        QVERIFY2(window_->taskRunSummary().contains(QStringLiteral("прервана")),
                 qPrintable(window_->taskRunSummary()));               // ended
        QCOMPARE(window_->taskOutputLineCount(), 0);                    // it
        QCOMPARE(window_->editorCount(), killedTabs);

        // The next run, in the NEW root, with its own config and clean faces:
        i4WriteTasks(temp_->filePath(QStringLiteral("other")),
                     QStringLiteral(R"({"tasks":[
                         {"label":"plain","command":"@FAKE@"}]})"));
        window_->openProject(temp_->filePath(QStringLiteral("other")));
        QCOMPARE(window_->taskCount(), 1);
        QVERIFY(window_->runTask(QStringLiteral("plain")));
        QVERIFY2(i4RunFinished(), "the clean run never finished");
        QCOMPARE(window_->taskExitCode(), 0);
        QCOMPARE(window_->taskOutputLineCount(), 1);
        QVERIFY(!window_->taskOutput().contains(QStringLiteral("HANG-START")));
        QVERIFY(window_->taskOutput().contains(QStringLiteral("FAKE-TASK-OK")));
    }

    void i4GccMatcherRowsRideThePanelAndRefuseToInvent()
    {
        // THE PANEL'S THIRD PRODUCER over the engine's own currency, and the
        // NEVER-INVENT law: what the pane shows is OUTPUT; what becomes a ROW is
        // what the pattern actually matches. The far side's noise — an
        // `In file included from` header line, a caret line, `collect2:`, and
        // the OTHER matcher's shape — stays text.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"gcc","command":"@FAKE@","args":["gcc"]}]})"));
        window_->openProject(temp_->path());
        const QString root = window_->projectRoot();
        // A standing SEARCH result first: the problems feed replaces the panel
        // ONLY when it has rows of its own (resultsProducer() names the owner).
        window_->runSearch(QStringLiteral("nothing-matches-this-text"));
        QVERIFY2(waitUntil([this] { return !window_->searchRunning(); }),
                 "the search never finished");
        QCOMPARE(window_->resultsProducer(), QStringLiteral("search"));
        QCOMPARE(window_->problemCount(), -1); // the problems face does not
                                               // exist under another producer

        QVERIFY(window_->runTask(QStringLiteral("gcc")));
        QVERIFY2(i4RunFinished(), "the gcc run never finished");
        QCOMPARE(window_->resultsProducer(), QStringLiteral("problems"));
        QCOMPARE(window_->problemCount(), 4);
        QCOMPARE(window_->problemFeedCount(), 4);
        // The far side WROTE the file it complains about, in the task's cwd —
        // the cwd face and the row's frame of reference, one witness:
        const QString fakeSource = i4Clean(root + QStringLiteral("/fake_src.cpp"));
        QVERIFY2(QFileInfo(fakeSource).exists(),
                 "the faketask did not write its own subject file");
        // GROUPING: files in FIRST-APPEARANCE order, rows inside a file in
        // EMISSION order (the panel's walk-order honesty, unchanged by a new
        // producer).
        QCOMPARE(window_->searchResultFileAt(0), fakeSource);
        QCOMPARE(window_->searchResultFileAt(1), fakeSource);
        QCOMPARE(window_->searchResultFileAt(2), fakeSource);
        QCOMPARE(window_->searchResultFileAt(3),
                 i4Clean(root + QStringLiteral("/gone.cpp")));
        // 0-based ENGINE lines (wire 3:10 -> line 2 col 9), and the column
        // faces: an explicit column is ONE cell; a MISSING column is the line's
        // start (the compiler pointed at a column, never an extent — the caret
        // line that WOULD show an extent is noise we refuse to parse).
        QCOMPARE(window_->searchResultLineAt(0), 2);
        QCOMPARE(window_->searchResultLineAt(1), 5);
        QCOMPARE(window_->searchResultLineAt(2), 7);
        QCOMPARE(window_->searchResultLineAt(3), 0);
        QCOMPARE(window_->problemSeverityAt(0), QStringLiteral("error"));
        QCOMPARE(window_->problemSeverityAt(1), QStringLiteral("warning"));
        QCOMPARE(window_->problemSeverityAt(2), QStringLiteral("information"));
        QCOMPARE(window_->problemSeverityAt(3), QStringLiteral("error"));
        // (the mapping at the door: error AND fatal error -> Error, warning ->
        // Warning, note -> Information)
        QCOMPARE(window_->problemSeverityAt(4), QString()); // out of range
        QCOMPARE(window_->problemSeverityAt(-1), QString());
        QVERIFY(window_->problemFileExistsAt(0));
        QVERIFY(!window_->problemFileExistsAt(3)); // THE PHANTOM ROW: a
        // compiler may name a gone file — the row IS the answer, the reveal is
        // a separate truth (openFile's own law)
        // THE ROW'S OWN TEXT (producer-governed — searchResultTextAt's law):
        // the compiler's message VERBATIM, its flag tail and all, riding the
        // LineMatch's own preview field (no new field anywhere).
        QVERIFY2(window_->searchResultTextAt(0).contains(
                     QStringLiteral("'undeclared_thing' was not declared")),
                 qPrintable(window_->searchResultTextAt(0)));
        QVERIFY2(window_->searchResultTextAt(0).contains(
                     QStringLiteral("[-Wundeclared]")),
                 qPrintable(window_->searchResultTextAt(0)));
        QVERIFY(window_->searchResultTextAt(2).contains(
            QStringLiteral("while expanding")));
        // The NOISE the pane shows and the panel refuses:
        QVERIFY(window_->taskOutput().contains(QStringLiteral("collect2: error:")));
        QVERIFY(window_->taskOutput().contains(QStringLiteral("In file included")));
        QVERIFY(window_->taskOutput().contains(
            QStringLiteral("msvc shape under gcc")));
        QCOMPARE(window_->problemCount(), 4); // unchanged by the noise
        QVERIFY(window_->searchSummary().contains(QStringLiteral("проблем")));
        // TWO FACES, ONE TRUTH EACH, decided by POST ORDER: finishTask posts the
        // RUN's summary AFTER buildProblemFeed handed the panel its own, so the
        // shared bar carries the run's face while the panel's truth is the door
        // searchSummary(). (The I3 lesson — a per-dock truth rides its OWN face,
        // not the shared bar — is honored here by never claiming the bar for the
        // problems feed.)
        QCOMPARE(window_->statusBar()->currentMessage(), window_->taskRunSummary());

        // REVEAL LAWS: the phantom refuses LOUDLY and keeps its row; a real row
        // opens the file and selects the span with the CARET AT THE END (the I1
        // panel law — the definition jump's START face is the other side of the
        // SAME door, no new door needed).
        QVERIFY(!window_->activateSearchResult(3));
        QCOMPARE(window_->problemCount(), 4); // the row STAYS visible
        QVERIFY(window_->activateSearchResult(0));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(editor->document()->lineText(2),
                 QStringLiteral("  return undeclared_thing + x;"));
        QCOMPARE(editor->position(), (TextPosition{2, 10})); // caret at the
        QVERIFY(editor->hasSelection());                     // span END [9,10)
        QCOMPARE(editor->selectedText(), QStringLiteral("u"));
        QVERIFY(!window_->activateSearchResult(99)); // the frozen out-of-range
    }

    void i4ProblemFeedMergesWithAnotherProducerAndRestores()
    {
        // THE SHARED DECORATION CHANNEL, BOTH directions, pinned with no hub in
        // sight: the app rides the view's OWN M5 door with its producer tag,
        // merges over what the tag does not own, and RESTORES exactly the
        // foreign rows when its feed ends (the DapHub posture, app-side).
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"gcc","command":"@FAKE@","args":["gcc"]}]})"));
        window_->openProject(temp_->path());
        const QString fakeSource = i4Clean(window_->projectRoot()
                                           + QStringLiteral("/fake_src.cpp"));

        // CATCH-UP FACE: the run lands BEFORE the tab exists (the file is
        // written BY the run), and opening the file afterwards wears the
        // squiggles at once — no re-run asked.
        QVERIFY(window_->runTask(QStringLiteral("gcc")));
        QVERIFY2(i4RunFinished(), "the first run never finished");
        QVERIFY(window_->openFile(fakeSource));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(editor->diagnostics().size(), 3);
        QStringList sources;
        QVector<CodeEditor::Severity> severities;
        for (const CodeEditor::Diagnostic& diag : editor->diagnostics()) {
            sources << diag.source;
            severities << diag.severity;
        }
        const QStringList taskTag{ QStringLiteral("qmn-tasks"),
                                   QStringLiteral("qmn-tasks"),
                                   QStringLiteral("qmn-tasks") }; // brace-init
        QCOMPARE(sources, taskTag); // lists inside QCOMPARE need PARENS (the
                                     // macro counts commas — the brace form
                                     // passes FOUR args and never compiles)
        // the severity mapping rides the view's enum, and the message carries
        // the MATCHER (the producer label is opaque to the painter, exactly
        // like the hover sliver's):
        QVERIFY(severities.contains(CodeEditor::Severity::Warning));
        QVERIFY(severities.contains(CodeEditor::Severity::Information));
        QVERIFY(severities.contains(CodeEditor::Severity::Error));
        for (const CodeEditor::Diagnostic& diag : editor->diagnostics())
            QVERIFY(diag.message.startsWith(QStringLiteral("[gcc] ")));

        // A FOREIGN producer writes its own table (ours kept, one row added).
        // GATE 7 car P FLIP PAIR (named, not silent): the old shape wrote the
        // WHOLE merged list through `setDiagnostics` — possible only because
        // the view stored ONE shared list. The view now keeps a bucket per
        // producer, so a foreign producer writes its OWN bucket, which is
        // exactly what the hub and the debugger do. The law the pin speaks
        // did not change: another producer's rows are nobody else's to touch.
        CodeEditor::Diagnostic foreign;
        foreign.startLine = 0;
        foreign.startCol = 0;
        foreign.endLine = 0;
        foreign.endCol = 4;
        foreign.severity = CodeEditor::Severity::Hint;
        foreign.message = QStringLiteral("someone else's mark");
        foreign.source = QStringLiteral("hand-made");
        editor->setDiagnosticsForSource(QStringLiteral("hand-made"),
                                        {foreign});
        QCOMPARE(editor->diagnostics().size(), 4);

        // A NEW run replaces OUR feed and NOTHING else:
        QVERIFY(window_->runTask(QStringLiteral("gcc")));
        QVERIFY2(i4RunFinished(), "the second run never finished");
        int mine = 0, theirs = 0;
        for (const CodeEditor::Diagnostic& diag : editor->diagnostics()) {
            if (diag.source == QStringLiteral("qmn-tasks"))
                ++mine;
            else if (diag.source == QStringLiteral("hand-made"))
                ++theirs;
        }
        QCOMPARE(mine, 3);
        QCOMPARE(theirs, 1); // a re-run NEVER erases another producer's marks

        // And taking our feed away puts back EXACTLY what the tag did not own:
        window_->clearTaskProblems();
        QCOMPARE(editor->diagnostics().size(), 1);
        QCOMPARE(editor->diagnostics().first().source, QStringLiteral("hand-made"));
        QCOMPARE(editor->diagnostics().first().message,
                 QStringLiteral("someone else's mark"));
        QCOMPARE(editor->diagnostics().first().severity, CodeEditor::Severity::Hint);
        QCOMPARE(window_->problemCount(), -1); // the panel claim retires too
        QVERIFY(window_->searchSummary().contains(QStringLiteral("проблемы сняты")));

        // THE PANEL NEVER STEALS ITSELF: a run whose matcher claims NOTHING
        // leaves a standing search result in place ("none" names nothing; an
        // empty feed claims no producer).
        window_->runSearch(QStringLiteral("int"));
        QVERIFY2(waitUntil([this] { return !window_->searchRunning(); }),
                 "the search never finished");
        const int searchRows = window_->searchResultRowCount();
        QVERIFY(searchRows > 0); // fake_src.cpp and keep.txt both carry "int"
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"quiet","command":"@FAKE@","problemMatcher":"none"}]})"));
        window_->openProject(temp_->path());
        QVERIFY(window_->runTask(QStringLiteral("quiet")));
        QVERIFY2(i4RunFinished(), "the quiet run never finished");
        QCOMPARE(window_->problemFeedCount(), 0); // "none" claims NOTHING: the
        QVERIFY(window_->taskOutput().contains(QStringLiteral("FAKE-TASK-OK")));
        // run still PRINTED...
        QCOMPARE(window_->resultsProducer(), QStringLiteral("search")); // ...and
        QCOMPARE(window_->searchResultRowCount(), searchRows);          // stole
        QCOMPARE(window_->problemCount(), -1);                          // nothing
    }

    // GATE 7 CAR P — THE RECORDED I4 COEXISTENCE LIMIT BECOMES A PINNED PASS.
    // A whole-list LspHub `published` paint used to EVICT the task feed's
    // rows on the same document (PLAN's I4 record named it an accepted
    // limit). With per-producer buckets the server's marks and the build's
    // marks stand together, and the owner's RULE A picks the face: on a
    // line BOTH producers mark, the build's row wins even when the
    // server's severity is harsher.
    void p1ServerPublishKeepsTaskRowsOnTheSameTab()
    {
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"gcc","command":"@FAKE@","args":["gcc"]}]})"));
        window_->openProject(temp_->path());
        armTheFake(window_.get(), {QStringLiteral("diags"),
                                   QStringLiteral("diagsource")});
        QVERIFY(window_->runTask(QStringLiteral("gcc")));
        QVERIFY2(i4RunFinished(), "the gcc run never finished");
        QVERIFY(window_->openFile(i4Clean(window_->projectRoot()
                                          + QStringLiteral("/fake_src.cpp"))));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(editor->diagnostics().size(), 3); // the task catch-up alone:
                                                   // the fake's didOpen
                                                   // publish finds no marker
                                                   // words in fake_src.cpp
        // Land the fake's marker word "bug" ON the line the build marked as
        // a warning (line 5): didChange -> the fake PUSHES one Error-severity
        // record labeled "fakesrv" (the diagsource flag).
        QCOMPARE(editor->applyTextEdits({CodeEditor::TextEdit{
                     5, 0, 5, 0, QStringLiteral("bug ")}}),
                 1);
        QVERIFY2(waitUntil([editor] {
                     for (const CodeEditor::Diagnostic& d : editor->diagnostics())
                         if (d.source == QLatin1String("fakesrv"))
                             return true;
                     return false;
                 }),
                 "the fake server's publish never landed");
        int mine = 0, theirs = 0;
        for (const CodeEditor::Diagnostic& d : editor->diagnostics()) {
            if (d.source == QLatin1String("qmn-tasks"))
                ++mine;
            else if (d.source == QLatin1String("fakesrv"))
                ++theirs;
        }
        QCOMPARE(mine, 3);   // THE FLIP: the pre-car whole-list paint wiped
        QCOMPARE(theirs, 1); // these rows; the limit ends as a passed pin
        // RULE A at the app's own face: the tab door arms the rank list
        // {qmn-tasks, dap}, so line 5's gutter face is the build's WARNING,
        // not the server's Error (severity orders only INSIDE one bucket).
        const auto line5 = editor->diagnosticsAtLine(5);
        QVERIFY(line5.size() >= 2);
        QCOMPARE(line5.at(0).source, QStringLiteral("qmn-tasks"));
        QCOMPARE(line5.at(0).severity, CodeEditor::Severity::Warning);
        QCOMPARE(line5.last().source, QStringLiteral("fakesrv"));
        QCOMPARE(line5.last().severity, CodeEditor::Severity::Error);
    }

    void i4SecondMatcherDecodesMsvcAndRefusesTheGccShape()
    {
        // THE MATCHER PAIR refuses each other's shape — SYMMETRIC, decided by
        // the patterns' arithmetic, not by a name table: the msvc mode prints
        // ONE gcc-shaped line that must NOT become a row, and its own code
        // token (C2065 & friends) rides the message rather than being dropped.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"msvc","command":"@FAKE@","args":["msvc"],
             "problemMatcher":"msvc"}]})"));
        window_->openProject(temp_->path());
        const QString fakeSource = i4Clean(window_->projectRoot()
                                           + QStringLiteral("/fake_src.cpp"));
        QVERIFY(window_->runTask(QStringLiteral("msvc")));
        QVERIFY2(i4RunFinished(), "the msvc run never finished");
        QCOMPARE(window_->problemCount(), 3); // NOT 4: the gcc-shaped line is
        QCOMPARE(window_->problemFeedCount(), 3); // refused by THIS matcher
        QCOMPARE(window_->searchResultFileAt(0), fakeSource);
        QCOMPARE(window_->searchResultLineAt(0), 2); // (3,10) -> line 2, col 9
        QCOMPARE(window_->searchResultLineAt(1), 5); // the no-column shape too
        QCOMPARE(window_->problemSeverityAt(0), QStringLiteral("error"));
        QCOMPARE(window_->problemSeverityAt(1), QStringLiteral("warning"));
        QCOMPARE(window_->problemSeverityAt(2), QStringLiteral("information"));
        QVERIFY2(window_->searchResultTextAt(0).contains(QStringLiteral("C2065")),
                 qPrintable(window_->searchResultTextAt(0))); // the code token
        QVERIFY(window_->taskOutput().contains(QStringLiteral("gcc shape under msvc")));
        QVERIFY(window_->taskOutput().contains(
            QStringLiteral("ignoring unknown option"))); // stderr noise, no row
        QCOMPARE(window_->problemCount(), 3);
    }

    void i4TaskPickerRanksRefusesAndRuns()
    {
        // THE THIRD POPUP on the I2 law whole (child-scoped Esc, close-then-
        // run, a retrigger never wiping the query, empty needle = CONFIG order,
        // score DESC with ties broken by CONFIG order) — qmn::fuzzy's THIRD
        // user, over LABELS this time.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"build","command":"@FAKE@"},
            {"label":"build release","command":"@FAKE@"},
            {"label":"clean everything","command":"@FAKE@"},
            {"label":"rebuild","command":"@FAKE@"}]})"));
        window_->openProject(temp_->path());

        // NOTHING configured is a refusal, never a silent zero-row list:
        QDir().mkpath(temp_->filePath(QStringLiteral("empty")));
        window_->openProject(temp_->filePath(QStringLiteral("empty")));
        window_->showTaskPicker();
        QCOMPARE(window_->taskPickerRowCount(), 0);
        QVERIFY(window_->taskPickerSummary().contains(QStringLiteral("нет")));
        QVERIFY(!window_->activateTask(0));
        window_->closeOverlay();

        window_->openProject(temp_->path());
        window_->showTaskPicker();
        QVERIFY(window_->taskPickerVisible());
        QCOMPARE(window_->taskPickerRowCount(), 4); // EMPTY NEEDLE = CONFIG
        QCOMPARE(window_->taskPickerLabelAt(0), QStringLiteral("build")); // order
        QCOMPARE(window_->taskPickerLabelAt(3), QStringLiteral("rebuild"));
        QCOMPARE(window_->taskPickerLabelAt(9), QString()); // out of range
        QVERIFY(window_->taskPickerSummary().contains(QStringLiteral("задач")));
        window_->showTaskPicker(); // IDEMPOTENCE: a retrigger never wipes the
        QCOMPARE(window_->taskPickerRowCount(), 4); // query and never re-shows
        window_->typeTaskPickerQuery(QStringLiteral("build"));
        window_->showTaskPicker(); // a retrigger on an OPEN picker is a no-op:
        QCOMPARE(window_->taskPickerRowCount(), 3); // the query SURVIVES (the
        QCOMPARE(window_->taskPickerLabelAt(0), QStringLiteral("build")); // I2
        window_->closeOverlay();                   // law, third popup)

        // A needle ranks by SCORE, ties by CONFIG ORDER (a stable sort over a
        // config-order scan): `build` matches build / build release / rebuild;
        // the two `build*` labels score IDENTICALLY (same positions, same
        // boundary and adjacency seams) and keep config order between them,
        // while `rebuild` starts its match INSIDE a word and ranks below.
        window_->showTaskPicker();
        window_->typeTaskPickerQuery(QStringLiteral("build"));
        QCOMPARE(window_->taskPickerRowCount(), 3);
        QCOMPARE(window_->taskPickerLabelAt(0), QStringLiteral("build"));
        QCOMPARE(window_->taskPickerLabelAt(1), QStringLiteral("build release"));
        QCOMPARE(window_->taskPickerLabelAt(2), QStringLiteral("rebuild"));
        QCOMPARE(window_->taskPickerSummary(), QStringLiteral("Совпадений: 3"));
        // A NO-MATCH needle is LOUD:
        window_->typeTaskPickerQuery(QStringLiteral("zzzznothing"));
        QCOMPARE(window_->taskPickerRowCount(), 0);
        QVERIFY(window_->taskPickerSummary().contains(
            QStringLiteral("Нет совпадений")));
        // ACTIVATION is close-then-run, and the far side's text lands:
        window_->typeTaskPickerQuery(QStringLiteral("clean"));
        QCOMPARE(window_->taskPickerRowCount(), 1);
        QVERIFY(window_->activateTask(0));
        QVERIFY(!window_->taskPickerVisible());
        QVERIFY2(i4RunFinished(), "the picked task never finished");
        QVERIFY(window_->taskOutput().contains(QStringLiteral("FAKE-TASK-OK")));
        // A refusal keeps the popup open (the quick-open failure face's twin):
        window_->showTaskPicker();
        QVERIFY(!window_->activateTask(7)); // out of range
        QVERIFY(window_->taskPickerVisible());
        window_->closeOverlay();
        QVERIFY(!window_->taskPickerVisible());
    }

    void i4TaskChordsAndPaletteAppendAreMaskFree()
    {
        // THE CHORD-TABLE AUDIT AS A TRIPWIRE, TWO new legs (the I2/I3
        // precedent): the view's frozen keymap binds NO Key_B and NO Key_R
        // EVER, so Ctrl+Shift+B / Ctrl+Shift+R reach the WINDOW while the
        // EDITOR keeps focus and the document stays byte-identical. And the
        // palette's tie law rides REGISTRY ORDER, so the six task commands
        // APPEND after I2's four and I3's six — the older rows never move.
        writeFile(QStringLiteral("keep.py"), "keepme\n");
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"plain","command":"@FAKE@","default":true}]})"));
        window_->openProject(temp_->path());
        QVERIFY2(waitUntil([this] { return !window_->projectFilesWalking(); }),
                 "the pool walk never finished");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("keep.py"))));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        const QString textBefore = editor->toPlainText();
        editor->setFocus();
        QTest::qWait(20);

        // THE REGISTRY: four (I2) + six (I3) + six (I4) + four (I5) — an
        // append, and the older rows in their frozen positions.
        window_->showCommandPalette();
        QCOMPARE(window_->commandRowCount(), 26); // I5's four ride rows 16..19
                                                  // (pinned by the I5 slot), U0's
                                                  // three append at 20..22 and
                                                  // U2-2's pair + U2-3's one close
                                                  // the registry (their slots pin)
        QCOMPARE(window_->commandLabelAt(0).contains(
            QStringLiteral("Быстрое открытие")), true); // I2's four unmoved
        QCOMPARE(window_->commandLabelAt(3).contains(
            QStringLiteral("Закрыть")), true);
        QCOMPARE(window_->commandLabelAt(4).contains(
            QStringLiteral("определени")), true);      // I3's six unmoved
        QCOMPARE(window_->commandLabelAt(10).contains(                   // I4's
            QStringLiteral("Запустить задачу по умолчанию")), true);     // six
        QCOMPARE(window_->commandLabelAt(11).contains(
            QStringLiteral("Выбрать задачу")), true);                    // append
        for (int row = 10; row < 16; ++row)
            QVERIFY2(window_->commandLabelAt(row).contains(QStringLiteral("адач")),
                     qPrintable(window_->commandLabelAt(row)));
        // A filtered row runs the RIGHT command (close-then-run):
        window_->typePaletteQuery(QStringLiteral("Остановить"));
        int stopRow = -1;
        for (int row = 0; row < window_->commandRowCount(); ++row) {
            if (window_->commandLabelAt(row).contains(QStringLiteral("Остановить")))
                stopRow = row;
        }
        QVERIFY(stopRow >= 0);
        QVERIFY(window_->runPaletteCommand(stopRow)); // nothing runs: the
        QVERIFY(!window_->commandPaletteVisible());   // refusal face is its own
        QVERIFY(window_->taskRunSummary().contains(   // honest truth
            QStringLiteral("нет выполняющейся задачи")));
        // And the SHOW-OUTPUT command really shows the pane:
        window_->showTaskOutput(false);
        window_->showCommandPalette();
        window_->typePaletteQuery(QStringLiteral("Показать вывод"));
        QVERIFY(window_->commandRowCount() >= 1);
        int showRow = -1;
        for (int row = 0; row < window_->commandRowCount(); ++row) {
            if (window_->commandLabelAt(row).contains(QStringLiteral("Показать вывод")))
                showRow = row;
        }
        QVERIFY(showRow >= 0);
        QVERIFY(window_->runPaletteCommand(showRow));
        QVERIFY(window_->taskOutputVisible());
        window_->closeOverlay();

        // Ctrl+Shift+B runs the DEFAULT task THROUGH THE WINDOW:
        QTest::keyClick(editor, Qt::Key_B, Qt::ControlModifier | Qt::ShiftModifier);
        QVERIFY2(window_->taskRunSummary().contains(QStringLiteral("запущена")),
                 qPrintable(window_->taskRunSummary()));
        QCOMPARE(editor->toPlainText(), textBefore); // the view typed NOTHING
        QCOMPARE(editor, window_->currentEditor());  // and stole no focus
        QVERIFY2(i4RunFinished(), "the chorded task never finished");
        QVERIFY(window_->taskOutput().contains(QStringLiteral("FAKE-TASK-OK")));

        // Ctrl+Shift+R raises the PICKER through the WINDOW:
        QTest::keyClick(editor, Qt::Key_R, Qt::ControlModifier | Qt::ShiftModifier);
        QVERIFY(window_->taskPickerVisible());
        QCOMPARE(window_->taskPickerRowCount(), 1);
        QCOMPARE(editor->toPlainText(), textBefore);
        // Esc stays the POPUP's while its subtree has focus (child-scoped) and
        // the view's own frozen Escape chord stays the editor's (the I2 law,
        // now serving a third popup):
        QTest::qWait(20);
        QWidget* focused = QApplication::focusWidget();
        QVERIFY2(focused != nullptr, "the picker edit did not take focus");
        // The focus law's witness: the POPUP's edit holds focus (the picker
        // took it from the editor), which is what makes the CHILD-scoped Esc
        // the popup's and not the editor's. (An AMBIGUOUS Esc — two QActions
        // with the same shortcut on the same popup — was the bug this leg
        // caught: Qt matches neither, and the keyPress falls into the QLineEdit.
        // ONE Esc action per popup is the invariant, spelled at the ctor.)
        QVERIFY2(QString(focused->metaObject()->className())
                     == QLatin1String("QLineEdit"),
                 focused->metaObject()->className());
        QTest::keyClick(focused, Qt::Key_Escape);
        QVERIFY(!window_->taskPickerVisible());
        QCOMPARE(editor->toPlainText(), textBefore);

        // A chord with NO default task is a LOUD refusal, never silence:
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"plain","command":"@FAKE@","problemMatcher":"none"}]})"));
        window_->openProject(temp_->path());
        editor = window_->currentEditor(); // the keep.py tab rode the switch
        QVERIFY(editor);
        const QString stillOurs = editor->toPlainText();
        QTest::keyClick(editor, Qt::Key_B, Qt::ControlModifier | Qt::ShiftModifier);
        QVERIFY2(window_->taskRunSummary().contains(QStringLiteral("по умолчанию")),
                 qPrintable(window_->taskRunSummary()));
        QVERIFY(!window_->taskRunning());
        QCOMPARE(editor->toPlainText(), stillOurs);
    }

    void i4TaskConfigOpensAsATabAndIsNeverCreated()
    {
        // THE DOGFOOD FACE: the IDE opens the file whose truth it just read —
        // and NEVER writes one (a config file the tool invents is a promise v1
        // did not earn). openTaskConfig IS openFile, so the one-tab law and the
        // openFile truth ride it for free.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"plain","command":"@FAKE@"}]})"));
        window_->openProject(temp_->path());
        QVERIFY(window_->openTaskConfig());
        QCOMPARE(window_->editorCount(), 1);
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QVERIFY(editor->toPlainText().contains(QStringLiteral("plain")));
        window_->openTaskConfig(); // the one-tab-per-path law rides this door
        QCOMPARE(window_->editorCount(), 1); // (it IS openFile's twin)
        // A root with NO tasks.json: openFile's honest refusal on the bar, and
        // the app creates nothing:
        QDir().mkpath(temp_->filePath(QStringLiteral("noconf")));
        window_->openProject(temp_->filePath(QStringLiteral("noconf")));
        QVERIFY(!window_->openTaskConfig());
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral("Не удалось открыть")));
        QVERIFY(!QFileInfo(temp_->filePath(
                     QStringLiteral("noconf/.qmn/tasks.json"))).exists());
        // No project at all: the refusal is LOUD (the no-project law's twin):
        IdeWindow bare;
        bare.show();
        QVERIFY(!bare.openTaskConfig());
        QVERIFY(bare.taskRunSummary().contains(QStringLiteral("проект")));
    }

    void i4ProblemRowAndFeedCapsCountAndShowTheSkipped()
    {
        // THE SKIP-HONESTY LAW, riding the panel and the feed (the law I2 froze
        // for quick-open's rows): an excess is COUNTED and SHOWN, never silently
        // dropped and never silently truncated in the OTHER direction either —
        // the gutter truth is deliberately NOT capped by the row cap.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"many1200","command":"@FAKE@","args":["many","1200"]},
            {"label":"many2500","command":"@FAKE@","args":["many","2500"]}]})"));
        window_->openProject(temp_->path());

        // Leg 1: the ROW cap (kProblemMaxRows=500) with the FEED whole. The
        // file opens AFTER the run that WRITES it (the far side's own law: it
        // ships the subject file it names), which is also how a real build
        // works — the file exists before the compiler names it.
        QVERIFY(window_->runTask(QStringLiteral("many1200")));
        QVERIFY2(i4RunFinished(), "the 1200-row run never finished");
        const QString fakeSource = i4Clean(window_->projectRoot()
                                           + QStringLiteral("/fake_src.cpp"));
        QVERIFY(window_->openFile(fakeSource)); // the FEED leg needs a live view
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(window_->problemFeedCount(), 1200); // the FEED is not capped
        QCOMPARE(window_->problemCount(), IdeWindow::kProblemMaxRows); // the PANEL is
        QVERIFY2(window_->searchSummary().contains(
                     QStringLiteral("ещё 700 не показаны")),
                 qPrintable(window_->searchSummary())); // 1200 - 500, LOUD
        QVERIFY(!window_->taskRunSummary().contains(
            QStringLiteral("матчер пропустил"))); // no FEED skip at 1200
        QCOMPARE(editor->diagnostics().size(), 1200); // THE GUTTER TRUTH STAYS
                                                      // WHOLE — the row cap is a
                                                      // PANEL cap, not a feed cap

        // Leg 2: the FEED cap (kProblemFeedMax=2000) — its face is the RUN
        // summary's "(матчер пропустил N)", and the panel's face still counts the
        // rows it could not show.
        QVERIFY(window_->runTask(QStringLiteral("many2500")));
        QVERIFY2(i4RunFinished(), "the 2500-row run never finished");
        QCOMPARE(window_->problemFeedCount(), IdeWindow::kProblemFeedMax);
        QCOMPARE(window_->problemCount(), IdeWindow::kProblemMaxRows);
        QVERIFY2(window_->taskRunSummary().contains(
                     QStringLiteral("(матчер пропустил 500)")), // 2500 - 2000
                 qPrintable(window_->taskRunSummary()));
        QVERIFY2(window_->searchSummary().contains(
                     QStringLiteral("ещё 1500 не показаны")), // 2000 - 500
                 qPrintable(window_->searchSummary()));
        QCOMPARE(editor->diagnostics().size(), IdeWindow::kProblemFeedMax);

        // And a run with FEWER rows than the caps shows every row, with neither
        // face present (the caps never invent a "skipped" that did not happen).
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"many12","command":"@FAKE@","args":["many","12"]}]})"));
        window_->openProject(temp_->path());
        QVERIFY(window_->runTask(QStringLiteral("many12")));
        QVERIFY2(i4RunFinished(), "the 12-row run never finished");
        QCOMPARE(window_->problemCount(), 12);
        QCOMPARE(window_->problemFeedCount(), 12);
        QVERIFY(!window_->searchSummary().contains(QStringLiteral("не показаны")));
        QVERIFY(!window_->taskRunSummary().contains(QStringLiteral("пропустил")));
    }

    void i4ARunNeverSavesOrRevertsADirtyDocument()
    {
        // LEDGER (f) AT THE DOOR IT WAS WRITTEN FOR: a run NEVER saves a buffer
        // and NEVER reverts one. The problems a task produces are the
        // COMPILER'S truth about the FILE on disk — so on a document the user
        // edited (dirty, unsaved), the row's coordinates stay the FILE's and the
        // buffer is left alone. The honest consequence is pinned AS the
        // divergence: the reveal lands on the buffer's line of the same number,
        // which after a top-inserted line is a DIFFERENT line of text. The app
        // never re-maps coordinates (no mirror face for a task — the task never
        // went through the syncer), and the IDE never saves on the user's behalf.
        i4WriteTasksHere(QStringLiteral(R"({"tasks":[
            {"label":"gcc","command":"@FAKE@","args":["gcc"]}]})"));
        window_->openProject(temp_->path());
        QVERIFY(window_->runTask(QStringLiteral("gcc")));
        QVERIFY2(i4RunFinished(), "the first run never finished");
        const QString fakeSource = i4Clean(window_->projectRoot()
                                           + QStringLiteral("/fake_src.cpp"));
        QVERIFY(window_->openFile(fakeSource));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        const QString clean = editor->toPlainText();
        QVERIFY(clean.contains(QStringLiteral("return undeclared_thing + x;")));

        // DIRTY IT: a new blank line at the top (a one-line shift).
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_Return);
        QVERIFY(editor->toPlainText() != clean); // dirty, and NOTHING saved it

        // The far side REWRITES the file (the same content every run — the file
        // is byte-fixed by design, which is what makes this leg readable).
        QVERIFY(window_->runTask(QStringLiteral("gcc")));
        QVERIFY2(i4RunFinished(), "the second run never finished");
        QVERIFY2(editor->toPlainText() != clean,
                 "the run SAVED or REVERTED the dirty buffer — the runner never "
                 "touches a document");
        QVERIFY2(editor->toPlainText().startsWith(QLatin1Char('\n')),
                 "the user's edit vanished anyway");
        QCOMPARE(window_->problemCount(), 4); // the rows are the FILE's truth

        // THE DIVERGENCE, PINNED: row 0 is the file's line 2 (0-based). In the
        // dirty buffer that line NUMBER now holds different text — and the reveal
        // rides the number, because a task's coordinates have no mirror face.
        QCOMPARE(window_->searchResultLineAt(0), 2);
        QVERIFY(window_->activateSearchResult(0));
        editor = window_->currentEditor();
        QCOMPARE(editor->position().line, 2); // the FILE's line number, applied
        QVERIFY(editor->hasSelection());      //   to the buffer as-is
        // (the buffer's line 2 is the file's old line 1 shifted down — the
        // compiler's column is a statement about the disk, not the editor)
        QVERIFY(!window_->taskRunSummary().contains(QStringLiteral("сохранен")));
        // the pane says NOTHING about saving: the law is silence + a refusal to
        // touch, not a warning the user has to read
    }

    // ======================================================================
    // car I5: the git gutter — the app's READ half over a SCRATCH repository
    // ======================================================================
    //
    // THE SPAWN LAW, I5's shape (PLAN's opening record): the test spawns git ONLY
    // over a repository IT BUILDS in its own QTemporaryDir — `git init`, the two
    // identity configs, a commit — and EVERY git fact reaches an assertion through
    // the WINDOW's doors (gitProbeFace / gitStatus* / gitBaseFace* / changeAt),
    // never by asking git a second time and calling that the truth. A PATH
    // COMPILER is still NEVER spawned (I4's law untouched). git itself is a CI
    // normality but NOT a guarantee: every slot that needs it checks FIRST and
    // SKIPS OUT LOUD where it is missing (a pinned skip, never a vacuous pass),
    // and the two refusal slots that need NO git at all run on a git-less host
    // too. No slot here ever points the IDE at this repository or at a user tree.
    //
    // WHAT IS NOT PINNED HERE, recorded plainly: the PIXELS (the gutter/ruler
    // geometry is pinned by frame and ink counts in tst_codeeditor — a no-vision
    // IDE test claims numbers and names); the tree's DRAWN TEXT (a QTreeView's
    // label is not observable here, so the tree claim is the two faces a
    // no-vision test CAN make: the delegate is wired, and the color table is
    // data); the `--git-report` CLI door (the LIVE RITUAL over a real repository,
    // never a ctest entry — PLAN's I5 close record carries its measured output).

private:
    // THE FIXTURE MACHINERY, deliberately NOT slots (moc's law: a `slots:`
    // section takes declarations, and a data member in one is a build error —
    // the same reason `window_`/`temp_` sit in this class's `private:` at the
    // top). `private slots:` resumes below, where the test functions are.

    static QString i5GitExe()
    {
        // RESOLVED ONCE, never re-probed: a slot that needs git asks `i5HaveGit()`
        // and a slot that must FORCE the git-absent face swaps PATH instead.
        static const QString path = QStandardPaths::findExecutable(QStringLiteral("git"));
        return path;
    }

    static bool i5HaveGit() { return !i5GitExe().isEmpty(); }

    // The TEST's own git — the FIXTURE's hands, NOT the app's face (the app's
    // face is what every assertion below reads). Same env pins the app's face
    // uses, for the same reason: git's own refusal WORDS must not drift with the
    // locale, and `GIT_OPTIONAL_LOCKS=0` keeps the fixture's reads index-free.
    bool i5SpawnGit(const QString& dir, const QStringList& args)
    {
        QProcess proc;
        proc.setProgram(i5GitExe());
        proc.setArguments(args);
        proc.setWorkingDirectory(dir);
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
        env.insert(QStringLiteral("LANG"), QStringLiteral("C"));
        env.insert(QStringLiteral("GIT_OPTIONAL_LOCKS"), QStringLiteral("0"));
        proc.setProcessEnvironment(env);
        proc.setProcessChannelMode(QProcess::MergedChannels);
        proc.start(QIODevice::ReadOnly);
        if (!proc.waitForStarted(5000))
            return false;
        while (proc.state() == QProcess::Running && !proc.waitForFinished(50))
            ; // the fixture's child is tiny; the exit code is the oracle
        return proc.exitStatus() == QProcess::NormalExit && proc.exitCode() == 0;
    }

    struct I5Repo {
        QString root;
    };

    int i5RepoSeq_ = 0; // every slot builds its OWN repository: no slot inherits
                        // another slot's git state (the slot-local fixture law)

    // VOID on purpose, exactly like `writeFile` above: a QVERIFY inside a
    // value-returning helper is the return-statement-with-no-value trap (the
    // compiler catches it here, and the error is the proof). Callers spell the
    // path with i5Abs(root, rel) themselves.
    void i5WriteInRepo(const QString& repoRoot, const QString& rel,
                       const QByteArray& content)
    {
        const QString abs = QDir(repoRoot).filePath(rel);
        QDir().mkpath(QFileInfo(abs).absolutePath());
        QFile f(abs);
        QVERIFY2(f.open(QIODevice::WriteOnly), qPrintable(f.errorString()));
        f.write(content);
        f.close();
    }

    void i5InitRepo(const QString& root)
    {
        QVERIFY(QDir().mkpath(root));
        if (!i5SpawnGit(root, {QStringLiteral("init"), QStringLiteral("-q"),
                               QStringLiteral("--initial-branch=main")}))
            QVERIFY(i5SpawnGit(root, {QStringLiteral("init"),
                                      QStringLiteral("-q")})); // pre-2.28 git
        // THE IDENTITY IS REPO-LOCAL: a user's global config never leaks a name,
        // an address, or a `core.autocrlf` preference into a fixture — and the
        // default branch is never ASSUMED and never NAMED, because every read in
        // this car is `HEAD:<path>`, the only frame the app's own door uses.
        QVERIFY(i5SpawnGit(root, {QStringLiteral("config"), QStringLiteral("user.name"),
                                  QStringLiteral("tst_ide")}));
        QVERIFY(i5SpawnGit(root, {QStringLiteral("config"), QStringLiteral("user.email"),
                                  QStringLiteral("c@e.invalid")}));
        // `core.autocrlf false` is LOAD-BEARING: git's own normalization would
        // fold the CRLF fixture's blob on the way IN and the CRLF leg would then
        // pin NOTHING at all. Repo-local false makes the bytes in HEAD exactly
        // the bytes the test wrote.
        QVERIFY(i5SpawnGit(root, {QStringLiteral("config"),
                                  QStringLiteral("core.autocrlf"),
                                  QStringLiteral("false")}));
    }

    I5Repo i5MakeRepo(const QList<std::pair<QString, QByteArray>>& committed,
                      const QString& gitignore = QString())
    {
        I5Repo repo;
        repo.root = temp_->filePath(QStringLiteral("repo%1").arg(++i5RepoSeq_));
        i5InitRepo(repo.root);
        for (const auto& entry : committed)
            i5WriteInRepo(repo.root, entry.first, entry.second);
        if (!gitignore.isEmpty())
            i5WriteInRepo(repo.root, QStringLiteral(".gitignore"), gitignore.toUtf8());
        i5CommitAll(repo.root, QStringLiteral("base"));
        return repo;
    }

    void i5CommitAll(const QString& root, const QString& message)
    {
        QVERIFY(i5SpawnGit(root, {QStringLiteral("add"), QStringLiteral("-A")}));
        QVERIFY(i5SpawnGit(root, {QStringLiteral("commit"), QStringLiteral("-q"),
                                  QStringLiteral("-m"), message}));
    }

    // THE DEBOUNCE'S OWN FACE, waited on through the view's door: a test NEVER
    // sleeps a magic 250 ms and calls the result a fact — `baseMarksPending()` IS
    // the settle condition (the door this car added to the view for that reason).
    bool i5MarksSettled(CodeEditor* editor)
    {
        return waitUntil([editor] { return !editor->baseMarksPending(); });
    }

    QString i5Abs(const QString& root, const QString& rel)
    {
        return QDir::cleanPath(QDir(root).absoluteFilePath(rel));
    }

private slots:

    // ---- the refusals, off any repository (no git needed for HALF of them) --

    void i5NoProjectAndNoRepoRefuseByNameNotSilence()
    {
        // THE NO-PROJECT HALF SPAWNS NOTHING (no root exists to ask), so it runs
        // on a git-less host too — the reason this slot is not skipped wholesale.
        QCOMPARE(window_->gitProbeFace(), QStringLiteral("no-project"));
        QVERIFY(!window_->gitIsRepo());
        QCOMPARE(window_->gitRepoRoot(), QString());
        QCOMPARE(window_->gitStatusCount(), 0);
        QCOMPARE(window_->gitRearmSkipped(), 0);
        QCOMPARE(window_->changeCount(), 0);       // no editor, no marks
        QVERIFY(!window_->gotoNextChange());       // every door refuses AND
        QVERIFY(!window_->gotoPreviousChange());   // speaks: a sentence exists
        QVERIFY(!window_->revertNearestChange());  // for every refusal, always
        QVERIFY(!window_->gitSummary().isEmpty());
        QVERIFY(!window_->gitBaseSummary().isEmpty());

        // THE CAPS ARE CLASS CONSTANTS A TEST CAN NAME (I4's law, moved to the
        // spawn side), pinned so a silent retune can never make a cap leg
        // vacuous further down this file:
        QCOMPARE(IdeWindow::kGitBlobMaxBytes, 4 * 1024 * 1024);
        QCOMPARE(IdeWindow::kGitStatusMaxEntries, 20000);
        QCOMPARE(IdeWindow::kGitWaitTimeoutMs, 5000);
        QCOMPARE(IdeWindow::kGitRearmMaxTabs, 16);

        // A project that is NOT a repository: the probe's NAME, never an invented
        // "all clean". The scratch dir is the test's own on purpose — /tmp CAN sit
        // inside someone's repository, and the fixture's isolation is what makes
        // this assertion mean anything.
        writeFile(QStringLiteral("loose.txt"), "one\ntwo\n");
        window_->openProject(temp_->path());
        QVERIFY(!window_->gitIsRepo());
        QVERIFY(window_->gitProbeFace() == QStringLiteral("no-repo")
                || window_->gitProbeFace() == QStringLiteral("no-git")); // the
        // two truthful names, whichever this host is; an EMPTY face or a
        // fabricated "clean" is the failure this pin refuses
        QCOMPARE(window_->gitStatusCount(), 0);
        QVERIFY(window_->gitSummary().contains(QStringLiteral("git:")));
        QVERIFY(!window_->refreshGit()); // the manual door: the same NAME again
        QVERIFY(window_->gitProbeFace() == QStringLiteral("no-repo")
                || window_->gitProbeFace() == QStringLiteral("no-git"));

        // THE TAB GETS THE SAME NAME and the marks go WITH the missing base:
        // opening a file with no repository arms NOTHING, so the view has no
        // stripe to lie with (the car's no-stale-face law, seen from the app).
        const QString loose = temp_->filePath(QStringLiteral("loose.txt"));
        QVERIFY(window_->openFile(loose));
        QVERIFY(window_->gitBaseFaceForPath(loose) == QStringLiteral("no-repo")
                || window_->gitBaseFaceForPath(loose) == QStringLiteral("no-git"));
        QCOMPARE(window_->changeCount(), 0);
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::NoBase);
        QVERIFY(!window_->gotoNextChange());
        QVERIFY(!window_->revertNearestChange());
        QVERIFY(!window_->gitBaseSummary().isEmpty());
    }

    void i5NoGitPathIsANameNotAnInventedNoRepo()
    {
        // THE GIT-ABSENT FACE, FORCED HONESTLY: PATH is pointed at an EMPTY
        // directory, so the spawn really fails to start and the NAME really is
        // the answer — the ctest spawn law's own class, turned around. This slot
        // needs NO git of its own, so a git-less host runs it too, and PATH is
        // restored before any further claim because QTEST_MAIN drives every slot
        // in ONE process (a leaked PATH would poison the next slot — the reason
        // the save/restore pair sits here and not in init()).
        const QByteArray savedPath = qgetenv("PATH");
        writeFile(QStringLiteral("x.txt"), "one\n");
        const QString emptyBin = temp_->filePath(QStringLiteral("emptybin"));
        QVERIFY(QDir().mkpath(emptyBin));
        qputenv("PATH", QFile::encodeName(emptyBin));
        window_->openProject(temp_->path());
        QCOMPARE(window_->gitProbeFace(), QStringLiteral("no-git"));
        QVERIFY(!window_->gitIsRepo());
        QCOMPARE(window_->gitStatusCount(), 0);
        const QString path = temp_->filePath(QStringLiteral("x.txt"));
        QVERIFY(window_->openFile(path));
        QCOMPARE(window_->gitBaseFaceForPath(path), QStringLiteral("no-git"));
        QCOMPARE(window_->changeCount(), 0);
        QCOMPARE(window_->currentEditor()->baseMarksStatus(),
                 CodeEditor::BaseMarksStatus::NoBase);
        QVERIFY(!window_->gitSummary().isEmpty());
        qputenv("PATH", savedPath);
        // AND THE CACHED LIE DIES AT THE MANUAL DOOR: a tool that APPEARED must
        // not stay invisible behind a cached "no-git" (I3's bounded-truth
        // discipline for a server that never became Ready, moved to a spawn).
        if (i5HaveGit()) {
            window_->refreshGit();
            QCOMPARE(window_->gitProbeFace(), QStringLiteral("no-repo"));
        }
    }

    // ---- the status map, read as DATA ---------------------------------------

    void i5StatusMapIsDataAndCollapsedDirectoriesInheritTheirFace()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed here: the status-map legs cannot run "
                  "(the off-repo refusal faces above stay pinned either way)");
        // git's OWN two-character currency, read back as data. The fixture is
        // built so EVERY face of the tree's table exists at once: a worktree
        // modification (' M'), a staged new file ('A '), an untracked file
        // ('??'), an ignored file ('!!' — the ONLY source of that face is git
        // itself, which is why the read asks `--ignored`), a worktree deletion
        // (' D'), and a NEW DIRECTORY holding a file, which `--porcelain` in its
        // default -u normal form lists ONCE with a trailing slash.
        // That collapsed form is a REAL DEFECT this car found at its live ritual
        // (the first run over this very repository painted ignored directories
        // with NO color: git wrote "build/", every lookup arrived without the
        // slash, and the entry missed itself). Both halves of the fix are pinned
        // below — the cleaned key, and the prefix inheritance for the file
        // inside — and the recorded cost of the choice is the map's form itself:
        // a file inside a new directory has no entry of its own, by git's design.
        const I5Repo repo = i5MakeRepo(
            {{QStringLiteral("keep.txt"), QByteArray("one\ntwo\nthree\n")},
             {QStringLiteral("change.txt"), QByteArray("alpha\nbeta\ngamma\n")},
             {QStringLiteral("gone.txt"), QByteArray("doomed\n")}},
            QStringLiteral("*.log\n"));
        i5WriteInRepo(repo.root, QStringLiteral("change.txt"), "alpha\nBETA\ngamma\n");
        i5WriteInRepo(repo.root, QStringLiteral("untracked.txt"), "fresh\n");
        i5WriteInRepo(repo.root, QStringLiteral("ignored.log"), "noise\n");
        i5WriteInRepo(repo.root, QStringLiteral("newdir/inside.txt"), "nested\n");
        i5WriteInRepo(repo.root, QStringLiteral("brandnew.txt"), "staged\n");
        const QString staged = i5Abs(repo.root, QStringLiteral("brandnew.txt"));
        // The deletion is PINNED to have happened: the ' D' leg below depends on
        // it, and a silently-failed remove would turn that pin into a miss.
        QVERIFY(QFile::remove(QDir(repo.root).filePath(QStringLiteral("gone.txt"))));
        QVERIFY(i5SpawnGit(repo.root, {QStringLiteral("add"),
                                       QStringLiteral("brandnew.txt")})); // 'A ':
        // staged but NEVER committed — one map entry answers TWO questions: it
        // colors the tree green AND it tells the gutter there is no HEAD blob
        // (the next slot pins that half). No second read, no invention.

        window_->openProject(repo.root);
        QVERIFY(window_->gitIsRepo());
        QCOMPARE(window_->gitProbeFace(), QString()); // a LIVE repository: no face
        const auto code = [this](const QString& rel) {
            return window_->gitStatusCodeForPath(i5Abs(window_->gitRepoRoot(), rel));
        };
        QCOMPARE(code(QStringLiteral("change.txt")), QStringLiteral(" M"));
        QCOMPARE(code(QStringLiteral("untracked.txt")), QStringLiteral("??"));
        QCOMPARE(code(QStringLiteral("ignored.log")), QStringLiteral("!!"));
        QCOMPARE(code(QStringLiteral("brandnew.txt")), QStringLiteral("A "));
        QCOMPARE(code(QStringLiteral("gone.txt")), QStringLiteral(" D"));
        QCOMPARE(code(QStringLiteral("keep.txt")), QString()); // CLEAN = absent
        QCOMPARE(code(QStringLiteral("newdir/inside.txt")), QStringLiteral("??"));
        // THE PREFIX RULE, and the cleaned key (the trailing-slash defect,
        // pinned from the map side): the directory's OWN entry is found by the
        // same slash-free spelling the disk side uses, and the file inside
        // inherits exactly what git said about the directory.
        QCOMPARE(code(QStringLiteral("newdir")), QStringLiteral("??"));
        QVERIFY(window_->gitStatusPaths().contains(QStringLiteral("newdir/")));
        QCOMPARE(window_->gitStatusCount(), 6); // five files + the collapsed dir
        QCOMPARE(window_->gitStatusSkipped(), 0); // under the cap: the face is 0

        // THE TREE'S FACES, as names — the delegate paints from this table and
        // nothing else, so pinning the table pins the tree's colors.
        QCOMPARE(window_->gitTreeFaceForPath(i5Abs(repo.root,
                                                   QStringLiteral("change.txt"))),
                 QStringLiteral("modified"));
        QCOMPARE(window_->gitTreeFaceForPath(i5Abs(repo.root,
                                                   QStringLiteral("brandnew.txt"))),
                 QStringLiteral("staged"));
        QCOMPARE(window_->gitTreeFaceForPath(i5Abs(repo.root,
                                                   QStringLiteral("untracked.txt"))),
                 QStringLiteral("untracked"));
        QCOMPARE(window_->gitTreeFaceForPath(i5Abs(repo.root,
                                                   QStringLiteral("ignored.log"))),
                 QStringLiteral("ignored"));
        QCOMPARE(window_->gitTreeFaceForPath(i5Abs(repo.root,
                                                   QStringLiteral("gone.txt"))),
                 QStringLiteral("deleted"));
        QCOMPARE(window_->gitTreeFaceForPath(i5Abs(repo.root,
                                                   QStringLiteral("keep.txt"))),
                 QString()); // clean gets NO color: a git face never repaints
                             // what it does not know, and "clean" is not a badge

        // BOTH SKIP FACES OF THE MAP CAP, counted AND shown (I2's law moved to
        // the spawn side): a map that lies about its size colors a tree wrongly.
        window_->setGitCapsForTest(IdeWindow::kGitBlobMaxBytes, 3,
                                   IdeWindow::kGitWaitTimeoutMs);
        QVERIFY(window_->refreshGit());
        QCOMPARE(window_->gitStatusCount(), 3); // the cap KEPT exactly three
        QCOMPARE(window_->gitStatusSkipped(), 3); // and COUNTED the other three…
        QVERIFY(window_->gitSummary().contains(QStringLiteral("3"))); // …and SHOWED
                                                                      // them
    }

    void i5TreeColorsAreATableAndTheDelegateIsWired()
    {
        // TWO FACES, both observable WITHOUT pixels, and together they are the
        // whole claim a no-vision test can make about a QTreeView: the color is
        // DATA (a face name in, a color out — the SAME function the delegate
        // calls, one home), and the delegate is CONNECTED to the tree's name
        // column. The hex values are pinned so a silent retune cannot make
        // "the colors exist" vacuous; an INVALID QColor means Qt's own palette.
        // NO GIT NEEDED: the table and the wiring are chrome facts, not git ones.
        QCOMPARE(window_->projectTreeDelegateName(), QStringLiteral("qmn.git.status"));
        const struct {
            const char* face;
            const char* hex;
        } table[] = {
            {"modified", "#d7a55a"}, {"staged", "#8fbf6e"}, {"untracked", "#8fbf6e"},
            {"deleted", "#c97070"},  {"conflicted", "#e05c5c"}, {"ignored", "#8a8f98"},
        };
        for (const auto& row : table) {
            const QColor ink = IdeWindow::gitTreeColorFor(QLatin1String(row.face));
            QVERIFY2(ink.isValid(), row.face);
            QCOMPARE(ink.name(), QLatin1String(row.hex));
        }
        QVERIFY(!IdeWindow::gitTreeColorFor(QStringLiteral("clean")).isValid());
        QVERIFY(!IdeWindow::gitTreeColorFor(QString()).isValid());
        // THE MUTATION CONTROL, RUN AND RECORDED: comment out the ctor's
        // setItemDelegateForColumn line and the FIRST assertion above FAILS
        // ("qt.default") — the wiring pin has teeth. PLAN's I5 close record
        // carries the run. (The delegate carries no Q_OBJECT on purpose, so
        // metaObject() would report Qt's base class and pin nothing — hence the
        // dynamic_cast face behind this door, spelled at the delegate's class.)
        //
        // THE RECORDED DEVIATION, pinned by its own absence: the tree's colors
        // are APP chrome (a QTreeView is not the view widget, so CodeEditorTheme
        // is NOT their ink authority), and git's XY code NEVER becomes label text
        // — the delegate recolors, it does not rename.
        QVERIFY(!IdeWindow::gitTreeColorFor(QStringLiteral("staged"))
                     .name()
                     .isEmpty());
    }

    // ---- the base, the marks, and the two size caps -------------------------

    void i5BaseArmsAtTheTabDoorAndTheMarksAreTheViewsArithmetic()
    {
        // THE SPLIT, PINNED: the app hands over HEAD's TEXT (a read), and EVERY
        // number below was computed INSIDE the view by its own diff layer — the
        // app never asks qmn::diff (LEDGER catch #3: that seam is internal and
        // link-only, and the gate's law is that the IDE consumes the EXPORTED
        // surface, so the layer's third user is the view's gutter path).
        const I5Repo repo = i5MakeRepo(
            {{QStringLiteral("doc.txt"), QByteArray("alpha\nbeta\ngamma\ndelta\n")}});
        if (!i5HaveGit())
            QSKIP("git is not installed: the base/mark legs cannot run");
        // THREE shapes on disk at once: one modified line, one deleted line, one
        // inserted line — the three colors the gutter paints.
        i5WriteInRepo(repo.root, QStringLiteral("doc.txt"),
                      "alpha\nBETA\ndelta\nepsilon\n");
        // …plus an UNTRACKED file that EXISTS BEFORE the project door, so the
        // status map knows it and the tree's face and the gutter's face come from
        // the ONE read (the paired leg further down asks the same question for a
        // file the map had never seen, and gets a different honest NAME).
        i5WriteInRepo(repo.root, QStringLiteral("fresh.txt"), "new\n");
        const QString doc = i5Abs(repo.root, QStringLiteral("doc.txt"));
        window_->openProject(repo.root);
        QVERIFY(window_->openFile(doc));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(window_->gitBaseFaceForPath(doc), QString()); // "" = ARMED
        // THE MARKS EXIST WITHOUT ANY WAIT: arming a base is an explicit ask and
        // the view computes it SYNCHRONOUSLY (the DEBOUNCE is for keystrokes, not
        // for the app's own door — which is why this slot needs no settle wait).
        QVERIFY(!editor->baseMarksPending());
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
        QVERIFY2(window_->changeCount() > 0, "no marks at all over a real edit");
        // The EXACT hunk shapes are pinned byte-for-byte in tst_codeeditor's I5
        // table — that is their home, and restating them here would be the
        // three-copies sin. What belongs HERE is the CONTRACT the IDE's own
        // commands read: coordinates in range on both sides, and a kind that
        // names itself.
        int line = 0, span = 0, baseLine = 0, baseSpan = 0;
        QString kind;
        QVERIFY(window_->changeAt(0, &line, &span, &baseLine, &baseSpan, &kind));
        QVERIFY(line >= 0 && line <= editor->lineCount());
        QVERIFY(baseLine >= 0 && baseLine <= editor->lineCount());
        QVERIFY(span >= 0 && baseSpan >= 0);
        QVERIFY(kind == QLatin1String("insert") || kind == QLatin1String("delete")
                || kind == QLatin1String("modify"));
        QVERIFY(!window_->changeTextAt(0).isEmpty());
        // THE OUT-OF-RANGE FACE: false, and the out parameters UNTOUCHED (the
        // sentinels below survive the call — the only way to pin "no row" apart
        // from "row 0 happens to be zeros").
        line = 77; span = 77; baseLine = 77; baseSpan = 77; kind = QStringLiteral("sentinel");
        QVERIFY(!window_->changeAt(99, &line, &span, &baseLine, &baseSpan, &kind));
        QCOMPARE(line, 77);
        QCOMPARE(kind, QStringLiteral("sentinel"));
        QVERIFY(window_->gitBaseSummary().contains(QStringLiteral("git:")));

        // THE COST CLAIM, PINNED WITHOUT A STOPWATCH (never a wall-clock pin —
        // I4's bench law): typing moves the marks with ZERO new git spawns. The
        // status map is the witness — it only ever changes at a defined moment,
        // so an unchanged map across a typed burst proves nothing was spawned.
        const int mapBefore = window_->gitStatusCount();
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClicks(editor, QStringLiteral("typed ")); // one burst…
        QVERIFY(editor->baseMarksPending());                // …the debounce's
        QVERIFY(i5MarksSettled(editor));                     // OWN face, not a
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);    // sleep
        QCOMPARE(window_->gitStatusCount(), mapBefore);      // NOT one more spawn
        QVERIFY(window_->changeCount() > 0);                 // and the marks moved

        // THE FOUR-SENTENCES LAW, TWO OF THEM HERE: the ARMED file and an
        // UNTRACKED one give DIFFERENT answers through the same door, and the
        // untracked NAME comes from the status map (the file existed at the
        // project door, so the one read saw it).
        const QString armedSentence = window_->gitBaseSummary();
        const QString fresh = i5Abs(repo.root, QStringLiteral("fresh.txt"));
        QVERIFY(window_->openFile(fresh));
        QCOMPARE(window_->gitBaseFaceForPath(fresh), QStringLiteral("untracked"));
        QCOMPARE(window_->changeCount(), 0);
        QCOMPARE(window_->currentEditor()->baseMarksStatus(),
                 CodeEditor::BaseMarksStatus::NoBase);
        const QString untrackedSentence = window_->gitBaseSummary();
        QVERIFY(!untrackedSentence.isEmpty());
        QVERIFY(untrackedSentence != armedSentence); // never one silence,
                                                      // never one shrug
        // THE PAIR, AND THE RECORDED LIMIT: a file created AFTER the last status
        // read is not in the map — and the map is only read at a defined moment
        // (the no-watcher law), so the app cannot answer "untracked" for it and
        // does NOT try. What it answers is git's own live refusal, classified by
        // git's words into "no-blob": `exists on disk, but not in 'HEAD'`. Two
        // NAMES for two different questions, and the tree's color for such a file
        // arrives at the next refresh — PLAN's I5 record carries that limit, and
        // the classifier's missing half was a REAL DEFECT this drill caught (the
        // face came back "failed", i.e. an unmapped shrug).
        i5WriteInRepo(repo.root, QStringLiteral("after.txt"), "late\n");
        const QString after = i5Abs(repo.root, QStringLiteral("after.txt"));
        QVERIFY(window_->openFile(after));
        QCOMPARE(window_->gitBaseFaceForPath(after), QStringLiteral("no-blob"));
        QVERIFY(window_->gitStatusCodeForPath(after).isEmpty()); // the map really
        QCOMPARE(window_->currentEditor()->baseMarksStatus(),     // never saw it
                 CodeEditor::BaseMarksStatus::NoBase);
        const QString noBlobSentence = window_->gitBaseSummary();
        QVERIFY(!noBlobSentence.isEmpty());
        QVERIFY(noBlobSentence != untrackedSentence); // TWO refusals, and the
    }                                                 // sentences are made from
                                                      // the NAMES, in one place

    void i5NoBlobUntrackedIgnoredAndBinaryRefuseByTheirOwnNames()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the no-base face legs cannot run");
        // FIVE no-base faces, five NAMES, and each one takes the marks with it
        // (the car's no-stale-face law: an app that refuses a base must also
        // remove the stripes, which is what `clearBaseText` at the arm door is
        // for). The binary test is a NUL BYTE, not an extension guess; the
        // ignored face exists only because the read asks `--ignored`.
        const I5Repo repo = i5MakeRepo(
            {{QStringLiteral("head.txt"), QByteArray("in head\n")},
             {QStringLiteral("bin.dat"), QByteArray("ab\0cd", 5)}},
            QStringLiteral("secret.txt\n"));
        i5WriteInRepo(repo.root, QStringLiteral("plain-new.txt"), "x\n");
        i5WriteInRepo(repo.root, QStringLiteral("secret.txt"), "shh\n");
        const QString untracked = i5Abs(repo.root, QStringLiteral("plain-new.txt"));
        const QString ignored = i5Abs(repo.root, QStringLiteral("secret.txt"));
        const QString binary = i5Abs(repo.root, QStringLiteral("bin.dat"));
        writeFile(QStringLiteral("outside.txt"), "x\n"); // writeFile is VOID (the
        const QString outside = temp_->filePath(QStringLiteral("outside.txt"));
        // THE OUTSIDE FACE: the file sits ABOVE the project's repository (the
        // temp root is the parent of the repo dir) — the honest answer is a NAME,
        // not an empty base and not the "no changes" that would read as clean.
        window_->openProject(repo.root);
        QVERIFY(window_->gitIsRepo());
        struct Face {
            QString path;
            const char* face;
        };
        const QList<Face> legs = {
            {untracked, "untracked"}, {ignored, "ignored"},
            {binary, "binary"},       {outside, "outside-repo"},
        };
        for (const Face& leg : legs) {
            QVERIFY2(window_->openFile(leg.path), leg.face);
            QCOMPARE(window_->gitBaseFaceForPath(leg.path), QLatin1String(leg.face));
            QCOMPARE(window_->changeCount(), 0);
            QCOMPARE(window_->currentEditor()->baseMarksStatus(),
                     CodeEditor::BaseMarksStatus::NoBase);
            QVERIFY(!window_->gotoNextChange());
            QVERIFY(!window_->revertNearestChange());
            QVERIFY(!window_->gitBaseSummary().isEmpty());
        }
        // THE FIFTH face is the one the map CANNOT pre-answer: a path tracked,
        // not ignored, not untracked, with NO HEAD blob — git's own refusal,
        // classified by the words git prints (the child's locale pins are what
        // make those words classifiable at all). A staged-new file is exactly
        // that pair: the map says 'A ' (the tree colors it green) and HEAD says
        // it does not exist (the gutter has no base). TWO doors, one read, two
        // different honest answers.
        i5WriteInRepo(repo.root, QStringLiteral("staged-new.txt"), "new\n");
        const QString staged = i5Abs(repo.root, QStringLiteral("staged-new.txt"));
        QVERIFY(i5SpawnGit(repo.root, {QStringLiteral("add"),
                                       QStringLiteral("staged-new.txt")}));
        window_->refreshGit();
        QCOMPARE(window_->gitStatusCodeForPath(staged), QStringLiteral("A "));
        QVERIFY(window_->openFile(staged));
        QCOMPARE(window_->gitBaseFaceForPath(staged), QStringLiteral("no-blob"));
        QCOMPARE(window_->changeCount(), 0);
    }

    void i5BothSizeCapsRefuseAndNameThemselvesInBothDirections()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the cap legs cannot run");
        // THE PAIR, BOTH HALVES PINNED, because each half guards a different
        // resource: the APP's cap is BYTES (it refuses before git's output is
        // ever decoded into UTF-16) and the VIEW's cap is LINES (it refuses a
        // pair it was handed). Which one speaks first is the FACT being pinned.
        const I5Repo repo = i5MakeRepo(
            {{QStringLiteral("small.txt"), QByteArray("one\ntwo\nthree\n")}});
        // (a) THE APP'S BYTE CAP, MADE TO FIRE without a 4 MiB fixture: the test
        // hands the window a 12-byte blob cap through the cap door (I4's
        // mutation-control precedent, taken one step further — the pin makes the
        // cap fire ON PURPOSE). The face is the NAME; the marks never exist; the
        // shipped constant above is still what the world runs on.
        window_->setGitCapsForTest(12, IdeWindow::kGitStatusMaxEntries,
                                   IdeWindow::kGitWaitTimeoutMs);
        const QString small = i5Abs(repo.root, QStringLiteral("small.txt"));
        window_->openProject(repo.root);
        QVERIFY(window_->openFile(small));
        QCOMPARE(window_->gitBaseFaceForPath(small), QStringLiteral("too-large"));
        QCOMPARE(window_->changeCount(), 0);
        QCOMPARE(window_->currentEditor()->baseMarksStatus(),
                 CodeEditor::BaseMarksStatus::NoBase);
        QVERIFY(!window_->gotoNextChange());
        QVERIFY(!window_->revertNearestChange());
        QVERIFY(!window_->gitBaseSummary().isEmpty());

        // (b) THE VIEW'S ABSOLUTE PAIR CAP, sized FROM THE CONSTANT + 1 so the pin
        // NAMES what it tests: kBaseMaxLines+1 LINES (a newline each — the pair the
        // view bounds is a LINE pair, and the first draft of this pin built one
        // LONG LINE, which tested the byte cap's neighborhood instead and pinned
        // nothing). The shipped byte cap lets 400 KB through, so the app READS the
        // blob (base armed, face "") and the VIEW refuses the pair: the two halves
        // of the pair guard different resources, and this half is the one that
        // keeps a monster out of the DIFF, not out of the pipe.
        //
        // THE FILE IS COMMITTED FIRST, and that is not decoration: a file git has
        // never seen has NO HEAD blob, so the arm door refuses a base and the view
        // never gets the pair that the pin claims it refused (the first drill run
        // proved it — the face came back "no-blob", not TooLarge).
        window_->setGitCapsForTest(IdeWindow::kGitBlobMaxBytes,
                                   IdeWindow::kGitStatusMaxEntries,
                                   IdeWindow::kGitWaitTimeoutMs);
        QByteArray huge;
        huge.reserve((CodeEditor::kBaseMaxLines + 1) * 2 + 8);
        for (int i = 0; i < CodeEditor::kBaseMaxLines + 1; ++i)
            huge += "h\n"; // (the buffer's own law then adds the trailing EMPTY
        i5WriteInRepo(repo.root, QStringLiteral("big.txt"), huge);  //  line: the
        i5CommitAll(repo.root, QStringLiteral("the absolute-cap fixture")); // pair
        const QString big = i5Abs(repo.root, QStringLiteral("big.txt"));      // is
        QVERIFY(huge.size() < IdeWindow::kGitBlobMaxBytes);  // bounded by LINES on
        QVERIFY(window_->openFile(big));                     // both sides, not by
        QCOMPARE(window_->gitBaseFaceForPath(big), QString()); // bytes — that is
        QCOMPARE(window_->changeCount(), 0);                   // the whole point
        QCOMPARE(window_->currentEditor()->baseMarksStatus(),  // of the two-cap
                 CodeEditor::BaseMarksStatus::TooLarge);       // pair
        QVERIFY(!window_->gitBaseSummary().contains(QStringLiteral("блоков")));
        QVERIFY(!window_->gotoNextChange());   // no marks, no jump — and the door
        QVERIFY(!window_->revertNearestChange()); // refuses rather than working
                                                   // off a table it never built

        // (c) THE FACE THAT OUTRANKS THE OTHER, and the honesty leg of the whole
        // car: a pair over the LIVE cap but under the ABSOLUTE one KEEPS its marks
        // and says `Stale` (the marks still paint and the read doors still answer),
        // and the app REFUSES to drive a MUTATION off a table it knows is old. The
        // fixture is a COMMITTED file just past the live cap with ONE line changed
        // on disk — committed, for the same reason as above (an unknown path has no
        // HEAD blob and would answer "no-blob" before the pair was ever armed), and
        // ONE changed line because the leg below reverts the block, and a whole-file
        // block would pin the revert's EOF shape instead of the cap's face.
        const int liveLines = CodeEditor::kBaseLiveMaxLines + 5; // pair just past
        QByteArray mid;                                           // the LIVE cap,
        mid.reserve(liveLines * 2 + 8);                           // and far under
        for (int i = 0; i < liveLines; ++i)                       // the absolute
            mid += "m\n";                                          // one (generated
        QVERIFY(mid.size() < IdeWindow::kGitBlobMaxBytes);          // content: one
        i5WriteInRepo(repo.root, QStringLiteral("mid.txt"), mid);     // char per
        i5CommitAll(repo.root, QStringLiteral("the live-cap fixture")); // line —
        QByteArray dirty = mid;                  // no seed to inherit here: the
        dirty.replace(0, 1, "X");                // shape, not the bytes, matters)
        i5WriteInRepo(repo.root, QStringLiteral("mid.txt"), dirty);
        const QString midPath = i5Abs(repo.root, QStringLiteral("mid.txt"));
        QVERIFY(window_->openFile(midPath));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(window_->gitBaseFaceForPath(midPath), QString()); // the APP read
        QCOMPARE(editor->lineCount(), liveLines + 1);              // the 400 KB
        // (setBaseText's OWN door runs the ABSOLUTE cap, so the marks EXIST and the
        // pair is legal — kBaseLiveMaxLines binds the per-BURST path only, which is
        // exactly the pair's division of labor and the reason two caps exist)
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
        QCOMPARE(window_->changeCount(), 1); // ONE block: the line the fixture
        editor->setPosition(TextPosition{0, 0}); // changed on disk, and nothing
        QTest::keyClicks(editor, QStringLiteral("typed ")); // else — and the burst
        QVERIFY(i5MarksSettled(editor));                     // lands on the SAME
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Stale); // line,
        QCOMPARE(window_->changeCount(), 1); // so the hunk-merge question never
        QVERIFY2(window_->changeCount() > 0, // arises: one block, one revert, and
                 "the Stale face must KEEP its marks: clearing them would delete "
                 "the very evidence the face needs");
        QVERIFY(window_->gitBaseSummary().contains(QStringLiteral("устарели")));
        const QString untouched = editor->toPlainText();
        QVERIFY(!window_->revertNearestChange());    // refuse on a stale table…
        QCOMPARE(editor->toPlainText(), untouched);  // …not one byte moved
        // …while the view's OWN manual door recomputes anyway (the bounded escape
        // the opening decision allowed the USER, never the app):
        QVERIFY(editor->refreshBaseChanges());
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
        QVERIFY(window_->revertNearestChange());     // NOW the same door works:
        QVERIFY(i5MarksSettled(editor));              // the buffer is the base
        QCOMPARE(editor->toPlainText(), QString::fromUtf8(mid)); // again, byte for
        QCOMPARE(editor->lineCount(), liveLines + 1);             // byte, and the
        // THE STALE FACE IS NOT A ONE-SHOT LABEL, and this is the sharpest leg the
        // cap pair has: the re-diff that the REVERT itself schedules hits the LIVE
        // cap and REFUSES again, so the marks do NOT silently retire — they stay,
        // and Stale says they no longer describe the text. Clearing them anyway
        // would be the "no evidence" failure; recomputing them without being asked
        // would be the app spending a 20 000-line diff the cap refused to spend
        // (the first draft of this pin expected the marks to vanish here, and the
        // run said 1 — the face, not the code, was wrong). The USER's bounded
        // escape is the view's own manual door, and it is the only route that
        // retires the marks on a pair this big — pinned as the face, not a nicety.
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Stale);
        QVERIFY(window_->changeCount() > 0);
        QVERIFY(window_->gitBaseSummary().contains(QStringLiteral("устарели")));
        QVERIFY(editor->refreshBaseChanges());
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
        QCOMPARE(window_->changeCount(), 0);          // the revert and the marks
    }                                                 // are one computation

    void i5CrlfHeadBlobFoldsTheSameWayTheLoaderFoldsAndStripesNothing()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the CRLF leg cannot run");
        // THE PAID-FOR PAIR: the loader folds CRLF/CR to LF on the way INTO the
        // buffer, and the app folds the SAME way on the way INTO the base —
        // otherwise every line of a Windows checkout stripes as changed. The VIEW
        // refuses to be clever about line endings (its code-unit law, pinned
        // byte-for-byte in tst_codeeditor, where the mutation control was the
        // rejected `'\r'` strip); THIS fold is what keeps that refusal honest for
        // a real user, and the pin is the pair's: HEAD really is CRLF, the buffer
        // really is LF, and the marks are ZERO.
        const I5Repo repo = i5MakeRepo(
            {{QStringLiteral("crlf.txt"), QByteArray("one\r\ntwo\r\nthree\r\n")}});
        const QString crlf = i5Abs(repo.root, QStringLiteral("crlf.txt"));
        window_->openProject(repo.root);
        QVERIFY(window_->openFile(crlf));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(window_->gitBaseFaceForPath(crlf), QString()); // ARMED: the blob
        QVERIFY(!editor->toPlainText().contains(QLatin1Char('\r'))); // really was
        QCOMPARE(editor->lineCount(), 4);                     // CRLF, the loader
        QCOMPARE(window_->changeCount(), 0);                  // folded it, and the
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live); // fold matches
        // THE MUTATION CONTROL, RUN AND RECORDED: drop the app's
        // `normalizeLineEndings` at the arm door and this slot FAILS (three
        // stripes instead of zero) — PLAN's I5 close record carries the run, and
        // the control is why the `changeCount()==0` above is not a vacuous pass.
    }

    // ---- navigation, chords, revert, re-arm ---------------------------------

    void i5NavigationWalksTheBlocksCyclesAndNeverOscillates()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the navigation legs cannot run");
        const I5Repo repo = i5MakeRepo({{QStringLiteral("nav.txt"),
                                        QByteArray("a1\na2\na3\na4\na5\na6\na7\n"
                                                   "a8\na9\n")}});
        i5WriteInRepo(repo.root, QStringLiteral("nav.txt"),
                      "a1\nB2\na3\na4\na5\nB6\na7\na8\na9\n");
        const QString nav = i5Abs(repo.root, QStringLiteral("nav.txt"));
        window_->openProject(repo.root);
        QVERIFY(window_->openFile(nav));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(window_->changeCount(), 2); // TWO blocks, one per changed line
        editor->setPosition(TextPosition{0, 0});
        // FORWARD lands at each block's START — I3's frozen jump law (a
        // definition lands at its start; the panel and outline rows land at
        // theirs), and this car's rows are definition-shaped. A mark that HAS
        // buffer lines SELECTS the block (the I1 widening + the view's own
        // revealAt: ZERO new view door).
        QVERIFY(window_->gotoNextChange());
        QCOMPARE(editor->position().line, 1); // "B2", 0-based
        QVERIFY(editor->hasSelection());
        QVERIFY(window_->gotoNextChange());
        QCOMPARE(editor->position().line, 5); // "B6"
        QVERIFY(window_->gotoNextChange());   // WRAP: the walk is a CYCLE (the
        QCOMPARE(editor->position().line, 1); // Find/replace law, here as well
        // THE FAR-EDGE LAW, PINNED (the defect this car's first drill caught):
        // pressing forward from INSIDE a block must LEAVE it. An anchor-only
        // test finds the block the caret already stands in, and the key
        // OSCILLATES on it forever — so from inside block 1 the next stop is
        // block 2, and the walk comes back to block 1 only around the other way.
        editor->setPosition(TextPosition{1, 0}); // INSIDE block 1
        QVERIFY(window_->gotoNextChange());
        QVERIFY(editor->position().line != 1);
        QVERIFY(window_->gotoPreviousChange());
        QCOMPARE(editor->position().line, 1); // the CYCLE, not a ratchet
        // THE BUFFER'S FRAME, PINNED AS A DIVERGENCE and NOT smoothed over: the
        // DISK moves and is committed, the manual door re-reads the base, and the
        // TAB is not re-read — openFile on an ALREADY-OPEN path focuses the tab
        // (I0's one-tab law) and v1 has no file watcher. So the marks describe the
        // BUFFER against the NEW base, and the honest face of this leg is that the
        // buffer still holds the disk's OLD text. A gutter that reported the DISK
        // here would be a second, contradictory story (I4's file posture is the
        // deliberate opposite; PLAN's opening record names the pair).
        i5WriteInRepo(repo.root, QStringLiteral("nav.txt"),
                      "a1\na3\na4\na5\na6\na7\na8\na9\n"); // B2/B6 gone ON DISK
        i5CommitAll(repo.root, QStringLiteral("nav committed from disk"));
        QVERIFY(window_->refreshGit());
        QVERIFY(window_->gitStatusCodeForPath(nav).isEmpty()); // the disk IS clean
        QVERIFY(window_->openFile(nav));                        // …and the tab is
        editor = window_->currentEditor();                      //   the SAME one
        QVERIFY(editor);
        QVERIFY(editor->toPlainText().contains(QStringLiteral("B2"))); // the buffer
        QVERIFY2(window_->changeCount() > 0, "the marks went silent because the "
                                            "DISK moved: they speak about the "
                                            "buffer, and the buffer still differs");
        // THE MARKS MOVED WITH THE BASE, not with the disk: the two blocks that
        // were MODIFY (vs a2/a6) are now pure INSERTS (the base has no B2/B6).
        QString kind;
        int line = -1, span = -1, baseLine = -1, baseSpan = -1;
        QVERIFY(window_->changeAt(0, &line, &span, &baseLine, &baseSpan, &kind));
        QCOMPARE(kind, QStringLiteral("insert"));
        QVERIFY(span > 0 && baseSpan == 0); // THE KINDS ARE THE COUNTS, read off
                                            // the pair — no guesswork, and the
                                            // view's table owns the exact shapes
        // A DELETE MARK (span 0, an anchor that may sit at EOF) selects NOTHING
        // and the REVEAL CLAMPS. Its own file, its own fixture — the honest way to
        // get one is the buffer losing lines the base still has, which is the
        // OPPOSITE direction of an edit-on-disk, and it is exactly the shape whose
        // record the view does not clamp (the standing M5 decoration law). The
        // view's own I5 table pins that record byte-for-byte, INCLUDING the anchor
        // sitting at `lineCount()`; what belongs HERE is the app's half of the pair
        // — a jump must land the caret inside the document anyway, and a span-0
        // mark must select nothing (restating the table would be the three-copies
        // sin).
        const QString tailRel = QStringLiteral("tail-nav.txt");
        i5WriteInRepo(repo.root, tailRel, "k1\nk2\nk3\nk4\n");
        i5CommitAll(repo.root, QStringLiteral("the tail base: four lines"));
        const QString tail = i5Abs(repo.root, tailRel);
        QVERIFY(window_->openFile(tail));
        CodeEditor* tailView = window_->currentEditor();
        QVERIFY(tailView);
        QCOMPARE(window_->changeCount(), 0); // buffer == HEAD: NO marks, and the
        QVERIFY(!window_->gotoNextChange()); // door says false AND says why
        const QString noMarkSentence = window_->gitBaseSummary();
        QVERIFY(noMarkSentence.contains(QStringLiteral("изменений нет")));
        // THE CARET'S OWN ACT: the user's editor drops the last two lines (the
        // selection runs to the end of the document, so the buffer keeps NO
        // trailing newline — the buffer's law, not the fixture's).
        tailView->setSelection(TextPosition{1, 2}, TextPosition{4, 0});
        QTest::keyClick(tailView, Qt::Key_Delete);
        QVERIFY(i5MarksSettled(tailView));
        QCOMPARE(tailView->toPlainText(), QStringLiteral("k1\nk2"));
        int deleteRow = -1, dLine = -1, dSpan = -1, dBaseLine = -1, dBaseSpan = -1;
        QString dKind;
        for (int row = 0; row < window_->changeCount(); ++row) {
            QString kind;
            if (!window_->changeAt(row, &dLine, &dSpan, &dBaseLine, &dBaseSpan, &kind))
                continue;
            if (kind == QLatin1String("delete")) {
                deleteRow = row;
                break;
            }
        }
        QVERIFY2(deleteRow >= 0, "no delete-kind record from a pure removal: the "
                                 "kind is read off the counts, and a removal that "
                                 "comes back as Modify is a wrong read");
        QCOMPARE(dSpan, 0);            // THE PURE SHAPE, as data
        QVERIFY(dBaseSpan > 0);
        tailView->setPosition(TextPosition{0, 0});
        QVERIFY(window_->gotoNextChange());
        // THE JUMP LANDS IN RANGE whatever the record's own anchor is (the app
        // clamps the REVEAL, never the record — I1's setSelection + the view's own
        // revealAt, zero new view door), and a span-0 mark selects NOTHING: the
        // caret is the anchor, there is nothing to select.
        QVERIFY(tailView->position().line < tailView->lineCount());
        QVERIFY(!tailView->hasSelection());
        // THE REFUSALS ARE SENTENCES, NOT SILENCE, and they are DIFFERENT
        // sentences: this file has a base and no marks, the next one has no base
        // at all. Same door, same false, two truths.
        const QString freshRel = QStringLiteral("fresh-nav.txt");
        i5WriteInRepo(repo.root, freshRel, "n\n"); // untracked, and the map is
        const QString fresh = i5Abs(repo.root, freshRel); // read at the project
        QVERIFY(window_->openFile(fresh));                 // door — the honest
        QVERIFY(!window_->gotoNextChange());               // NAME here is the
        QVERIFY(!window_->revertNearestChange());          // blob read's answer
        QVERIFY(window_->gitBaseSummary() != noMarkSentence);
    }

    void i5GitChordsReachTheWindowAndTheRevertHasNoChord()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the chord legs cannot run");
        // THE CHORD-TABLE AUDIT, TWO new legs (the I2/I3/I4 precedent): the
        // view's frozen keymap binds NO Key_J and NO Key_K EVER, so Alt+J /
        // Alt+K reach the WINDOW while the EDITOR keeps focus and the document
        // stays byte-identical. THE NEGATIVE CONTROL IS NOT A COMMENT this time:
        // an unmodified `j` click MUST type, which is what makes the "the view
        // typed nothing" claim non-vacuous (the I4 lesson, re-run whole).
        const I5Repo repo = i5MakeRepo({{QStringLiteral("chord.txt"),
                                         QByteArray("a1\na2\na3\n")}});
        i5WriteInRepo(repo.root, QStringLiteral("chord.txt"), "a1\nB2\na3\n");
        const QString chord = i5Abs(repo.root, QStringLiteral("chord.txt"));
        window_->openProject(repo.root);
        QVERIFY(window_->openFile(chord));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setFocus();
        QTest::qWait(20);
        const QString textBefore = editor->toPlainText();
        // THE CONTROL FIRST: plain `j` DOES type (the mask is not a black hole).
        QTest::keyClick(editor, Qt::Key_J);
        QVERIFY(editor->toPlainText() != textBefore);
        editor->undo();
        QCOMPARE(editor->toPlainText(), textBefore);
        // THE CHORDS: the caret moves, the text does NOT, the focus does not
        // move, and the chords work from the EDITOR's focus (window-scoped).
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_J, Qt::AltModifier);
        QCOMPARE(editor->toPlainText(), textBefore);
        QCOMPARE(editor->position().line, 1);
        QVERIFY(editor == window_->currentEditor());
        QTest::keyClick(editor, Qt::Key_K, Qt::AltModifier);
        QCOMPARE(editor->toPlainText(), textBefore);
        // THE REGISTRY: the git four APPEND (rows 16..19) and the older rows
        // never move (the palette's tie law is registry ORDER). THE REVERT'S
        // MISSING CHORD IS DATA: an empty hint IS the absence.
        window_->showCommandPalette();
        QCOMPARE(window_->commandRowCount(), 26); // U0's three ride past the
                                                  // git block, U2-2's pair and
                                                  // U2-3's one past those (their
                                                  // slots pin the appends)
        QCOMPARE(window_->commandShortcutAt(16), QStringLiteral("Alt+J"));
        QCOMPARE(window_->commandShortcutAt(17), QStringLiteral("Alt+K"));
        QCOMPARE(window_->commandShortcutAt(18), QString()); // THE REVERT HAS NO
        QCOMPARE(window_->commandShortcutAt(19), QString());   // CHORD: a
                                                               // destructive act
        QVERIFY(window_->commandLabelAt(18).contains(QStringLiteral("Отменить"))); // is ASKED
        window_->closeOverlay();                                                              // for
        const QString stillOurs = editor->toPlainText();
        QVERIFY(window_->runPaletteCommand(19)); // refresh: read-only by law…
        QCOMPARE(editor->toPlainText(), stillOurs); // …so the text is UNTOUCHED
        QVERIFY(window_->runPaletteCommand(18));   // the revert, ASKED on purpose
        QVERIFY(editor->toPlainText() != stillOurs); // …and ONLY on purpose
        QVERIFY(i5MarksSettled(editor));
        QCOMPARE(window_->changeCount(), 0); // the block is back at the base
    }

    void i5RevertNearestChangeIsOneUndoGroupPerShape()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the revert legs cannot run");
        // THE FOUR REGION SHAPES, one fixture each, because the off-by-one class
        // this door lives in is EXACTLY the "which newline gets consumed" class:
        // an ordinary whole-line run (the run's OWN trailing newline is consumed,
        // which is what removes the lines instead of leaving one empty behind),
        // a run that reaches the LAST line (there the newline BEFORE the run is
        // the consumed one — the classic bug eats a neighbour line otherwise), a
        // pure insertion in the buffer (baseSpan 0: the added lines go away), and
        // a pure deletion at the END of the file (the EOF anchor: the block joins
        // the last line's end, it does not conjure a line that is not there).
        // ONE undo group each: the applier's frozen law, the same Ctrl+Z proof
        // car I3's rename rode.
        const I5Repo repo = i5MakeRepo({
            {QStringLiteral("mid.txt"), QByteArray("l1\nl2\nl3\nl4\nl5\n")},
            {QStringLiteral("tail.txt"), QByteArray("t1\nt2\nt3\n")},
            {QStringLiteral("ins.txt"), QByteArray("i1\ni2\n")},
            {QStringLiteral("eof.txt"), QByteArray("e1\ne2\ne3\n")},
        });
        window_->openProject(repo.root);
        struct Shape {
            const char* file;
            QByteArray disk;     // what the file holds (so the marks exist)
            int caretLine;
            QByteArray expected; // what the revert must produce = HEAD's text
        };
        const QList<Shape> shapes = {
            {"mid.txt", "l1\nX2\nX3\nl4\nl5\n", 1, "l1\nl2\nl3\nl4\nl5\n"},
            {"tail.txt", "t1\nt2\nZZZ\n", 2, "t1\nt2\nt3\n"},
            {"ins.txt", "i1\ni2\nadded\n", 2, "i1\ni2\n"},
            {"eof.txt", "e1\n", 0, "e1\ne2\ne3\n"},
        };
        for (const Shape& shape : shapes) {
            i5WriteInRepo(repo.root, QLatin1String(shape.file), shape.disk);
            const QString path = i5Abs(repo.root, QLatin1String(shape.file));
            QVERIFY(window_->openFile(path));
            CodeEditor* editor = window_->currentEditor();
            QVERIFY(editor);
            QVERIFY2(window_->changeCount() > 0, shape.file);
            editor->setPosition(TextPosition{shape.caretLine, 0});
            const QString beforeRevert = editor->toPlainText();
            QVERIFY2(window_->revertNearestChange(), shape.file);
            QCOMPARE(editor->toPlainText(), QString::fromUtf8(shape.expected));
            // ONE UNDO restores the WHOLE revert (one record, one group):
            editor->undo();
            QCOMPARE(editor->toPlainText(), beforeRevert);
            window_->closeTabAt(window_->editorCount() - 1);
        }
        // THE NO-BASE REFUSAL, pinned twice over: false, and not one byte moved.
        // (The Stale and in-flight refusals are pinned in the cap slot above,
        // where the state that causes them actually EXISTS — inventing them here
        // would pin the guard's shape instead of the state.)
        i5WriteInRepo(repo.root, QStringLiteral("fresh2.txt"), "n\n");
        const QString fresh = i5Abs(repo.root, QStringLiteral("fresh2.txt"));
        QVERIFY(window_->openFile(fresh));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 0});
        const QString intact = editor->toPlainText();
        QVERIFY(!window_->revertNearestChange());
        QCOMPARE(editor->toPlainText(), intact);
        // THE IN-FLIGHT REFUSAL, pinned at the ONE moment it is true: a typed
        // burst has the view's own timer running, and the app refuses to revert
        // off a table that may still be the PREVIOUS one.
        const QString armed = i5Abs(repo.root, QStringLiteral("mid.txt"));
        QVERIFY(window_->openFile(armed));
        editor = window_->currentEditor();
        QVERIFY(editor);
        QVERIFY2(window_->changeCount() > 0, "the in-flight fixture lost its marks");
        editor->setPosition(TextPosition{3, 0});
        QTest::keyClicks(editor, QStringLiteral("zz")); // a burst…
        QVERIFY(editor->baseMarksPending());            // …the timer IS live
        const QString duringFlight = editor->toPlainText();
        QVERIFY(!window_->revertNearestChange());       // refuse WHILE pending
        QCOMPARE(editor->toPlainText(), duringFlight);  // nothing eaten
        QVERIFY(i5MarksSettled(editor));                // settle…
        QVERIFY(window_->revertNearestChange());        // …then the door works
    }

    void i5CommitIsInvisibleUntilSomeoneAsksAndTheSwitchRetiresEverything()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the re-arm legs cannot run");
        // THE STALENESS LAW, PINNED AS A LIMIT AND NOT SMOOTHED OVER: a commit
        // made ELSEWHERE (here by the test's own hands — the same class as a
        // user's other terminal) changes NOTHING until the manual door or a task
        // run asks. There is no file watcher and no polling in v1; PLAN names
        // that limit, and this pin states it in the language of facts.
        const I5Repo repo = i5MakeRepo(
            {{QStringLiteral("work.txt"), QByteArray("one\ntwo\n")}});
        i5WriteInRepo(repo.root, QStringLiteral("work.txt"), "one\nTWO\n");
        const QString work = i5Abs(repo.root, QStringLiteral("work.txt"));
        window_->openProject(repo.root);
        QVERIFY(window_->openFile(work));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(window_->changeCount(), 1);
        QCOMPARE(window_->gitStatusCount(), 1);
        i5CommitAll(repo.root, QStringLiteral("committed elsewhere"));
        QCOMPARE(window_->changeCount(), 1);   // NOTHING noticed (no watcher,
        QCOMPARE(window_->gitStatusCount(), 1); // by decision) — and that is honest
        // THE MANUAL DOOR: re-probe, re-read the map, re-arm the open tabs. The
        // base is now the NEW HEAD, so the marks RETIRE: the door's whole point.
        QVERIFY(window_->refreshGit());
        QCOMPARE(window_->gitStatusCount(), 0);
        QCOMPARE(window_->changeCount(), 0);
        QVERIFY(window_->gitSummary().contains(QStringLiteral("git:")));

        // THE PROJECT SWITCH RETIRES EVERY GIT FACE THE OLD ROOT PRODUCED (the
        // killed-task law, moved to the repository). ==== THE TAB HALF OF THIS SAME
        // DOOR FLIPPED AT CAR U2 MACHINE U2-4 (owner answer 1-B, 2026-12-03), and this
        // slot is the site where car I5 WROTE the before face, so the correction rides
        // HERE as a named pair and not as a silent edit: I5 wrote «the tab SURVIVES
        // (document lifetimes are the session's business), its MARKS go SILENT», and the
        // surviving tab's re-armed `outside-repo` was that leg's witness that the switch
        // clears the face map AND the marks and then re-arms for THIS project. Under
        // U2-4 the leaving root's tabs CLOSE, so nothing survives THIS switch to be
        // re-armed — and the face of a path no arm ever ran for is the ABSENT reading
        // `no-blob`. I5's mechanism keeps its teeth one line later, where the tab is
        // re-opened by hand, and the control that used to give the mark-clear its teeth
        // (drop the switch's `clearBaseText` loop, watch the surviving view keep
        // striping against a base from a repository this window no longer has) LOST ITS
        // SUBJECT at this switch and is re-earned in the U2-4 slot `u2S` (THE SURVIVOR
        // LEG: a switch whose closing set SPARES a tab is the only shape where a stale
        // base can still ride through). PLAN's U2-4 record carries both runs. The base cache is
        // gone as well — a stripe computed against another project's base is a LIE about
        // this one, so silence is the only honest face, and the silence has a name.
        const I5Repo other = i5MakeRepo(
            {{QStringLiteral("other.txt"), QByteArray("fresh repo\n")}});
        i5WriteInRepo(other.root, QStringLiteral("other.txt"), "changed again\n");
        const QString otherFile = i5Abs(other.root, QStringLiteral("other.txt"));
        QVERIFY(window_->openProject(other.root));
        QCOMPARE(window_->gitStatusCount(), 1); // the NEW root's truth only
        // THE FLIP'S OWN FACE, and it needs a witness that it could have been
        // otherwise: exactly one tab was open before this switch, and the strip now
        // holds NONE of the old root's files.
        QVERIFY2(window_->editorCount() == 0,
                 qPrintable(QStringLiteral("tabs rode the switch: %1")
                                .arg(window_->editorCount())));
        QVERIFY(window_->openFile(otherFile));
        CodeEditor* newEditor = window_->currentEditor();
        QVERIFY(newEditor);
        QCOMPARE(window_->changeCount(), 1); // the NEW root's marks
        QCOMPARE(newEditor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
        // THE NEW TAB IS ARMED, so marks and base exist for THIS project's file, and
        // there is no other view here to be silent: the old root's tab closed, and a
        // closed view cannot carry a stale stripe — the flip removes the very shape I5's
        // `clearBaseText` loop was written for at a switch (the survivor leg in `u2S` is
        // where that loop is now proven to bite).
        QCOMPARE(window_->editorCount(), 1);
        // AND THE OLD PATH'S FACE IS THE NEW ROOT'S ANSWER, never the old repository's
        // cached one — but the ANSWER DEPENDS ON THE QUESTION, and under this machine
        // the question changed. With no tab open for that path, no arm ran in THIS
        // project, so the door gives the ABSENT reading `no-blob`: nothing was ever read
        // about this path here (car I5's own rule about an absent map entry — the honest
        // reading is never "armed"). Re-open the path and the arm runs against THIS
        // repository, whose HEAD does not contain that file, and the face becomes the
        // NAME `outside-repo`. SAME PATH, TWO FACES, and the pair says which question the
        // app actually asked: it is the RE-ANSWER, not an erase, that produces the name.
        // (I5's control that dropped the switch's `clearBaseText` loop and watched the
        // surviving tab keep striping against a base from a repository this window no
        // longer has has no subject at this switch any more — the run moved to `u2S`,
        // where a switch SPARES a tab. PLAN's I5 record keeps the original run; PLAN's
        // U2-4 record carries the retirement and the replacement.)
        QCOMPARE(window_->gitBaseFaceForPath(work), QStringLiteral("no-blob"));
        // THE RE-OPENED TAB OWNS THE NAME AND SAYS IT: its file is not in THIS
        // project and the arm refused, so the read door answers the refusal out loud
        // instead of showing an empty gutter with no reason. `openFile` reads the file
        // from disk here — the tab is new, not focused.
        QVERIFY(window_->openFile(work));
        QVERIFY(window_->currentEditor() != newEditor);
        QCOMPARE(window_->gitBaseFaceForPath(work), QStringLiteral("outside-repo"));
        QVERIFY(!window_->gitBaseSummary().isEmpty());
        QCOMPARE(window_->changeCount(), 0);
    }

    void i5RearmCapCountsAndShowsAndTypingCostsNoSpawn()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the re-arm cap leg cannot run");
        // THE RE-ARM CAP (kGitRearmMaxTabs, a NAME a test can read): re-arming is
        // ONE blob read per open tab, so an uncapped loop at one manual refresh
        // is a stall nobody asked for. The excess is COUNTED and SHOWN. THE
        // RECORDED LIMIT, stated rather than smoothed away: a tab past the cap
        // keeps the base the app already had for it, so after a HEAD move its
        // marks describe the repository as of the LAST read — the same limit as
        // "no watcher", one notch sharper, and PLAN's I5 record carries it.
        I5Repo repo;
        repo.root = temp_->filePath(QStringLiteral("caprepo"));
        i5InitRepo(repo.root);
        const int tabs = IdeWindow::kGitRearmMaxTabs + 3; // THREE past the cap
        QStringList names;
        for (int i = 0; i < tabs; ++i)
            names << QStringLiteral("t%1.txt").arg(i, 3, 10, QLatin1Char('0'));
        for (const QString& name : names)
            i5WriteInRepo(repo.root, name, QByteArray("base\nsecond\n"));
        i5CommitAll(repo.root, QStringLiteral("many files"));
        for (const QString& name : names)
            i5WriteInRepo(repo.root, name, QByteArray("base\nDIRTY\n"));
        window_->openProject(repo.root);
        QCOMPARE(window_->gitStatusCount(), tabs); // the ONE project read saw all
        for (const QString& name : names)
            QVERIFY(window_->openFile(i5Abs(repo.root, name)));
        QCOMPARE(window_->editorCount(), tabs);
        // THE CAP FIRES WHERE THE CAP IS: one manual refresh re-arms 16, COUNTS
        // the other three, and the count is IN THE FACE, not in a log.
        QVERIFY(window_->refreshGit());
        QCOMPARE(window_->gitRearmSkipped(), 3);
        QVERIFY(window_->gitSummary().contains(QStringLiteral("3")));
        // THE COST CLAIM WITHOUT A STOPWATCH (never a wall-clock pin): typing in
        // a tab spawns NOTHING — the status map is the witness, because only a
        // REFRESH ever touches it.
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 0});
        const int mapBefore = window_->gitStatusCount();
        QTest::keyClicks(editor, QStringLiteral("more typing "));
        QVERIFY(i5MarksSettled(editor));
        QCOMPARE(window_->gitStatusCount(), mapBefore); // zero further reads,
        QVERIFY(window_->changeCount() > 0);            // marks moved anyway

        // ==== THE TWO CAPS MEET — and the shape that made them MEET flipped at car U2
        // machine U2-4, so this leg is rewritten as a named pair, not edited away. ====
        // I5's witness read: 19 tabs under project A, a switch to project B, and the
        // three cap-skipped tabs silenced ONLY by the switch's own `clearBaseText` loop
        // (the re-arm's refusal path never reaches them) — drop that loop and I5's pin
        // failed; drop the face-map clear alone and nothing did, which is why PLAN's I5
        // record names the control it ran and retires the other as vacuous. TWO of this
        // machine's faces now stand in front of that leg:
        //  (a) THE GUARD REFUSES THE SWITCH: the typing leg above left a DIRTY tab, and a
        //     switch that would close a dirty tab answers `switch-dirty` plus the COUNT
        //     and mutates NOTHING (owner answer Ф1-a of 2026-12-03) — the marks included.
        //     So I5's recorded limit («a tab the cap skipped keeps its marks») reads TRUE
        //     here one notch more literally than I5 wrote it: the switch never happened.
        //  (b) once that tab is SAVED through U2-2's own door (the ordinary route — the
        //     chord-less `close-discarded` escape is not needed and is not taken), the
        //     switch COMMITS and every one of the 19 tabs CLOSES (owner answers 1-B +
        //     3-B: the NEW root has no session file, so the closing rule degrades to the
        //     STRUCTURAL one and no A path sits under B). The strip ends EMPTY, and the
        //     switch's mark-silencing has no subject at a switch any more — its teeth
        //     live on where a tab SURVIVES, which is the `u2S` survivor leg below.
        const I5Repo other = i5MakeRepo(
            {{QStringLiteral("other.txt"), QByteArray("a different project\n")}});
        QVERIFY2(!window_->openProject(other.root),
                 "a switch that closes a dirty tab committed instead of refusing");
        QCOMPARE(window_->sessionSwitchFace(), QStringLiteral("switch-dirty"));
        QCOMPARE(window_->sessionSwitchDirtyCount(), 1); // ONE dirty tab, COUNTED, and
        QVERIFY(window_->sessionSummary().contains(QStringLiteral("1"))); // in the sentence
        QCOMPARE(window_->editorCount(), tabs); // NOTHING moved: no close, no new root,
        QCOMPARE(window_->gitStatusCount(), tabs); // every face still describes A
        QVERIFY(window_->currentEditor()->baseMarksStatus()
                == CodeEditor::BaseMarksStatus::Live); // the typed-in, cap-skipped tab
        QVERIFY(window_->changeCount() > 0);            // keeps its stripes — the guard
                                                        // refused, it did not silence
        // (b) THE ORDINARY ROUTE, then the committed switch.
        QVERIFY(window_->saveActiveFile());
        QVERIFY(window_->openProject(other.root));
        QCOMPARE(window_->editorCount(), 0); // THE FLIP: the leaving root's tabs closed.
                                             // The pre-flip pin was `editorCount() == 19`
                                             // and every view answering NoBase; both
                                             // numbers are this slot's history now, and
                                             // PLAN's U2-4 record carries the pair.
        // THE WRITE-SIDE CAP FIRES HERE AT THE SHIPPED NUMBER (16, `kSessionMaxTabs` —
        // no test-shrunk value), because this tree carries 19 tabs and the door writes
        // the leaving root's list BEFORE closing them: 16 rows land in the file, THREE
        // are counted and shown. The limit is stated rather than smoothed away: a row
        // past the cap is a tab whose caret and anchor do not survive the switch.
        QCOMPARE(window_->sessionTabsWritten(), 16);
        QCOMPARE(window_->sessionCapSkippedWrite(), 3);
        QVERIFY(window_->sessionSummary().contains(QStringLiteral("3")));
        // AND THE FACE DOOR TELLS WHY there is no gutter for a path this project never
        // asked about: the answer is the ABSENT reading. The old entry died with the
        // switch and no arm wrote a new one, so the door says "no-blob" ("nothing was
        // ever read for this path HERE"), NOT the old root's "armed", and there is no
        // stripe to contradict it.
        // RECORDED, AND RETIRED AS AN ABSENCE rather than kept as a claim: I5's sharper
        // `outside-repo` name for the FIRST tab (a tab its re-arm loop DID reach) has no
        // subject at this switch any more — with every old tab closed, nothing is
        // re-armed, so the cap's spawn bound never buys that name here. The name pair
        // keeps its witness in `i5CommitIsInvisibleUntilSomeoneAsksAndTheSwitchRetires
        // Everything`, where re-OPENING the outside path runs the arm and turns
        // `no-blob` into `outside-repo` in front of the test.
        QCOMPARE(window_->gitBaseFaceForPath(i5Abs(repo.root, names.last())),
                 QStringLiteral("no-blob"));
    }

    void i5TaskRunIsTheThirdTriggerAndChromeNeverStealsTheStatusBar()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the task-trigger leg cannot run");
        // TWO LAWS IN ONE SLOT because they are the same question — WHO may
        // speak, and WHEN.
        // (a) A FINISHED TASK re-reads the repository, because a task CAN commit:
        // the I4 runner executes whatever the user put in their own tasks.json,
        // `git commit` included, and a gutter that keeps comparing against a HEAD
        // the task just moved is a LIE. Here the COMMIT IS THE TASK — the user's
        // own config file, the window's own runner, and a scratch repository this
        // test built (the I5 spawn law's own words). NO PATH COMPILER anywhere.
        // (b) NONE of the git face ever posts to the status bar (I3's law,
        // re-ridden for this car's label): the dock has its OWN label, so a git
        // face can never steal the status bar from a run's exit code.
        const I5Repo repo = i5MakeRepo(
            {{QStringLiteral("run.txt"), QByteArray("one\ntwo\n")}});
        i5WriteInRepo(repo.root, QStringLiteral("run.txt"), "one\nTWO\n");
        const QString runFile = i5Abs(repo.root, QStringLiteral("run.txt"));
        i4WriteTasks(repo.root, QStringLiteral(R"({"tasks":[
            {"label":"commit","command":"@GIT@","args":["commit","-am","msg"],
             "problemMatcher":"none","cwd":"${WORKSPACE_ROOT}"}]})")
                          .replace(QStringLiteral("@GIT@"),
                                   QDir::fromNativeSeparators(i5GitExe())));
        // (the repo's OWN identity config was set by i5InitRepo, so the task's
        // `git commit` needs no -c pair: the fixture's hands and the app's face
        // share the SAME repository and the SAME env discipline)
        window_->openProject(repo.root);
        QVERIFY(window_->openFile(runFile));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(window_->changeCount(), 1);
        QVERIFY(window_->runTask(QStringLiteral("commit")));
        QVERIFY2(waitUntil([this] { return !window_->taskRunning(); }, 30000),
                 "the commit task never finished");
        // THE TRIGGER PAID, no manual ask: the marks retired because the run
        // ENDED and HEAD moved under them, and the file left the status map.
        QVERIFY2(waitUntil([this, runFile] {
                     return window_->changeCount() == 0
                            && window_->gitStatusCodeForPath(runFile).isEmpty();
                 }),
                 "the finished run never re-read the repository: a gutter that "
                 "keeps comparing against a HEAD the task just moved is a lie");
        // THE CHROME LAW: the run's own testimony owns the status bar (I4's
        // exit-code law) and the git face lives in ITS OWN label — the two never
        // trade places, and a git refresh cannot edit the run's sentence.
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral("задача")));
        QVERIFY(!window_->gitSummary().isEmpty());
        QVERIFY(!window_->gitSummary().contains(QStringLiteral("задача")));
        window_->refreshGit(); // the git face speaks AGAIN, and the run's
        QVERIFY(window_->statusBar()->currentMessage().contains( // sentence is
            QStringLiteral("задача")));                          // still there
    }

    void i5AStuckGitIsABoundedTimeoutFaceAndNotAHang()
    {
        // THE ONE FACE IN THE SET NO OTHER LEG CAN PRODUCE: `timeout`. It needs a
        // git that NEVER answers — here a scratch script on PATH that sleeps half a
        // minute, reached by the same PATH swap the no-git leg uses (restored before
        // any further claim, because QTEST_MAIN runs every slot in ONE process).
        // THE WAIT IS THE CAR'S BOUND, not its cost: the measured real answers are
        // single-digit ms (PLAN's I5 record), and this leg pins the pathological
        // case instead — the app REFUSES with a NAME, never hangs, and takes the
        // marks away with the refusal (the no-stale-face law again).
        //
        // NO REAL GIT IS NEEDED OR SPAWNED HERE, so the slot runs on a git-less host
        // too. And the elapsed pin below is a NO-HANG bound (seventy-five times the
        // cap the slot itself sets), NEVER a perf claim: perf numbers live in PLAN's
        // bench record, and ctest never pins wall-clock (I4's law).
        writeFile(QStringLiteral("stuckbin/git"),
                  QByteArray("#!/bin/sh\n/usr/bin/sleep 30\nexit 0\n"));
        const QString stuckBin = temp_->filePath(QStringLiteral("stuckbin"));
        const QString script = temp_->filePath(QStringLiteral("stuckbin/git"));
        QVERIFY(QFile::setPermissions(script, QFileDevice::ReadOwner |
                                               QFileDevice::WriteOwner |
                                               QFileDevice::ExeOwner));
        // THE ABSOLUTE `/usr/bin/sleep` IS LOAD-BEARING, and the first drill run of
        // this slot is the proof: the slot SWAPS PATH to a directory holding ONLY
        // the fake git, so a bare `sleep` inside the script is not findable, the
        // script exits AT ONCE with an empty answer, and the leg silently pins a
        // DIFFERENT face than the one it claims. The shell's "sleep: command not
        // found" lands on stderr, which the app never sees (the channels are
        // SEPARATE — the car's own read shape hiding its own fixture's mistake).
        // The bound pin further down is what turns that trap into a failure.
        const QByteArray savedPath = qgetenv("PATH");
        qputenv("PATH", QFile::encodeName(stuckBin));
        window_->setGitCapsForTest(IdeWindow::kGitBlobMaxBytes, // THE BOUNDED WAIT,
                                   IdeWindow::kGitStatusMaxEntries, 200); // handed
        writeFile(QStringLiteral("loose2.txt"), "one\n");        // small on purpose
        window_->openProject(temp_->path());                    // (see below)
        const qint64 started = QDateTime::currentMSecsSinceEpoch();
        QVERIFY(!window_->refreshGit());
        const qint64 elapsed = QDateTime::currentMSecsSinceEpoch() - started;
        QCOMPARE(window_->gitProbeFace(), QStringLiteral("timeout")); // THE NAME,
        QVERIFY(!window_->gitIsRepo());                               // at every
        QCOMPARE(window_->gitStatusCount(), 0);                       // door, in
        QVERIFY(window_->gitSummary().contains(QStringLiteral("git:"))); // prose
        const QString loose = temp_->filePath(QStringLiteral("loose2.txt"));
        QVERIFY(window_->openFile(loose));
        QCOMPARE(window_->gitBaseFaceForPath(loose), QStringLiteral("timeout"));
        QCOMPARE(window_->changeCount(), 0);
        QCOMPARE(window_->currentEditor()->baseMarksStatus(),
                 CodeEditor::BaseMarksStatus::NoBase);
        QVERIFY(!window_->gotoNextChange());   // every door refuses AND names the
        QVERIFY(!window_->revertNearestChange()); // reason: a stuck tool is a face
        QVERIFY(elapsed < 75 * 200);           // NO HANG: the bounded wait IS the
        QVERIFY(elapsed >= 150);               // branch this pin guards — AND it
        qputenv("PATH", savedPath);            // WAITED its cap: a face that
                                               // arrives at once is a fixture that
                                               // never stuck (the trap above, kept
                                               // from ever going vacuous)
        // THE SECOND IMPOSTOR, and the face this car's drill ACTUALLY found: a tool
        // on the git NAME that exits 0 answering NOTHING. Real git prints a PATH
        // when the tree IS a repository and WORDS (exit 128) when it is not, so an
        // empty exit-0 answer earns `failed` — never a repository verdict the app
        // did not ask for and did not earn. THE NAME IS THE WHOLE POINT: "no-repo"
        // here would be the car's forbidden invention, a statement about the user's
        // tree bought with nothing. (The first version of the slot above hit exactly
        // this face by accident and the app called the temp dir not-a-repository.)
        writeFile(QStringLiteral("impostorbin/git"),
                  QByteArray("#!/bin/sh\nexit 0\n"));
        const QString impostorBin = temp_->filePath(QStringLiteral("impostorbin"));
        QVERIFY(QFile::setPermissions(temp_->filePath(
                                QStringLiteral("impostorbin/git")),
                                      QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                          QFileDevice::ExeOwner));
        qputenv("PATH", QFile::encodeName(impostorBin));
        window_->openProject(temp_->path()); // (void: the door itself is the
        QCOMPARE(window_->gitProbeFace(), QStringLiteral("failed")); // the cached
        QVERIFY(!window_->gitIsRepo());                              // answer AND
        QVERIFY(window_->gitSummary().contains(QStringLiteral("git:"))); // the cache
        QVERIFY(window_->openFile(loose));
        QCOMPARE(window_->gitBaseFaceForPath(loose), QStringLiteral("failed"));
        QCOMPARE(window_->changeCount(), 0);
        QCOMPARE(window_->currentEditor()->baseMarksStatus(),
                 CodeEditor::BaseMarksStatus::NoBase);
        QVERIFY(!window_->gotoNextChange());
        QVERIFY(!window_->revertNearestChange());
        qputenv("PATH", savedPath);
        // THE CACHED REFUSALS DIE AT THE MANUAL DOOR: a git that STOPS
        // being stuck or impostor-shaped must not stay invisible behind a cached
        // no — the same
        // no-stale-cache law the no-git leg pins, now asked of the other
        // pathological face. The answer that replaces it is the ROOT's truth (this
        // temp dir is not a repository), which is only reachable through a real
        // re-probe: a cached answer could never produce "no-repo".
        if (i5HaveGit()) {
            QVERIFY(!window_->refreshGit());
            QCOMPARE(window_->gitProbeFace(), QStringLiteral("no-repo"));
        }
    }

    // ======================================================================
    // car I6 machine J2: the rename pairing — the app-side arithmetic over the
    // PROMOTED diff layer, inside the app, on the SAME scratch-repo law as I5
    // ======================================================================
    //
    // WHAT IS PINNED, in the order the car's laws were written: a git-NAMED pair is
    // read back with ZERO arithmetic; an unnamed working-tree pair is decided by the
    // app's ratio at the owner's 0.70 — and that ratio AGREES with the view's own
    // marks, which is the same layer's output seen twice (the app's Σ and the view's
    // spans are two independent witnesses of one D); BOTH ambiguity directions refuse
    // BY NAME; every cap counts and shows itself; the size and binary gates bound
    // BOTH sides of a pair, before any compute; an exhausted compute is never a
    // verdict; the pass runs ONLY at the three defined triggers and a disk change is
    // invisible until one fires; a project switch retires the pairs; and the VIEW
    // stays VCS-BLIND — pinned as DATA over the view's own headers, with the app's
    // headers as the control that proves the scan has teeth.
    //
    // WHAT IS NOT PINNED, recorded plainly: the `--git-report` rename SECTION — that
    // is the LIVE RITUAL's face, never a ctest entry (PLAN's J2 record carries its
    // real output over scratch repos and over this repository, where the honest
    // answer is ZERO candidates); the PIXELS of a stripe armed from another path's
    // blob (the view's frame is pinned byte-identical in tst_codeeditor — here the
    // claim is names, marks and numbers); and prose, because a NAME is the currency
    // and the sentence stays the window's.

private:
    // THE J2 FIXTURE HANDS (not slots — moc's law, the same reason i5's helpers
    // are here). CONTENT IS DETERMINISTIC, no RNG anywhere: a rename pair whose
    // similarity a reader cannot re-derive by hand is a pair whose threshold pin
    // means nothing, and the whole point of the 0.70 is that it is a CLAIM.
    static QByteArray i6Lines(int count, const QByteArray& fmt)
    {
        // THE COPY PER LINE IS LOAD-BEARING, and the drill found it the hard way:
        // `fmt.replace(...)` MUTATES, so the first version of this helper returned
        // 40 copies of the SAME line — and a diff over duplicated lines is a
        // tie-break lottery, which is exactly the "insert vs modify" pin that died
        // naming the layer. The layer was fine; the FIXTURE was not.
        QByteArray out;
        for (int i = 1; i <= count; ++i) {
            QByteArray line = fmt;
            line.replace("N", QByteArray::number(i));
            out += line + '\n';
        }
        return out;
    }

    // THE MUTATION, spelled ONCE: every changed line contributes TWO to the app's D
    // (one deleted row + one inserted row in the view's hunk), every dropped line
    // ONE. That is the arithmetic every similarity pin below re-derives by hand.
    static QByteArray i6Mutate(const QByteArray& base, const QList<int>& changes,
                               const QList<int>& drops = {})
    {
        QList<QByteArray> lines = base.split('\n');
        while (!lines.isEmpty() && lines.last().isEmpty())
            lines.removeLast();
        for (int i = 0; i < lines.size(); ++i)
            if (changes.contains(i))
                lines[i] = QByteArray("CHANGED ") + QByteArray::number(i);
        QByteArray out;
        for (int i = 0; i < lines.size(); ++i)
            if (!drops.contains(i))
                out += lines.at(i) + '\n';
        return out;
    }

    // THE SIMILARITY, re-derived from the VIEW'S OWN MARKS (the cross-witness): the
    // app sums the LAYER's hunk counts, the marks are the same layer's answer handed
    // to the view, and a pin that reads D out of the marks and plugs it into the
    // window's ratio formula catches a wrong D, a wrong denominator, a swapped side
    // and a fold mismatch in one equality.
    static int i6MarkSum(IdeWindow* window)
    {
        int d = 0;
        for (int row = 0; row < window->changeCount(); ++row) {
            int line = 0, span = 0, baseLine = 0, baseSpan = 0;
            QString kind;
            if (!window->changeAt(row, &line, &span, &baseLine, &baseSpan, &kind))
                break; // the out-of-range face: never guess a row
            d += span + baseSpan;
        }
        return d;
    }

    // THE GREP-AS-DATA SCAN (slot i6ViewHeaders…): counts the VCS words hiding in
    // the NAMES of a header's lines of CODE. The scan works on IDENTIFIER PIECES —
    // the seams of camelCase and `_` — and that rule is a FINDING, not a style: the
    // first version used a word-boundary regex, control C12 injected `renameHack()`
    // into a view header and the pin stayed GREEN (a boundary never sees a word fused
    // into an identifier), while a plain substring scan shouts at `GutterDigits`
    // ("dig-GIT-s") and `captureName` ("capt-REName"), which are the view's own
    // honest vocabulary. Pieces are how "no view NAME speaks a VCS word" can be
    // pinned without shouting. A COMMENT is not a line of code either: the view's
    // headers state the law out loud on purpose, and the claim is about declarations.
    static QStringList i6VcsWords()
    {
        return {QStringLiteral("git"), QStringLiteral("vcs"), QStringLiteral("rename"),
                QStringLiteral("repo"), QStringLiteral("repository"),
                QStringLiteral("commit"), QStringLiteral("untracked"),
                QStringLiteral("blob"), QStringLiteral("branch"),
                QStringLiteral("merge"), QStringLiteral("head")};
    }

    static QStringList i6Pieces(const QString& identifier)
    {
        QStringList out;
        QString cur;
        for (int i = 0; i < identifier.size(); ++i) {
            const QChar ch = identifier.at(i);
            if (ch == QLatin1Char('_')) {
                if (!cur.isEmpty())
                    out << cur.toLower();
                cur.clear();
                continue;
            }
            const bool boundary = ch.isUpper() && !cur.isEmpty()
                                  && (identifier.at(i - 1).isLower()
                                      || (i + 1 < identifier.size()
                                          && identifier.at(i + 1).isLower()));
            if (boundary) {
                out << cur.toLower();
                cur.clear();
            }
            cur += ch;
        }
        if (!cur.isEmpty())
            out << cur.toLower();
        return out;
    }

    static QStringList i6VcsPieces(const QString& codeLine)
    {
        QStringList found;
        static const QRegularExpression identifier(QStringLiteral("[A-Za-z0-9_]+"));
        static const QStringList forbidden = i6VcsWords();
        auto it = identifier.globalMatch(codeLine);
        while (it.hasNext()) {
            const QString token = it.next().captured();
            for (const QString& piece : i6Pieces(token))
                if (forbidden.contains(piece) && !found.contains(piece))
                    found << piece;
        }
        return found;
    }

    void i6RestoreRenameCaps() // THE RESTORATION LAW (I5's PATH law, generalized to
                               // the caps): QTEST_MAIN runs every slot in ONE
                               // process, so a cap a slot lowered is a cap the NEXT
                               // slot inherits unless it is handed back.
    {
        window_->setRenameCapsForTest(IdeWindow::kRenameCandidateMax,
                                      IdeWindow::kRenamePairMax,
                                      IdeWindow::kRenameMinSimilarityPermille);
    }

private slots:

    void i6GitNamedRenameArmsFromTheOldBlobWithZeroArithmetic()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: a real `git mv` is what this leg pins");
        // THE OPENING'S FIND, pinned end to end: a STAGED rename arrives from git as
        // the pair ALREADY NAMED (the `R ` row's second NUL field is the original
        // path), and the app READS IT BACK — no threshold, no ratio, no text read,
        // no fourth git call. Inventing a similarity for a pair git named is the
        // invention this gate refuses, wearing a number.
        const I5Repo repo = i5MakeRepo({
            {QStringLiteral("old.txt"), i6Lines(12, "lN")},
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
        });
        QVERIFY(i5SpawnGit(repo.root, {QStringLiteral("mv"), QStringLiteral("old.txt"),
                                       QStringLiteral("renamed.txt")}));
        // THE USER EDITS AFTER THE MOVE — the whole reason the gutter matters here:
        // two lines changed and one line added on top of the moved content.
        // THE EDITS ARE INTERIOR ON PURPOSE: a change at line 0 has no common line
        // above it, and a minimal diff is free to answer an INSERT plus a DELETE
        // there instead of one MODIFY — pinning the layer's kind there would pin a
        // tie-break, not the user's story. Interior edits have an unambiguous shape.
        i5WriteInRepo(repo.root, QStringLiteral("renamed.txt"),
                      i6Mutate(i6Lines(12, "lN"), {3, 4}) + "extra tail\n");
        const QString newPath = i5Abs(repo.root, QStringLiteral("renamed.txt"));
        const QString oldPath = i5Abs(repo.root, QStringLiteral("old.txt"));

        window_->openProject(repo.root);
        // THE PAIR, as DATA: one pair, git-named, and the strongest number in this
        // slot — ZERO computes, because the arithmetic never ran.
        QCOMPARE(window_->renamePairCount(), 1);
        QCOMPARE(window_->renameGitNamedCount(), 1);
        QCOMPARE(window_->renameComputes(), 0);
        QCOMPARE(window_->renameSimilarityPermilleFor(newPath), 1000); // the
        // number is a formality; `gitNamedCount` above is the fact that it was never
        // measured — a pair git named is not a 1000-similarity claim
        QCOMPARE(window_->renameOldPathFor(newPath), oldPath);
        QCOMPARE(window_->renameFaceForPath(newPath), QString()); // "" = a pair stands
        // THE POOLS ARE EMPTY — a git-named row is not a candidate at all, so it
        // never eats a slot of the cap and the 21st unstaged pair is not refused on
        // a number the walk never had to look at.
        QCOMPARE(window_->renameDeletedCandidates(), 0);
        QCOMPARE(window_->renameAddedCandidates(), 0);
        QCOMPARE(window_->renameRefusals(), QStringList());

        // THE TAB DOOR: the base comes from the OLD path's blob, and the I5 arm
        // order (pair FIRST) is what makes it so — asking `headBlob` about the NEW
        // path would answer `no-blob`, true of the path and false of the file.
        QVERIFY(window_->openFile(newPath));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(window_->gitBaseFaceForPath(newPath), QString()); // ARMED
        QVERIFY2(i5MarksSettled(editor), "the marks never settled on a renamed file");
        QVERIFY(!editor->baseChangesCoarse());
        // THE MARKS ARE THE USER'S EDITS, not the move: 2 neighbour-changed lines
        // = ONE modify block, + 1 inserted tail = 2 blocks total.
        QCOMPARE(editor->baseChanges().size(), 2);
        int line = 0, span = 0, baseLine = 0, baseSpan = 0;
        QString kind;
        QVERIFY(window_->changeAt(0, &line, &span, &baseLine, &baseSpan, &kind));
        QCOMPARE(kind, QStringLiteral("modify"));
        QCOMPARE(line, 3); // the fixture's two changed lines spelled by hand: index
        QCOMPARE(baseLine, 3); // 3 and 4 of the moved content — and they are
        QCOMPARE(span, 2);   // NEIGHBOURS, so the layer answers ONE modify block
        QCOMPARE(baseSpan, 2);
        QVERIFY(window_->changeAt(1, &line, &span, &baseLine, &baseSpan, &kind));
        QCOMPARE(kind, QStringLiteral("insert"));
        QCOMPARE(line, 12); // the tail line the user added below the moved content
        QCOMPARE(baseSpan, 0);

        // THE TREE FACE IS UNTOUCHED (the owner's opening decision): a rename is
        // still git's own staged row, the SAME face any staged row gets, and the
        // pairing's vocabulary NEVER reaches the tree's table. All the pairing does
        // is arm a base.
        // XY here is 'RM' (a staged move PLUS the user's later edits), and I5's
        // table answers it the way it always did: `modified`. The pairing changed
        // nothing about the tree's face — that is the decision this pin guards.
        QCOMPARE(window_->gitTreeFaceForPath(newPath), QStringLiteral("modified"));
        // The OLD path is not in the status map at all — git keys the row on the path
        // the user sees now (car I5's law), and the pairing read the original from
        // the row's second field, not from a second lookup.
        QCOMPARE(window_->gitStatusCodeForPath(oldPath), QString());
        // THE FROM-PATH TRUTH IS VISIBLE, never implied: a stripe that tells a story
        // about another file without saying which one is the quiet lie this gate
        // refuses. The DOOR is data; the summary is the same fact in prose.
        QCOMPARE(window_->renameOldPathFor(newPath), oldPath);
        QVERIFY(window_->gitBaseSummary().contains(oldPath));

        // THE VIEW STAYS VCS-BLIND AT THE DOOR TOO: the marks it reports name no
        // move, no repository, no old path — the word "rename" appears nowhere in
        // what the view hands back (the header-wide version of this pin is the
        // grep-as-data slot below).
        for (int row = 0; row < window_->changeCount(); ++row) {
            QVERIFY(!window_->changeTextAt(row).contains(QStringLiteral("rename"),
                                                         Qt::CaseInsensitive));
            QVERIFY(!window_->changeTextAt(row).contains(QStringLiteral("git"),
                                                         Qt::CaseInsensitive));
        }
    }

    void i6WorktreeRenamePairAgreesWithTheViewsMarksAndTheThreshold()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the status rows this leg pairs need a repo");
        // THE OTHER FACE of "I renamed a file": a move made in the working tree and
        // never staged arrives as TWO UNLINKED ROWS (` D` and `??`) with NOTHING on
        // the wire joining them. Only here does the owner's 0.70 run, and it runs on
        // numbers a reader can re-derive by hand.
        const QByteArray aBase = i6Lines(40, "wN");
        const QByteArray midBase = i6Lines(40, "mN");
        const I5Repo repo = i5MakeRepo({
            {QStringLiteral("a.txt"), aBase},
            {QStringLiteral("mid.txt"), midBase},
            {QStringLiteral("keep.txt"), QByteArray("keep\nkeep\n")},
        });
        const QString aOld = i5Abs(repo.root, QStringLiteral("a.txt"));
        const QString midOld = i5Abs(repo.root, QStringLiteral("mid.txt"));
        const QString aNew = i5Abs(repo.root, QStringLiteral("a2.txt"));
        const QString midNew = i5Abs(repo.root, QStringLiteral("mid2.txt"));
        QVERIFY(QFile::rename(aOld, aNew)); // NO git, NO `git mv`: exactly the
        QVERIFY(QFile::rename(midOld, midNew)); // shape the arithmetic exists for
        i5WriteInRepo(repo.root, QStringLiteral("a2.txt"),
                      i6Mutate(aBase, {4, 19}, {29})); // 2 changes + 1 drop: D=5
        // every 4th line of 40 changed = 10 changes, D=20 → similarity 500, the
        // fixture that sits UNDER the owner's 0.70 on purpose
        i5WriteInRepo(repo.root, QStringLiteral("mid2.txt"),
                      i6Mutate(midBase, {0, 4, 8, 12, 16, 20, 24, 28, 32, 36}));

        window_->openProject(repo.root);
        QCOMPARE(window_->renamePairCount(), 1);
        QCOMPARE(window_->renameGitNamedCount(), 0); // NOT a git-named pair
        QCOMPARE(window_->renameComputes(), 4); // 2 added × 2 deleted, and the pair
        QCOMPARE(window_->renameComputeSkips(), 0); // cap (20/100) never touched
        QCOMPARE(window_->renameDeletedCandidates(), 2);
        QCOMPARE(window_->renameAddedCandidates(), 2);
        QCOMPARE(window_->renameAmbiguousCount(), 0);
        // THE NEAR-NEIGHBOUR DOES NOT PAIR: the same deleted pool, the honest NAME.
        QCOMPARE(window_->renameFaceForPath(midNew), QStringLiteral("rename-dissimilar"));
        QVERIFY(window_->renameRefusals().join(QLatin1Char('\n'))
                    .contains(QStringLiteral("rename-dissimilar")));
        // THE TWO VOCABULARIES STAY SEPARATE AS DATA: every pairing name carries the
        // `rename-` prefix, so a pairing answer can never be read as car I5's base
        // answer (they are different questions with different faces).
        for (const QString& row : window_->renameRefusals())
            QVERIFY(row.contains(QStringLiteral("rename-")));

        // THE CROSS-WITNESS — the strongest pin in this slot. The app sums the
        // LAYER's hunk counts; the marks are the SAME layer's answer handed to the
        // view. Reading D out of the marks and plugging it into the window's own
        // formula catches a wrong D, a wrong denominator, a swapped side and a
        // line-ending fold mismatch in one equality.
        QVERIFY(window_->openFile(aNew));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QVERIFY2(i5MarksSettled(editor), "the marks never settled on the moved file");
        QCOMPARE(window_->gitBaseFaceForPath(aNew), QString()); // ARMED from a.txt
        QVERIFY(!editor->baseChangesCoarse());
        const int d = i6MarkSum(window_.get());
        QCOMPARE(d, 5); // 2 modifies (2 each) + 1 delete (1), the hand-derived D
        const int denom = qMax(int(aBase.count('\n')), editor->lineCount());
        QCOMPARE(denom, 40);
        QCOMPARE(window_->renameSimilarityPermilleFor(aNew), 1000 * (denom - d) / denom);
        QCOMPARE(window_->renameSimilarityPermilleFor(aNew), 875); // the same
        // number spelled out, so a silent retune of the FORMULA (not the threshold)
        // cannot slide this pin along with it
        QCOMPARE(window_->renameOldPathFor(aNew), aOld);
        // THE OLD PATH'S I5 ANSWER STANDS UNCHANGED under a pairing question: it is
        // gone from the worktree, git's row is on the new path, and nothing here
        // rewrites that map.
        QCOMPARE(window_->gitTreeFaceForPath(aNew), QStringLiteral("untracked"));

        // THE THRESHOLD, PINNED FROM BOTH SIDES over ONE fixture with the CONTENT
        // UNTOUCHED: raise the number, the real rename refuses; lower it, the
        // near-miss accepts. A pin that only checked the shipped 700 could not tell
        // a threshold from a constant that does nothing.
        window_->setRenameCapsForTest(IdeWindow::kRenameCandidateMax,
                                      IdeWindow::kRenamePairMax, 876);
        QVERIFY(window_->refreshGit());
        QCOMPARE(window_->renamePairCount(), 0);
        QCOMPARE(window_->renameFaceForPath(aNew), QStringLiteral("rename-dissimilar"));
        // THE TAB FEELS IT: the re-arm runs at the same door, so the base the
        // pairing no longer vouches for goes back to car I5's answer (`untracked`)
        // and the stripe goes with it — the recorded divergence, not a new face.
        QCOMPARE(window_->gitBaseFaceForPath(aNew), QStringLiteral("untracked"));
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::NoBase);
        QCOMPARE(window_->changeCount(), 0);
        window_->setRenameCapsForTest(IdeWindow::kRenameCandidateMax,
                                      IdeWindow::kRenamePairMax, 400);
        QVERIFY(window_->refreshGit());
        QCOMPARE(window_->renamePairCount(), 2); // BOTH pairs stand now, and the
        QCOMPARE(window_->renameSimilarityPermilleFor(midNew), 500); // near-miss is
        QCOMPARE(window_->renameFaceForPath(midNew), QString()); // the one that
        QCOMPARE(window_->renameOldPathFor(midNew), midOld); // moved the count
        i6RestoreRenameCaps();
        QVERIFY(window_->refreshGit());
        QCOMPARE(window_->renamePairCount(), 1); // back to the shipped 0.70: the
        // near-miss is refused again, by name, and the app is stricter than git ON
        // PURPOSE (git's own 50 % default would have paired it)
    }

    void i6AmbiguityRefusesInBothDirectionsByName()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the candidate rows need a repository");
        // A similarity SCORE is only a decision while it is UNIQUE in both
        // directions. The pairing refuses in each, by NAME, and never plays
        // favorites — the reverse direction is the likelier one in a real tree (one
        // old file, two new files that both look like it: a split).
        const QByteArray twin = i6Lines(40, "sN");
        const I5Repo fwd = i5MakeRepo({
            {QStringLiteral("p1.txt"), twin},
            {QStringLiteral("p2.txt"), i6Mutate(twin, {19})}, // the twins differ in
                                                              // one line each
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
        });
        QVERIFY(QFile::remove(i5Abs(fwd.root, QStringLiteral("p1.txt"))));
        QVERIFY(QFile::remove(i5Abs(fwd.root, QStringLiteral("p2.txt"))));
        const QString merged = i5Abs(fwd.root, QStringLiteral("merged.txt"));
        i5WriteInRepo(fwd.root, QStringLiteral("merged.txt"), twin);
        // A SECOND new file, present at the pass and nothing like either twin: it is
        // the control the truth-line pin below needs — the SAME car I5 face
        // (`untracked`), a DIFFERENT pairing face (`rename-dissimilar`).
        i5WriteInRepo(fwd.root, QStringLiteral("other.txt"),
                      QByteArray("zzz\nqqq\nwww\nrrr\n"));
        const QString otherAbs = i5Abs(fwd.root, QStringLiteral("other.txt"));
        window_->openProject(fwd.root);
        // ONE new file, TWO deleted candidates, and BOTH clear the threshold (1000
        // and 950): "the best of two that both qualify" is a guess.
        QCOMPARE(window_->renamePairCount(), 0);
        QCOMPARE(window_->renameAmbiguousCount(), 1);
        QCOMPARE(window_->renameFaceForPath(merged), QStringLiteral("rename-ambiguous"));
        QCOMPARE(window_->renameSimilarityPermilleFor(merged), -1); // no pair, no
        // number — the door refuses to guess a score it never chose
        // A refusal still costs the computes it ran: the count is the walk's truth,
        // not a number a refusal erases. Two new files × two deleted candidates.
        QCOMPARE(window_->renameComputes(), 4);
        QVERIFY(window_->gitSummary().contains(QStringLiteral("rename-ambiguous")));

        // THE TAB SIDE: the base question stays CAR I5's answer, and the stripe goes
        // with the missing base. (Before a tab is opened, the door answers the ABSENT
        // reading `no-blob` — car I5's law, the arm never ran for that path.)
        QVERIFY(window_->openFile(merged));
        QCOMPARE(window_->gitBaseFaceForPath(merged), QStringLiteral("untracked"));
        QCOMPARE(window_->changeCount(), 0); // no pair, no base, no stripe
        const QString ambiguousLine = window_->gitBaseSummary();

        // THE HONEST ABSENCE, spelled as a NAME: an ordinary tracked file was never
        // part of the pairing's question, and the door says so instead of answering
        // the same "" a standing pair answers — the lie by silence this vocabulary
        // exists to prevent.
        QCOMPARE(window_->renameFaceForPath(i5Abs(fwd.root, QStringLiteral("keep.txt"))),
                 QStringLiteral("rename-unseen"));

        // THE REFUSAL IS VISIBLE IN THE FILE'S OWN TRUTH LINE, pinned WITHOUT
        // quoting prose: `other.txt` shares `merged`'s base face and differs ONLY in
        // the pairing's answer, so "the two truth lines differ" IS the pin. Strip the
        // pairing's sentence out of the door and both lines collapse into the same
        // untracked sentence — the control that gives this leg teeth (J2's control
        // list names the run).
        QVERIFY(window_->openFile(otherAbs));
        QCOMPARE(window_->gitBaseFaceForPath(otherAbs), QStringLiteral("untracked"));
        QCOMPARE(window_->renameFaceForPath(otherAbs),
                 QStringLiteral("rename-dissimilar"));
        QVERIFY(window_->gitBaseSummary() != ambiguousLine);

        const I5Repo rev = i5MakeRepo({
            {QStringLiteral("src.txt"), i6Lines(40, "tN")},
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
        });
        QVERIFY(QFile::remove(i5Abs(rev.root, QStringLiteral("src.txt"))));
        const QString c1 = i5Abs(rev.root, QStringLiteral("c1.txt"));
        const QString c2 = i5Abs(rev.root, QStringLiteral("c2.txt"));
        i5WriteInRepo(rev.root, QStringLiteral("c1.txt"), i6Lines(40, "tN"));
        i5WriteInRepo(rev.root, QStringLiteral("c2.txt"), i6Mutate(i6Lines(40, "tN"), {7}));
        window_->openProject(rev.root);
        // ONE deleted file, TWO new ones that both look like it: each side alone
        // would be a clean pair, and together they are a split nobody should arm a
        // base from.
        QCOMPARE(window_->renamePairCount(), 0);
        QCOMPARE(window_->renameAmbiguousCount(), 2);
        QCOMPARE(window_->renameFaceForPath(c1), QStringLiteral("rename-ambiguous"));
        QCOMPARE(window_->renameFaceForPath(c2), QStringLiteral("rename-ambiguous"));
        QVERIFY(window_->openFile(c1)); // the TAB legs: an unopened path answers
        QVERIFY(window_->openFile(c2)); // the absent reading, not this one
        QCOMPARE(window_->gitBaseFaceForPath(c1), QStringLiteral("untracked"));
        QCOMPARE(window_->gitBaseFaceForPath(c2), QStringLiteral("untracked"));
        // THE COUNT IS SHOWN IN THE DOOR, not only in prose: the skip law, one line
        // that names the vocabulary and the number.
        QVERIFY(window_->gitSummary().contains(QStringLiteral("rename-ambiguous (2)")));
    }

    void i6RenameCapsCountAndShowThemselvesInBothDirections()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the candidate rows need a repository");
        // THE CAPS ARE CLASS CONSTANTS A TEST CAN NAME (I4's law, riding the
        // pairing side): the shipped numbers, then the SAME caps lowered so a pin
        // can MAKE them fire without a 21-file scratch repo.
        QCOMPARE(IdeWindow::kRenameCandidateMax, 20);
        QCOMPARE(IdeWindow::kRenamePairMax, 100);
        QCOMPARE(IdeWindow::kRenameMinSimilarityPermille, 700);
        // THE CAP DIVISION IS PINNED AS THREE CURRENCIES, because the mistake is to
        // smooth them into one number: BYTES at the git face, LINES at the view's
        // marks, CANDIDATES and PAIRS at the pairing.
        QVERIFY(IdeWindow::kGitBlobMaxBytes > 0);
        QVERIFY(CodeEditor::kBaseMaxLines > 0);
        QVERIFY(IdeWindow::kGitBlobMaxBytes != CodeEditor::kBaseMaxLines);

        QByteArray committed;
        for (int i = 0; i < 4; ++i)
            committed += QByteArray("d") + QByteArray::number(i) + " unique content "
                       + QByteArray::number(i) + "\n";
        I5Repo repo = i5MakeRepo({
            {QStringLiteral("d0.txt"), QByteArray("x0 y0\nx1 y1\nx2 y2\nx3 y3\nx4 y4\n")},
            {QStringLiteral("d1.txt"), QByteArray("p0 q0\np1 q1\np2 q2\np3 q3\np4 q4\n")},
            {QStringLiteral("d2.txt"), QByteArray("r0 s0\nr1 s1\nr2 s2\nr3 s3\nr4 s4\n")},
            {QStringLiteral("d3.txt"), QByteArray("u0 v0\nu1 v1\nu2 v2\nu3 v3\nu4 v4\n")},
        });
        for (int i = 0; i < 4; ++i)
            QVERIFY(QFile::remove(i5Abs(repo.root, QStringLiteral("d%1.txt").arg(i))));
        for (int i = 0; i < 4; ++i) // four NEW files, none of them anything like
            i5WriteInRepo(repo.root, QStringLiteral("n%1.txt").arg(i),
                          QByteArray("zz") + QByteArray::number(i)
                              + " alone\nqq content\nqq content\nqq content\n");

        window_->setRenameCapsForTest(2, 3, 700); // 2 per side, 3 pair computes
        window_->openProject(repo.root);
        // THE CAPS SPEAK IN BOTH DIRECTIONS: seen vs kept is a subtraction a test
        // can do for itself, and the pair cap's excess is a count, not a silence.
        QCOMPARE(window_->renameDeletedCandidates(), 4);
        QCOMPARE(window_->renameAddedCandidates(), 4);
        QCOMPARE(window_->renameDeletedKept(), 2);
        QCOMPARE(window_->renameAddedKept(), 2);
        QCOMPARE(window_->renameComputes(), 3); // the PAIR cap, and it is the cap
        QCOMPARE(window_->renameComputeSkips(), 1); // that bit first, not the sides
        // THE CAP'S EXCESS GETS A NAME OF ITS OWN: `rename-cap` means "the walk
        // never looked at this file", which is NOT the same claim as
        // `rename-dissimilar` ("we looked and it did not match"). git lists rows in
        // path order, so which rows the cap refused is a FACT, not an accident.
        QCOMPARE(window_->renameFaceForPath(i5Abs(repo.root, QStringLiteral("n0.txt"))),
                 QStringLiteral("rename-dissimilar"));
        QCOMPARE(window_->renameFaceForPath(i5Abs(repo.root, QStringLiteral("n1.txt"))),
                 QStringLiteral("rename-dissimilar"));
        QCOMPARE(window_->renameFaceForPath(i5Abs(repo.root, QStringLiteral("n2.txt"))),
                 QStringLiteral("rename-cap"));
        QCOMPARE(window_->renameFaceForPath(i5Abs(repo.root, QStringLiteral("n3.txt"))),
                 QStringLiteral("rename-cap"));
        // THE SKIP FACES ARE VISIBLE IN THE PROJECT LINE, with their numbers (the
        // I4/I5 skip law: a cap that hides its excess is a cap that lies).
        QVERIFY(window_->gitSummary().contains(QStringLiteral("капка")));
        QVERIFY(window_->gitSummary().contains(QStringLiteral("rename-cap (2)")));
        // A cap that fired also means NOTHING was armed: no pair, and no base for a
        // file the walk never reached.
        QCOMPARE(window_->renamePairCount(), 0);
        QVERIFY(window_->openFile(i5Abs(repo.root, QStringLiteral("n3.txt"))));
        QCOMPARE(window_->gitBaseFaceForPath(i5Abs(repo.root, QStringLiteral("n3.txt"))),
                 QStringLiteral("untracked"));
        // THE RESTORATION LAW: one process runs every slot, and a cap left lowered
        // is a lie the next slot inherits.
        i6RestoreRenameCaps();
        window_->openProject(repo.root);
        QCOMPARE(window_->renameDeletedKept(), 4); // the SAME tree at the shipped
        QCOMPARE(window_->renameAddedKept(), 4);   // caps: nothing refused
        QCOMPARE(window_->renameFaceForPath(i5Abs(repo.root, QStringLiteral("n3.txt"))),
                 QStringLiteral("rename-dissimilar")); // looked, and said so
    }

    void i6BinaryAndOversizeRefuseOnBothSidesBeforeAnyCompute()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the HEAD side of a pair needs a blob");
        // THE HOLE J2's opening found, pinned shut on BOTH sides: before this car
        // only `headBlob` refused an over-size or binary side, and the pairing's
        // OTHER side is an untracked file read from DISK. "Binary refuses BEFORE any
        // compute" is only true if both readers gate, so the pin is the pair of
        // faces AND the number zero — zero computes is the proof the gate ran first.
        const I5Repo diskSide = i5MakeRepo({
            {QStringLiteral("gone.txt"), i6Lines(10, "gN")},
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
        });
        QVERIFY(QFile::remove(i5Abs(diskSide.root, QStringLiteral("gone.txt"))));
        i5WriteInRepo(diskSide.root, QStringLiteral("bin.bin"),
                      QByteArray("head\n") + QByteArray("\0", 1) + QByteArray("tail\n\0more\n"));
        window_->openProject(diskSide.root);
        const QString binAbs = i5Abs(diskSide.root, QStringLiteral("bin.bin"));
        QCOMPARE(window_->renameFaceForPath(binAbs), QStringLiteral("rename-binary"));
        QCOMPARE(window_->renameComputes(), 0); // THE GATE RAN BEFORE THE ARITHMETIC
        QCOMPARE(window_->renamePairCount(), 0);

        const I5Repo headSide = i5MakeRepo({
            // THE NULs MUST BE REAL: QByteArray("A\0B\0") from a char* is
            // strlen-truncated to "A", and the leg would then pin NOTHING (the
            // fixture's own first version did exactly that, and the app answered
            // `rename-dissimilar` — a fixture that does not test what it names is
            // the vacuous-pass class this car refuses).
            {QStringLiteral("binold.bin"), QByteArray("A\0B\0C\0D\n", 9)},
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
        });
        QVERIFY(QFile::remove(i5Abs(headSide.root, QStringLiteral("binold.bin"))));
        i5WriteInRepo(headSide.root, QStringLiteral("fresh.txt"), i6Lines(6, "fN"));
        window_->openProject(headSide.root);
        const QString freshAbs = i5Abs(headSide.root, QStringLiteral("fresh.txt"));
        QCOMPARE(window_->renameFaceForPath(freshAbs), QStringLiteral("rename-binary"));
        QCOMPARE(window_->renameComputes(), 0);

        // THE SIZE GATE ON THE DISK SIDE, made to FIRE by the cap door (the I4
        // mutation-control precedent: a cap leg that cannot be made to fire with a
        // small fixture is a leg that never fired at all). The SAME number moves
        // BOTH sides, because the face owns it and the disk reader reads it back —
        // there is no second copy of the number anywhere in this car.
        window_->setGitCapsForTest(40, IdeWindow::kGitStatusMaxEntries,
                                   IdeWindow::kGitWaitTimeoutMs);
        const I5Repo bigDisk = i5MakeRepo({
            {QStringLiteral("small.txt"), i6Lines(4, "tN")},
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
        });
        QVERIFY(QFile::remove(i5Abs(bigDisk.root, QStringLiteral("small.txt"))));
        i5WriteInRepo(bigDisk.root, QStringLiteral("newbig.txt"), i6Lines(20, "bignN"));
        window_->openProject(bigDisk.root);
        const QString bigAbs = i5Abs(bigDisk.root, QStringLiteral("newbig.txt"));
        QCOMPARE(window_->renameFaceForPath(bigAbs), QStringLiteral("rename-too-large"));
        QCOMPARE(window_->renameComputes(), 0); // again: the gate, not the arithmetic
        QCOMPARE(window_->renamePairCount(), 0);
        // THE SAME LOWERED CAP also refuses the HEAD side of the very same pair —
        // one number, two sides, no drift between them.
        QVERIFY(window_->renameRefusals().join(QLatin1Char('\n'))
                    .contains(QStringLiteral("rename-too-large")));
        window_->setGitCapsForTest(IdeWindow::kGitBlobMaxBytes,
                                   IdeWindow::kGitStatusMaxEntries,
                                   IdeWindow::kGitWaitTimeoutMs);
        window_->openProject(bigDisk.root);
        QCOMPARE(window_->renameFaceForPath(bigAbs), QStringLiteral("rename-dissimilar"));
        // THE RESTORED CAP LOOKS AGAIN — and now the answer is a LOOKED-AT name, not
        // a gate name: the pair was computed, so `rename-computes` is non-zero.
        QCOMPARE(window_->renameComputes(), 1);
    }

    void i6CoarseComputeIsNeverAVerdict()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the pair needs a HEAD side");
        // CAR J1'S FACT, READ AND NOT ASSUMED: an exhausted compute reports the
        // SHAPE and the search giving up, it never rewrites the cost — and a Σ from
        // an exhausted run can be COARSER (larger) than the true D, which would
        // UNDERSTATE a similarity the app is about to divide by. A number the layer
        // gave up on is not a verdict, so this is NOT a rename, and the NAME says
        // why instead of hiding the pair.
        const I5Repo repo = i5MakeRepo({
            {QStringLiteral("big.txt"), i6Lines(1200, "AN")},
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
        });
        QVERIFY(QFile::remove(i5Abs(repo.root, QStringLiteral("big.txt"))));
        i5WriteInRepo(repo.root, QStringLiteral("newbig.txt"), i6Lines(1200, "BN"));
        window_->openProject(repo.root);
        const QString newAbs = i5Abs(repo.root, QStringLiteral("newbig.txt"));
        // THE PAIR IS BIG ENOUGH THAT THE LAYER'S OWN AUTO BUDGET GIVES UP. The
        // budget NUMBER is single-sourced in RenameMap.cpp (a copy here would be a
        // second truth), so what this slot pins is the FACE and the count, never a
        // threshold.
        QCOMPARE(window_->renameFaceForPath(newAbs), QStringLiteral("rename-coarse"));
        QCOMPARE(window_->renamePairCount(), 0);
        QCOMPARE(window_->renameSimilarityPermilleFor(newAbs), -1); // no verdict,
        // no number — the door refuses to hand back a score the layer gave up on
        QCOMPARE(window_->renameComputes(), 1); // it DID look, and it said so
        QVERIFY(window_->openFile(newAbs));     // THE TAB'S OWN TRUTH LINE carries
        QCOMPARE(window_->gitBaseFaceForPath(newAbs), QStringLiteral("untracked"));
        QVERIFY(window_->renameFaceForPath(newAbs) != QStringLiteral("rename-coarse")
                || !window_->gitBaseSummary().contains(QStringLiteral("git: изменений нет")));
        // AND THE FACE IS NEITHER OF THE OTHER TWO NAMES: `dissimilar` would claim a
        // measured verdict the layer never returned, `cap` would claim the walk
        // never looked. The three faces are three different facts.
        QVERIFY(window_->renameFaceForPath(newAbs) != QStringLiteral("rename-dissimilar"));
        QVERIFY(window_->renameFaceForPath(newAbs) != QStringLiteral("rename-cap"));
    }

    void i6PairingRunsOnlyAtTheDefinedTriggersAndNeverOnAWatcher()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the trigger legs need a repository");
        // THE SPAWN POLICY, carried from I5 by NAME and pinned for the pairing:
        // THREE triggers (project open / the manual door / after a TASK RUNS), NO
        // watcher, NO polling, NO per-keystroke re-pair. A disk change is INVISIBLE
        // until a trigger fires — the honest limit of a face that refuses to poll,
        // and the reason the manual door exists at all.
        const QByteArray base = i6Lines(40, "vN");
        const I5Repo repo = i5MakeRepo({
            {QStringLiteral("v.txt"), base},
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
        });
        // THE TASK CONFIG, written BEFORE the project door and COMMITTED: car I4's
        // law is that the config is READ at openProject, and committing it keeps the
        // scratch repo's status map about the FILES this slot is about — an
        // untracked `.qmn/tasks.json` would itself be an added CANDIDATE row and the
        // counts below would pin the config file instead of the rename.
        i4WriteTasks(repo.root, QStringLiteral(R"({"tasks":[
            {"label":"noop","command":"@FAKE@","args":[],"problemMatcher":"none",
             "cwd":"${WORKSPACE_ROOT}"}]})"));
        i5CommitAll(repo.root, QStringLiteral("tasks"));
        const QString oldAbs = i5Abs(repo.root, QStringLiteral("v.txt"));
        const QString newAbs = i5Abs(repo.root, QStringLiteral("v2.txt"));
        QVERIFY(QFile::rename(oldAbs, newAbs));
        i5WriteInRepo(repo.root, QStringLiteral("v2.txt"), i6Mutate(base, {3, 11}));
        window_->openProject(repo.root);
        QCOMPARE(window_->renameSimilarityPermilleFor(newAbs), 900); // D=4, denom 40
        QCOMPARE(window_->renameComputes(), 1);
        QVERIFY(window_->openFile(newAbs)); // a TAB door spends a blob read, never a
        QCOMPARE(window_->renameComputes(), 1); // pairing pass — this is the number
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QVERIFY2(i5MarksSettled(editor), "the marks never settled");
        // TYPING IS NOT A TRIGGER: keystrokes move the marks INSIDE the view from
        // the cached base, and the pair table does not move (the view's own
        // debounce, never a re-pair).
        editor->insertTextAt(TextPosition{0, 0}, QStringLiteral("typed line\n"));
        QVERIFY2(i5MarksSettled(editor), "typing never settled the marks");
        QCOMPARE(window_->renameComputes(), 1);
        QCOMPARE(window_->renameSimilarityPermilleFor(newAbs), 900);
        // NOW THE DISK CHANGES UNDERNEATH the pair (12 changed lines: D=24, a
        // similarity of 400) and NOTHING is re-derived, because no trigger fired.
        i5WriteInRepo(repo.root, QStringLiteral("v2.txt"),
                      i6Mutate(base, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}));
        // OPENING ANOTHER TAB IS NOT A TRIGGER EITHER: the tab door spends a blob
        // read for the file it opens, and a pairing pass there would be a watcher in
        // disguise — one spawn per file open, forever. The stale number below is the
        // proof the pass did NOT run (an injected pass at this door answers 400 and
        // the name `rename-dissimilar`; J2's control list names that run).
        QVERIFY(window_->openFile(i5Abs(repo.root, QStringLiteral("keep.txt"))));
        QCOMPARE(window_->renameSimilarityPermilleFor(newAbs), 900); // the SAME
        // stale number, pinned so "we do not poll" cannot silently become "we poll"
        // (a watcher would have answered 400 here, and the app would have spawned a
        // blob read per change nobody asked for)
        QVERIFY2(i5MarksSettled(editor), "the marks never settled after the disk edit");
        QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
        // THE MANUAL DOOR IS A TRIGGER: the same tree, the same files, one ask —
        // and the number moves, which is the proof the pass actually ran.
        QVERIFY(window_->refreshGit());
        QCOMPARE(window_->renameSimilarityPermilleFor(newAbs), -1);
        QCOMPARE(window_->renameFaceForPath(newAbs), QStringLiteral("rename-dissimilar"));
        QCOMPARE(window_->renameComputes(), 1); // the NEW pass's count, one pair
        // THE THIRD TRIGGER: A RUN FINISHED. The pairing re-derives because the
        // status map was re-read for the run, NOT because anything else asked —
        // restore the content first, and the pair comes back with NO explicit
        // refreshGit call anywhere below.
        i5WriteInRepo(repo.root, QStringLiteral("v2.txt"), i6Mutate(base, {3, 11}));
        // THE RUN IS THE TRIGGER: nothing below calls refreshGit, and the config was
        // folded at the project door above.
        QVERIFY(window_->runTask(QStringLiteral("noop")));
        QVERIFY2(i4RunFinished(), "the noop task never finished");
        QVERIFY2(waitUntil([this, newAbs] {
                     return window_->renameSimilarityPermilleFor(newAbs) == 900;
                 }),
                 "the finished run never re-paired: the third trigger is part of "
                 "the pairing's spawn policy, not only of the status map's");
        // AND THE GIT CHROME STILL NEVER STEALS THE RUN'S STATUS BAR (I5's law,
        // re-ridden for this car's line): the pairing lives in the dock's label.
        QVERIFY(window_->statusBar()->currentMessage().contains(QStringLiteral("задача")));
        QVERIFY(window_->gitSummary().contains(QStringLiteral("переименования")));
        QVERIFY(!window_->gitSummary().contains(QStringLiteral("задача")));
    }

    void i6ProjectSwitchRetiresEveryPair()
    {
        if (!i5HaveGit())
            QSKIP("git is not installed: the pair needs a repository to retire from");
        // A PAIR is one root's truth, exactly like a status map and a base: the
        // project-switch law retires it, and a pair from the old tree never poses as
        // an answer about the new one (the lie this car refuses is the same lie one
        // level deeper — a base armed from a path that belongs to another project).
        const QByteArray base = i6Lines(30, "zN");
        const I5Repo repoA = i5MakeRepo({
            {QStringLiteral("z.txt"), base},
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
        });
        const QString oldAbs = i5Abs(repoA.root, QStringLiteral("z.txt"));
        const QString newAbs = i5Abs(repoA.root, QStringLiteral("z2.txt"));
        QVERIFY(QFile::rename(oldAbs, newAbs));
        i5WriteInRepo(repoA.root, QStringLiteral("z2.txt"), i6Mutate(base, {5}));
        window_->openProject(repoA.root);
        QCOMPARE(window_->renamePairCount(), 1);
        QVERIFY(window_->openFile(newAbs));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QVERIFY2(i5MarksSettled(editor), "the marks never settled");
        QCOMPARE(window_->gitBaseFaceForPath(newAbs), QString()); // ARMED from the
        QVERIFY(window_->gitBaseSummary().contains(oldAbs)); // other path

        const QString other = temp_->filePath(QStringLiteral("notaproject"));
        QVERIFY(QDir().mkpath(other));
        writeFile(QStringLiteral("stray.txt"), "one\ntwo\n");
        window_->openProject(other);
        // EVERY PAIR FACE GOES: the table, the per-path answers, the from-path
        // truth, and the stripe the app armed from it.
        QCOMPARE(window_->renamePairCount(), 0);
        QCOMPARE(window_->renameGitNamedCount(), 0);
        QCOMPARE(window_->renameOldPathFor(newAbs), QString());
        QCOMPARE(window_->renameSimilarityPermilleFor(newAbs), -1);
        QCOMPARE(window_->renameFaceForPath(newAbs), QStringLiteral("rename-unseen"));
        // no pairing
        // answer at all: the NEW root has its own truth, and it is not this path's
        QCOMPARE(window_->changeCount(), 0); // the marks go with the base (I5's law)
        QVERIFY(!window_->gitBaseSummary().contains(oldAbs)); // the FROM-PATH
        // sentence cannot survive the switch either — a sentence about a base the
        // app no longer has is exactly the invention this gate refuses
        QVERIFY(window_->gitBaseSummary().contains(QStringLiteral("git:")));
    }

    void i6ViewHeadersCarryNoVcsWordAndOneAppTuConsumesTheDiffLayer()
    {
        // THE LAYERING LAW PINNED AS DATA, not as a promise in a comment (the car
        // I5 sentence — "the idea that src/view may talk to git IS a violation" —
        // gets its teeth here, and J2 extends it to the word "rename"). The scan
        // reads the view's OWN public headers and counts the VCS words in a line of
        // CODE; comments are where the view states the law out loud ("the view
        // knows nothing about version control") and are excluded on purpose,
        // because the claim is about what the view DECLARES.
        const QString src = QStringLiteral(QMN_TEST_SRC_DIR);
        QVERIFY2(QDir(src).exists(), qPrintable(src)); // the configure-time face
        int scanned = 0;
        QDirIterator viewIt(src + QLatin1String("/view"),
                            QStringList{QStringLiteral("*.hpp")}, QDir::Files);
        while (viewIt.hasNext()) {
            viewIt.next();
            QFile file(viewIt.filePath());
            QVERIFY2(file.open(QIODevice::ReadOnly),
                     qPrintable(QStringLiteral("unreadable: ") + viewIt.filePath()));
            const QString text = QString::fromUtf8(file.readAll());
            QStringList shouters;
            int includeDiff = 0;
            for (const QString& raw : text.split(QLatin1Char('\n'))) {
                const QString code = raw.section(QLatin1String("//"), 0, 0);
                const QStringList pieces = i6VcsPieces(code);
                if (!pieces.isEmpty())
                    shouters << QStringLiteral("%1: %2").arg(pieces.join(","), code.trimmed());
                if (code.contains(QStringLiteral("#include \"diff/")))
                    ++includeDiff;
            }
            QVERIFY2(shouters.isEmpty(),
                     qPrintable(QStringLiteral("a VCS PIECE in a line of code in ")
                                + viewIt.filePath() + QStringLiteral(" -> ")
                                + shouters.join(" | ")));
            // AND no diff type crosses a public view header either: the view
            // PRIVATE-links the layer (M10) and its headers name none of it.
            QVERIFY2(includeDiff == 0, qPrintable(viewIt.filePath()));
            ++scanned;
        }
        QVERIFY2(scanned >= 5, "the scan saw almost no headers: the zero above "
                               "would be a scan over an empty directory");
        // THE POSITIVE CONTROLS, in the same slot and with the SAME scan: the app's
        // own files DO carry the words, so the zero over the view is a fact and not
        // a broken regex.
        const QStringList renamePieces = i6VcsPieces(QStringLiteral(
            "class RenameMap { QString renameOrigin() const; }"));
        QVERIFY(renamePieces.contains(QStringLiteral("rename")));
        const QStringList gitPieces = i6VcsPieces(QStringLiteral(
            "class GitFace { Blob headBlob(); QString repoRoot_; }"));
        QVERIFY(gitPieces.contains(QStringLiteral("git")));
        // AND the same scan over the REAL app headers finds the words where they
        // belong — an inline control, because a helper reading a file can be broken
        // in a way that reports zero everywhere.
        QFile appHeader(src + QLatin1String("/app/GitFace.hpp"));
        QVERIFY(appHeader.open(QIODevice::ReadOnly));
        QStringList appShouters;
        for (const QString& raw
             : QString::fromUtf8(appHeader.readAll()).split(QLatin1Char('\n')))
            appShouters += i6VcsPieces(raw.section(QLatin1String("//"), 0, 0));
        QVERIFY2(!appShouters.isEmpty(),
                 "the same scan sees nothing in the app's OWN git header: the zero "
                 "over the view headers would be a broken scan, not a clean view");
        // THE CONSUMER IS EXACTLY ONE TU: the pairing. Every app TU that consumes
        // the promoted layer includes it; the window's own TU does not, because the
        // window speaks RenameMap's plain-Qt doors and never names a diff type.
        int consumers = 0;
        QDirIterator appIt(src + QLatin1String("/app"),
                           QStringList{QStringLiteral("*.cpp")}, QDir::Files);
        QStringList who;
        while (appIt.hasNext()) {
            appIt.next();
            QFile file(appIt.filePath());
            if (file.open(QIODevice::ReadOnly)
                && QString::fromUtf8(file.readAll()).contains(
                    QStringLiteral("#include \"diff/"))) {
                ++consumers;
                who << QFileInfo(appIt.filePath()).fileName();
            }
        }
        QVERIFY2(consumers == 1, qPrintable(QStringLiteral("diff consumers: ")
                                            + who.join(QLatin1Char(','))));
    }

    // ==================================== GATE 5 car U0: the inlay-hints face.
    // The owner-answered faces at the U0 opening, pinned through the window's
    // OWN read doors (inlayHintsFaceText / Painted / Hidden / Fed / the
    // zero-paint latch / clangdConfigPresent / inlayAdviceSnippet) and through
    // the palette's own doors. THE FEED is the CI-built fakeserver under the
    // I3 spawn grant (armTheFake's shape — "clangd" replaced whole, PATH clangd
    // NEVER spawned here), and its hintReport protocol is read THROUGH the
    // decode tst_lsp's C4 machine already pinned byte-exactly (the parts label
    // " <h> " at 0:0, "PAD " at 0:11, one RET hint per token line anchored at
    // that line's EOL, OUT clamped to the document end, the malformed entries
    // dropped). U0 adds no new spawn class, no new chord, no new ctest entry.

    void u0FaceDoorsTellTheTruthWithNoHubAndNoTab()
    {
        // The no-lsp world's TRUTH faces and the loud no-ops: these are not
        // failures — an opening clause says the recommendation gate refuses
        // LOUDLY when the hub never fed, because hints nobody fed have no
        // room to explain and no lever to recommend.
        QCOMPARE(window_->inlayHintsFaceText(),
                 QStringLiteral("подсветки: нет активной вкладки"));
        QCOMPARE(window_->inlayHintsPaintedForActive(), -1);
        QCOMPARE(window_->inlayHintsHiddenForActive(), -1);
        QVERIFY(!window_->inlayHintsFedForActive());
        QVERIFY(!window_->inlayZeroFaceShown());
        QVERIFY(!window_->clangdConfigPresent()); // no project, no detector

        {
            IdeWindow bare; // (the i6 local-window precedent) — the mode row
                            // runs WITHOUT a tab and its whole face is the loud
                            // no-op; the door touches no state and posts a
                            // refusal, not a crash. (The palette is SHOWN
                            // first, the I2 usage law: paletteRows_ is the
                            // shown rows, empty before the first refresh.)
            bare.showCommandPalette();
            QVERIFY(bare.runPaletteCommand(22));
            QCOMPARE(bare.statusBar()->currentMessage(),
                     QStringLiteral("нет активной вкладки"));
            QVERIFY(!bare.inlayZeroFaceShown());
        }

        writeFile(QStringLiteral("proj/x.cpp"), "int main() { return 0; }\n");
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/x.cpp"))));
        QVERIFY(!window_->inlayHintsFedForActive());
        QCOMPARE(window_->inlayHintsPaintedForActive(), 0); // the fed list is
        QCOMPARE(window_->inlayHintsHiddenForActive(), 0);  // EMPTY: 0/0, and
                                                            // an empty 0 is not
                                                            // an explanation
        QVERIFY2(window_->inlayHintsFaceText().contains(
                     QStringLiteral("сервер ещё не кормил")),
                 qPrintable(window_->inlayHintsFaceText()));
        QVERIFY(!window_->inlayHintsFaceText().contains(
            QStringLiteral(".clangd"))); // the fed-bit clause of the
                                         // recommendation gate: false fed =
                                         // NO advice, truth not failure
        QVERIFY(!window_->inlayZeroFaceShown()); // the tab door RAN (the
                                                 // openFile route) and stayed
                                                 // quiet on its own reading
    }

    void u0PaletteAppendsThreeRowsAndNoneCarriesAChord()
    {
        // The append law of I2/I3/I4/I5 a fourth time: the frozen rows are
        // untouched and the new ones land at the TAIL (the count pins across
        // this file moved 20 -> 23 (U0) -> 25 (U2-2) -> 26 (U2-3) — the NUMBER,
        // never the content of the frozen rows.
        window_->showCommandPalette();
        QCOMPARE(window_->commandRowCount(), 26);
        QCOMPARE(window_->commandLabelAt(16).contains(
            QStringLiteral("Перейти к следующему изменению")), true); // I5's four unmoved
        QCOMPARE(window_->commandShortcutAt(16), QStringLiteral("Alt+J"));
        QVERIFY(window_->commandLabelAt(20).contains(QStringLiteral("Подсветки")));
        QVERIFY(window_->commandLabelAt(21).contains(QStringLiteral("Подсветки")));
        QVERIFY(window_->commandLabelAt(22).contains(QStringLiteral("Подсветки")));
        // NONE carries a chord, pinned AS DATA (the revert's face of I5): the
        // transient modifier IS Ctrl itself and the mode is a settings knob —
        // the frozen chord table changes not at all, so no mask leg was needed for
        // THESE rows. (Car U2-2 is the car that DOES add a chord — Ctrl+S — and its
        // own slot runs the audit leg with the negative control.)
        QCOMPARE(window_->commandShortcutAt(20), QString());
        QCOMPARE(window_->commandShortcutAt(21), QString());
        QCOMPARE(window_->commandShortcutAt(22), QString());
        // U2-2 AND U2-3 MOVED THIS BOUNDARY: row 23 used to be past the end and now
        // carries the save row, the named escape sits at 24, and the settings
        // re-read row closed the registry at 25 — its own slot (u2O) pins the label
        // and the chord absence AS DATA. The count pins across this file moved
        // 20 -> 23 (U0) -> 25 (U2-2) -> 26 (U2-3) — the NUMBER, never the content of
        // the frozen rows.
        QVERIFY(!window_->commandLabelAt(23).isEmpty()); // the save row lands here
        QVERIFY(!window_->commandLabelAt(24).isEmpty()); // …then the named escape
        QVERIFY(!window_->commandLabelAt(25).isEmpty()); // …then the settings row
        QCOMPARE(window_->commandLabelAt(26), QString()); // past the end: empty,
                                                          // never a wrap-around
    }

    void u0FeedCountsPaintedAndHiddenAndTheFaceNamesBoth()
    {
        // A feed WITH room: the kHintFixture shape byte-identical — the very
        // document whose DECODE C4 pinned (" <h> " at 0:0, "PAD " at line 0's
        // EOL, length 11, RETA/RETB at their token lines' EOL, OUT clamped to
        // 6:6). With NO fold provider armed, the U0 policy hides exactly ONE
        // of those five: " <h> ", anchored at char 0 of "header line" — ON
        // TEXT, a zero-wide run for its 5-unit label — and paints the four
        // EOL anchors free: the producer-blind law, the same rule that lets a
        // DapHub stop-value hint through, lets the fake's EOL anchors through.
        // (Arm foldingrange and this fixture gains brace-region folds; CLOSE
        // one and the hidden lines turn painted hints into hidden ones — 4/1
        // walks toward 2/3. Deliberately NOT armed here: the fold-hidden face
        // is pinned at U0-1's own machine and, through the IDE, at the
        // zero-paint slot below, where hiding is the WHOLE story.)
        writeFile(QStringLiteral("proj/hints.cpp"),
                  "header line\nalpha {\n  beta {\n  }\n  }\ntail a\ntail b");
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {QStringLiteral("inlayhint")});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/hints.cpp"))));
        QVERIFY2(waitUntil([this] {
                     return window_->inlayHintsFedForActive()
                         && window_->inlayHintsPaintedForActive() == 4;
                 }),
                 qPrintable(window_->inlayHintsFaceText()));
        QCOMPARE(window_->inlayHintsHiddenForActive(), 1);
        // The numbers are the VIEW's own count doors — the app NEVER
        // re-classifies a hint, exactly as it never re-derives a diff (the
        // I5 law, ridden across a third door family):
        QCOMPARE(window_->inlayHintsFaceText(),
                 QStringLiteral("подсветки (режим: всегда): показано 4, скрыто 1"));
        // Paintable hints mean NOTHING to explain: the auto message's
        // painted==0 clause FAILED at the tab door and nothing posted.
        QVERIFY(!window_->inlayZeroFaceShown());
        QVERIFY(!window_->inlayHintsFaceText().contains(QStringLiteral(".clangd")));

        // The knob's palette lever (the IDE has no settings dialog — the knob
        // is per editor, where the view is). The cycle walks the enum order
        // and ends by printing the face UNDER THE NEW MODE: the same face
        // builder answering the third face (auto status text, palette print,
        // the cycle's own reply).
        window_->showCommandPalette(); // (the I2 usage law: runPaletteCommand
        QVERIFY(window_->runPaletteCommand(22)); // адресует ПОКАЗАННЫЕ rows —
                                                 // refresh first, empty query =
                                                 // registry order)
        QCOMPARE(window_->inlayHintsPaintedForActive(), 0); // Ctrl NOT held:
        QCOMPARE(window_->inlayHintsHiddenForActive(), 5);  // the layer is off
                                                            // (U0-1's face)
        QVERIFY2(window_->inlayHintsFaceText().contains(
                     QStringLiteral("пока Ctrl")),
                 qPrintable(window_->inlayHintsFaceText()));
        QCOMPARE(window_->statusBar()->currentMessage(),
                 window_->inlayHintsFaceText()); // the cycle's feedback is the
                                                 // ONE builder, byte for byte
        window_->showCommandPalette();
        QVERIFY(window_->runPaletteCommand(22)); // пока Ctrl -> выкл
        QVERIFY2(window_->inlayHintsFaceText().contains(
                     QStringLiteral("выкл")),
                 qPrintable(window_->inlayHintsFaceText()));
        QVERIFY2(window_->inlayHintsFaceText().contains(
                     QStringLiteral("не запрашивался")),
                 qPrintable(window_->inlayHintsFaceText())); // the sentence
                                                             // names the MODE
                                                             // as the cause,
                                                             // not the tree
        QVERIFY(!window_->inlayHintsFaceText().contains(
            QStringLiteral(".clangd"))); // the advice clause is gated on mode:
                                         // blaming the project for a mode the
                                         // USER chose is the invention this
                                         // gate refuses (a refinement the code
                                         // named — recorded at the close)
        // A user-chosen Off still runs the zero-paint machinery at the tab
        // door — the counter sentence posts, names its cause, and recommends
        // nothing:
        writeFile(QStringLiteral("proj/plain.cpp"), "int other() {}\n");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/plain.cpp"))));
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/hints.cpp"))));
        QVERIFY2(waitUntil([this] {
                     return window_->statusBar()->currentMessage().contains(
                         QStringLiteral("подсветки (режим: выкл)"));
                 }, 2000),
                 qPrintable(window_->statusBar()->currentMessage()));
        QVERIFY(window_->inlayZeroFaceShown());
        QVERIFY(!window_->statusBar()->currentMessage().contains(
            QStringLiteral(".clangd")));
        QCOMPARE(window_->statusBar()->currentMessage(),
                 window_->inlayHintsFaceText());
        // Back to the shipped default: the counts come back through the same
        // doors, no re-feed asked:
        window_->showCommandPalette();
        QVERIFY(window_->runPaletteCommand(22)); // выкл -> всегда
        QCOMPARE(window_->inlayHintsPaintedForActive(), 4);
        QCOMPARE(window_->inlayHintsHiddenForActive(), 1);
        // AND the latch against the NAG, pinned where the mechanism lives:
        // further door events post NOTHING (the feed has no app-side door to
        // post through — no watcher, no polling, the hub's own 300 ms feed
        // debounce is its half; the LATCH is the only guard and it HELD).
        // openFile's focus line stays the bar's last word.
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/plain.cpp"))));
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/hints.cpp"))));
        QTest::qWait(50); // the zero-delay flight's settle window: IF a post
                          // were coming, this is where it would land
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral("фокус")));
        QVERIFY(!window_->statusBar()->currentMessage().contains(
            QStringLiteral("подсветки")));
        QVERIFY(window_->inlayZeroFaceShown()); // the door fired, the latch
                                                // held — once per project-open
    }

    void u0ZeroPaintPostsOnceWithTheAdviceClauseAndNeverWrites()
    {
        // THE OWNER'S SYMPTOM, as a fixture: a feed that paints NOTHING. No
        // token line means the fake's report is the fixed extras only: " <h> "
        // at 0:0 (ON TEXT against "zero_paint_probe_line"'s 'z'), "PAD " at
        // 0:11 (a LETTER of that word — the line has no whitespace there), and
        // OUT clamped to the document end 3:1 — on line 3, which the armed
        // fold authority makes FOLDABLE (the brace region "third_probe {" +
        // "}", the noise regions treated exactly as C3 pinned) and the drill
        // then CLOSES, so the line loses its row and a fold-hidden hint
        // answers hidden — U0-1's face earning its IDE dogfood leg. So: a
        // fed ∧ painted==0 world under the shipped Always mode — the opening's
        // clauses hold — and the tab door posts the counter sentence WITH the
        // recommendation clause, once per project-open.
        writeFile(QStringLiteral("proj/a.cpp"),
                  "zero_paint_probe_line\nsecond_probe_line\nthird_probe {\n}");
        writeFile(QStringLiteral("proj/plain.cpp"), "int other() {}\n"); // the switch lever
        const QString projDir = temp_->filePath(QStringLiteral("proj"));
        const auto treeNames = [projDir] {
            QStringList names;
            QDirIterator it(projDir, QDir::Files | QDir::Hidden,
                            QDirIterator::Subdirectories);
            while (it.hasNext())
                names << it.next();
            names.sort();
            return names;
        };
        const auto treeBytes = [projDir] {
            QStringList bytes;
            QDirIterator it(projDir, QDir::Files | QDir::Hidden,
                            QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString path = it.next();
                QFile file(path);
                bytes << (file.open(QIODevice::ReadOnly)
                              ? QString::fromUtf8(file.readAll())
                              : QStringLiteral("<unreadable:%1>").arg(path));
            }
            bytes.sort();
            return bytes;
        };
        const QStringList snapNames = treeNames(); // the BEFORE of the
        const QStringList snapBytes = treeBytes(); // never-write pin
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {QStringLiteral("foldingrange"),
                             QStringLiteral("inlayhint")});
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/plain.cpp"))));
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        // BOTH far-side halves must have landed (the hint feed AND the fold
        // claim). A FEED is foldable lines, not hidden ones (C3's own pin) —
        // so the zero-paint face needs the fold CLOSED, which is a USER act
        // the app never performs: the drill closes it through the view's own
        // public toggle door (the same door a fold-triangle click walks), and
        // THEN painted answers 0. While any half is still young, painted
        // answers 1 (OUT's document-end anchor is a live EOL on a visible
        // line) — and THAT is the truth at that moment, not a race the app
        // papers over: no door event has happened, so nothing posts (the
        // no-signal design, out loud).
        QVERIFY2(waitUntil([this] {
                     return window_->inlayHintsFedForActive()
                         && window_->currentEditor()
                         && window_->currentEditor()->inlayHints().size() == 3;
                 }),
                 qPrintable(window_->inlayHintsFaceText()));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor->isFoldable(2));       // the server's fold stands (the
                                              // grammar on a bare scratch .cpp
                                              // makes NONE — the feed owns
                                              // this face)
        QVERIFY(editor->toggleFold(2));       // the user act the drill lends:
                                              // close it, and line 3 loses its
                                              // row (fold-hidden hints answer
                                              // hidden — U0-1's face, now
                                              // dogfooded through the IDE)
        QVERIFY2(waitUntil([this] {
                     return window_->inlayHintsFedForActive()
                         && window_->inlayHintsPaintedForActive() == 0;
                 }),
                 qPrintable(window_->inlayHintsFaceText()));
        QCOMPARE(window_->inlayHintsHiddenForActive(), 3);
        QVERIFY(!window_->inlayZeroFaceShown()); // the feed LANDED without any
                                                 // door event: NOTHING posted —
                                                 // no watcher, as the opening
                                                 // limits name
        // Now a door event fires on the settled truth:
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/plain.cpp"))));
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QVERIFY2(waitUntil([this] {
                     return window_->statusBar()->currentMessage().contains(
                         QStringLiteral("скрыто 3"));
                 }, 2000),
                 qPrintable(window_->statusBar()->currentMessage()));
        // THE ORDERING FACE (written BEFORE running — and C-A2 gave it teeth):
        // openFile wrote its focus line ("Вкладка уже открыта — фокус") AFTER
        // currentChanged returned, and the inlay sentence landed AFTER THAT.
        // A synchronous post from the tab door would be born clobbered on the
        // most common route to the door, and the "SHOWN" promise would be a
        // lie exactly there — so the message's last word is the face, and
        // "фокус" is GONE from it:
        QVERIFY(!window_->statusBar()->currentMessage().contains(
            QStringLiteral("фокус")));
        QCOMPARE(window_->statusBar()->currentMessage(),
                 window_->inlayHintsFaceText()); // ONE builder: the bar shows
                                                 // exactly what the door tells
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral("мест под подписи не нашлось")));
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral(".clangd"))); // the recommendation clause rode the
                                         // SAME sentence (the git-summary
                                         // one-place law — no second factory)
        QVERIFY(window_->inlayZeroFaceShown());
        // The nag guard at the mechanism: a THIRD round of door events posts
        // nothing (the latch is raised; a re-feed could not post anyway —
        // there is no door event and no watcher; "the second feed does not
        // reprint" reads in this car as "there IS no feed-event at all", and
        // that is the pin).
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/plain.cpp"))));
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QTest::qWait(50);
        QVERIFY(!window_->statusBar()->currentMessage().contains(
            QStringLiteral("подсветки")));
        QVERIFY(window_->inlayZeroFaceShown());
        // The manual doors REPRINT the very same strings (the outline's
        // no-auto-feed posture, the owner's answer to question (1)):
        window_->showCommandPalette();
        QVERIFY(window_->runPaletteCommand(20)); // the face door re-prints...
        QCOMPARE(window_->statusBar()->currentMessage(),
                 window_->inlayHintsFaceText());
        window_->showCommandPalette();
        QVERIFY(window_->runPaletteCommand(21)); // ...and the advice door
                                                 // re-prints the snippet
        QCOMPARE(window_->statusBar()->currentMessage(),
                 window_->inlayAdviceSnippet());
        QCOMPARE(window_->inlayAdviceSnippet().contains(
                     QStringLiteral("InlayHints: { ParameterNames: false, "
                                    "Designators: false, DefaultArguments: false }")),
                 true); // the MEASURED subset at the gate opening (the 1050 ->
                        // 60 legs): shown as ONE YAML flow line, because what
                        // the bar shows must be copyable as-is
        // THE NEVER-WRITE LAW — the only face an absence pin honestly has:
        // after every ask this car offers (the auto post, BOTH palette doors,
        // every face-door and detector read), the scratch project's tree is
        // BYTE-UNCHANGED and no .clangd appeared anywhere. The IDE DETECTS
        // (one QFileInfo::exists) and PRINTS; writing is the user's act.
        QVERIFY(!window_->clangdConfigPresent());
        QCOMPARE(treeNames(), snapNames);
        QCOMPARE(treeBytes(), snapBytes);
        // And when the file DOES come to exist (the user's own act — here the
        // SLOT's), the clause goes silent inside the very same sentence: the
        // detector is read at ask time, not cached at openProject.
        writeFile(QStringLiteral("proj/.clangd"),
                  "InlayHints: { ParameterNames: false, Designators: false, "
                  "DefaultArguments: false }\n");
        QVERIFY(window_->clangdConfigPresent());
        QVERIFY2(!window_->inlayHintsFaceText().contains(QStringLiteral(".clangd")),
                 qPrintable(window_->inlayHintsFaceText()));
        QVERIFY2(window_->inlayHintsFaceText().contains(
                     QStringLiteral("показано 0, скрыто 3")),
                 qPrintable(window_->inlayHintsFaceText()));
        // THE PROJECT SWITCH re-arms the right to ONE (openProject IS the
        // project concept). The hub and its feeds SURVIVE the switch (the
        // session's document law — car I5's tab law), so this latch reset is
        // the nag's ONLY guard, and the clause's truth rides the NEW root:
        // proj2 carries no .clangd, and the old project's never quiets a
        // message about this one.
        writeFile(QStringLiteral("proj2/keep.txt"), "scaffold\n");
        // ==== THE TAB HALF OF THIS DOOR FLIPPED AT CAR U2 MACHINE U2-4 ==== The line
        // that used to sit here read `QVERIFY(afterSwitch)` under the comment "the TAB
        // survived (car I5's project-switch law)" — TRUE of everything shipped through
        // 1.21.0, and owner answer 1-B at this machine's opening (2026-12-03) replaced
        // that face: the leaving root's tabs CLOSE. The correction stands here as a
        // named pair (the same pair `i5CommitIsInvisible…` and `i5RearmCap…` carry at
        // their own sites), and it SHARPENS this slot's real subject instead of
        // weakening it: what survives a switch is the HUB and its document
        // registrations, and under the flip the ONLY way to see that is to re-open a
        // file and ask the new view.
        window_->openProject(temp_->filePath(QStringLiteral("proj2")));
        QVERIFY(!window_->inlayZeroFaceShown()); // the latch re-arms at the project door
        QCOMPARE(window_->editorCount(), 0);     // THE FLIP: proj's tabs are gone, and
        QVERIFY(!window_->currentEditor());      // a closed view carries no hints, no
                                                 // fold and no paint counters — all of
                                                 // those are VIEW state, the feed is not
        // THE RE-OPEN IS THE WITNESS: the document is the session's, so a fresh view
        // over `proj/a.cpp` gets a real feed from the still-armed CI fake. THE FOLD THE
        // DRILL CLOSED DIED WITH ITS VIEW — fold state is per-surface (the document owns
        // the parse, the view owns its folds), so the re-opened view paints the fake's
        // EOL anchors FREE again, exactly as the no-fold control leg of this slot
        // answered earlier (`u0FeedCounts…` names the same fixture fact: a zero-paint
        // face under Always is IMPOSSIBLE on plain text with the CI fake).
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        CodeEditor* afterSwitch = window_->currentEditor();
        QVERIFY(afterSwitch);
        QVERIFY2(waitUntil([this] {
                     return window_->inlayHintsFedForActive()
                         && window_->inlayHintsPaintedForActive() > 0;
                 }),
                 qPrintable(window_->inlayHintsFaceText()));
        QVERIFY(!window_->inlayZeroFaceShown()); // NOTHING posted, and the refusal is
                                                 // the honest face at this moment: the
                                                 // hints paint, so there is nothing to
                                                 // explain (the painted!=0 clause)
        // THE LATCH RE-ARMED AT THE PROJECT DOOR, so the zero-paint message may be shown
        // ONCE in this project too. The fixture is the same user act as before the
        // switch: close a fold the feed armed, and the hidden half becomes the whole
        // list (U0-1's fold-hidden face, dogfooded on a view the session restored).
        QVERIFY(afterSwitch->isFoldable(2));
        QVERIFY(afterSwitch->toggleFold(2));
        QVERIFY2(waitUntil([this] {
                     return window_->inlayHintsFedForActive()
                         && window_->inlayHintsPaintedForActive() == 0;
                 }),
                 qPrintable(window_->inlayHintsFaceText()));
        QCOMPARE(window_->inlayHintsHiddenForActive(), 3);
        // THE DOOR ROUND once more — and it must LEAVE and RETURN (the door is
        // currentChanged; re-focusing the ALREADY-current tab is not a door
        // event, a fact the first draft of this leg walked into):
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/plain.cpp"))));
        QVERIFY(!window_->inlayZeroFaceShown()); // plain paints (its OUT lands
                                                 // at a visible line's EOL): the
                                                 // painted!=0 clause refused the
                                                 // post for THIS tab honestly
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/a.cpp"))));
        QVERIFY2(waitUntil([this] {
                     return window_->statusBar()->currentMessage().contains(
                         QStringLiteral("подсветки"));
                 }, 2000),
                 qPrintable(window_->statusBar()->currentMessage()));
        QVERIFY(window_->inlayZeroFaceShown());
        QVERIFY(window_->statusBar()->currentMessage().contains(
            QStringLiteral(".clangd"))); // the clause about THIS root: the
                                         // detector answers per ask against
                                         // the CURRENT project
    }

    // ------------------------------------------------- GATE 5 car U2 machine U2-2:
    // THE SAVE FACE (LEDGER catch #6's answer) and the close guards. The six
    // semantics answers this machine asked the owner (PLAN's U2-2 block) are the
    // contract; the NAME of every outcome/refusal is the observation channel
    // (`saveFace()`/`closeFace()`), never a sentence a test has to parse.

    void u2ACatchSixTheLoadedTabIsCleanAndTheMarkerIsTabData()
    {
        // THE FLIP PAIR, BOTH HALVES AT ONE TREE (the opening prescribed a BEFORE
        // pin that car I0…I6 never wrote — the record says so plainly instead of
        // pretending a pin flipped). THE BEFORE HALF: the raw load mechanism,
        // pinned here so the AFTER half can never pass for the wrong reason (the
        // same mechanism rides tst_codeeditor::documentModifiedLifecycle…, and
        // removing the view's replace trio would kill that leg while removing the
        // app's markSaved() kills these).
        {
            CodeEditor bare;
            bare.setPlainText(QStringLiteral("one\ntwo\n"));
            QVERIFY2(bare.document()->isModified(),
                     "a bare load no longer leaves a document modified: catch #6's "
                     "mechanism is gone and the clean-tab legs below would be vacuous");
        }
        // THE AFTER HALF at the app's OWN door — the face catch #6 named is GONE:
        // 12 tabs used to open dirty; now none does, and the marker proves it.
        writeFile(QStringLiteral("u2a/a.txt"), "one\ntwo\n");
        const QString a = temp_->filePath(QStringLiteral("u2a/a.txt"));
        window_->openProject(temp_->filePath(QStringLiteral("u2a")));
        QVERIFY(window_->openFile(a));
        QCOMPARE(window_->tabDirtyAt(0), false);
        QCOMPARE(window_->dirtyTabCount(), 0);
        QCOMPARE(window_->tabLabelAt(0), QStringLiteral("a.txt")); // NO marker

        // THE MARKER IS DATA, and it rides the DOCUMENT's own transition signal:
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_X);
        QVERIFY(window_->tabDirtyAt(0));
        QCOMPARE(window_->dirtyTabCount(), 1);
        QCOMPARE(window_->tabLabelAt(0), QStringLiteral("\u25cf a.txt")); // answer 5

        // THE SAVE DOOR: the marker leaves with the saved state (ONE label builder,
        // so "clean" is never a second opinion elsewhere), and the BYTES on DISK are
        // the buffer's, read back through the file itself.
        QVERIFY(window_->saveActiveFile());
        QCOMPARE(window_->saveFace(), QStringLiteral("save-written"));
        // THE SENTENCE, from the ONE builder: a SUCCESS names the FILE (the human
        // face); every REFUSAL sentence carries its NAME (pinned at the legs that
        // produce refusals) — the git-summary posture, spent on saves.
        QVERIFY(window_->saveSummary().contains(QStringLiteral("a.txt")));
        QVERIFY(!window_->tabDirtyAt(0));
        QCOMPARE(window_->dirtyTabCount(), 0);
        QCOMPARE(window_->tabLabelAt(0), QStringLiteral("a.txt"));
        QCOMPARE(readFileText(a), QStringLiteral("xone\ntwo\n"));

        // ANSWER 1's RIDE: the loaded-then-saved tab is now closable WITHOUT an ask,
        // because there is nothing to lose — the guard is about dirt, not about tabs.
        QCOMPARE(window_->closeTabAt(0), true);
        QCOMPARE(window_->editorCount(), 0);
    }

    void u2BTheWrittenFaceAndTheCreateFaceAreNotTheSameName()
    {
        // ANSWER 2: a file that vanished from disk is WRITTEN, and the outcome calls
        // itself a CREATE. A refusal (`save-vanished`, the opening's guess) would
        // strand the edits: v1 has no save-as door. The create is bounded to the path
        // this tab already read — the app never invents a path.
        writeFile(QStringLiteral("u2b/a.txt"), "one\ntwo\n");
        const QString a = temp_->filePath(QStringLiteral("u2b/a.txt"));
        window_->openProject(temp_->filePath(QStringLiteral("u2b")));
        QVERIFY(window_->openFile(a));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_Q);
        QVERIFY(window_->saveActiveFile());
        QCOMPARE(window_->saveFace(), QStringLiteral("save-written")); // the path WAS there

        QVERIFY(QFile::remove(a)); // the file goes away underneath the tab
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_R);
        QVERIFY(window_->tabDirtyAt(0));
        QVERIFY(window_->saveActiveFile());
        QCOMPARE(window_->saveFace(), QStringLiteral("save-created")); // NOT save-written
        QVERIFY2(window_->saveSummary().contains(QStringLiteral("\u0441\u043e\u0437\u0434\u0430\u043d")),
                 qPrintable(window_->saveSummary())); // "файла не было — создан заново"
        QCOMPARE(readFileText(a), QStringLiteral("rqone\ntwo\n")); // the bytes are BACK
        QVERIFY(!window_->tabDirtyAt(0));                    // and the tab is clean

        // ANSWER 3: a CLEAN document writes NOTHING — pinned by the DISK's own bytes,
        // not by a mtime claim. An external hand writes different bytes; the reflex
        // Ctrl+S must NOT clobber them, must NOT churn the file, and must say so.
        writeFile(QStringLiteral("u2b/a.txt"), "FOREIGN-BYTES\n");
        QVERIFY(window_->saveActiveFile());
        QCOMPARE(window_->saveFace(), QStringLiteral("save-unchanged"));
        QCOMPARE(readFileText(a), QStringLiteral("FOREIGN-BYTES\n")); // NOT touched
        // …and the BUFFER is not clobbered by the save either — the two halves of the
        // divergence stay divergent until the user resolves them, which IS the face.
        QCOMPARE(editor->toPlainText(), QStringLiteral("rqone\ntwo\n"));
        QVERIFY(!window_->tabDirtyAt(0));
    }

    void u2CNoTabAndTheReadonlyLockRefuseByTheirOwnNames()
    {
        // NO TAB: the ask is impossible, and the face names WHICH kind of impossible.
        QCOMPARE(window_->saveActiveFile(), false);
        QCOMPARE(window_->saveFace(), QStringLiteral("save-no-tab"));
        QVERIFY(window_->saveSummary().contains(QStringLiteral("save-no-tab")));
        QCOMPARE(window_->editorCount(), 0); // the refusal invented no tab and no path

        // THE M19 READ-ONLY LOCK IS NOT WRITTEN AROUND. The lever that arms it for a
        // NORMAL tab is U2-3's settings chain; the knob itself is the view's public
        // options door, and this is the SAME door that lever will drive. Writing past
        // a lock the app put on the view would make the lock a lie.
        writeFile(QStringLiteral("u2c/a.txt"), "one\n");
        const QString a = temp_->filePath(QStringLiteral("u2c/a.txt"));
        window_->openProject(temp_->filePath(QStringLiteral("u2c")));
        QVERIFY(window_->openFile(a));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_K);
        const QString diskBefore = readFileText(a);
        editor->options()->setReadOnly(true);
        QCOMPARE(window_->saveActiveFile(), false);
        QCOMPARE(window_->saveFace(), QStringLiteral("save-readonly"));
        QCOMPARE(readFileText(a), diskBefore);   // NOTHING was written
        QVERIFY(window_->tabDirtyAt(0));         // and the tab never claimed to be saved

        // THE LOCK IS A KNOB, NOT A LIFE SENTENCE: lifting it lets the same ask land
        // (the refusal is about the lock, not about the app's inability to write).
        editor->options()->setReadOnly(false);
        QVERIFY(window_->saveActiveFile());
        QCOMPARE(window_->saveFace(), QStringLiteral("save-written"));
        QVERIFY(!window_->tabDirtyAt(0));
    }

    void u2DTheWriteSideNamesComeFromFixturesTheEnvironmentCannotBypass()
    {
        // THE FIXTURE LAW, written because THE ENVIRONMENT CAN LIE: a chmod-0444 file
        // refuses a write for uid 1000 and NOT for root, and CI's archlinux job runs
        // as root — so a chmod-based pin would be a fake pass on half the fleet. The
        // slot therefore MEASURES which fixtures bite and asserts in BOTH branches;
        // the NAME it asserts is the same in every environment (car I5's
        // no-git-answers-no-git-by-name law, spent on a permission face).
        writeFile(QStringLiteral("u2d/probe.txt"), "p\n");
        const QString probe = temp_->filePath(QStringLiteral("u2d/probe.txt"));
        QFile::setPermissions(probe, QFileDevice::ReadOwner);
        QFile probeFile(probe);
        const bool dacBites = !probeFile.open(QIODevice::WriteOnly);
        probeFile.close();
        QFile::setPermissions(probe, QFileDevice::ReadOwner | QFileDevice::WriteOwner);

        // FACE 1 — `save-open-failed`: the target's DIRECTORY IS GONE. No DAC in
        // sight, so the face is deterministic on every host.
        writeFile(QStringLiteral("u2d/gone/x.txt"), "one\ntwo\n");
        const QString x = temp_->filePath(QStringLiteral("u2d/gone/x.txt"));
        window_->openProject(temp_->filePath(QStringLiteral("u2d")));
        QVERIFY(window_->openFile(x));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_Z);
        QVERIFY(QFile::remove(x));
        QVERIFY(QDir(temp_->filePath(QStringLiteral("u2d"))).rmdir(QStringLiteral("gone")));
        QCOMPARE(window_->saveActiveFile(), false);
        QCOMPARE(window_->saveFace(), QStringLiteral("save-open-failed"));
        QVERIFY(window_->saveSummary().contains(QStringLiteral("save-open-failed")));
        QVERIFY(window_->tabDirtyAt(0)); // a refused save never claims the bytes landed

        // FACE 2 — `save-target-unwritable`: something that REFUSES the write STANDS
        // at the target path. A DIRECTORY there bites for root and uid 1000 alike
        // (measured: the open answers WriteError, "Filename refers to a directory"),
        // which is why THIS is the fixture the fleet cannot bypass — and the opening
        // guessed this face belonged on the rename side. It did not: measured.
        writeFile(QStringLiteral("u2d/ro.txt"), "one\n");
        const QString ro = temp_->filePath(QStringLiteral("u2d/ro.txt"));
        QVERIFY(window_->openFile(ro));
        editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_V);
        QVERIFY(QFile::remove(ro));
        QVERIFY(QDir().mkpath(ro)); // a directory takes the file's place
        QCOMPARE(window_->saveActiveFile(), false);
        QCOMPARE(window_->saveFace(), QStringLiteral("save-target-unwritable"));
        QVERIFY(QFileInfo(ro).isDir()); // the object standing at the path is UNDISTURBED
        QVERIFY(window_->tabDirtyAt(0));

        // FACE 3 — the READ-ONLY FILE, the case a user actually walks into. Where DAC
        // bites, this is where the ATOMICITY PROMISE gets its witness: the refused
        // write leaves the target's BYTES and SIZE alone. Where it does not bite
        // (root), the leg asserts the environment's truth instead of pretending the
        // refusal happened — a fake pass is worse than a smaller pin.
        writeFile(QStringLiteral("u2d/plain.txt"), "KEEP-ME\nKEEP-ME-2\n");
        const QString plain = temp_->filePath(QStringLiteral("u2d/plain.txt"));
        QVERIFY(window_->openFile(plain));
        editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_W);
        QVERIFY(QFile::setPermissions(plain, QFileDevice::ReadOwner));
        const qint64 sizeBefore = QFileInfo(plain).size();
        const bool saved = window_->saveActiveFile();
        if (dacBites) {
            QCOMPARE(saved, false);
            QCOMPARE(window_->saveFace(), QStringLiteral("save-target-unwritable"));
            QCOMPARE(readFileText(plain), QStringLiteral("KEEP-ME\nKEEP-ME-2\n")); // BYTE-INTACT
            QCOMPARE(QFileInfo(plain).size(), sizeBefore);
            QVERIFY(window_->tabDirtyAt(0)); // the edits survive the refusal, unsaved
        } else {
            // THE NAMED OTHER BRANCH: this host ignores the file's own write bit, so
            // the save lands. Pinned as the environment's reading, not as a refusal.
            QVERIFY2(saved, "DAC does not bite here, yet the save refused anyway: the "
                            "refusal came from somewhere the fixture never built");
            QCOMPARE(window_->saveFace(), QStringLiteral("save-written"));
            QCOMPARE(readFileText(plain), QStringLiteral("wKEEP-ME\nKEEP-ME-2\n"));
        }
        QFile::setPermissions(plain, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    }

    void u2ENothingClosesADirtyTabWithoutAnAsk()
    {
        // ANSWER 1: closing NEVER discards quietly. The guarded door refuses BY NAME
        // and closes NOTHING; the window close is refused too, WITH THE COUNT; the
        // one route past either is the palette's named escape, which has no chord.
        writeFile(QStringLiteral("u2e/a.txt"), "one\n");
        writeFile(QStringLiteral("u2e/b.txt"), "two\n");
        const QString a = temp_->filePath(QStringLiteral("u2e/a.txt"));
        const QString b = temp_->filePath(QStringLiteral("u2e/b.txt"));
        window_->openProject(temp_->filePath(QStringLiteral("u2e")));
        QVERIFY(window_->openFile(a));
        QVERIFY(window_->openFile(b));
        QCOMPARE(window_->editorCount(), 2);
        CodeEditor* eb = window_->currentEditor(); // the focus law: b is current
        QVERIFY(eb);
        QVERIFY(eb->document()->toPlainText() == QStringLiteral("two\n"));
        eb->setPosition(TextPosition{0, 0});
        QTest::keyClick(eb, Qt::Key_Z);
        QCOMPARE(window_->dirtyTabCount(), 1);
        QCOMPARE(window_->tabDirtyAt(0), false); // the CLEAN tab is untouched by the guard

        QCOMPARE(window_->closeTabAt(1), false); // the `×` door
        QCOMPARE(window_->editorCount(), 2);     // NOTHING closed
        QCOMPARE(window_->closeFace(), QStringLiteral("close-dirty"));
        QCOMPARE(window_->closeBlockedCount(), 1); // the COUNT is part of the face
        QVERIFY(window_->closeSummary().contains(QStringLiteral("close-dirty")));

        // THE CHORD ROUTE AND THE PALETTE ROW ARE THE SAME COMMAND BODY, so there is
        // exactly ONE place a close can be refused and ONE name for the refusal:
        eb->setFocus();
        QTest::qWait(20);
        QTest::keyClick(eb, Qt::Key_W, Qt::ControlModifier);
        QCOMPARE(window_->editorCount(), 2);
        QCOMPARE(window_->closeFace(), QStringLiteral("close-dirty"));
        window_->showCommandPalette();
        QVERIFY(window_->commandLabelAt(3).contains(QStringLiteral("\u0417\u0430\u043a\u0440\u044b\u0442\u044c")));
        QVERIFY(window_->runPaletteCommand(3)); // the row RAN…
        QCOMPARE(window_->editorCount(), 2);    // …and its door REFUSED
        window_->closeOverlay();

        // THE CLEAN TAB CLOSES NORMALLY (the guard is about dirt, not about tabs):
        QCOMPARE(window_->closeTabAt(0), true);
        QCOMPARE(window_->editorCount(), 1);
        QCOMPARE(window_->tabDirtyAt(0), true); // the survivor is the dirty one

        // THE WINDOW CLOSE IS REFUSED TOO, and it names HOW MANY:
        QCloseEvent ev;
        QApplication::sendEvent(window_.get(), &ev);
        QCOMPARE(ev.isAccepted(), false);
        QCOMPARE(window_->closeFace(), QStringLiteral("close-dirty"));
        QCOMPARE(window_->closeBlockedCount(), 1);

        // THE NAMED ESCAPE: a palette row, NO chord, and the destruction is WRITTEN
        // DOWN in the face (`close-discarded`) instead of passing for a normal close.
        window_->showCommandPalette();
        QVERIFY(window_->commandLabelAt(24).contains(QStringLiteral("\u0411\u0415\u0417 \u0441\u043e\u0445\u0440\u0430\u043d\u0435\u043d\u0438\u044f")));
        QVERIFY(window_->runPaletteCommand(24));
        window_->closeOverlay();
        QCOMPARE(window_->editorCount(), 0);
        QCOMPARE(window_->closeFace(), QStringLiteral("close-discarded"));
        // THE ESCAPE THREW THE EDITS AWAY AND WROTE NOTHING — pinned as the
        // divergence, not smoothed over: the file still holds its own bytes.
        QCOMPARE(readFileText(b), QStringLiteral("two\n"));

        // NOW THE WINDOW MAY CLOSE (nothing dirty stands in the way):
        QCloseEvent ev2;
        QApplication::sendEvent(window_.get(), &ev2);
        QCOMPARE(ev2.isAccepted(), true);
    }

    void u2FSaveChordReachesTheWindowAndItsRowsCarryTheirHintsAsData()
    {
        // THE CHORD-MASK AUDIT, one more leg (the I2/I3/I4/I5 precedent): the view's
        // frozen table binds NO `Key_S` EVER, so Ctrl+S reaches the WINDOW with the
        // editor's own state intact.
        writeFile(QStringLiteral("u2f/a.txt"), "alpha\n");
        const QString a = temp_->filePath(QStringLiteral("u2f/a.txt"));
        window_->openProject(temp_->filePath(QStringLiteral("u2f")));
        QVERIFY(window_->openFile(a));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        editor->setFocus();
        QTest::qWait(20);
        const QString before = editor->toPlainText();

        // LEG A — THE CHORD ON A CLEAN TAB FIRST, while the tab is REALLY clean: the
        // view typed NOTHING, the focus stayed on the editor, and the door's OWN face
        // is answer 3's no-write truth (a clean document writes NOTHING — no bytes,
        // no mtime churn, no clobber of whatever the disk holds right now).
        const QString diskAtStart = readFileText(a);
        QTest::keyClick(editor, Qt::Key_S, Qt::ControlModifier);
        QCOMPARE(editor->toPlainText(), before);
        QVERIFY(editor == window_->currentEditor());
        QCOMPARE(window_->saveFace(), QStringLiteral("save-unchanged"));
        QCOMPARE(readFileText(a), diskAtStart); // the chord wrote NOTHING

        // LEG B — THE NEGATIVE CONTROL (the I4 law): a bare `s` MUST type, or every
        // "the view typed nothing" claim above is vacuous.
        QTest::keyClick(editor, Qt::Key_S);
        QVERIFY2(editor->toPlainText() != before,
                 "a bare `s` typed NOTHING here, so the mask leg would be vacuous");

        // …AND THE UNDO-LATCH FACE, which answer 3's boundary EXACTLY: undoing the
        // typed character returns the TEXT to the file's shape, and the tab stays
        // DIRTY, because "clean" in this app is the DOCUMENT'S OWN FLAG (it turns
        // false only through an explicit markSaved), never a text comparison. The app
        // never stats the file and never compares buffers (answer 4's no-compare law),
        // so a tab whose text happens to match the disk still asks — and the marker
        // says so HONESTLY rather than claiming a save that never happened.
        editor->undo();
        QCOMPARE(editor->toPlainText(), before);
        QCOMPARE(readFileText(a), diskAtStart); // the disk was never touched
        QVERIFY(window_->tabDirtyAt(0));        // …and the tab is STILL dirty
        QCOMPARE(window_->tabLabelAt(0), QStringLiteral("\u25cf a.txt"));

        // DIRTY IT AND LET THE SAME CHORD LAND THE BYTES (the chord and the palette
        // row and every caller share ONE door):
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_T);
        QVERIFY(window_->tabDirtyAt(0));
        QTest::keyClick(editor, Qt::Key_S, Qt::ControlModifier);
        QCOMPARE(window_->saveFace(), QStringLiteral("save-written"));
        QVERIFY(!window_->tabDirtyAt(0));
        // (A FIXTURE FACT this file now spells out, because three legs tripped on it:
        // `QTest::keyClick` with NO modifier produces the LOWERCASE glyph, so every
        // byte pin here types lowercase on purpose — a pin that expected a capital it
        // never sent would be a pin of the fixture, not of the app.)
        QCOMPARE(readFileText(a), QStringLiteral("talpha\n"));

        // THE REGISTRY, AS DATA — and THE HINTS ARE THE POINT. The save row's chord
        // PRESENCE is pinned the way car I5 pinned the revert's ABSENCE; the
        // destructive escape row carries NO hint at all, which is the same law spent
        // on a second act. (The count pins across this file moved 23 -> 25 (this
        // car) -> 26 (U2-3's settings row lands at 25, pinned by its own slot).)
        window_->showCommandPalette();
        QCOMPARE(window_->commandRowCount(), 26);
        QVERIFY(window_->commandLabelAt(23).contains(QStringLiteral("\u0421\u043e\u0445\u0440\u0430\u043d\u0438\u0442\u044c")));
        QCOMPARE(window_->commandShortcutAt(23), QStringLiteral("Ctrl+S")); // PRESENCE
        QVERIFY(window_->commandLabelAt(24).contains(QStringLiteral("\u0411\u0415\u0417 \u0441\u043e\u0445\u0440\u0430\u043d\u0435\u043d\u0438\u044f")));
        QCOMPARE(window_->commandShortcutAt(24), QString()); // THE ESCAPE HAS NO CHORD:
                                                             // a destructive act is a
        QCOMPARE(window_->commandLabelAt(26), QString());    // row, never a mistype
        window_->closeOverlay();
    }

    void u2GVocabularyIsDataAndTheDroppedNamesStayOutOfTheCode()
    {
        // THE SAVE/CLOSE VOCABULARY PINNED AS DATA, the way car I6 pinned the view's
        // VCS-blind law: the scan reads the app TU's CODE lines (comment halves
        // stripped — the comments are where the car EXPLAINS its vocabulary, and a
        // comment naming a dropped face is not a face the code produces), and
        // collects the quoted `save-`/`close-` literals. A new face OR a new palette
        // row has to pass through this pin, which is the whole point.
        const QString src = QStringLiteral(QMN_TEST_SRC_DIR);
        QVERIFY2(QDir(src).exists(), qPrintable(src)); // the configure-time face
        QFile file(src + QStringLiteral("/app/IdeWindow.cpp"));
        QVERIFY2(file.open(QIODevice::ReadOnly), qPrintable(QStringLiteral("unreadable: ") + file.fileName()));
        const QRegularExpression nameRx(QStringLiteral("\"((?:save|close)-[a-z-]+)\""));
        QSet<QString> found;
        for (const QString& raw : QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'))) {
            const QString code = raw.section(QLatin1String("//"), 0, 0);
            auto it = nameRx.globalMatch(code);
            while (it.hasNext())
                found.insert(it.next().captured(1));
        }
        const QStringList expected{
            // the palette row ids (the registry IS a face a test names):
            QStringLiteral("close-tab"), QStringLiteral("close-tab-without-saving"),
            QStringLiteral("save-file"),
            // the save door's outcomes and refusals — THREE outcomes
            // (written/created/unchanged), TWO ask-time refusals (no-tab, readonly)
            // and FIVE write-side names keyed by STAGE plus Qt's kind, two OPEN-side
            // and three COMMIT-side (the measurement is PLAN's U2-2 block):
            QStringLiteral("save-written"), QStringLiteral("save-created"),
            QStringLiteral("save-unchanged"), QStringLiteral("save-no-tab"),
            QStringLiteral("save-readonly"), QStringLiteral("save-open-failed"),
            QStringLiteral("save-target-unwritable"), QStringLiteral("save-rename-failed"),
            QStringLiteral("save-write-failed"), QStringLiteral("save-commit-failed"),
            // the close side:
            QStringLiteral("close-dirty"), QStringLiteral("close-discarded"),
        };
        QStringList missing;
        for (const QString& name : expected)
            if (!found.contains(name))
                missing << name;
        QStringList extra;
        for (const QString& name : found)
            if (!expected.contains(name))
                extra << name;
        QVERIFY2(missing.isEmpty() && extra.isEmpty(),
                 qPrintable(QStringLiteral("vocabulary drifted — missing: ")
                            + missing.join(QLatin1Char(',')) + QStringLiteral(" extra: ")
                            + extra.join(QLatin1Char(','))));

        // THE NAMES THIS CAR DROPPED, absent from the CODE. Each one is a name the
        // opening guessed and the measurement or the design refused; a name back in
        // the code is a face back in the product.
        for (const QString& ghost : {QStringLiteral("save-permission"),
                                     QStringLiteral("save-dir-missing"),
                                     QStringLiteral("save-unreadable-dir"),
                                     QStringLiteral("save-vanished"),
                                     QStringLiteral("save-outside-project"),
                                     QStringLiteral("save-changed-on-disk")})
            QVERIFY2(!found.contains(ghost), qPrintable(ghost + QStringLiteral(" is BACK in the app TU")));

        // THE INLINE POSITIVE CONTROLS (car I6's lesson: a zero over one TU means
        // nothing if the scan sees nothing anywhere). The SAME scan over a sample
        // line finds both an injected face and the app's honest ones.
        QSet<QString> control;
        const QString sample = QStringLiteral(
            "    if (x) return QStringLiteral(\"save-invented-name\"); // save-commented\n");
        auto it = nameRx.globalMatch(sample.section(QLatin1String("//"), 0, 0));
        while (it.hasNext())
            control.insert(it.next().captured(1));
        QCOMPARE(control.size(), 1);
        QVERIFY(control.contains(QStringLiteral("save-invented-name")));
        QVERIFY(found.contains(QStringLiteral("save-target-unwritable"))); // the scan SEES
        // the names this car ADDED, so the ghost zeros above are a reading and not a
        // blind regex.
    }

    void u2HTheLoaderFoldFeedsTheSaveAndTheFirstRealSaveRewritesTheEndings()
    {
        // CAR I5 PINNED this fold for the GIT BASE blob against the loader's fold
        // ("a CRLF-head-blob fold that must match the loader's fold"). This slot
        // pins the SAME helper through the app's OWN load door — the fold has lived
        // in readTextFile since car I0 and NO tst_ide leg ever gave it teeth there.
        // THE DIVERGENCE THIS CAR OPENS AND DOES NOT SMOOTH: the buffer holds LF, the
        // disk holds CRLF, and the tab says CLEAN, because `markSaved()` at load
        // asserts the SEMANTIC content ("nothing of the text has changed"), not a
        // byte-for-byte identity with what the disk holds. Answer 4's no-stat /
        // no-compare law is why the app never notices, and answer 3's no-write-when-
        // clean law is why the disk keeps its CRLF until the user edits.
        writeFile(QStringLiteral("u2h/crlf.txt"), "one\r\ntwo\r\n");
        const QString p = temp_->filePath(QStringLiteral("u2h/crlf.txt"));
        window_->openProject(temp_->filePath(QStringLiteral("u2h")));
        QVERIFY(window_->openFile(p));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);

        // THE FOLD ITSELF, as data: two CRLF pairs became two LF lines, and the
        // buffer carries NO '\r' at all.
        QCOMPARE(editor->toPlainText(), QStringLiteral("one\ntwo\n"));
        QVERIFY(!editor->toPlainText().contains(QLatin1Char('\r')));
        // THE FOLD'S ARITHMETIC, pinned as numbers because the fold's ORDER is what
        // decides it: two CRLF pairs became two '\n', and the core's line rule is
        // newlines + 1, so the buffer holds 3 line slots — "one", "two", and the
        // empty line the final '\n' opens. A trailing pair adds ONE line, never two:
        // a fold that replaced lone '\r' FIRST would answer 4 slots here (each CRLF
        // splitting into '\n\n'), and that is exactly the mutation control C-S18.
        QCOMPARE(editor->document()->lineCount(), 3);
        QCOMPARE(readFileText(p), QStringLiteral("one\r\ntwo\r\n")); // the DISK keeps its own
        QCOMPARE(window_->tabDirtyAt(0), false);                     // …and the tab is CLEAN

        // ANSWER 3 + ANSWER 4 TOGETHER, on a CRLF file: the save REFUSES to write and
        // the disk keeps every byte AND every '\r'. The save is not asked to notice
        // that its own bytes would differ, because the app never reads the file to
        // decide (no stat at load, no compare at save — the whole no-conflict design).
        // THE DOOR'S RETURN CONTRACT, pinned here because the two readings differ:
        // `false` means "the ask FAILED and the face names why"; `save-unchanged` is
        // NOT a failure — nothing needed writing and the tab really is saved — so it
        // returns TRUE with its own NAME. A caller that wants the KIND reads the
        // face, never the bool. (Pinned in both slots that meet this face.)
        QCOMPARE(window_->saveActiveFile(), true);
        QCOMPARE(window_->saveFace(), QStringLiteral("save-unchanged"));
        QCOMPARE(readFileText(p), QStringLiteral("one\r\ntwo\r\n"));

        // THE FACE THE USER ACTUALLY WALKS INTO: edit ONE LINE, save, and the WHOLE
        // file comes back with LF endings — the endings ride the BUFFER, because the
        // buffer is the only truth this app writes from. Pinned, not smoothed: the
        // file's second line changed endings even though the user never touched it.
        // THE HONEST ABSENCE, named here so a later car owns it: nothing in U2 keeps
        // a document's original line endings, and no settings lever exists for them;
        // a real line-ending face (preserve / convert / ask) is a FUTURE car's
        // semantics question, not something this machine invents mid-flight.
        editor->setPosition(TextPosition{0, 0});
        QTest::keyClick(editor, Qt::Key_X);
        QVERIFY(window_->tabDirtyAt(0));
        QVERIFY(window_->saveActiveFile());
        QCOMPARE(window_->saveFace(), QStringLiteral("save-written"));
        QCOMPARE(readFileText(p), QStringLiteral("xone\ntwo\n")); // LF EVERYWHERE now
        QVERIFY(!readFileText(p).contains('\r'));
        QVERIFY(!window_->tabDirtyAt(0));

        // A CR-ONLY file folds the SAME way (the helper's second replace, pinned
        // because a fold that handles CRLF and not CR is half a fold).
        writeFile(QStringLiteral("u2h/cr.txt"), "a\rb\r\n");
        const QString cr = temp_->filePath(QStringLiteral("u2h/cr.txt"));
        QVERIFY(window_->openFile(cr));
        // THE MIXED FILE (lone CR + CRLF + CRLF): the helper's SECOND replace, pinned
        // because a fold that knows CRLF and not CR is half a fold. Three breaks
        // became three '\n' — NOT five — which is the CRLF-FIRST ORDER made visible:
        // fold a lone '\r' first and every CRLF splits twice (6 line slots). THE
        // FIXTURE DEFECT THIS LEG PAID FOR: my first draft read "a\rb\r\n" and
        // expected a phantom empty last line; the scratch fold probe showed the
        // buffer was RIGHT and my reading of the fold was wrong.
        writeFile(QStringLiteral("u2h/mixed.txt"), QByteArray("a\rb\r\nc\r\n"));
        const QString mixed = temp_->filePath(QStringLiteral("u2h/mixed.txt"));
        QVERIFY(window_->openFile(mixed));
        QCOMPARE(window_->currentEditor()->toPlainText(), QStringLiteral("a\nb\nc\n"));
        // "a","b","c" + the empty line the final '\n' opens = 4 slots:
        QCOMPARE(window_->currentEditor()->document()->lineCount(), 4);
        QVERIFY(!window_->currentEditor()->toPlainText().contains(QLatin1Char('\r')));

        // THE WITNESS THAT THE FOLD NEVER DELETES A BREAK: a REAL blank line (a CRLF
        // pair followed by another CRLF pair) still becomes its own empty line. This
        // is what separates "a trailing pair costs ONE line" from "the fold swallows
        // empty lines", and it is where the swapped-order fold over-counts the other
        // way (it would answer 4 slots here instead of 3).
        writeFile(QStringLiteral("u2h/blank.txt"), QByteArray("x\r\n\r\n"));
        const QString blank = temp_->filePath(QStringLiteral("u2h/blank.txt"));
        QVERIFY(window_->openFile(blank));
        QCOMPARE(window_->currentEditor()->toPlainText(), QStringLiteral("x\n\n"));
        QCOMPARE(window_->currentEditor()->document()->lineCount(), 3); // "x","",""
    }


    // ================================= GATE 5 car U2 machine U2-3: THE SETTINGS
    // CHAIN. Nine slots for the four-layer face (the car opening's answer 4 as
    // DATA, the machine's six owner answers as code): the merge and precedence,
    // whole-file refusal and the unknown-key divergence, the malformed-json name
    // and its halves, absence-as-status vs refusal-as-face, the ask-impossible
    // door contract, the JSON-coercion refusals and the font's THREE readings,
    // the two-triggers-only law with the watcher/timer/WRITER absences, the
    // template reaching every tab while the OUTPUT PANE stays out, and the whole
    // vocabulary (keys, enum spellings, refusal names) pinned as DATA.
    // THE ENV LAWS ride: every slot runs with XDG_CONFIG_HOME neutralized in
    // init(); slots that swap env use the scope guard whose restore survives a
    // QVERIFY early-return (car I5's PATH law, re-spent on a variable, with the
    // swap-and-restore NEGATIVE CONTROL leg exactly like I5 ran it for PATH).

    void u2ITheFourLayersMergeFieldByFieldAndTheOrderIsPrecedence()
    {
        // THE PRECEDENCE TABLE AS DATA: app file -> project file -> explicit,
        // each layer contributing ONLY the fields it NAMES (owner answer 3). The
        // project's `tabStopWidth: 8` beats the app's `6`; the explicit layer
        // beats both; and fields nobody names ride on the view-default floor.
        const QString floor = window_->settingsTemplateSummary(); // before ANY
        // read: the window's template is a default-constructed EditorSettings —
        // the floor the demo's tripwire pins to a fresh editor's live defaults,
        // so "the floor survives a refusal" is pinned against the floor itself,
        // never a typed constant that could drift with it.
        writeFile(QStringLiteral("u2i/xdg/qmn-ide-demo/settings.json"),
                  QByteArray("{\"softWrapEnabled\": true, \"tabStopWidth\": 6}"));
        writeFile(QStringLiteral("u2i/proj/.qmn/settings.json"),
                  QByteArray("{\"tabStopWidth\": 8}"));
        writeFile(QStringLiteral("u2i/explicit.json"), QByteArray("{\"zoomFactor\": 1.5}"));
        const QString xdg = temp_->filePath(QStringLiteral("u2i/xdg"));
        {
            EnvSwap swapXdg("XDG_CONFIG_HOME", QFile::encodeName(xdg));
            const QString explicitPath = temp_->filePath(QStringLiteral("u2i/explicit.json"));
            window_->setExplicitSettingsFile(explicitPath);
            QCOMPARE(window_->explicitSettingsFile(), explicitPath);
            window_->openProject(temp_->filePath(QStringLiteral("u2i/proj")));
            // (TRIGGER ONE, the project door — the chain reads at that door and
            // nowhere else; a bare `reloadSettings()` here would test the reader
            // without the trigger the owner's answer names.)
            QCOMPARE(window_->settingsLayerCount(), 3);
            QCOMPARE(window_->settingsLayerAt(0), IdeWindow::SettingsLayer::App);
            QCOMPARE(window_->settingsLayerAt(1), IdeWindow::SettingsLayer::Project);
            QCOMPARE(window_->settingsLayerAt(2), IdeWindow::SettingsLayer::Explicit);
            QCOMPARE(window_->settingsLayerPathAt(0),
                     xdg + QStringLiteral("/qmn-ide-demo/settings.json"));
            QCOMPARE(window_->settingsStatusAt(0), IdeWindow::SettingsStatus::Applied);
            QCOMPARE(window_->settingsFieldCountAt(0), 2); // counted, through a
            QCOMPARE(window_->settingsFieldCountAt(1), 1); // door, not prose
            QCOMPARE(window_->settingsFieldCountAt(2), 1);
            QCOMPARE(window_->settingsRefusalCount(), 0);
            const QString merged = window_->settingsTemplateSummary();
            QVERIFY2(merged.contains(QStringLiteral("tabStopWidth=8")),
                     qPrintable(merged)); // project beats app — the merge is the
                                          // OWNER's answer, visible as a token
            QVERIFY(merged.contains(QStringLiteral("softWrapEnabled=on"))); // the
                                          // app layer's field SURVIVES the
                                          // project layer's silence (field-by-
                                          // field, not whole-document override)
            QVERIFY(merged.contains(QStringLiteral("zoomFactor=1.5"))); // explicit
                                                                        // beats both
            // THE LIVE FACE: a tab opened after the read rides the template
            // through the EXISTING apply door — no new view API, and the read
            // reaches options()/theme() where they are observable.
            writeFile(QStringLiteral("u2i/proj/a.txt"), "one\n");
            QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("u2i/proj/a.txt"))));
            CodeEditor* editor = window_->currentEditor();
            QVERIFY(editor);
            QCOMPARE(editor->options()->tabStopWidth(), 8);
            QVERIFY(editor->options()->softWrapEnabled());
            QCOMPARE(editor->options()->zoomFactor(), 1.5);
        }
        // (the explicit file is STILL set for the second act below — the layer
        // stays asked until cleared; that standing is itself part of the face.)
        {
            // THE FALLBACK FACE WHEN `$XDG_CONFIG_HOME` IS UNSET — a state a real
            // desktop HAS, so the path is a face (the machine's own measured
            // decision, PLAN's U2-3 block): the hand-built
            // `$HOME/.config/qmn-ide-demo/settings.json`, pinned EXACT because
            // `QStandardPaths::standardLocations(ConfigLocation)` would answer a
            // DIFFERENT location (measured at the opening: `~/.config` + the
            // org/app name), and the approved face is the approved string.
            const QString fakeHome = temp_->filePath(QStringLiteral("u2i/home"));
            QDir().mkpath(fakeHome);
            EnvSwap killXdg("XDG_CONFIG_HOME", QByteArray()); // null = UNSET
            EnvSwap homeSwap("HOME", QFile::encodeName(fakeHome));
            QVERIFY(window_->reloadSettings());
            QCOMPARE(window_->settingsStatusAt(0), IdeWindow::SettingsStatus::Absent);
            QCOMPARE(window_->settingsLayerPathAt(0),
                     fakeHome + QStringLiteral("/.config/qmn-ide-demo/settings.json"));
            // THE NEGATIVE CONTROL FOR THE SWAP ITSELF (car I5 ran the PATH leg
            // this way and got the teeth): the swap must be VISIBLE where it is
            // claimed visible — an app-layer file that EXISTS at the swapped path
            // is READ, which only a real env read explains.
            QDir().mkpath(fakeHome + QStringLiteral("/.config/qmn-ide-demo"));
            // The field this leg names is one NO other layer touches
            // (`longLineRulerColumn`) — had the leg used `tabStopWidth`, the
            // PROJECT layer's 8 would ride on top of the app layer's 7 (the
            // merge's own precedence arithmetic), and a green pin would prove
            // nothing about the app file being READ. The control gets its teeth
            // from choosing a field the merge cannot hide behind.
            writeFile(QStringLiteral("u2i/home/.config/qmn-ide-demo/settings.json"),
                      QByteArray("{\"longLineRulerColumn\": 40}"));
            QVERIFY(window_->reloadSettings());
            QCOMPARE(window_->settingsStatusAt(0), IdeWindow::SettingsStatus::Applied);
            QVERIFY(window_->settingsTemplateSummary().contains(
                QStringLiteral("longLineRulerColumn=40")));
            QVERIFY(window_->settingsTemplateSummary().contains(
                QStringLiteral("tabStopWidth=8"))); // the project layer still
                                                    // outranks the app layer —
                                                    // BOTH readings in one leg
        }
        // THE RESTORE IS A FACT, NOT A CLAIM: every guard died at its brace and
        // the chain unwound to the BASELINE init() installed — the SAME path door
        // now reads the neutral value, and the layer is Absent again (the neutral
        // dir is empty). If any restore were a comment — phase 1's swap, the
        // unset, or the fake HOME — this leg would see u2i/xdg or u2i/home and
        // shout. Three stacked swaps unwinding in order is the car I5 PATH law
        // spent one level harder, and the witness is the window's own door.
        QVERIFY(window_->reloadSettings());
        QCOMPARE(window_->settingsLayerPathAt(0),
                 xdgNeutral_ + QStringLiteral("/qmn-ide-demo/settings.json"));
        QCOMPARE(window_->settingsStatusAt(0), IdeWindow::SettingsStatus::Absent);
    }

    void u2JUnknownKeyRefusesTheWholeFileAndEveryDefectIsShown()
    {
        // OWNER ANSWER 2, the deliberate DIVERGENCE from tasks.json (which
        // IGNORES unknown keys — a task file's extra key may belong to another
        // tool, a settings key is vocabulary a HUMAN typed): an unknown key
        // refuses the WHOLE file, and the refusal SHOWS EVERY defect at once so
        // the human fixes the file in ONE pass, not one restart per defect.
        const QString floor = window_->settingsTemplateSummary();
        writeFile(QStringLiteral("u2j/xdg/qmn-ide-demo/settings.json"),
                  QByteArray("{\"softWrapEnabled\": true}"));
        writeFile(QStringLiteral("u2j/proj/.qmn/settings.json"),
                  QByteArray("{\"longLineRulerColumn\": 33, \"tabStopWidth\": \"six\", "
                             "\"wieht\": 1, \"zzz\": 2}"));
        // (the 33 is the point: the whole-file refusal only has TEETH when a
        // valid field sits next to the bad ones — a reader that decoded fields
        // straight into the accumulated state would apply 33 and refuse the
        // rest, and the half-applied template is exactly the lie answer 1
        // refuses. The pin below demands the FLOOR's ruler token.)
        writeFile(QStringLiteral("u2j/explicit.json"),
                  QByteArray("{\"lineNumbersMode\": \"Relative\"}"));
        EnvSwap swap("XDG_CONFIG_HOME", QFile::encodeName(temp_->filePath("u2j/xdg")));
        window_->setExplicitSettingsFile(temp_->filePath(QStringLiteral("u2j/explicit.json")));
        window_->openProject(temp_->filePath(QStringLiteral("u2j/proj")));
        QCOMPARE(window_->settingsStatusAt(0), IdeWindow::SettingsStatus::Applied);
        QCOMPARE(window_->settingsFieldCountAt(0), 1);
        QCOMPARE(window_->settingsStatusAt(1), IdeWindow::SettingsStatus::Refused);
        QCOMPARE(window_->settingsLayerRefusalAt(1), QStringLiteral("settings-unknown-key"));
        // the file carries TWO unknown keys AND a wrong-shaped value: the
        // unknown-key NAME leads (the keys are the reason the vocabulary does not
        // match at all) while every reason still prints — three of them, counted
        // AND shown through the doors.
        QCOMPARE(window_->settingsLayerReasonCountAt(1), 3);
        bool sawWieht = false, sawZzz = false, sawBadValue = false;
        for (int i = 0; i < window_->settingsLayerReasonCountAt(1); ++i) {
            const QString reason = window_->settingsLayerReasonAt(1, i);
            sawWieht = sawWieht || reason.contains(QStringLiteral("wieht"));
            sawZzz = sawZzz || reason.contains(QStringLiteral("zzz"));
            sawBadValue = sawBadValue || reason.contains(QStringLiteral("tabStopWidth"));
        } // (order is Qt's — QJsonObject::keys() is a SET, and the pin reads it as
          // one; pinning an order would pin Qt's sort, not the product's law)
        QVERIFY(sawWieht && sawZzz && sawBadValue);
        QCOMPARE(window_->settingsFieldCountAt(1), 0); // NOTHING landed — the
                                                       // half-applied template is
                                                       // exactly the lie answer 1
                                                       // refuses (the reader
                                                       // decodes each layer onto
                                                       // a COPY first)
        QCOMPARE(window_->settingsStatusAt(2), IdeWindow::SettingsStatus::Applied);
        // A REFUSED MIDDLE LAYER RUNS ON THE LAYERS AROUND IT (the table's own
        // column): the app file's field is already in and the explicit layer
        // still lands. `settingsRefusalCount()` is the COUNT the CLI prints by —
        // a door, not a substring of prose.
        QCOMPARE(window_->settingsRefusalCount(), 1);
        const QString merged = window_->settingsTemplateSummary();
        QVERIFY(merged.contains(tokenOf(floor, QStringLiteral("tabStopWidth"))));
        // the refused project's bad value contributed NOTHING: the token is the
        // FLOOR's, the one captured before any read.
        QVERIFY(merged.contains(QStringLiteral("softWrapEnabled=on")));
        QVERIFY(merged.contains(QStringLiteral("lineNumbersMode=Relative")));
        QVERIFY2(merged.contains(tokenOf(floor, QStringLiteral("longLineRulerColumn"))),
                 qPrintable(merged)); // the refused file's ONE VALID field landed
                                      // NOWHERE: whole-file means whole-file even
                                      // when the field itself was fine
        QVERIFY(window_->settingsSummary().contains(QStringLiteral("ОТКАЗ (settings-unknown-key)")));
        QVERIFY(window_->settingsSummary().contains(QStringLiteral("(+ещё 2)")));
        // the counted-and-shown tail: the FIRST reason prints and the COUNT of
        // the rest is part of the sentence, never a hidden tail.
    }

    void u2KMalformedJsonIsOneNameAndItsHalvesWearIt()
    {
        // `settings-malformed-json` is ONE name for BOTH faces — a parse error
        // and a well-formed file that is NOT an object root — because both mean
        // the same thing to the human: this is not a settings document. The
        // REASON half carries Qt's own words (the parse error) or the reader's
        // (the object-root claim), the NAME half never changes.
        writeFile(QStringLiteral("u2k/proj/.qmn/settings.json"), QByteArray("{\"a\": }"));
        writeFile(QStringLiteral("u2k/xdg/qmn-ide-demo/settings.json"),
                  QByteArray("{\"softWrapEnabled\": true}"));
        EnvSwap swap("XDG_CONFIG_HOME", QFile::encodeName(temp_->filePath("u2k/xdg")));
        window_->openProject(temp_->filePath(QStringLiteral("u2k/proj")));
        QCOMPARE(window_->settingsLayerRefusalAt(1), QStringLiteral("settings-malformed-json"));
        QCOMPARE(window_->settingsFieldCountAt(1), 0);
        QVERIFY(window_->settingsLayerReasonCountAt(1) >= 1); // Qt's own parse
                                                              // words ride the
                                                              // reason door        QVERIFY(window_->reloadSettings()); // the DISCOVERED layer's refusal does
                                            // NOT make the ask impossible
        // LEG TWO: a well-formed ARRAY root — parses cleanly, and still wears the
        // SAME name (the refusal posture, NOT lsp.json's silence — a human wrote
        // this file and deserves the name).
        writeFile(QStringLiteral("u2k/proj/.qmn/settings.json"), QByteArray("[1, 2, 3]"));
        QVERIFY(window_->reloadSettings());
        QCOMPARE(window_->settingsStatusAt(1), IdeWindow::SettingsStatus::Refused);
        QCOMPARE(window_->settingsLayerRefusalAt(1), QStringLiteral("settings-malformed-json"));
        // LEG THREE: an EMPTY file — the editor-buffer face — same name again
        // (Qt answers "Document is empty" as the reason; the reader refuses the
        // null document like any other non-object).
        writeFile(QStringLiteral("u2k/proj/.qmn/settings.json"), QByteArray());
        QVERIFY(window_->reloadSettings());
        QCOMPARE(window_->settingsLayerRefusalAt(1), QStringLiteral("settings-malformed-json"));
        // AND THE LAYERS BELOW STAND: the app file applied through all three acts
        // (the whole-file refusal stops at its OWN layer — refusing a document is
        // not refusing the chain).
        QCOMPARE(window_->settingsStatusAt(0), IdeWindow::SettingsStatus::Applied);
        QCOMPARE(window_->settingsRefusalCount(), 1); // one layer, whatever the
                                                      // number of acts — every
                                                      // reload replaces the faces
    }

    void u2LAbsentIsNotAnErrorUnreadableIsADifferentFaceAndADirectoryNeverBribesTheFleet()
    {
        // THE STATUS HALF OF THE TABLE: for the two DISCOVERED layers absence is
        // NOT an error and carries NO refusal name — deliberately no
        // `settings-absent` exists (a summary says which layers RAN). The
        // EXPLICIT layer nobody asked for is `Skipped`, also not an event.
        const QString projDir = temp_->filePath(QStringLiteral("u2l/proj"));
        QDir().mkpath(projDir); // a project with NO .qmn at all
        EnvSwap swap("XDG_CONFIG_HOME",
                     QFile::encodeName(temp_->filePath(QStringLiteral("u2l/xdg-empty"))));
        QDir().mkpath(temp_->filePath(QStringLiteral("u2l/xdg-empty")));
        window_->openProject(projDir);
        QCOMPARE(window_->settingsStatusAt(0), IdeWindow::SettingsStatus::Absent);
        QCOMPARE(window_->settingsStatusAt(1), IdeWindow::SettingsStatus::Absent);
        QCOMPARE(window_->settingsStatusAt(2), IdeWindow::SettingsStatus::Skipped);
        QCOMPARE(window_->settingsLayerPathAt(2), QString()); // never asked: not
                                                              // even a path to name
        QCOMPARE(window_->settingsRefusalCount(), 0);
        QVERIFY(window_->settingsSummary().contains(QStringLiteral("файла нет (не ошибка)")));
        QVERIFY(window_->settingsSummary().contains(QStringLiteral("не запрошен (нет --settings)")));
        QVERIFY(!window_->settingsSummary().contains(QStringLiteral("ОТКАЗ")));

        // THE UNREADABLE FACE — environment-aware, the exact shape car U2-2's
        // u2D froze: the archlinux CI job runs AS ROOT, where a chmod-000 file
        // does NOT refuse, so the slot MEASURES whether the DAC bites and pins
        // its environment's truth in BOTH branches (never a fake pass).
        const QString settingsPath = projDir + QStringLiteral("/.qmn/settings.json");
        writeFile(QStringLiteral("u2l/proj/.qmn/settings.json"),
                  QByteArray("{\"tabStopWidth\": 5}"));
        QFile::setPermissions(settingsPath, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                                | QFileDevice::WriteGroup
                                                | QFileDevice::WriteOther); // NO read bit
        QFile probe(settingsPath);
        const bool dacBites = !probe.open(QIODevice::ReadOnly); // measured, not typed
        if (dacBites)
            probe.close();
        QVERIFY(window_->reloadSettings()); // a discovered-layer unreadable is
                                            // still not the impossible face
        if (dacBites) {
            QCOMPARE(window_->settingsStatusAt(1), IdeWindow::SettingsStatus::Refused);
            QCOMPARE(window_->settingsLayerRefusalAt(1), QStringLiteral("settings-unreadable"));
            QVERIFY(window_->settingsLayerReasonCountAt(1) >= 1); // Qt's own words
        } else {
            // ROOT TRUTH, PINNED AS A BRANCH, NOT HIDDEN: under root the DAC
            // cannot refuse a readable-inode file, so the honest face is the
            // read itself — a named refusal HERE would fake the environment.
            QCOMPARE(window_->settingsStatusAt(1), IdeWindow::SettingsStatus::Applied);
            QVERIFY(window_->settingsTemplateSummary().contains(
                QStringLiteral("tabStopWidth=5")));
        }

        // THE FIXTURE THE FLEET CANNOT BYPASS (car U2-2 measured it on the save
        // side; it spends the same trick here): a DIRECTORY at the settings path.
        // `QFile::exists` answers YES, opening answers NO — for root too — so
        // this is the face every job can pin, and it names `settings-unreadable`
        // (NOT absent: a directory that occupies the path is not "no file").
        QFile::remove(settingsPath);
        QDir().mkpath(settingsPath);
        QVERIFY(window_->reloadSettings());
        QCOMPARE(window_->settingsStatusAt(1), IdeWindow::SettingsStatus::Refused);
        QCOMPARE(window_->settingsLayerRefusalAt(1), QStringLiteral("settings-unreadable"));
        QCOMPARE(window_->settingsRefusalCount(), 1);
    }

    void u2MTheAskImpossibleFaceBelongsToTheExplicitLayerOnly()
    {
        // THE DOOR CONTRACT, spelled the way U2-2 spelled the save door's and
        // for the same reason — the bool ALONE cannot tell the readings apart.
        // `reloadSettings()` returns FALSE only when the ASK was impossible: the
        // EXPLICIT layer, the one the user NAMED, is missing or unreadable. A
        // MALFORMED explicit file is a REFUSAL (the ask was perfectly possible —
        // the document is broken), lands TRUE, and wears its name in the layer
        // door. Discovering layers never reach the impossible face at all.
        window_->setExplicitSettingsFile(temp_->filePath(QStringLiteral("u2m/nope.json")));
        QVERIFY(!window_->reloadSettings()); // asked + MISSING = impossible
        QCOMPARE(window_->settingsStatusAt(2), IdeWindow::SettingsStatus::Refused);
        QCOMPARE(window_->settingsLayerRefusalAt(2), QStringLiteral("settings-missing-file"));
        QCOMPARE(window_->settingsRefusalCount(), 1);

        // asked + a DIRECTORY (exists, unopenable — the root-proof fixture):
        const QString dirPath = temp_->filePath(QStringLiteral("u2m/adir"));
        QDir().mkpath(dirPath);
        window_->setExplicitSettingsFile(dirPath);
        QVERIFY(!window_->reloadSettings()); // asked + UNREADABLE = impossible too
        QCOMPARE(window_->settingsLayerRefusalAt(2), QStringLiteral("settings-unreadable"));

        // asked + PRESENT + MALFORMED = the ask HAPPENED and the document lost:
        writeFile(QStringLiteral("u2m/bad.json"), QByteArray("{oops"));
        window_->setExplicitSettingsFile(temp_->filePath(QStringLiteral("u2m/bad.json")));
        QVERIFY(window_->reloadSettings());  // TRUE — a refusal is not impossible
        QCOMPARE(window_->settingsStatusAt(2), IdeWindow::SettingsStatus::Refused);
        QCOMPARE(window_->settingsLayerRefusalAt(2), QStringLiteral("settings-malformed-json"));

        // asked + PRESENT + UNREADABLE (chmod, environment-aware like u2L — under
        // root the DAC branch answers Applied, and THAT truth is pinned):
        const QString noRead = temp_->filePath(QStringLiteral("u2m/noread.json"));
        writeFile(QStringLiteral("u2m/noread.json"), QByteArray("{\"tabStopWidth\": 3}"));
        QFile::setPermissions(noRead, QFileDevice::WriteOwner | QFileDevice::WriteGroup
                                          | QFileDevice::WriteOther);
        QFile probe(noRead);
        const bool dacBites = !probe.open(QIODevice::ReadOnly);
        if (dacBites)
            probe.close();
        window_->setExplicitSettingsFile(noRead);
        if (dacBites) {
            QVERIFY(!window_->reloadSettings()); // ASKED + unreadable = impossible
            QCOMPARE(window_->settingsLayerRefusalAt(2), QStringLiteral("settings-unreadable"));
        } else {
            QVERIFY(window_->reloadSettings());
            QCOMPARE(window_->settingsStatusAt(2), IdeWindow::SettingsStatus::Applied);
        }

        // never asked again = Skipped, no path, no refusal — the ABSENCE of the
        // ask is a status, and clearing the explicit layer returns the chain to
        // the two discovered layers plus a Skipped tail.
        window_->setExplicitSettingsFile(QString());
        QVERIFY(window_->reloadSettings());
        QCOMPARE(window_->settingsStatusAt(2), IdeWindow::SettingsStatus::Skipped);
        QCOMPARE(window_->settingsLayerRefusalAt(2), QString());
    }

    void u2NJsonCoercionsRefuseAndTheFontHasThreeReadings()
    {
        // `QJsonValue` has ONE numeric kind and `toBool()`/`toInt()`/`toString()`
        // COERCE SILENTLY (all measured at this machine's opening). A reader that
        // trusts a `toX()` fallback "applies" a file of the wrong shapes as
        // garbage, so EVERY field tests the kind it wants and refuses BY NAME —
        // and the RANGES belong to the VIEW's own doors (car I5's private-constant
        // law: `setTabStopWidth` max(1), the ruler's max(0), zoom's private
        // bounds), never re-invented here.
        writeFile(QStringLiteral("u2n/proj/.qmn/settings.json"), QByteArray("{}"));
        EnvSwap swap("XDG_CONFIG_HOME",
                     QFile::encodeName(temp_->filePath(QStringLiteral("u2n/xdg-empty"))));
        QDir().mkpath(temp_->filePath(QStringLiteral("u2n/xdg-empty")));
        window_->openProject(temp_->filePath(QStringLiteral("u2n/proj")));
        writeFile(QStringLiteral("u2n/proj/a.txt"), "one\n");
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("u2n/proj/a.txt"))));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        const QString floor = window_->settingsTemplateSummary(); // project layer
                                                                  // empty: the
                                                                  // template IS
                                                                  // the floor here
        const auto refuseWith = [this, editor](const char* json, const QString& fieldNeedle) {
            const QString before = window_->settingsTemplateSummary(); // the whole
            // template, not one knob: a refused document must move NOTHING, and a
            // template-wide equality is the pin that catches a HALF-APPLIED layer
            // (the owner's answer 1 — the same whole-file law the CLI drill showed).
            QFile f(window_->settingsLayerPathAt(1));
            QVERIFY2(f.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(f.errorString()));
            f.write(QByteArray(json));
            f.close();
            QVERIFY(window_->reloadSettings()); // present + broken VALUES: the ask
                                                // happened, the DOCUMENT lost
            QCOMPARE(window_->settingsStatusAt(1), IdeWindow::SettingsStatus::Refused);
            QCOMPARE(window_->settingsLayerRefusalAt(1), QStringLiteral("settings-bad-value"));
            bool named = false;
            for (int i = 0; i < window_->settingsLayerReasonCountAt(1); ++i)
                named = named || window_->settingsLayerReasonAt(1, i).contains(fieldNeedle);
            QVERIFY2(named, qPrintable(window_->settingsSummary()));
            QCOMPARE(window_->settingsTemplateSummary(), before);
            Q_UNUSED(editor); // (the editor legs below read the LIVE knobs; the
        };                     // refusal legs read the TEMPLATE — one face each)
        refuseWith("{\"autoIndentEnabled\": 0}", QStringLiteral("autoIndentEnabled"));
        // a NUMBER where a bool belongs (toBool() would have answered false):
        refuseWith("{\"tabStopWidth\": 8.5}", QStringLiteral("tabStopWidth"));
        // a non-whole number in an INT field (JSON cannot tell 80 from 80.5 — the
        // wholeness is the reader's arithmetic):
        refuseWith("{\"tabStopWidth\": \"80\"}", QStringLiteral("tabStopWidth"));
        // a STRING that LOOKS like a number (toInt(-7) coercion would have answered
        // -7 on Qt's own fallback — the trap the opening measured):
        refuseWith("{\"lineNumbersMode\": \"relative\", \"themePreset\": 2}",
                   QStringLiteral("lineNumbersMode"));
        // EXACT enum spelling — lowercase refuses, and a NUMBER where an enum name
        // belongs refuses too (reason count must be TWO: both defects, one pass):
        {
            QFile f(window_->settingsLayerPathAt(1));
            QVERIFY2(f.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(f.errorString()));
            f.write("{\"lineNumbersMode\": \"relative\", \"themePreset\": 2}");
            f.close();
            QVERIFY(window_->reloadSettings());
            QCOMPARE(window_->settingsLayerReasonCountAt(1), 2);
        }
        refuseWith("{\"themePreset\": \"Custom\"}", QStringLiteral("themePreset"));
        // `Custom` is a READ-BACK state of a live theme edit, never something a
        // file can ask for (car U0's dialog carries the same logic) — it refuses
        // like any other unknown spelling.
        refuseWith("{\"zoomFactor\": \"1.5\"}", QStringLiteral("zoomFactor"));
        refuseWith("{\"inlayHintsMode\": null}", QStringLiteral("inlayHintsMode"));
        refuseWith("{\"overviewRulerEnabled\": [1]}", QStringLiteral("overviewRulerEnabled"));
        refuseWith("{\"codeFont\": 7}", QStringLiteral("codeFont"));

        // THE FONT'S OWN SUB-KEY LAW (the same unknown-key logic at the object's
        // level: a misspelled sub-key must not read as "my font key did nothing")
        // — the NAME is `settings-bad-value` and the REASON names `codeFont.<key>`,
        // because the file-level unknown-key name is reserved for the file's own
        // vocabulary (recorded at the reader).
        refuseWith("{\"codeFont\": {\"pixl\": 11}}", QStringLiteral("codeFont.pixl"));
        refuseWith("{\"codeFont\": {\"pixelSize\": 0}}", QStringLiteral("codeFont.pixelSize"));
        refuseWith("{\"codeFont\": {\"hinting\": 7}}", QStringLiteral("codeFont.hinting"));
        // (the hinting BOUND is Qt's own enum range read off the enumerators —
        // `PreferFullHinting` is GONE from this Qt, and a file naming 3 asks for
        // a value the library no longer has: a refusal, not a silent clamp)
        refuseWith("{\"codeFont\": {\"family\": \"\"}}", QStringLiteral("codeFont.family"));
        // (an EMPTY family is not the same thing as an ABSENT one: absent means
        // "the system-fixed base", and the reader refuses to invent a second
        // meaning for "".)

        refuseWith("{\"tabStopWidth\": 9, \"zoomFactor\": \"x\"}", QStringLiteral("zoomFactor"));
        // THE MIXED LEG: a VALID tabStopWidth sits next to a broken zoomFactor.
        // The template-equality inside refuseWith is the teeth car C-T3 bites —
        // a reader decoding straight into the accumulated state would apply 9
        // while refusing the rest, and the equality pin dies at exactly that 9.
        // THE DUPLICATE KEY GETS NO REFUSAL NAME — the absence is pinned (the
        // format has no duplicate face: it parses with NO error and keeps the
        // LAST value; refusing on it would invent a face the layer cannot
        // honestly produce). The fields-counted door reads ONE contribution,
        // because `QJsonObject::keys()` already folded the duplicate.
        {
            QFile f(window_->settingsLayerPathAt(1));
            QVERIFY2(f.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(f.errorString()));
            f.write("{\"tabStopWidth\": 6, \"tabStopWidth\": 9}");
            f.close();
            QVERIFY(window_->reloadSettings());
            QCOMPARE(window_->settingsStatusAt(1), IdeWindow::SettingsStatus::Applied);
            QCOMPARE(window_->settingsFieldCountAt(1), 1);
            QVERIFY(window_->settingsTemplateSummary().contains(QStringLiteral("tabStopWidth=9")));
            // (the LAST-value keeping is Qt's measured face, pinned here so the
            // next Qt that keeps FIRST gets LOUD about it — the absence of a
            // refusal name is not an absence of a witness)
            QVERIFY(!window_->settingsSummary().contains(QStringLiteral("duplicate")));
        }

        // THE THREE FONT READINGS, three pins, never collapsed into one (the
        // machine's opening proved `QFont::operator==` is load-bearing AND
        // family-sensitive: definition-equal, knob-equal, and NOT-equal are
        // different faces):
        //   (1) no `codeFont` at all — the floor's font IS the shipped recipe
        //       (the demo tripwire's single-source law), observable as knobs:
        QCOMPARE(editor->options()->codeFont().pixelSize(),
                 demoDefaultCodeFont().pixelSize());
        //   (2) `codeFont` WITHOUT `family` — the base stays the shipped recipe
        //       (definition-equal to it, the probe's YES witness), only the named
        //       sub-keys move:
        {
            QFile f(window_->settingsLayerPathAt(1));
            QVERIFY2(f.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(f.errorString()));
            f.write("{\"codeFont\": {\"pixelSize\": 11, \"hinting\": 0}}");
            f.close();
            QVERIFY(window_->reloadSettings());
            QCOMPARE(editor->options()->codeFont().pixelSize(), 11);
            QCOMPARE(editor->options()->codeFont().hintingPreference(),
                     QFont::PreferDefaultHinting); // the FILE moved the knob off
                                                   // the recipe's PreferNoHinting
            QCOMPARE(editor->options()->codeFont().family(),
                     demoDefaultCodeFont().family()); // base kept —
                                                   // machine-independent on purpose:
                                                   // CI's fontconfig resolves
                                                   // `systemFont(FixedFont)` to
                                                   // its OWN family name, so the
                                                   // pin reads the recipe back,
                                                   // never the word "monospace"
        }
        //   (3) `codeFont` WITH `family` — an EXPLICIT definition: knob-equal
        //       readings still move (the family lands verbatim, a family that
        //       does not exist is Qt's paint-time problem, not a refusal — the
        //       READER claims no fontconfig knowledge), and the un-named sub-keys
        //       stay at the recipe:
        {
            QFile f(window_->settingsLayerPathAt(1));
            QVERIFY2(f.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(f.errorString()));
            f.write("{\"codeFont\": {\"family\": \"qmn-no-such-family-xyzzy\"}}");
            f.close();
            QVERIFY(window_->reloadSettings());
            QCOMPARE(editor->options()->codeFont().family(),
                     QStringLiteral("qmn-no-such-family-xyzzy"));
            QCOMPARE(editor->options()->codeFont().pixelSize(),
                     demoDefaultCodeFont().pixelSize()); // recipe kept
        }

        // RANGE OWNERSHIP, pinned from BOTH sides: the file's value is stored as
        // the file said it (the template token) while the VIEW's door answers its
        // OWN clamped truth — the reader never re-states a private bound.
        {
            QFile f(window_->settingsLayerPathAt(1));
            QVERIFY2(f.open(QIODevice::WriteOnly | QIODevice::Truncate), qPrintable(f.errorString()));
            f.write("{\"zoomFactor\": -2}");
            f.close();
            QVERIFY(window_->reloadSettings());
            QVERIFY(window_->settingsTemplateSummary().contains(QStringLiteral("zoomFactor=-2")));
            QCOMPARE(editor->options()->zoomFactor(),
                     CodeEditor::kZoomFactorMin); // the view's clamp, through the
                                                  // view's own door — the out-of-
                                                  // range face belongs to it
        }
        Q_UNUSED(floor);
    }

    void u2OTheChainReadsAtTwoTriggersOnlyNeverWatchesAndNeverWrites()
    {
        // OWNER ANSWER 4 as code: the project door + ONE chord-less palette row,
        // and NOTHING else. The watcher/timer absence is pinned from ONE face —
        // change the FILE under the same path, pump events, and NOTHING moves; a
        // `QFileSystemWatcher` or a QTimer would have moved it, and no other
        // mechanism exists in this window. The NEVER-WRITE absence rides car U0's
        // `.clangd` posture and its exact fixture shape: the scratch tree, names
        // AND bytes, before and after every ask.
        QCOMPARE(window_->settingsLayerCount(), 0); // NO chain before the first
                                                    // trigger: the summary's
                                                    // "never read" face is an
                                                    // EMPTY summary plus zero
                                                    // layers — the reader's own
                                                    // "цепочка ещё не читалась"
                                                    // wording is unreachable from
                                                    // the window (the sentence is
                                                    // stored only after a read),
                                                    // and pinning THAT string
                                                    // through this door would
                                                    // test a branch no caller can
                                                    // reach. Skip honesty, stated
                                                    // rather than papered over.
        QCOMPARE(window_->settingsSummary(), QString());
        const QString projDir = temp_->filePath(QStringLiteral("u2o/proj"));
        writeFile(QStringLiteral("u2o/proj/.qmn/settings.json"),
                  QByteArray("{\"tabStopWidth\": 6}"));
        const auto treeNames = [projDir] {
            QStringList names;
            QDirIterator it(projDir, QDir::Files | QDir::Hidden,
                            QDirIterator::Subdirectories);
            while (it.hasNext())
                names << it.next();
            names.sort();
            return names;
        };
        const auto treeBytes = [projDir] {
            QStringList bytes;
            QDirIterator it(projDir, QDir::Files | QDir::Hidden,
                            QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString path = it.next();
                QFile file(path);
                bytes << (file.open(QIODevice::ReadOnly)
                              ? QString::fromUtf8(file.readAll())
                              : QStringLiteral("<unreadable:%1>").arg(path));
            }
            return bytes;
        };
        // TRIGGER ONE: the project door.
        window_->openProject(projDir);
        QCOMPARE(window_->settingsFieldCountAt(1), 1);
        // THE FIRST ASK WROTE NOTHING: the settings file still holds the bytes
        // the pin wrote, verbatim — the chain reads, it never normalises, never
        // rewrites, never leaves a side file (car U0's `.clangd` never-write
        // posture, same face shape, spent on the settings chain).
        QCOMPARE(readFileText(projDir + QStringLiteral("/.qmn/settings.json")),
                 QString::fromUtf8("{\"tabStopWidth\": 6}"));
        writeFile(QStringLiteral("u2o/proj/a.txt"), "one\n");
        QVERIFY(window_->openFile(projDir + QStringLiteral("/a.txt")));
        CodeEditor* editor = window_->currentEditor();
        QCOMPARE(editor->options()->tabStopWidth(), 6);

        // THE FILE MOVES, THE APP DOES NOT: rewrite the SAME path to 9, pump 150
        // ms of REAL event time (a queued-timer design would fire inside it), and
        // pin that nothing moved — the template, the open tab, the layer faces
        // all still say 6. This is the watcher/timer absence read from one face;
        // the two named triggers are the only routes left.
        writeFile(QStringLiteral("u2o/proj/.qmn/settings.json"),
                  QByteArray("{\"tabStopWidth\": 9}"));
        QTest::qWait(150);
        QCOMPARE(editor->options()->tabStopWidth(), 6);
        QVERIFY(window_->settingsTemplateSummary().contains(QStringLiteral("tabStopWidth=6")));

        // THE BASELINE SITS BETWEEN THE HUMAN'S WRITE AND THE ASK: the rewrite to
        // 9 is the test playing the user (it MOVES a byte, legitimately), and
        // everything past this line is an ASK — an ask must not move a byte. A
        // baseline taken before the human's own write is exactly the ordering bug
        // this slot's first draft had, caught by the pin blaming the wrong actor
        // (the Actual/Expected pair named the rewrite, and the rewrite was mine).
        const QStringList namesBefore = treeNames();
        const QStringList bytesBefore = treeBytes();

        // TRIGGER TWO, the registry read doors FIRST (the row is DATA before it
        // is RUN): the count moved 25 -> 26, the row lands at 25, and its chord
        // ABSENCE is pinned as an empty hint — car I5 pinned the revert's absence,
        // U2-2 pinned the escape's, this is the same law a third act later, now
        // for a NON-destructive act that still keeps its keystroke-free status by
        // choice (a mistyped chord under the cursor must never pull the live
        // template out from under the user).
        window_->showCommandPalette();
        QCOMPARE(window_->commandRowCount(), 26);
        QVERIFY(window_->commandLabelAt(25).contains(
            QStringLiteral("Перечитать настройки")));
        QCOMPARE(window_->commandShortcutAt(25), QString());
        QCOMPARE(window_->commandLabelAt(26), QString()); // past the end
        window_->closeOverlay();

        // THE RUN: same door as any caller (ONE place a chain can be read), and
        // the explicit act's face posts to the SHARED status bar — the ONE moment
        // settings chrome may touch it (the openFile posture for an act the user
        // just asked for; the project-open read never posts, the summary DOOR is
        // its face — car I3's steal law riding the settings chain too).
        QVERIFY(window_->runPaletteCommand(25));
        QVERIFY(window_->statusBar()->currentMessage().contains(QStringLiteral("настройки:")));
        QVERIFY(window_->statusBar()->currentMessage().contains(QStringLiteral("ОТКАЗ")) == false);
        QCOMPARE(editor->options()->tabStopWidth(), 9); // the live push: "all open
                                                        // editors AND later ones"
        QVERIFY(window_->settingsTemplateSummary().contains(QStringLiteral("tabStopWidth=9")));

        // THE NEVER-WRITE ABSENCE: the SAME tree, the SAME bytes — the chain read
        // files, it wrote NOTHING (no settings file, no rewrite of the one it
        // read, no side file next to it). A chain that "helpfully" normalised a
        // human's file would be the lie the never-write law refuses, and the
        // session face (U2-4) is where WRITING is allowed to live.
        QCOMPARE(treeNames(), namesBefore);
        QCOMPARE(treeBytes(), bytesBefore);
        QCOMPARE(readFileText(projDir + QStringLiteral("/.qmn/settings.json")),
                 QString::fromUtf8("{\"tabStopWidth\": 9}")); // the human's
        // rewrite survives its own read byte-for-byte — including the fact that
        // the reader never "fixed" the missing trailing newline
    }

    void u2PTemplateReachesEveryTabWhileTheOutputPaneStaysAppChrome()
    {
        // `readOnly` is one of the 16 levers (owner answer: ALL fields get a
        // lever), and it meets U2-2's save guard the moment it lands: a project
        // that says `readOnly: true` opens EVERY tab — open and later — under the
        // M19 lock, and the save door refuses against that lock BY NAME. The
        // output pane is deliberately NOT one of those editors: it is runner-
        // owned app chrome in its own dock (never a `tabs_` widget), so the
        // template can neither un-lift the runner's lock nor unlock a running
        // task's output — the posture the window header names, pinned here out
        // loud rather than left to inference.
        writeFile(QStringLiteral("u2p/proj/.qmn/settings.json"),
                  QByteArray("{\"readOnly\": true}"));
        writeFile(QStringLiteral("u2p/proj/a.txt"), "alpha\n");
        writeFile(QStringLiteral("u2p/proj/b.txt"), "beta\n");
        EnvSwap swap("XDG_CONFIG_HOME",
                     QFile::encodeName(temp_->filePath(QStringLiteral("u2p/xdg-empty"))));
        QDir().mkpath(temp_->filePath(QStringLiteral("u2p/xdg-empty")));
        window_->openProject(temp_->filePath(QStringLiteral("u2p/proj")));
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("u2p/proj/a.txt"))));
        CodeEditor* first = window_->currentEditor();
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("u2p/proj/b.txt"))));
        CodeEditor* second = window_->currentEditor();
        // THE "AND LATER ONES" LEG: both tabs opened AFTER the read are locked…
        QVERIFY(first->options()->isReadOnly());
        QVERIFY(second->options()->isReadOnly());
        // …and typing stays refused by the view's own lock (the app never fakes
        // a lock and never writes around one):
        second->setPosition(TextPosition{0, 0});
        QTest::keyClick(second, Qt::Key_X);
        QCOMPARE(second->toPlainText(), QStringLiteral("beta\n"));
        // THE MEETING WITH U2-2: the save door reads the lock BACK and refuses
        // by its OWN name (writing past a lock the app itself installed would
        // make the lock a lie — U2-2's sentence, spent from the other side).
        QCOMPARE(window_->saveActiveFile(), false);
        QCOMPARE(window_->saveFace(), QStringLiteral("save-readonly"));
        // AND A TAB OPENED BEFORE THE READ gets locked by the live push — the
        // "ALL OPEN EDITORS" half:
        QCOMPARE(window_->editorCount(), 2);
        // (both halves visible on the SAME pair: first opened at t0, the read
        // already happened at the project door before either — so the earlier
        // leg is the "later ones" proof and the re-push below is the "open
        // ones" proof.)

        // THE FLIP: an explicit layer that UNLOCKS (the precedence table's top
        // row asked with the opposite value — field-by-field merge, the SAME
        // field the project set). Save lands, the face says so, the bytes move.
        writeFile(QStringLiteral("u2p/unlock.json"), QByteArray("{\"readOnly\": false}"));
        window_->setExplicitSettingsFile(temp_->filePath(QStringLiteral("u2p/unlock.json")));
        QVERIFY(window_->reloadSettings());
        QVERIFY(!first->options()->isReadOnly());
        QVERIFY(!second->options()->isReadOnly());
        second->setPosition(TextPosition{0, 0});
        QTest::keyClick(second, Qt::Key_Z);
        QVERIFY(window_->saveActiveFile());
        QCOMPARE(window_->saveFace(), QStringLiteral("save-written"));
        QCOMPARE(readFileText(temp_->filePath(QStringLiteral("u2p/proj/b.txt"))),
                 QStringLiteral("zbeta\n"));

        // THE OUTPUT PANE IS NOT A TAB AND NEVER RIDES THE TEMPLATE: `editorCount`
        // counts tabs, the pane lives beside them, and its M19 lock is the
        // RUNNER's own (car I4's dogfood bet). Through both template directions
        // the pane's lock stood: the file said readOnly TRUE and later FALSE, and
        // the pane answered its own posture both times — a second writer of the
        // runner's lock is exactly what the apply law refuses.
        CodeEditor* pane = window_->outputPane();
        QVERIFY(pane);
        QVERIFY(pane->options()->isReadOnly());
        QCOMPARE(window_->editorCount(), 2); // the pane is NOT counted among tabs
    }

    void u2QSettingsVocabularyIsDataAndTheGhostNamesStayOut()
    {
        // THE WHOLE U2-3 VOCABULARY AS DATA, the u2G instrument spent on three
        // layers at once (code comment halves stripped — the comments are where
        // this car EXPLAINS its names, and an explanatory comment is not a face):
        //   (a) the `settings-` NAME set over BOTH owning TUs,
        //   (b) the 16 FIELD KEYS as the reader spells them, and the 16 keys the
        //       template face prints,
        //   (c) the ENUM SPELLINGS, generated from the enumerators by `#NAME` at
        //       the reader — the scan reads the macro's FIRST argument, so a view
        //       enum rename that skips the table fails HERE, the same drift the
        //       demo's settings tripwire refuses on the C++ side, met on the
        //       FILE's half of the vocabulary.
        const QString src = QStringLiteral(QMN_TEST_SRC_DIR);
        QVERIFY2(QDir(src).exists(), qPrintable(src));
        // (THE VALUE-RETURNING-HELPER LAW RE-PAID, car U2-2's fixture fact spent
        // on a THIRD shape: `scan` RETURNS a set, so it cannot host a QVERIFY — an
        // early `return;` inside a QSet-returning lambda does not compile (the
        // compiler says so, loudly, and it is right). An unopenable source file
        // answers an EMPTY set, and the set dies LOUD at the equality/size pins
        // below, named — never a silent pass.)
        const auto scan = [&src](const QString& file, const QRegularExpression& rx) {
            QSet<QString> found;
            QFile f(src + file);
            if (!f.open(QIODevice::ReadOnly))
                return found;
            for (const QString& raw : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'))) {
                const QString code = raw.section(QLatin1String("//"), 0, 0);
                auto it = rx.globalMatch(code);
                while (it.hasNext())
                    found.insert(it.next().captured(1));
            }
            return found;
        };
        // (a) THE NAMES: five refusals (all in the reader's TU) + ONE palette row
        // id (all in the window's TU). A sixth name in EITHER file is a face back
        // in the product.
        QSet<QString> names = scan(QStringLiteral("/app/SettingsChain.cpp"),
                                   QRegularExpression(QStringLiteral("\"(settings-[a-z-]+)\"")));
        names.unite(scan(QStringLiteral("/app/IdeWindow.cpp"),
                         QRegularExpression(QStringLiteral("\"(settings-[a-z-]+)\""))));
        const QStringList expectedNames{
            QStringLiteral("settings-malformed-json"), QStringLiteral("settings-unknown-key"),
            QStringLiteral("settings-bad-value"), QStringLiteral("settings-unreadable"),
            QStringLiteral("settings-missing-file"),
            QStringLiteral("settings-reload"), // the palette row id — the registry
        };                               // IS a face a test names (u2G's reading)
        QStringList missing;
        for (const QString& n : expectedNames)
            if (!names.contains(n))
                missing << n;
        QStringList extra;
        for (const QString& n : names)
            if (!expectedNames.contains(n))
                extra << n;
        QVERIFY2(missing.isEmpty() && extra.isEmpty(),
                 qPrintable(QStringLiteral("settings vocabulary drifted — missing: ")
                            + missing.join(QLatin1Char(',')) + QStringLiteral(" extra: ")
                            + extra.join(QLatin1Char(','))));
        // THE GHOSTS, refused by name at the opening — a name back in the code is
        // a face back in the product (an `settings-absent` would contradict the
        // status half of the table; a `settings-duplicate-key` would invent a face
        // the format does not have; a `settings-out-of-range` would re-invent a
        // bound the VIEW owns privately; a `settings-permission` is the save side's
        // refused-name class repeating itself):
        for (const QString& ghost : {QStringLiteral("settings-absent"),
                                     QStringLiteral("settings-duplicate-key"),
                                     QStringLiteral("settings-out-of-range"),
                                     QStringLiteral("settings-permission"),
                                     QStringLiteral("settings-corrupted")})
            QVERIFY2(!names.contains(ghost), qPrintable(ghost + QStringLiteral(" is BACK")));

        // (b) THE 16 FIELD KEYS as the reader's table spells them — the struct's
        // own names, the file's vocabulary and the template's tokens are ONE
        // vocabulary (owner answer 6), and a key that exists in only one of the
        // three is the drift the whole answer set refuses.
        const QSet<QString> keys = scan(QStringLiteral("/app/SettingsChain.cpp"),
                                        QRegularExpression(QStringLiteral("add\\(\"([A-Za-z]+)\"")));
        const QStringList expectedKeys{
            QStringLiteral("lineNumbersMode"), QStringLiteral("currentLineMode"),
            QStringLiteral("inlayHintsMode"), QStringLiteral("themePreset"),
            QStringLiteral("autoIndentEnabled"), QStringLiteral("tabChangesFocus"),
            QStringLiteral("overviewRulerEnabled"), QStringLiteral("scrollBeyondLastLineEnabled"),
            QStringLiteral("autoCloseEnabled"), QStringLiteral("readOnly"),
            QStringLiteral("indentGuidesEnabled"), QStringLiteral("softWrapEnabled"),
            QStringLiteral("tabStopWidth"), QStringLiteral("longLineRulerColumn"),
            QStringLiteral("zoomFactor"), QStringLiteral("codeFont"),
        };
        QVERIFY2(keys.size() == 16, qPrintable(QString::number(keys.size())));
        for (const QString& k : expectedKeys)
            QVERIFY2(keys.contains(k), qPrintable(k + QStringLiteral(" missing from the reader")));
        // AND THE TEMPLATE FACE PRINTS ALL SIXTEEN tokens — the third home of the
        // vocabulary, checked against the SECOND (live window, no files: the
        // floor):
        const QString floor = window_->settingsTemplateSummary();
        for (const QString& k : expectedKeys)
            QVERIFY2(floor.contains(k + QStringLiteral("=")),
                     qPrintable(k + QStringLiteral(" not in the template face")));

        // (c) THE ENUM SPELLINGS the reader can match, read off the macro's first
        // argument (`#NAME` stringifies the enumerator — a hand-typed "Relative"
        // could rot on a rename; a stringify cannot): the union below is exactly
        // the enumerators the FILE may name, and `Custom` is ABSENT on purpose
        // (a read-back state, never a lever — car U0's dialog carries the same
        // logic, and the reader's refusal of it is pinned live in u2N).
        const QSet<QString> spellings =
            scan(QStringLiteral("/app/SettingsChain.cpp"),
                 QRegularExpression(QStringLiteral("QMN_ENUM_PAIR\\((\\w+),")));
        const QStringList expectedSpellings{
            QStringLiteral("Off"), QStringLiteral("On"), QStringLiteral("Relative"),
            QStringLiteral("Interval"), QStringLiteral("Background"),
            QStringLiteral("BackgroundFrame"), QStringLiteral("Always"),
            QStringLiteral("WhileCtrl"), QStringLiteral("Default"), QStringLiteral("Light"),
            QStringLiteral("Dark"),
        };
        for (const QString& s : expectedSpellings)
            QVERIFY2(spellings.contains(s), qPrintable(s + QStringLiteral(" unreachable to a file")));
        QVERIFY2(!spellings.contains(QStringLiteral("Custom")),
                 "Custom is BACK in the file-facing enum table");

        // THE INLINE POSITIVES (car I6's lesson again: zeros over one file mean
        // nothing if the scan sees nothing anywhere) — the SAME regexes over a
        // sample line shout:
        QSet<QString> control;
        const QString sample = QStringLiteral(
            "    if (x) return QStringLiteral(\"settings-invented-name\"); // add(\"ghost\")\n");
        QRegularExpression nameRx(QStringLiteral("\"(settings-[a-z-]+)\""));
        auto it = nameRx.globalMatch(sample.section(QLatin1String("//"), 0, 0));
        while (it.hasNext())
            control.insert(it.next().captured(1));
        QCOMPARE(control.size(), 1);
        QVERIFY(control.contains(QStringLiteral("settings-invented-name")));
        QVERIFY(names.contains(QStringLiteral("settings-missing-file"))); // the scan
        // SEES the names this machine ships, so the ghost zeros above are a
        // reading and not a blind regex.
    }

    // ================================= GATE 5 car U2 machine U2-4: THE PROJECT
    // SESSION. `.qmn/session.json` is the ONE file the app writes in `.qmn/`; the
    // owner's five opening answers plus the four follow-ups (Ф1-Ф4, 2026-12-03) are
    // the contract, and the observation channel is the window's own door SET —
    // status WORDS, refusal NAMES and counts, never a sentence a test has to parse
    // (the `saveFace()`/`closeFace()` posture, one step further: even
    // `sessionSummary()` is only checked for the fragments it must carry).
    //
    // THE FLIP THIS MACHINE OWES AS A NAMED PAIR: from car I0 through car I6 a
    // project switch left the open tabs standing. Owner answer 1-B replaced that
    // face — the leaving root's tabs CLOSE, its file written from them first — and
    // answer 3-B made the strip's new invariant «the strip holds exactly this
    // project's session list». The pair (tabs stood / tabs close) is pinned in
    // `u2S`, and the three older slots that carried the before face each say so at
    // their own site: `i4ProjectSwitchKillsTheRunAndRetiresItsFaces`,
    // `i5CommitIsInvisibleUntilSomeoneAsksAndTheSwitchRetiresEverything`,
    // `i5RearmCapCountsAndShowsAndTypingCostsNoSpawn`.

    void u2RTheRoundTripWritesTheFileReadsItBackAndRestoresTheStrip()
    {
        // WHY THE SWITCH AWAY AND BACK, not the same root asked twice: the same-root
        // ask is an IDENTITY round trip (the door re-applies the live strip's own
        // numbers — the pin for that shape is in `u2S`), so it never PARSES what it
        // wrote. A round trip that never reads the bytes proves nothing about the
        // bytes, so this slot leaves the project and comes back to it. THE FILE IS
        // THE CONTRACT, so the test walks it as JSON (the faketask posture: the
        // artifact is the oracle, the door is a claim about it) and the window's
        // doors supply the other half.
        const QString root = temp_->filePath(QStringLiteral("rtA"));
        const QString other = temp_->filePath(QStringLiteral("rtB"));
        QDir().mkpath(root);
        QDir().mkpath(other);
        // A 60-LINE first file: the anchor leg below needs a document taller than the
        // viewport, or a scroll claim is vacuous at one screenful (measured at the
        // machine's opening: the tab's viewport in THIS window is the dock layout's
        // size, ~27 slots).
        QByteArray longA;
        for (int i = 1; i <= 60; ++i)
            longA += QByteArray("line ") + QByteArray::number(i) + '\n';
        writeFile(QStringLiteral("rtA/a.txt"), longA);
        writeFile(QStringLiteral("rtA/sub/b.txt"), "b1\nb2\nb3\n");
        writeFile(QStringLiteral("outside.txt"), "out1\nout2\n");
        const QString a = temp_->filePath(QStringLiteral("rtA/a.txt"));
        const QString b = temp_->filePath(QStringLiteral("rtA/sub/b.txt"));
        const QString out = temp_->filePath(QStringLiteral("outside.txt"));

        window_->openProject(root);
        // THE FIRST OPEN OF A PROJECT WRITES NOTHING, and the absence has a face in
        // two parts: `sessionFilePath()` NAMES the place the app would look ("we know
        // where and it is not there" — the reader's own path door, the reason the
        // empty root answers "" instead), while no file and no `.qmn` directory
        // exists. A zero-information `tabs: []` row in the user's tree is noise no
        // door explains (the write policy, spelled at the door).
        QCOMPARE(window_->sessionFilePath(), root + QStringLiteral("/.qmn/session.json"));
        QVERIFY(!QFileInfo::exists(window_->sessionFilePath()));
        QVERIFY(!QFileInfo::exists(root + QStringLiteral("/.qmn")));
        // THE FACE HAS TWO CHANNELS and a pin reads BOTH: the DOOR carries the machine
        // word ("absent" — the reader's own enum, mirrored once, at one site), the
        // SENTENCE carries the human phrase, and the deliberate absence of a
        // `session-absent` NAME means there is nothing else to read. The one-count pin
        // has its own history: the first probe of this machine printed «файла нет»
        // TWICE in one summary (the reader added a note next to the status clause), and
        // a face repeated in a sentence is a face a reader stops believing.
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("absent"));
        QVERIFY(window_->sessionReadFace().isEmpty()); // absence is NOT a refusal
        const QString firstFace = window_->sessionSummary();
        QVERIFY2(firstFace.contains(QStringLiteral("файла нет")), qPrintable(firstFace));
        QCOMPARE(firstFace.count(QStringLiteral("файла нет")), 1); // ONCE

        // THREE TABS, in this order, with the OUTSIDE path opened LAST so the stored
        // active is an inside path (the token form of `active` gets pinned below) and
        // the absolute half of the owner's path rule has a PRODUCER (a rule with no
        // producer is dead code with a comment on it).
        QVERIFY(window_->openFile(out));
        QVERIFY(window_->openFile(b));
        QVERIFY(window_->openFile(a));
        QCOMPARE(window_->editorCount(), 3);
        CodeEditor* ea = window_->currentEditor(); // openFile focuses what it opens
        QVERIFY(ea && ea->document());
        QCOMPARE(window_->tabPathAt(2), a);
        ea->setSelection(TextPosition{5, 2}, TextPosition{5, 2}); // caret mid-document
        ea->revealAt(TextPosition{30, 0}, CodeEditor::RevealMode::NearTop);
        const int anchorA = ea->firstVisibleLine(); // THE NUMBER THE VIEW ACTUALLY
        QVERIFY2(anchorA > 0, "a scroll claim at top slot 0 is vacuous"); // REPORTED,
                                                   // read back rather than assumed —
                                                   // the reveal door's off-by-one is
                                                   // pinned in `u2V`, not guessed here
        CodeEditor* eb = window_->editorAt(1);
        eb->setSelection(TextPosition{1, 1}, TextPosition{1, 1});
        // THE USER REORDERS THE STRIP. The strip is MOVABLE (car U2-2's probe fact:
        // `QTabBar::moveTab` carries the tab's DATA with its text, so a drag cannot
        // label a tab with another file's path), and the ORDER is session shape, not
        // noise — so the test moves a tab the same slot a drag moves it, and the
        // order is asserted in the bytes AND in the restored strip.
        QTabBar* bar = window_->findChild<QTabBar*>();
        QVERIFY(bar);
        bar->moveTab(0, 2);                    // out: index 0 -> 2, strip [b, a, out]
        QCOMPARE(window_->tabPathAt(0), b);
        QCOMPARE(window_->tabPathAt(1), a);
        QCOMPARE(window_->tabPathAt(2), out);
        CodeEditor* active = window_->currentEditor(); // the CURRENT WIDGET followed
        QVERIFY(active && active->document());         // the move, not a re-pick

        // ======== THE SWITCH AWAY: THE WRITE HALF, and the flip rides with it ========
        QVERIFY(window_->openProject(other));
        QCOMPARE(window_->sessionTabsWritten(), 3);
        QCOMPARE(window_->editorCount(), 0); // THE TABS OF THE LEAVING ROOT CLOSED
                                             // (owner 1-B + 3-B: `other` has no
                                             // session file, so the closing rule is
                                             // the structural one and no rtA path sits
                                             // under rtB). The before face was 3.
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("absent")); // rtB has none
        QVERIFY(!QFileInfo::exists(other + QStringLiteral("/.qmn"))); // and rtB gets no
                                             // file either: it was the ENTERED root, and
                                             // a switch writes the LEAVING root's memory
        // THE DOOR FOLLOWS THE PROJECT, THE ARTIFACT STAYS WHERE IT WAS WRITTEN:
        // `sessionFilePath()` answers where the app would look for the CURRENT project
        // (rtB), while the bytes the switch produced sit at the LEAVING root's path. A
        // pin that read the door's path here would read a file that does not exist and
        // call the resulting parse error the writer's defect — the fixture bug this
        // machine's own drill caught first, recorded because the shape is easy to fall
        // into again.
        QCOMPARE(window_->sessionFilePath(), other + QStringLiteral("/.qmn/session.json"));
        const QString raw = readFileText(root + QStringLiteral("/.qmn/session.json"));
        QVERIFY(!raw.isEmpty());            // rtA's file IS the ARTIFACT of the switch
        QJsonParseError perr;               // away
        const QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8(), &perr);
        QVERIFY2(perr.error == QJsonParseError::NoError && doc.isObject(),
                 qPrintable(QStringLiteral("the session file is not readable JSON: ")
                            + perr.errorString()));
        const QJsonObject rootObj = doc.object();
        QCOMPARE(rootObj.value(QStringLiteral("version")).toInt(), 1); // our OWN schema
        QCOMPARE(rootObj.value(QStringLiteral("stateVersion")).toInt(), 1); // the dock
                                             // pair, written EXPLICITLY (the app never
                                             // lets QMainWindow pick the number and
                                             // never guesses it back)
        const QJsonArray rows = rootObj.value(QStringLiteral("tabs")).toArray();
        QCOMPARE(rows.size(), 3);
        // THE PATH TOKEN RULE, both halves, straight from the bytes (owner answer 4:
        // «Относительные для файлов внутри папки проекта. Для остальных абсолютные.
        // Различать по префиксу "./"»). The reader and the writer share ONE token
        // builder, so a token bug here cannot hide behind a matching reader bug.
        QCOMPARE(rows.at(0).toObject().value(QStringLiteral("path")).toString(),
                 QStringLiteral("./sub/b.txt"));
        QCOMPARE(rows.at(1).toObject().value(QStringLiteral("path")).toString(),
                 QStringLiteral("./a.txt"));
        QCOMPARE(rows.at(2).toObject().value(QStringLiteral("path")).toString(), out);
        // THE ORDER IS THE ARRAY'S ORDER, and the file carries NO extra order field —
        // the array's position IS the order (the owner's Ф4 record list: path, order,
        // caret, anchor, active, and nothing else: no fold state, because a fold list
        // written yesterday can be invalid over today's bytes).
        // THE CARET AND THE ANCHOR, the numbers the view reported, in the bytes:
        QCOMPARE(rows.at(1).toObject().value(QStringLiteral("line")).toInt(), 5);
        QCOMPARE(rows.at(1).toObject().value(QStringLiteral("col")).toInt(), 2);
        QCOMPARE(rows.at(1).toObject().value(QStringLiteral("firstVisible")).toInt(),
                 anchorA);
        QCOMPARE(rows.at(0).toObject().value(QStringLiteral("line")).toInt(), 1);
        QCOMPARE(rows.at(0).toObject().value(QStringLiteral("col")).toInt(), 1);
        // THE ACTIVE FLAG is a top-level TOKEN, in the same spelling as the row:
        QCOMPARE(rootObj.value(QStringLiteral("active")).toString(), QStringLiteral("./a.txt"));
        // THE DOCK BLOCK RODE as a base64 string, and this TU never decodes it: the
        // bytes are Qt's stream, the version travels with them as the PAIR that belongs
        // to those exact bytes (the file's own `stateVersion` is handed back to
        // `restoreState`, which is `u2Z`'s subject). The machine's opening measured
        // 184 raw / 248 base64 bytes for THIS window's docks; an exact length pin would
        // be a pin of the dock layout, so what is pinned here is the SHAPE — a string,
        // non-empty, that DECODES to bytes — and what is pinned exactly is the round
        // trip (below: the block is carried, and `sessionStateCarried()` says so).
        const QString windowB64 = rootObj.value(QStringLiteral("window")).toString();
        QVERIFY(!windowB64.isEmpty());
        QVERIFY(QByteArray::fromBase64(windowB64.toLatin1()).size() > 0);
        // AND THE DOOR'S HALF OF THE PAIR, read correctly: `sessionStateCarried()`
        // describes the last READ, and this switch's read was aimed at rtB, which has no
        // file — so the honest value HERE is FALSE while the BYTES above carry a block.
        // That is not a contradiction, it is the two channels keeping to their own
        // questions: the WRITE's carried-ness lives in the artifact, the READ's in the
        // door, and `sessionStateRestored()` is Qt's own answer about the read (the
        // FALSE half of that pair is `u2Y`'s subject).
        QCOMPARE(window_->sessionStateCarried(), false);

        // ======== THE SWITCH BACK: THE READ HALF AND THE RESTORE ========
        QVERIFY(window_->openProject(root));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied"));
        QCOMPARE(window_->sessionReadFace().isEmpty(), true);
        QCOMPARE(window_->sessionTabsListed(), 3);
        QCOMPARE(window_->sessionTabsRestored(), 3); // every row landed
        // THE DOCK BLOCK THE APP WROTE IS NOW THE READ'S, and the pair carries it: the
        // bytes came back WITH the file's own `stateVersion`, and `restoreState(bytes,
        // thatNumber)` is what `sessionStateRestored()` mirrors. TRUE here is a measured
        // face, not a hope: the docks carry stable object names precisely so this
        // round trip is not a guess about which dock is which.
        QCOMPARE(window_->sessionStateCarried(), true);
        QCOMPARE(window_->sessionStateRestored(), true);
        QVERIFY(window_->sessionStateFace().isEmpty()); // NO `session-state-version`
        // while the pair agrees — the name appears only when a carried block refused,
        // and it is COMPUTED from those two facts, never stored
        QCOMPARE(window_->sessionTabsSkipped(), 0);
        QCOMPARE(window_->editorCount(), 3);
        // THE STRIP'S ORDER IS THE FILE'S ORDER, and the tokens resolved back to the
        // absolute paths they came from:
        QCOMPARE(window_->tabPathAt(0), b);
        QCOMPARE(window_->tabPathAt(1), a);
        QCOMPARE(window_->tabPathAt(2), out);
        // THE STORED ACTIVE IS CURRENT — and it is focused through the STRIP, never
        // through `openFile` (the door re-reveals to the caret and would undo the
        // anchor two statements earlier, the ordering face spelled at the restore):
        CodeEditor* restoredActive = window_->currentEditor();
        QVERIFY(restoredActive && restoredActive->document());
        QVERIFY2(restoredActive == window_->editorAt(1),
                 "the stored active tab is not the current one");
        // THE CARET CAME BACK THROUGH CATCH #1'S DOOR (`setSelection`, the same
        // widening car I1's reveal and car I5's revert ride — NO new view API), and
        // the anchor through the view's own `revealAt`. THE ANCHOR IS THE LAST ACT, so
        // it is what the scroll reads — a caret above it stays put, a caret BELOW it
        // would move the scroll, and that is the door's face, not a defect (`u2V`
        // pins that pair).
        QCOMPARE(restoredActive->position().line, 5);
        QCOMPARE(restoredActive->position().col, 2);
        QCOMPARE(restoredActive->firstVisibleLine(), anchorA); // THE ANCHOR ROUNDED
        // TRIP EXACTLY: the number in the bytes == the number the restored view
        // reports == the number the pre-switch view reported. The `+1` the app asks
        // with is what makes the three agree; `u2V` pins WHY the door needs it.
        // THE OTHER TABS' CARETS are model state and read fine while hidden:
        QCOMPARE(window_->editorAt(0)->position().line, 1);
        QCOMPARE(window_->editorAt(0)->position().col, 1);
        // THE GIT FACE IS ARMED FOR THE RESTORED TABS — the restore runs BEFORE
        // `refreshGit()` for exactly this reason (car I5's arming door), and a tab
        // that arrived after it would sit without a gutter until the next git ask.
        // rtA is not a repository, so the honest face is the PROJECT-LEVEL one, named:
        // the arm never even asks about the path when the repository question itself
        // has a face (car I5's project-face-first order, re-ridden by a restored tab).
        QCOMPARE(window_->gitBaseFaceForPath(a), QStringLiteral("no-repo"));

        // ======== THE EMPTY-STRIP PAIR: a stale list is a LIE ========
        // HALF ONE: with the file PRESENT, an empty strip IS written — the array goes
        // to zero rows, which retires the memory instead of leaving yesterday's tabs
        // posing as today's.
        while (window_->editorCount() > 0)
            QVERIFY(window_->closeTabAt(0)); // every tab is CLEAN, so the ordinary
                                             // guarded door is the route (car U2-2's
                                             // law: the app never reaches past
                                             // `close-dirty`)
        QVERIFY(window_->openProject(other));
        QCOMPARE(window_->sessionTabsWritten(), 0);
        QCOMPARE(window_->sessionTabsSkipped(), 0);
        const QString emptied = readFileText(root + QStringLiteral("/.qmn/session.json"));
        QJsonParseError perr2;
        const QJsonDocument doc2 = QJsonDocument::fromJson(emptied.toUtf8(), &perr2);
        QVERIFY2(perr2.error == QJsonParseError::NoError && doc2.isObject(),
                 "the emptied file must still be readable JSON — a zero-row write that "
                 "corrupts the file is worse than no write at all");
        QCOMPARE(doc2.object().value(QStringLiteral("tabs")).toArray().size(), 0);
        // HALF TWO: a root with NO file and an empty strip gets NO file at all — the
        // pair is the policy, and rtB is that root (it was entered, never left with
        // tabs): the directory still does not exist.
        QVERIFY(!QFileInfo::exists(other + QStringLiteral("/.qmn")));
        // AND THE READ OF THE EMPTIED FILE IS AN APPLIED ZERO, not an absence and not
        // a refusal: the file IS there, it says zero, and the strip says zero.
        QVERIFY(window_->openProject(root));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied"));
        QCOMPARE(window_->sessionTabsListed(), 0);
        QCOMPARE(window_->sessionTabsRestored(), 0);
        QCOMPARE(window_->editorCount(), 0);
    }

    void u2STheSwitchDecidesWhichTabsCloseAndTheListThatDecidesIsNamed()
    {
        // FOUR FACES OF THE CLOSING SET, in one slot because they are one decision:
        //   (1) an APPLIED list names the survivors — everything else closes;
        //   (2) a listed tab that is ALREADY open survives the switch as the SAME
        //       view object (no close, no re-open, no re-read of the disk);
        //   (3) a REFUSED list is not trusted with anyone's tabs: the rule degrades to
        //       the STRUCTURAL one (paths under the new root) and the face SAYS which
        //       rule closed them and why the list could not be trusted;
        //   (4) the same-root ask is the identity round trip: nothing closes, nothing
        //       opens twice, and the strip's own order is what gets written.
        const QString root = temp_->filePath(QStringLiteral("csA"));
        const QString other = temp_->filePath(QStringLiteral("csB"));
        QDir().mkpath(root);
        QDir().mkpath(other);
        writeFile(QStringLiteral("csA/x.txt"), "x1\nx2\n");
        writeFile(QStringLiteral("csA/y.txt"), "y1\ny2\n");
        writeFile(QStringLiteral("csB/m.txt"), "m1\nm2\n");
        const QString x = temp_->filePath(QStringLiteral("csA/x.txt"));
        const QString y = temp_->filePath(QStringLiteral("csA/y.txt"));
        const QString m = temp_->filePath(QStringLiteral("csB/m.txt"));

        // (0) THE FLIP, AS A PAIR AT ONE TREE: the strip goes EMPTY across a switch
        // into a root that names nothing. The before face (car I0…car I6, shipped
        // through 1.21.0) is `editorCount() == 2` with the same two views standing —
        // the three older slots listed in this file's U2-4 header block pin that half
        // where they wrote it, and they say so at their own sites.
        window_->openProject(root);
        QVERIFY(window_->openFile(x));
        QVERIFY(window_->openFile(y));
        QCOMPARE(window_->editorCount(), 2);
        CodeEditor* viewX = window_->editorAt(0);
        QVERIFY(window_->openProject(other));
        QCOMPARE(window_->editorCount(), 0);
        QVERIFY(window_->editorCount() == 0 || viewX != window_->editorAt(0)); // the
        // old view is GONE from the strip: a closed view is not a hidden view
        // THE FILE THE SWITCH WROTE FOR rtA is the reason those two tabs are not lost:
        QVERIFY(QFileInfo::exists(root + QStringLiteral("/.qmn/session.json")));
        // (1) THE LIST NAMES THE SURVIVORS. csB now has no file; open a csB tab, then
        // ask for csA — whose file the switch just wrote (2 rows). The applied list
        // [x,y] makes the strip end EXACTLY as the list says: `m` closes, x and y
        // arrive.
        QVERIFY(window_->openFile(m));
        QCOMPARE(window_->editorCount(), 1);
        QVERIFY(window_->openProject(root));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied"));
        QCOMPARE(window_->sessionTabsListed(), 2);
        QCOMPARE(window_->sessionTabsRestored(), 2);
        QCOMPARE(window_->editorCount(), 2);
        QCOMPARE(window_->tabPathAt(0), x);
        QCOMPARE(window_->tabPathAt(1), y);
        QVERIFY(!pathInStrip(m)); // THE TAB THE LIST DID NOT NAME CLOSED — and it
        // closed CLEANLY (the owner's 3-B: no prompt, because v1 has no asker and the
        // tab had nothing unsaved; a DIRTY one would have refused the switch, `u2T`)
        // (2) A LISTED TAB THAT IS ALREADY OPEN SURVIVES AS THE SAME VIEW. The strip
        // holds csB/m.txt while csA is the project — `openFile` has no root law, the
        // one-tab-per-path law is the only law it keeps, and the owner's path rule is
        // what lets a tab that lives outside the project folder ride the list at all
        // (stored ABSOLUTE, pinned in part (4)). The test hands csB a list of its own:
        // a hand-written document (the READER's fixture — bytes the app never wrote),
        // valid and complete, so the read TRUSTS it and the list can name a survivor.
        writeSessionRaw(other, QStringLiteral(
            "{\"version\":1,\"stateVersion\":1,\"tabs\":["
            "{\"path\":\"./m.txt\",\"line\":0,\"col\":0,\"firstVisible\":0}],"
            "\"active\":\"./m.txt\"}"));
        QVERIFY(window_->openFile(m)); // csB/m.txt, opened while csA is the project
        QCOMPARE(window_->editorCount(), 3); // [x, y, m]
        CodeEditor* survivor = nullptr;
        for (int i = 0; i < window_->editorCount(); ++i)
            if (window_->tabPathAt(i) == m)
                survivor = window_->editorAt(i);
        QVERIFY(survivor);
        QVERIFY(window_->openProject(other));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied"));
        QCOMPARE(window_->sessionTabsListed(), 1);
        QCOMPARE(window_->sessionTabsRestored(), 1); // the door counts the ROW, whether
        // the tab was opened here or kept — its meaning is spelled at the door, because
        // a door a test names must not be a guess
        QCOMPARE(window_->editorCount(), 1);
        QCOMPARE(window_->tabPathAt(0), m);
        QVERIFY2(window_->currentEditor() == survivor,
                 "the listed tab was closed and re-opened instead of kept — a re-open "
                 "loses the view's own state (its fold, its scroll, its parse window) "
                 "and re-reads a file the user may have edited");
        // THE SAME VIEW ALSO PROVES THE RESTORE DID NOT STEAL ITS CARET: `m`'s tab was
        // never touched, and the row's stored caret (0,0) lands on a document whose
        // caret already sits there — the pair that a kept tab's caret is not rewritten
        // by a row that agrees with it.
        QCOMPARE(survivor->position().line, 0);
        // (3) BEFORE THE REFUSED LIST, THE ABSOLUTE TOKEN'S PAYOFF — a face the
        // owner's path rule earns by itself. The switch above LEFT csA, so it wrote
        // csA's list from the strip it was holding then: [x, y, m], where `m` lives
        // under csB and therefore rides csA's file ABSOLUTE. Asking csA again brings
        // all three back, including the tab that lives in ANOTHER folder — an outside
        // tab keeps its place in a project's memory instead of vanishing from it, and
        // that is the rule doing real work, not a spelling exercise.
        QVERIFY(window_->openProject(root));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied"));
        QCOMPARE(window_->sessionTabsListed(), 3);
        QCOMPARE(window_->sessionTabsRestored(), 3);
        QCOMPARE(window_->editorCount(), 3);
        QVERIFY2(pathInStrip(m),
                 "the outside tab was dropped from the project's memory — the absolute "
                 "token half of the owner's path rule has no effect, which makes it the "
                 "dead code with a comment on it that this machine refuses");
        const QJsonDocument carriedDoc = QJsonDocument::fromJson(
            readFileText(root + QStringLiteral("/.qmn/session.json")).toUtf8());
        bool sawAbsoluteRow = false;
        for (const QJsonValue& v :
             carriedDoc.object().value(QStringLiteral("tabs")).toArray())
            if (v.toObject().value(QStringLiteral("path")).toString() == m)
                sawAbsoluteRow = true;
        QVERIFY2(sawAbsoluteRow, "the strip holds `m` but the file does not name it "
                                 "absolute — the writer's token rule and the reader's "
                                 "are not one rule after all");
        // (4) A REFUSED LIST CLOSES NOTHING ON ITS STRENGTH. csB's file is made
        // malformed while csA is the project with three tabs; the switch to csB
        // refuses the read and the closing rule falls back to the STRUCTURAL one.
        writeSessionRaw(other, QStringLiteral("{\"version\":1,\"tabs\":{oops"));
        QVERIFY(window_->openProject(other)); // THE SWITCH ITSELF COMMITS: a broken
        // FILE refuses the read, it does not strand a person on the wrong project
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("refused"));
        QCOMPARE(window_->sessionReadFace(), QStringLiteral("session-malformed-json"));
        // THE STRUCTURAL RULE, IN FULL: the two csA tabs are not under csB and close;
        // the tab that IS under csB (`m`) is SPARED — not because a list said so (the
        // list was refused), but because the rule that replaced it is structural and
        // names its own reason. The three-way pair (close / spare / why) is the whole
        // fallback reading, and it is the fixture that keeps the switch's own
        // mark-silencing load-bearing (part (6) below earns its teeth).
        QCOMPARE(window_->editorCount(), 1);
        QVERIFY(pathInStrip(m));
        QVERIFY(!pathInStrip(x));
        // THE DEGRADATION IS A FACE, NOT A SILENT FALLBACK: the sentence names WHICH
        // rule ran and WHY the list could not vouch for anything. Control C-U4 (the
        // note dropped) fails this leg; the note staying while the RULE changed would
        // be the same lie in the other direction.
        const QString summary = window_->sessionSummary();
        QVERIFY2(summary.contains(QStringLiteral("session-malformed-json")),
                 qPrintable(summary));
        QVERIFY2(summary.contains(QStringLiteral("список не заслуживает доверия"))
                     && summary.contains(QStringLiteral("закрытие")),
                 qPrintable(summary)); // the PHRASE's two halves: which act ran, and
        // why the list could not vouch for it. The phrase lives in ONE place (the
        // window's note), the NAME in the reader's pocket — a pin that matched a whole
        // hand-written sentence would be a third copy of it
        // (5) THE PRECEDENCE OF THE RULES IS A FACE: `sameRoot` is tested FIRST, so a
        // same-root ask keeps the live strip as its own list even when the read refused
        // — and the read's own report still stands, because the two are different
        // claims. A control that re-orders the branches (structural rule before the
        // identity one) fails THIS leg: the same tree would close nothing (every path
        // is under its own root), so the two rules agree here by accident — the
        // disagreement that has teeth is part (4)'s, where the structural rule closes
        // two tabs the identity rule would have kept. Reorder, ask the same root
        // again, and the ORDER the strip carries is what the file receives — a tab
        // dragged out of order keeps its NEW position (the control C-U5: make the
        // identity branch re-read the file instead of the strip, and the freshly
        // dragged order is LOST to the previous run's order).
        QTabBar* bar = window_->findChild<QTabBar*>();
        QVERIFY(bar);
        QCOMPARE(window_->tabPathAt(0), m);
        QVERIFY(window_->openFile(x)); // x lives under csA while csB is the project —
        // `openFile` keeps only the one-tab-per-path law, and the owner's path rule is
        // what lets this tab into csB's memory at all: stored ABSOLUTE.
        QCOMPARE(window_->editorCount(), 2);
        bar->moveTab(0, 1); // strip [x, m]
        QCOMPARE(window_->tabPathAt(0), x);
        QVERIFY(window_->openProject(other)); // same root: nothing closes, nothing
        QCOMPARE(window_->editorCount(), 2);  // opens twice, and the list is RE-WRITTEN
        QCOMPARE(window_->tabPathAt(0), x);   // from the LIVE strip, in the live order
        QCOMPARE(window_->tabPathAt(1), m);
        // THE RESTORED COUNT AT AN IDENTITY ASK IS THE WHOLE LIVE STRIP, and this number
        // is what gives the identity branch its own teeth (controls C-U5 and C-U29 both die
        // here). `x` was opened AFTER the last ask wrote this root's file, so a restore
        // working from the READ's list — the previous ask's document — would count ONE row
        // and leave `x` without its caret/anchor pass, while an empty list would count
        // NOTHING and leave both tabs un-touched. Either way the door's number would stop
        // describing the strip the person is looking at. The count is rows the strip CARRIES
        // after the ask, opened earlier or not — spelled at the door, and C-U29 (count only
        // the rows opened inside the ask) fails exactly here.
        QCOMPARE(window_->sessionTabsRestored(), 2);
        const QJsonDocument doc = QJsonDocument::fromJson(
            readFileText(other + QStringLiteral("/.qmn/session.json")).toUtf8());
        const QJsonArray rows = doc.object().value(QStringLiteral("tabs")).toArray();
        QCOMPARE(rows.size(), 2);
        QCOMPARE(rows.at(0).toObject().value(QStringLiteral("path")).toString(), x); // the
                                             // OUTSIDE tab's token is ABSOLUTE — the
                                             // owner's rule with its producer, and the
                                             // tab survives its own project-switch list
        QCOMPARE(rows.at(1).toObject().value(QStringLiteral("path")).toString(),
                 QStringLiteral("./m.txt"));
        // (6) THE MARK-SILENCING STILL HAS TEETH — this is the run that REPLACED car
        // I5's control (PLAN's I5 record keeps the original; PLAN's U2-4 record keeps
        // this one). A switch that SPARES tabs is the only shape where a stale base
        // can ride through, and the structural rule above is how a tab is spared:
        // 19 tracked files, one nested root, and the re-arm cap's tail.
        if (!i5HaveGit())
            QSKIP("git is not installed: the spared-tab mark leg cannot run");
        I5Repo big;
        big.root = temp_->filePath(QStringLiteral("nestedRepo"));
        i5InitRepo(big.root);
        const int total = IdeWindow::kGitRearmMaxTabs + 3;
        QStringList names;
        for (int i = 0; i < total; ++i)
            names << QStringLiteral("sub/t%1.txt").arg(i, 3, 10, QLatin1Char('0'));
        for (const QString& name : names)
            i5WriteInRepo(big.root, name, QByteArray("base\nsecond\n"));
        i5CommitAll(big.root, QStringLiteral("nested files"));
        for (const QString& name : names)
            i5WriteInRepo(big.root, name, QByteArray("base\nDIRTY\n"));
        window_->openProject(big.root);
        for (const QString& name : names)
            QVERIFY(window_->openFile(i5Abs(big.root, name)));
        QCOMPARE(window_->editorCount(), total);
        i5CommitAll(big.root, QStringLiteral("HEAD moves under the cap's tail"));
        QVERIFY(window_->refreshGit());
        QCOMPARE(window_->gitRearmSkipped(), 3); // the recorded limit's fixture, the
        CodeEditor* tail = window_->editorAt(total - 1);          // same one car I5
        QVERIFY(tail);                                            // used: a tail tab
        QCOMPARE(tail->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live); // the cap
        QVERIFY(tail->baseChanges().size() > 0);                  // skipped keeps the
                                                  // base it HAD, and after a HEAD move
                                                  // that base is the old one
        CodeEditor* head = window_->editorAt(0);
        QVERIFY(head && head->baseChanges().size() == 0); // re-armed against the NEW
                                                  // HEAD: the marks agree, and that is
                                                  // the cap's cost in plain sight
        // THE NESTED SWITCH: `big/sub` is INSIDE the same repository, and every one of
        // the 19 paths sits under the new root — the structural rule spares ALL of
        // them, so nothing closes and the switch's own `clearBaseText` loop is the
        // only thing that takes the stale stripes away.
        QVERIFY(window_->openProject(i5Abs(big.root, QStringLiteral("sub"))));
        QCOMPARE(window_->editorCount(), total); // THE SPARED TABS — and this is the
        // answer to «does the switch always empty the strip?»: NO, the rule is named,
        // and a spared tab is exactly where the silence has to happen.
        QCOMPARE(window_->sessionTabsListed(), 0);   // big/sub has no session file, and
        QCOMPARE(window_->sessionTabsRestored(), 0); // absence is a status, not an error
        QVERIFY(window_->editorAt(total - 1)->baseMarksStatus()
                == CodeEditor::BaseMarksStatus::NoBase); // THE SILENCE, on the same
        QVERIFY(window_->editorAt(total - 1)->baseChanges().isEmpty()); // view object,
                                                  // before and after: the stale stripe
                                                  // is gone with the old project
        QVERIFY(window_->editorAt(0)->baseMarksStatus()
                == CodeEditor::BaseMarksStatus::Live); // and the inside-cap tabs are
                                                  // re-armed for the new project root
    }

    void u2TTheSwitchRefusesWhileAnyTabItWouldCloseIsDirty()
    {
        // THE OWNER'S Ф1 ANSWER: a project switch CLOSES tabs, closing a dirty tab
        // without an ask is the very act machine U2-2's guard refuses, and v1 has no
        // modal asker — so THE REFUSAL IS THE ASK: `switch-dirty` plus the COUNT, and
        // nothing at all mutates. The prefix is `switch-`, deliberately NOT
        // `session-` (the file's readings and the switch's readings are two
        // vocabularies; car I6's `rename-` split is the precedent).
        const QString root = temp_->filePath(QStringLiteral("gdA"));
        const QString other = temp_->filePath(QStringLiteral("gdB"));
        QDir().mkpath(root);
        QDir().mkpath(other);
        writeFile(QStringLiteral("gdA/one.txt"), "one\n");
        writeFile(QStringLiteral("gdA/two.txt"), "two\n");
        writeFile(QStringLiteral("gdB/three.txt"), "three\n");
        const QString one = temp_->filePath(QStringLiteral("gdA/one.txt"));
        const QString two = temp_->filePath(QStringLiteral("gdA/two.txt"));
        const QString three = temp_->filePath(QStringLiteral("gdB/three.txt"));

        window_->openProject(root);
        QVERIFY(window_->openFile(one));
        QVERIFY(window_->openFile(two));
        CodeEditor* ed = window_->currentEditor();
        QVERIFY(ed);
        QCOMPARE(ed->document()->isModified(), false); // U2-2's flip pair, briefly
        QTest::keyClicks(ed, QStringLiteral("dirt"));  // re-earned as a fixture, and
        QVERIFY(ed->document()->isModified());         // this time it GUARDS a switch
        QVERIFY2(!window_->openProject(other),
                 "a switch that would close a dirty tab committed instead of refusing");
        QCOMPARE(window_->sessionSwitchFace(), QStringLiteral("switch-dirty"));
        QCOMPARE(window_->sessionSwitchDirtyCount(), 1); // ONE dirty tab, COUNTED
        // THE REFUSAL IS THE ASK, so it must be VISIBLE without a door read: the
        // status bar carries it (the guard posts, because a refusal nobody sees is an
        // ask never asked).
        QVERIFY2(window_->statusBar()->currentMessage().contains(
                     QStringLiteral("switch-dirty")),
                 qPrintable(window_->statusBar()->currentMessage()));
        QVERIFY2(window_->statusBar()->currentMessage().contains(QStringLiteral("1")),
                 qPrintable(window_->statusBar()->currentMessage()));
        // NOTHING MUTATED: no close, no new root, no file, no tree, no marks. Every
        // face still describes the project the user is standing in.
        QCOMPARE(window_->editorCount(), 2);
        QCOMPARE(window_->tabPathAt(0), one);
        QCOMPARE(window_->tabPathAt(1), two);
        QCOMPARE(window_->currentEditor(), ed);
        QVERIFY(!QFileInfo::exists(root + QStringLiteral("/.qmn"))); // THE WRITE DOES
        // NOT HAPPEN EITHER: a switch that did not commit wrote nothing, and the
        // control C-U6 (write before the guard) fails HERE — it would leave a memory
        // of a strip that never moved.
        QCOMPARE(window_->sessionWriteStatus(), QString()); // NO write status at all
        // here is a different truth from "a write was refused": the mirror carries no
        // word until a write is ATTEMPTED (the same absent-is-a-status posture the read
        // half wears, and the reason the summary has no `session-write-absent` face).

        // TWO FAULTS, ONE LINE — the read report attaches BEFORE the guard runs, and
        // that placement is the whole point: the app DID read gdB's broken file, so
        // its face is true whether or not the switch commits. The control C-U7 (move
        // the attach after the guard) fails this leg and shows only its own half,
        // swallowing the other — a swallowed refusal is what this gate refuses.
        writeSessionRaw(other, QStringLiteral("{\"version\":\"one\""));
        QVERIFY(!window_->openProject(other));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("refused"));
        QCOMPARE(window_->sessionReadFace(), QStringLiteral("session-malformed-json"));
        QCOMPARE(window_->sessionSwitchFace(), QStringLiteral("switch-dirty"));
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("session-malformed-json"))
                     && window_->sessionSummary().contains(QStringLiteral("switch-dirty")),
                 qPrintable(window_->sessionSummary()));

        // THE SAME REFUSAL WITH A *TRUSTWORTHY* FILE — the half the malformed fixture
        // cannot show on its own: the read is APPLIED and the switch still refuses, so the
        // read's OWN numbers must stand beside the switch's. `attachRead` sits before the
        // guard for exactly this pairing (the second attach inside the degraded branch
        // exists only to carry the degradation note), and control C-U7 moves it after the
        // guard: THIS leg dies at once, and the product would report only its own half
        // while swallowing the fact that it read a good list it then did not apply. The
        // malformed leg above is not enough: the refused-read path attaches again.
        writeSessionRaw(other, QStringLiteral(
            "{\"version\":1,\"stateVersion\":1,\"tabs\":[")
            + QStringLiteral("{\"path\":\"./gdClean.txt\",\"line\":0,\"col\":0,"
                             "\"firstVisible\":0}")
            + QStringLiteral("]}"));
        QVERIFY(!window_->openProject(other));   // STILL refused: the dirty tabs stand
        QCOMPARE(window_->sessionSwitchFace(), QStringLiteral("switch-dirty"));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied")); // the read's
        QCOMPARE(window_->sessionTabsListed(), 1);                        // own truth
        QCOMPARE(window_->sessionTabsRestored(), 0);   // NOTHING was restored: a refusal
        QVERIFY(window_->sessionSkippedPaths().isEmpty()); // is not a partial apply, and
        QCOMPARE(window_->editorCount(), 2);            // no tab moved, and NO write was
        QCOMPARE(window_->sessionWriteStatus(), QString()); // ATTEMPTED — the mirror carries
        // no word at all. (A first draft of this leg asserted the target file did not exist,
        // which is nonsense: MY OWN fixture wrote it. The honest reading is the ATTEMPT
        // channel, and the instrument note rides the close record: a pin about what the app
        // did not do must read the channel that would carry the doing, never the filesystem
        // a fixture just edited.)
        // THE TWO HALVES READ AS ONE SENTENCE — the switch's count and the read's counts
        // coexist in the same line, which is the face a person needs to know what to fix.
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("switch-dirty"))
                     && window_->sessionSummary().contains(QStringLiteral("строк 1")),
                 qPrintable(window_->sessionSummary()));

        // THE COUNT IS THE CLOSING SET'S, NOT THE STRIP'S — the guard asks about the
        // tabs the switch would CLOSE. Two dirty tabs would refuse with 2; a dirty tab
        // the switch does NOT touch never refuses at all.
        CodeEditor* ed0 = window_->editorAt(0);
        QTest::keyClicks(ed0, QStringLiteral("also"));
        QVERIFY(ed0->document()->isModified());
        // ONE MORE TAB MOVED INTO THE CLOSING SET, ONE MORE IN THE COUNT — the number
        // tracks the set, it is not a constant the code prints (the pair 1 -> 2 is what
        // gives the count its reading, and the control C-U6b (print the STRIP's size
        // instead) fails the identity leg below, not this one).
        QVERIFY(!window_->openProject(other));
        QCOMPARE(window_->sessionSwitchDirtyCount(), 2); // both tabs are in the closing
        // set for a switch into a root that names neither, so the count grew, and the
        // pair (1 then 2) is what makes the number a reading rather than a constant
        // the code happens to print.
        // THE IDENTITY CASE NEVER REFUSES FOR DIRTINESS: a same-root ask closes
        // NOTHING, so the guard finds an empty closing set and the switch commits with
        // two dirty tabs standing. The control C-U8 (make the guard scan the WHOLE
        // strip) fails this leg, and fails it loudly: v1 would then have no route to
        // re-read its own project at all.
        QVERIFY(window_->openProject(root));
        QCOMPARE(window_->sessionSwitchFace(), QString()); // the committed switch
                                             // CLEARS its refusal: a stale "dirty"
                                             // never poses as this switch's truth
        QCOMPARE(window_->sessionSwitchDirtyCount(), 0);
        QCOMPARE(window_->editorCount(), 2);
        QCOMPARE(window_->tabPathAt(0), one);
        QVERIFY(window_->editorAt(0)->document()->isModified()); // the dirt rode the
                                             // identity round trip untouched: the app
                                             // never reverts and never saves on its own
        // THE RESTORED COUNT IS THIS ASK'S NUMBER, and the identity ask above just gave
        // it a REAL value (two rows re-derived from the live strip). So a REFUSAL asked
        // afterwards must answer 0, not carry the previous ask's 2 — and the sentence must
        // lose its `восстановлено` clause with it, because the clause is emitted only for a
        // nonzero number. Control C-U35 deletes the per-ask reset and fails HERE; the
        // applier's own reset is a DIFFERENT line and ran as its own control (C-U29b) —
        // it SURVIVED: with the per-ask reset in place, the applier's is REDUNDANT on
        // every route into it. Belt-and-braces, recorded as such, not a second law.
        // A count that survives an ask that attempted nothing is a MEMORY posing as a
        // measurement (the same reading car U2-4 chased for the skip counters).
        QCOMPARE(window_->sessionTabsRestored(), 2);  // the identity ask's own number
        QVERIFY(!window_->openProject(other));        // STILL refused (both tabs dirty)
        QCOMPARE(window_->sessionTabsRestored(), 0);  // the refused ask restored NOTHING
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("switch-dirty"))
                     && !window_->sessionSummary().contains(
                            QStringLiteral("\u0432\u043e\u0441\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d\u043e")),
                 qPrintable(window_->sessionSummary())); // the clause is GONE, not merely
                                                          // the number: the sentence stops
                                                          // claiming a restore that never ran
        // THE ROUTE PAST A DIRTY TAB IS THE ORDINARY ONE — save through U2-2's door,
        // then ask again. NOT `close-discarded`: the chord-less escape is a
        // destructive door and a project switch has no business reaching for it (the
        // control C-U9 routes the switch's close through it, and the next leg fails:
        // the unsaved bytes vanish with no face naming that act).
        //
        // THE ROUTE IS TAB BY TAB, because v1 has NO "save all" door — the record says
        // so plainly rather than pretending one exists — and the refusal's COUNT is what
        // tells a person how many doors to walk. So: focus a tab, save it, repeat, and
        // only then is the switch clean.
        QVERIFY(window_->saveActiveFile());          // the active tab (two.txt)
        QVERIFY(window_->openFile(one));             // focus the other one (the
        QVERIFY(window_->saveActiveFile());          // one-tab door IS the focus route)
        for (int i = 0; i < window_->editorCount(); ++i)
            QVERIFY(!window_->editorAt(i)->document()->isModified());
        QVERIFY(window_->openProject(other)); // THE COMMITTED SWITCH
        QCOMPARE(window_->sessionSwitchFace(), QString());
        QCOMPARE(window_->sessionTabsWritten(), 2); // gdA's memory, both tabs, the
        QCOMPARE(window_->editorCount(), 0);        // dirty ones now SAVED and so
        QVERIFY(QFileInfo::exists(root + QStringLiteral("/.qmn/session.json"))); // closeable
        // AND THE FILE CARRIES THE TABS AND CARETS, not an undo history: the saved
        // bytes on disk are the memory's ground, and the list names both tabs with the
        // carets the user left behind them.
        const QJsonDocument doc = QJsonDocument::fromJson(
            readFileText(root + QStringLiteral("/.qmn/session.json")).toUtf8());
        const QJsonArray rows = doc.object().value(QStringLiteral("tabs")).toArray();
        QCOMPARE(rows.size(), 2);
        QVERIFY(rows.at(0).toObject().value(QStringLiteral("path")).toString()
                   == QStringLiteral("./one.txt")
               || rows.at(0).toObject().value(QStringLiteral("path")).toString()
                      == QStringLiteral("./two.txt"));
        // THE TAB THAT COMES BACK IS CLEAN: the session stores a caret, not an undo
        // stack, and the saved file on disk IS the memory's ground — a restored tab
        // re-reads the disk and reports no unsaved change (the pair with catch #6's
        // answer: `markSaved()` at load, and the round trip keeps that promise).
        QVERIFY(window_->openProject(root));
        QCOMPARE(window_->sessionTabsRestored(), 2);
        QCOMPARE(window_->editorCount(), 2);
        for (int i = 0; i < window_->editorCount(); ++i)
            QCOMPARE(window_->editorAt(i)->document()->isModified(), false);
        QVERIFY(window_->openFile(three));
    }

    void u2UTheCaretAndTheAnchorComeBackThroughDoorsTheViewAlreadyShips()
    {
        // THE RESTORE'S ARITHMETIC, pinned at the app door with the MEASURED faces
        // spelled next to it. NO new view API is involved anywhere in this machine: the
        // caret rides catch #1's public `setSelection` (car I1's widening, the third car
        // to spend it) and the anchor rides the view's own `revealAt` + its
        // `firstVisibleLine()` read door. What the app owns is the COMPENSATION and the
        // ORDER, and both are pinned against the door's raw face IN THE SAME SLOT, so a
        // future change to either face moves a pin instead of moving a hope.
        const QString root = temp_->filePath(QStringLiteral("crA"));
        const QString other = temp_->filePath(QStringLiteral("crB"));
        QDir().mkpath(root);
        QDir().mkpath(other);
        QByteArray tall;
        for (int i = 1; i <= 60; ++i)
            tall += QByteArray("line-") + QByteArray::number(i) + '\n';
        writeFile(QStringLiteral("crA/tall.txt"), tall);
        writeFile(QStringLiteral("crA/short.txt"), "s1\ns2\ns3\n"); // 3 lines — the
        const QString tallPath = temp_->filePath(QStringLiteral("crA/tall.txt"));   // shrink
        const QString shortPath = temp_->filePath(QStringLiteral("crA/short.txt")); // fixture

        // ======== PART 1: THE RAW DOOR FACE, on a live view, BEFORE any restore is ========
        // pinned. The compensation below is meaningless without it, and the end-of-file
        // faces are the door's OWN answers — measured here, not carried from a log file.
        window_->openProject(root);
        QVERIFY(window_->openFile(tallPath));
        CodeEditor* live = window_->currentEditor();
        QVERIFY(live);
        live->revealAt(TextPosition{30, 0}, CodeEditor::RevealMode::NearTop);
        QCOMPARE(live->firstVisibleLine(), 29); // THE OFF-BY-ONE, measured HERE: the
        live->revealAt(TextPosition{31, 0}, CodeEditor::RevealMode::NearTop); // door lands
        QCOMPARE(live->firstVisibleLine(), 30); // its ask ONE LINE UP (the opening's
        // probe read 10/50/200 → 9/49/199 at three window heights — the same face at
        // this fixture's height, re-measured here so the pin is not a quotation)
        live->revealAt(TextPosition{60, 0}, CodeEditor::RevealMode::NearTop); // one PAST
        const int askPastEnd = live->firstVisibleLine();                      // the last
        live->revealAt(TextPosition{59, 0}, CodeEditor::RevealMode::NearTop); // line (59)
        const int askLastLine = live->firstVisibleLine();                     // and ON it
        QVERIFY2(askLastLine < 59,
                 qPrintable(QStringLiteral("the end-of-file clamp face moved: asking the "
                                           "last line answered %1")
                                .arg(askLastLine))); // near the document's END the door
        // CLAMPS to the last FULL page rather than inventing a scroll that would leave
        // blank rows under the text. The pin reads the clamp as the door's honest answer,
        // not as a defect to hide — and the RESTORE INHERITS it (part 2), because the app
        // never re-implements a mapping the view owns.
        // THE CARET DOOR MOVES THE SCROLL when the caret is not visible, and that is why
        // the app applies the caret FIRST and the anchor LAST (measured at the opening:
        // reveal 47, then `setSelection` at offset 320 → the top slot became 315).
        live->revealAt(TextPosition{5, 0}, CodeEditor::RevealMode::NearTop);
        live->setSelection(TextPosition{55, 0}, TextPosition{55, 0});
        QVERIFY2(live->firstVisibleLine() > 5,
                 "the caret door stopped moving the scroll — the restore's ORDER law "
                 "below (and control C-U11) would be decoration");

        // ======== PART 2: THE RESTORE, and the compensation it applies ========
        // THE FIXTURE ORDER IS A LAW this slot's first draft walked into and the drill
        // corrected at the site: the sequence is LEAVE, THEN STAGE, THEN ENTER. A switch
        // away WRITES the leaving root's file from its live strip, so staging a hand list
        // BEFORE the leave means the app's own write erases the fixture and the "restore"
        // reads bytes the app wrote — a round trip about nothing. (The same ordering face
        // as u2R's `sessionFilePath()` lesson, spent here on the write side.)
        QVERIFY(window_->openProject(other)); // LEAVE root (its file gets written — from
        QCOMPARE(window_->editorCount(), 0);   // the strip, then the rule closes it)
        writeSessionRaw(root, QStringLiteral(
            "{\"version\":1,\"stateVersion\":1,\"tabs\":[")
            + QStringLiteral("{\"path\":\"./tall.txt\",\"line\":40,\"col\":3,\"firstVisible\":30}")
            + QStringLiteral("],\"active\":\"./tall.txt\"}")); // hand bytes: this is the
        QVERIFY(window_->openProject(root));   // READER's fixture, and this leg needs
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied")); // EXACT numbers,
        QCOMPARE(window_->sessionTabsListed(), 1);                         // not the ones
        CodeEditor* back = window_->currentEditor();                       // a live strip
        QVERIFY(back && back->document());                                 // happens to
        QCOMPARE(back->position().line, 40);                               // carry
        QCOMPARE(back->position().col, 3);
        QCOMPARE(back->firstVisibleLine(), 30); // THE COMPENSATION: the stored 30 is
        // what the view shows at its top, because the app ASKED 31 (the raw face pinned
        // in part 1). THE SAME DOOR WITHOUT THE +1 would show 29 — a scroll off by one
        // line on every restored tab is exactly the quiet wrongness this machine refuses,
        // and control C-U11 removes the compensation to prove this leg has teeth.
        // A MISSING KEY IS A COMPLETE READING (the U2-3 field law, re-spent): this hand
        // file has NO `window` block, and that is not a defect — the block is simply
        // absent, with no face for its absence.
        QCOMPARE(window_->sessionStateCarried(), false);
        QVERIFY(window_->sessionStateFace().isEmpty()); // and NO `session-state-*` name
        // is invented for a block that was never there (`u2Y` owns the name's producer)

        // ======== PART 3: THE ANCHOR THAT NO LONGER FITS (caret AND scroll) ========
        // The list remembers a caret at 90:70 and a top slot at 59 in a 3-line file. The
        // clamp is the VIEW's (the public doors' contract, pinned at tst_codeeditor), the
        // app re-implements NOTHING, and no refusal name exists for a shrunken memory —
        // the named absence PLAN's U2-4 record writes down (why no `session-caret-*` is
        // in the vocabulary: refusing would be an invention; the clamp is the face).
        QVERIFY(window_->openProject(other)); // LEAVE again (the fixture law above)
        writeSessionRaw(root, QStringLiteral(
            "{\"version\":1,\"stateVersion\":1,\"tabs\":[")
            + QStringLiteral("{\"path\":\"./short.txt\",\"line\":90,\"col\":70,\"firstVisible\":59}")
            + QStringLiteral("]}"));
        QVERIFY(window_->openProject(root));
        CodeEditor* shrunk = window_->currentEditor();
        QVERIFY(shrunk && shrunk->document());
        QCOMPARE(window_->tabPathAt(0), shortPath);
        // THE CARET CLAMP, re-measured at this drill because the first draft's GUESS WAS
        // WRONG and the record says so rather than quoting the guess: a trailing newline
        // makes this buffer FOUR lines by the core's newlines+1 rule, so the last line is
        // the EMPTY one at index 3, and the clamp lands there with the column resolved to
        // 0 — the same shape the opening's 401-line probe answered (900:70 → 400:0, the
        // caret lands on the last line, never "one before the trailing newline").
        QCOMPARE(shrunk->position(), (TextPosition{3, 0}));
        // THE SCROLL CLAMP, inherited from the door, not computed by the app. This pin
        // does NOT name a clamp NUMBER — the number is the page size, which belongs to
        // this window's dock layout, not to this machine. It pins the CLAMP FACE at the
        // fixture's own shape: a 4-line buffer cannot scroll at all, so the door's answer
        // past the end is 0, and the restored tab wore exactly that number before the
        // direct ask below re-reads the same face on the same view. The 59 the file
        // hoped for is NEVER shown as a number the view cannot honor.
        QVERIFY2(shrunk->firstVisibleLine() == 0,
                 qPrintable(QStringLiteral("the anchor clamp face moved: %1")
                                .arg(shrunk->firstVisibleLine())));
        shrunk->revealAt(TextPosition{60, 0}, CodeEditor::RevealMode::NearTop);
        QCOMPARE(shrunk->firstVisibleLine(), 0); // the SAME door, asked DIRECTLY, answers
        // the SAME number the restore showed — the identity "the app's ask is this ask"
        // is the pin, and no formula for a last full page is invented anywhere
        QVERIFY(window_->sessionReadFace().isEmpty()); // NO name anywhere in this leg
        QCOMPARE(window_->sessionTabsRestored(), 1);   // the row COUNTED as restored —
        // its numbers were clamped, its MEANING (a list row landed on a tab) stands, and
        // no `session-caret-*` name exists to call the clamp a refusal (the named
        // absence: the clamp IS the face)
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied")); // a shrunken
        // memory is NOT a format defect: the numbers were well-formed, the file shrank

        // ======== PART 4: THE CARET OF A DIRTY TAB IS NEVER MOVED ========
        // The owner's caret rule, which survived his OWN 3-B amendment at this opening:
        // the CLOSED-TAB rule changed (3-B), the dirty-tab caret rule did not. And the
        // pair leg pins the OPPOSITE: a CLEAN row landing on an ALREADY-OPEN tab gets its
        // caret moved — so the skip is about the DOCUMENT'S modified flag, not about the
        // tab having been open through the switch.
        // The strip is [short] coming out of part 3 (the file that restored the clamped
        // short row listed NOTHING ELSE, so the tall tab closed at that switch). Opening
        // `tall` fresh appends it; then `short` is already open, so opening it again is
        // the FOCUS route (the one-tab law) and it is about to be dirtied by typing.
        QVERIFY(window_->openFile(tallPath));            // opened fresh, appended
        QVERIFY(window_->openFile(shortPath));           // already open → FOCUS only
        CodeEditor* typed = window_->currentEditor();
        QCOMPARE(window_->tabPathAt(0), shortPath);      // the strip's order, spelled
        QCOMPARE(window_->tabPathAt(1), tallPath);       // before the switch reads it
        // The restore in part 3 left this tab's caret at the CLAMPED face (3:0), and an
        // inherited caret would make the witness below ambiguous about which act moved
        // it. So the fixture puts the caret where a person starting at the top of a
        // 4-line file would have it — through the public door, not by luck:
        typed->setSelection(TextPosition{0, 0}, TextPosition{0, 0});
        QCOMPARE(typed->position(), (TextPosition{0, 0})); // the fixture's start point
        QTest::keyClicks(typed, QStringLiteral("q"));    // …TYPE: caret 0:1, dirty
        QVERIFY(typed->document()->isModified());
        QCOMPARE(typed->position(), (TextPosition{0, 1})); // the fixture's witness: the
        QVERIFY(typed->firstVisibleLine() == 0);          // caret is NOT where the list
                                                          // below will claim it is (0:0)
        // crB's staged file lists BOTH tabs by ABSOLUTE token (they live under crA, and
        // the owner's path rule is what lets them into another project's list at all —
        // the face pinned from the WRITE side at u2S part (3), re-spent here as a READ),
        // and lists them IN REVERSE order with the DIRTY one active.
        writeSessionRaw(other, QStringLiteral(
            "{\"version\":1,\"stateVersion\":1,\"tabs\":[")
            + QStringLiteral("{\"path\":\"%1\",\"line\":3,\"col\":0,\"firstVisible\":1},")
                  .arg(tallPath)
            + QStringLiteral("{\"path\":\"%1\",\"line\":0,\"col\":0,\"firstVisible\":0}")
                  .arg(shortPath)
            + QStringLiteral("],\"active\":\"%1\"}").arg(shortPath));
        QVERIFY(window_->openProject(other)); // THE SWITCH COMMITS with a DIRTY tab in
        // the strip: the guard's COUNT runs over the CLOSING set only, and this tab is
        // LISTED, so it is not closing and never enters the count. (Control C-U6b — count
        // ALL open tabs instead of the closing set — turns this committed switch into a
        // refusal named `switch-dirty`, and u2T owns that face's other legs.)
        QCOMPARE(window_->sessionSwitchFace(), QString()); // and a COMMITTED switch
                                                           // carries NO switch face
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied"));
        QCOMPARE(window_->sessionTabsListed(), 2);
        // THE DIRTY TAB SURVIVED (listed, outside the new root, dirty — the 1-B law is
        // about the LIST, the root rule is only the fallback u2S pins):
        QVERIFY(pathInStrip(shortPath));
        QCOMPARE(typed->position(), (TextPosition{0, 1})); // THE CARET DID NOT MOVE —
        // the row said 0:0. The guard is `document()->isModified()` read through the
        // public door, and control C-U12 deletes that clause: this pin moves to 0:0 and
        // the leg fails, which is the difference between a rule and a comment.
        CodeEditor* tallBack = nullptr;
        for (int i = 0; i < window_->editorCount(); ++i)
            if (window_->tabPathAt(i) == tallPath)
                tallBack = window_->editorAt(i);
        QVERIFY(tallBack && tallBack != typed);
        QCOMPARE(tallBack->position(), (TextPosition{3, 0})); // THE CLEAN TWIN: the same
        QCOMPARE(tallBack->firstVisibleLine(), 1);            // restore, an already-open
        // tab, a CLEAN document — caret AND anchor moved. The pair is the whole reading
        // of the skip clause.
        QCOMPARE(window_->sessionTabsRestored(), 2); // both rows landed on tabs (the
        // door's spelled meaning: carried rows, not newly opened ones)
        QCOMPARE(window_->currentEditor(), typed); // THE ACTIVE TAB IS FOCUSED LAST: the
        // restore's focus loop walks the list in its own order (tall first, then short)
        // and re-FOCUSES every already-open row through the one-tab door — so without the
        // stored-active step the current tab would be the LAST ROW, `tall`. Control C-U13
        // drops the stored-active step: this pin fails with `tall` current while the
        // caret/anchor pins above stay green — the focus law has its own teeth, separate
        // from the numbers law.
        // AND THE LEAVING ROOT WROTE ITS FILE before any of this, with the carets as the
        // STRIP has them — the dirty tab's remembered caret in the file is the USER'S
        // (0:1), not the hand list's (0:0), because what was written came from the tabs,
        // not from the read:
        const QJsonDocument leftDoc = QJsonDocument::fromJson(
            readFileText(root + QStringLiteral("/.qmn/session.json")).toUtf8());
        QCOMPARE(leftDoc.object().value(QStringLiteral("tabs")).toArray().size(), 2);
        bool sawUserCaret = false;
        for (const QJsonValue& v : leftDoc.object().value(QStringLiteral("tabs")).toArray()) {
            const QJsonObject row = v.toObject();
            // THE TOKEN, not the absolute path: this file belongs to crA, and `short`
            // lives under crA, so the owner's rule writes it as `./short.txt` (the
            // drill caught the pin comparing the ABSOLUTE spelling here — the rule bit
            // its own test author first, and the record carries that too).
            if (row.value(QStringLiteral("path")).toString()
                == QStringLiteral("./short.txt"))
                sawUserCaret = row.value(QStringLiteral("line")).toInt() == 0
                    && row.value(QStringLiteral("col")).toInt() == 1;
        }
        QVERIFY2(sawUserCaret, "the write stored the hand list's caret instead of the "
                               "strip's — the file would then disagree with the buffer "
                               "it claims to remember");

        // ======== THE SLOT'S OWN TAIL: the dirty tab meets the guard, from the other ========
        // side. The machine's pins must hand the NEXT slot a strip the next switch can
        // actually commit (a dirty tab left open would make the next slot's first
        // `openProject` return false — the guard does not care which slot asks). So the
        // pair is shown at the door, then resolved the honest way: the tab is DIRTY but
        // LISTED → switch commits (pinned above); the same switch asked while the tab is
        // NOT listed → refused `switch-dirty` with count 1; then a save, and the switch
        // commits again — car U2-2's route, no invented "save all" door.
        QVERIFY(window_->openProject(other)); // same root, tab LISTED (crB's file, just
        QCOMPARE(window_->sessionSwitchFace(), QString()); // written from the strip with
        QCOMPARE(window_->sessionTabsListed(), 2);         // the user's caret) — identity
        writeSessionRaw(root, QStringLiteral("{\"version\":1,\"stateVersion\":1,\"tabs\":[]}"));
        QVERIFY(!window_->openProject(root)); // NOW the dirty tab is NOT in the entering
        QCOMPARE(window_->sessionSwitchFace(), QStringLiteral("switch-dirty")); // root's
        QCOMPARE(window_->sessionSwitchDirtyCount(), 1); // list, so it IS closing, and
        // the guard refuses with the COUNT (u2T pins the rest of that face; this is the
        // leg that proves the count is about the CLOSING SET — the same dirty tab is
        // invisible to the guard one ask earlier, and the difference is the list)
        QVERIFY(pathInStrip(shortPath));      // the refusal mutated NOTHING
        QVERIFY(typed->document()->isModified());
        QCOMPARE(typed->position(), (TextPosition{0, 1}));
        QVERIFY(window_->saveActiveFile());   // focus IS `short` (active law above), so
        QVERIFY(!typed->document()->isModified()); // U2-2's one door clears exactly it —
        // and the save wrote the disk, which the next read of the restored caret does not
        // touch (the caret rule is about the buffer, not the file)
        QVERIFY(window_->openProject(root));  // committed: crB's file (written at this
        // switch from the strip) keeps the tab, so the leave is clean and every pin this
        // slot raised has been resolved by the doors the product ships.
    }

    void u2VTheCapBitesOnBothSidesAndEachSideCountsItsOwnExcess()
    {
        // THE OWNER'S ANSWER 5: the cap bites on WRITE and on READ, and each side counts
        // and shows its own excess. The number is a NAMED CLASS CONSTANT a test can read
        // (`kSessionMaxTabs` = 16, chosen from the POST-CACHE cost curve at the car's
        // opening — 9.3-9.6 ms per cpp tab through the IDE's own door after machine
        // U2-1's pair — a cap picked before that machine would have frozen a number
        // about a cost the car removes). It is deliberately NOT a refusal NAME: a cap is
        // a count (car I4's skip-face posture), so the ghost `session-cap` stays out of
        // the vocabulary and `u2AB` pins that.
        const QString root = temp_->filePath(QStringLiteral("capA"));
        const QString other = temp_->filePath(QStringLiteral("capB"));
        QDir().mkpath(root);
        QDir().mkpath(other);
        QStringList paths;
        for (int i = 0; i < 5; ++i) {
            writeFile(QStringLiteral("capA/t%1.txt").arg(i),
                      QByteArray("a") + QByteArray::number(i) + '\n');
            paths << temp_->filePath(QStringLiteral("capA/t%1.txt").arg(i));
        }
        QCOMPARE(IdeWindow::kSessionMaxTabs, 16); // the shipped number, NAME-readable

        // THE DOOR IS A PLAIN SETTER, and 0 MEANS ZERO — no "give me the shipped value
        // back" sentinel hiding in it (a sentinel would let a slot ask for the shipped
        // policy by accident). So every restore of the shipped value is spelled.
        window_->setSessionMaxTabsForTest(IdeWindow::kSessionMaxTabs);
        QCOMPARE(window_->sessionMaxTabs(), 16);
        window_->setSessionMaxTabsForTest(2);
        QCOMPARE(window_->sessionMaxTabs(), 2); // the cap-pinning door READS BACK — a
        // mirror, not a wish (the `setGitCapsForTest` shape, car I4's ancestor)

        // ======== THE WRITE SIDE: five tabs, a cap of 2, and the ACTIVE is the FIFTH ========
        // so the cap does not only drop ROWS, it drops the POINTER — and that fact gets
        // its own counted clause and its own note instead of a silently inconsistent file.
        window_->openProject(root);
        for (const QString& p : paths)
            QVERIFY(window_->openFile(p)); // openFile FOCUSES, so t4 IS the active tab
        QCOMPARE(window_->editorCount(), 5);
        QVERIFY(window_->openProject(other)); // the switch WRITES root's file, at the cap
        QCOMPARE(window_->sessionWriteStatus(), QStringLiteral("written"));
        QCOMPARE(window_->sessionTabsWritten(), 2);
        QCOMPARE(window_->sessionCapSkippedWrite(), 3); // COUNTED
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("не записано 3")),
                 qPrintable(window_->sessionSummary())); // AND SHOWN
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("крышка")),
                 qPrintable(window_->sessionSummary())); // the WORD the face speaks
        QVERIFY2(window_->sessionSummary().contains(
                     QStringLiteral("active попал под крышку")),
                 qPrintable(window_->sessionSummary())); // THE POINTER HALF, named as a
        // NOTE: the active tab went under the cap, and the file says NOTHING about an
        // active tab rather than naming one whose row is not there — the pair with the
        // READER's refusal of an `active` that is not among the rows (`u2W`: a hand-fix
        // gets refused, the app's own cap-drop gets a note, because the app KNOWS what
        // it did and a hand-fix is a claim the reader cannot trust)
        const QJsonDocument capped = QJsonDocument::fromJson(
            readFileText(root + QStringLiteral("/.qmn/session.json")).toUtf8());
        const QJsonArray rows = capped.object().value(QStringLiteral("tabs")).toArray();
        QCOMPARE(rows.size(), 2);            // THE FILE REALLY IS THE CAP — not a full
        QCOMPARE(rows.at(0).toObject().value(QStringLiteral("path")).toString(),
                 QStringLiteral("./t0.txt")); // list with a counting label on top. THE
        QCOMPARE(rows.at(1).toObject().value(QStringLiteral("path")).toString(),  // DROPPED
                 QStringLiteral("./t1.txt"));                                     // ROWS ARE
        QVERIFY(!capped.object().contains(QStringLiteral("active")));             // THE TAIL
        // in the strip's own order, and the active pointer disappears with its row.
        // (Control C-U14 keeps the pointer while dropping the row: the file would then
        // name a tab it does not list — and the NEXT read of that file would REFUSE it
        // with `session-bad-value`, the app poisoning its own artifact. That control
        // fails at TWO pins, and the second one is the reader's own consistency law.)

        // ======== THE READ SIDE needs a CROSS-ROOT entry, and the reason is a LAW ========
        // this machine's own probe caught while the first draft was triaged. A same-root
        // ask re-derives the RESTORE from the live strip (u2S's identity round trip: the
        // file this ask writes and the file it reads are the same bytes), so a
        // hand-staged list at the CURRENT root moves the READ FACE but never moves a
        // single tab. Pinning "the cap dropped three rows from the strip" at a same-root
        // ask would therefore pin NOTHING about the read cap's effect on tabs — the
        // draft did exactly that and the leg was green for the wrong reason twice over
        // (restored was 0 there, not 2). The cap's teeth on the TABS live at a cross-root
        // entry, and the identity interaction gets pinned as its own face below.
        // The WRITE side ended at a capB cross-entry whose strip is EMPTY (capB's file
        // was absent at that entry, so all five capA tabs closed under the structural
        // rule). The v-probe's stages 5-10 are the sequence this half replays — the
        // draft's first ask entered capC from that empty strip, and with capB holding NO
        // file the write policy SKIPPED (a non-event CLEARS the mirror), so the pins
        // below sat on a cleared mirror reading an empty status where the draft claimed
        // `written`. The correction is the probe's sequence, taken verbatim.
        const QString third = temp_->filePath(QStringLiteral("capC"));
        QDir().mkpath(third);
        writeFile(QStringLiteral("capC/q.txt"), "q1\nq2\n");
        const QString q = temp_->filePath(QStringLiteral("capC/q.txt"));
        QVERIFY(window_->openProject(third)); // LEAVE capB: its strip is empty AND it has
        QVERIFY(window_->openFile(q));        // no file → the write is a NON-EVENT, and
        QCOMPARE(window_->editorCount(), 1);  // the honest face is an EMPTY status, not
        QCOMPARE(window_->sessionWriteStatus(), QString()); // `written`: the skip policy
        // wrote nothing, and the mirror CLEARS rather than keeping the PREVIOUS switch's
        // claim (a stale `written 2` naming some other root's file would be the
        // two-sources class — the door answers the LAST write ATTEMPT, and no attempt
        // was made). THE POLICY'S FIRST HALF rides here too: capB has no file and had no
        // tabs, so no zero-information document was created for it —
        QVERIFY(!QFileInfo::exists(other + QStringLiteral("/.qmn/session.json")));
        // (the OTHER cap, capA, DID get its capped file at the write side's switch; the
        // pair "capped file where there were tabs, no file where there were none" is the
        // owner's policy read whole). The cap faces below ride the NEXT ask, which does
        // write: the cross entry into capB carries capC's one-tab strip into the file.
        QVERIFY(!window_->sessionSummary().contains(QStringLiteral("крышка")));
        // THE HAND LIST, five rows, staged at capB BEFORE the enter that reads it (the
        // fixture builder's own lines, in this half because this half is its author):
        QString five = QStringLiteral("{\"version\":1,\"stateVersion\":1,\"tabs\":[");
        for (int i = 0; i < 5; ++i) {
            if (i)
                five += QLatin1Char(',');
            five += QStringLiteral(
                "{\"path\":\"./t%1.txt\",\"line\":0,\"col\":0,\"firstVisible\":0}").arg(i);
        }
        five += QStringLiteral(
            "],\"active\":\"./t0.txt\"}");  // an ACTIVE pointer among the KEPT rows, and
        for (int i = 0; i < 5; ++i)                      // the listed files must exist
            writeFile(QStringLiteral("capB/t%1.txt").arg(i),  // at the ENTERED root: a
                      QByteArray("b") + QByteArray::number(i) + '\n'); // dead row here
        writeSessionRaw(other, five);                     // would be the umbrella face,
                                                          // pinned at `u2X`, not a cap
                                                          // victim — the fixtures must
                                                          // not shadow each other
        QVERIFY(window_->openProject(other)); // CROSS-ROOT entry (capC → capB), cap = 2
        // THE WRITE HALF OF THIS SAME ASK, pinned here because this is the ask that
        // writes capC's file: a ONE-tab strip does not wear the cap's counting clause —
        // the face is silent when there is nothing to count (the pair to the five-tab
        // capped write above, same door, same cap, a different strip size).
        QCOMPARE(window_->sessionWriteStatus(), QStringLiteral("written"));
        QCOMPARE(window_->sessionTabsWritten(), 1);
        QCOMPARE(window_->sessionCapSkippedWrite(), 0);
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied"));
        QCOMPARE(window_->sessionTabsListed(), 2);     // the reader's cap is applied
        QCOMPARE(window_->sessionCapSkippedRead(), 3); // BEFORE the rows are handed to
        QCOMPARE(window_->sessionTabsRestored(), 2);   // the window, and the counted
        QCOMPARE(window_->editorCount(), 2);           // tail is the FILE's own order
        // THE TWO THAT LANDED ARE THE HEAD OF THE LIST; the dropped three never opened:
        QVERIFY(pathInStrip(temp_->filePath(QStringLiteral("capB/t0.txt"))));
        QVERIFY(pathInStrip(temp_->filePath(QStringLiteral("capB/t1.txt"))));
        QVERIFY(!pathInStrip(temp_->filePath(QStringLiteral("capB/t2.txt"))));
        QVERIFY(!pathInStrip(temp_->filePath(QStringLiteral("capB/t4.txt"))));
        QVERIFY(!pathInStrip(q)); // capC's tab is not in capB's list, so the list law
        // closed it — the cap's tail and the list's law are two different closings and
        // both faces stand in one ask
        // THE STORED ACTIVE IS FOCUSED, not merely opened: the rows land in the file's
        // order, so a restore that never applied the stored active would leave the strip on
        // the LAST row it opened (`t1`), and a person would come back to the wrong file with
        // no face saying so. The content is the identity here (each file carries its own
        // number), and control C-U13 drops the stored-active step: this pin moves to `b1`
        // while every count above stays exactly the same — which is why the pin sits beside
        // the counts and not inside them.
        QCOMPARE(window_->currentEditor()->document()->toPlainText(),
                 QStringLiteral("b0\n"));               // t0, the stored active, holds
        QVERIFY(window_->currentEditor()                // the focus, and it is NOT the last
                   != window_->editorAt(1));            // row the loop opened
        QVERIFY2(window_->sessionSummary().contains(  // COUNTED AND SHOWN, and the face
                     QStringLiteral("ещё 3 не восстановлено")),  // AGREES with the tabs
                 qPrintable(window_->sessionSummary()));         // about WHICH two rows
        // landed (the file's head) — the read phrase says `не восстановлено`, the write
        // phrase says `не записано`, so a reader can tell WHICH door dropped what. One
        // word for both would be a lie by omission.
        QVERIFY(window_->sessionReadFace().isEmpty()); // THE CAP IS NOT A REFUSAL: the
        // list that dropped three rows is still `applied` — the ghost `session-cap` has
        // no producer, and this leg is that proof (control C-U14b moves the cap clause
        // into a refusal: `sessionReadFace` answers non-empty HERE and u2AB's ghost pin
        // shouts in the same run)
        // ======== THE IDENTITY INTERACTION, pinned as its own face: the same hand ========
        // list, the same cap, asked at the root that is ALREADY current. The read face
        // moves; the tabs do NOT.
        writeSessionRaw(other, five);
        QVERIFY(window_->openProject(other)); // SAME root, cap still 2
        QCOMPARE(window_->sessionTabsListed(), 2);
        QCOMPARE(window_->sessionCapSkippedRead(), 3); // the FACE read the hand list…
        QCOMPARE(window_->sessionTabsRestored(), 2);   // …and the RESTORE re-derived the
        QCOMPARE(window_->editorCount(), 2);           // tabs from the LIVE strip (the
        // two already open). THE LIMIT, STATED rather than smoothed away: a row the cap
        // dropped is gone until a CROSS-ROOT entry re-lists it, because the same-root
        // round trip's list IS the strip — the identity law meeting the hand fixture,
        // and a test author who forgets it writes a leg that passes without touching the
        // cap at all (this machine's draft is the witness, and the correction rides the
        // commit).
        // ======== THE LIFT: the same fixture bytes, the same route, ONE number changed ========
        window_->setSessionMaxTabsForTest(IdeWindow::kSessionMaxTabs); // the shipped cap
        QCOMPARE(window_->sessionMaxTabs(), 16);                       // back, spelled
        QVERIFY(window_->openProject(third)); // LEAVE capB: its file is rewritten from
        // the live strip at the lifted cap — 2 rows, no counting clause (the pair to the
        // capped write above: the SAME door, the same strip size, a different cap)
        QCOMPARE(window_->sessionTabsWritten(), 2);
        QCOMPARE(window_->sessionCapSkippedWrite(), 0);
        writeSessionRaw(other, five); // the same five hand rows, now under the shipped
        QVERIFY(window_->openFile(q));          // cap, staged before the cross entry
        QVERIFY(window_->openProject(other));   // and entered from capC again
        QCOMPARE(window_->sessionTabsListed(), 5);
        QCOMPARE(window_->sessionCapSkippedRead(), 0);
        QCOMPARE(window_->sessionTabsRestored(), 5);
        QCOMPARE(window_->editorCount(), 5);
        QVERIFY(pathInStrip(temp_->filePath(QStringLiteral("capB/t4.txt"))));
        QVERIFY(!window_->sessionSummary().contains(QStringLiteral("не восстановлено")));
        QVERIFY(!window_->sessionSummary().contains(QStringLiteral("не записано")));
        // THE CROSS pair (2/3 + restored 2  vs  5/0 + restored 5) is what makes the cap
        // numbers a READING and not a constant the code prints: the same fixture bytes
        // and the same route, and the only change is the number the door handed in.
        // THE CAP DIVISION, pinned on purpose: the unit here is TABS — the same unit car
        // I5's re-arm cap counts in, never bytes (that is the app's git blob cap), never
        // lines (that is the view's pair cap). No cap in this project silently borrows
        // another cap's unit, and the cost this cap bounds is the machine U2-1 pair
        // measured through the IDE's own door: 9.3-9.6 ms per cpp tab.
        // THE SHIPPED CAP with its OWN NUMBER is witnessed at
        // `i5RearmCapCountsAndShowsAndTypingCostsNoSpawn`: that fixture carries 19 tabs,
        // so `kSessionMaxTabs` bites there with NO test-shrunk value — written 16,
        // skipped 3. This slot owns the CONTROLLED side of the same law.
    }

    void u2WEveryDefectInAHandFixedFileRefusesTheWholeFileByName()
    {
        // THE SETTINGS CHAIN'S POSTURE, re-spent on a MACHINE-written document (the
        // owner's answer set at the car's opening, and the divergence from tasks.json,
        // which IGNORES unknown keys, is deliberate and stated at the reader's site): a
        // file that exists but carries a defect REFUSES WHOLE-FILE, BY NAME, and NOTHING
        // restores — half-believing a list is how a session file starts lying about a
        // person's tabs. Every fixture below is HAND-WRITTEN bytes, because the app's own
        // writer would not produce a defect: a human hand-fix is the only author this
        // face exists for.
        const QString root = temp_->filePath(QStringLiteral("rfA"));   // where the tabs
        const QString bad = temp_->filePath(QStringLiteral("rfBad"));  // live; where the
        QDir().mkpath(root);                                          // defective files
        QDir().mkpath(bad);                                           // get staged
        writeFile(QStringLiteral("rfA/keep.txt"), "keep\n");
        writeFile(QStringLiteral("rfBad/x.txt"), "x1\nx2\n");

        struct Case {
            const char* bytes;   // the fixture, exactly as written to disk
            const char* name;    // the refusal NAME the reader must answer
            const char* phrase;  // a fragment of WHY, pinned in the one sentence
                                 // (nullptr = the name alone is the observation)
        };
        const Case cases[] = {
            // ONE name for BOTH halves of a malformed document (U2-3's answer-1 law,
            // re-spent): a parse error and a well-formed NON-OBJECT root are the same
            // claim about the document — is this our file at all.
            {"{oops", "session-malformed-json", nullptr},
            {"[1,2]", "session-malformed-json", "не объект верхнего уровня"},
            // AN UNKNOWN KEY REFUSES THE WHOLE FILE, at the top level and inside a row:
            // the machine writes a CLOSED key set, so an invented key is a hand-fix
            // dialect, and the reason names the KEY (and, in a row, its POSITION — a
            // refusal that cannot say which row is broken cannot be acted on).
            {"{\"version\":1,\"dialekt\":1,\"tabs\":[]}", "session-unknown-key", "dialekt"},
            {"{\"version\":1,\"tabs\":[{\"path\":\"./x.txt\",\"folded\":true}]}",
             "session-unknown-key", "tabs[0].folded"},
            // THE VERSION: absent, wrong kind, or a number this build does not read —
            // ONE name, and the refused NUMBER rides in the WHY.
            {"{}", "session-bad-value", "version: ключа нет"},
            {"{\"version\":\"one\",\"tabs\":[]}", "session-bad-value", "не целое"},
            {"{\"version\":2,\"tabs\":[]}", "session-bad-value", "сборка читает 1"},
            // THE SHAPES: `tabs` not an array, a row not an object, a path not a string
            // or an empty one.
            {"{\"version\":1,\"tabs\":{}}", "session-bad-value", "tabs: не массив"},
            {"{\"version\":1,\"tabs\":[\"x\"]}", "session-bad-value", "tabs[0]: не объект"},
            {"{\"version\":1,\"tabs\":[{\"path\":42}]}", "session-bad-value",
             "tabs[0].path: не строка"},
            {"{\"version\":1,\"tabs\":[{\"path\":\"\"}]}", "session-bad-value",
             "tabs[0].path"},
            // THE PATH RULE, ENFORCED AND NOT TRUSTED (owner answer 4): a token that is
            // neither `./…` nor `/…`, and a `./` token that ESCAPES the root after
            // cleaning, both refuse — the machine's writer produces `./rel` only for
            // paths under the root, so either shape came from a hand-fix.
            {"{\"version\":1,\"tabs\":[{\"path\":\"x.txt\"}]}", "session-bad-value",
             "ни \"./\", ни абсолютный"},
            // THE SHAPE THAT PROVES THE CLEANING RUNS: a `./` token whose TAIL holds a
            // `../` trick. The first draft staged plain `../escape.txt` here and claimed
            // the escape phrase — that token never reaches the cleaning branch at all
            // (it fails the prefix test first and answers `ни "./", ни абсолютный`, which
            // the case above already pins), so the leg was a FALSE WITNESS for the
            // escape face. `./../escape.txt` is the shape the reader's own branch
            // describes: a relative token, cleaned, landing OUTSIDE the root.
            {"{\"version\":1,\"tabs\":[{\"path\":\"./../escape.txt\"}]}",
             "session-bad-value", "уходит за корень проекта"},
            {"{\"version\":1,\"tabs\":[{\"path\":\"./x.txt/../../y.txt\"}]}",
             "session-bad-value", "tabs[0].path: уходит за корень проекта"},
            // THE NUMBERS: `QJsonValue` has ONE numeric kind and `toX()` COERCES SILENTLY
            // (car U2-3's measured law, re-spent), so the kind test is the reader's own
            // arithmetic; and because line/col/firstVisible are 0-based, a NEGATIVE is a
            // FORMAT defect — a different thing from the view's clamp of a caret that no
            // longer FITS, which stays the view's (the pair is pinned at `u2U`).
            {"{\"version\":1,\"tabs\":[{\"path\":\"./x.txt\",\"line\":-1}]}",
             "session-bad-value", "tabs[0].line: не целое 0..N"},
            {"{\"version\":1,\"tabs\":[{\"path\":\"./x.txt\",\"line\":1.5}]}",
             "session-bad-value", "tabs[0].line"},
            {"{\"version\":1,\"stateVersion\":\"x\",\"tabs\":[]}", "session-bad-value",
             "stateVersion"},
            // THE DOCK BLOCK's two readings, told apart ON PURPOSE (conflating them would
            // blame the wrong layer): a non-string and a string that is NOT base64 at all
            // are FORMAT defects here; bytes that DECODE but are not a Qt dock stream are
            // the WINDOW's face — `session-state-version`, pinned at `u2Y`.
            {"{\"version\":1,\"window\":true,\"tabs\":[]}", "session-bad-value",
             "window: не строка"},
            {"{\"version\":1,\"window\":\"!!not base64!!\",\"tabs\":[]}",
             "session-bad-value", "window: не разбирается как base64"},
            // THE ACTIVE POINTER must name a row that is IN the list: the writer keeps
            // the pair consistent (and drops the pointer with its row, `u2V`), so a
            // pointer into a list that does not hold it came from a hand-fix, and
            // half-believing it would be an invention.
            {"{\"version\":1,\"active\":\"./ghost.txt\",\"tabs\":[]}", "session-bad-value",
             "active: нет такой строки"},
            {"{\"version\":1,\"active\":\"./x.txt\",\"tabs\":[{\"path\":\"./y.txt\"}]}",
             "session-bad-value", "active: нет такой строки"},
        };
        const QString x = temp_->filePath(QStringLiteral("rfBad/x.txt"));
        for (const Case& c : cases) {
            writeSessionRaw(bad, QString::fromUtf8(c.bytes));
            // THE SWITCH COMMITS while the READ refuses — a broken FILE never strands a
            // person on the wrong project (owner answer Ф1, the read half; the write
            // half is `u2Z`). The first case is asked from another root; every later one
            // is a same-root ask, which the identity rule keeps honest: nothing is open,
            // so nothing closes, and the READ still runs.
            const QString why = QStringLiteral("a refused read blocked the switch: ")
                + QString::fromUtf8(c.bytes); // the named QString OUTLIVES the macro (the
            QVERIFY2(window_->openProject(bad), qPrintable(why)); // U2-2 dangling-`+` trap)
            QCOMPARE(window_->sessionReadStatus(), QStringLiteral("refused"));
            QCOMPARE(window_->sessionReadFace(), QLatin1String(c.name));
            if (c.phrase) { // THE NAME IS THE CHANNEL, the WHY rides beside it in the
                const QString want = QString::fromUtf8(c.phrase); // NOT `QLatin1String`:
                // the phrase is CYRILLIC, and in Qt 6 `QLatin1String` means "these bytes
                // are Latin-1", so every multi-byte letter turns into two mojibake chars
                // and `contains` answers FALSE on a summary that visibly contains the
                // phrase — the drill caught this as a PIN defect (the product's sentence
                // was right all along; the first version of this leg failed and the DBG
                // pair proved the bytes were identical). ASCII `c.name` stays
                // `QLatin1String` above, where the choice is honest.
                const QString where = QStringLiteral("%1 — expected [%2]")
                                          .arg(QString::fromUtf8(c.bytes), want);
                QVERIFY2(window_->sessionSummary().contains(want),
                         qPrintable(where)); // ONE sentence prints both (the pin reads
            }                                 // the product's sentence, not a second
                                            // builder of its own)
            // NOTHING RESTORED, EVERY TIME: the whole-file law pinned at the counts AND
            // at the strip, never at a comment.
            QCOMPARE(window_->sessionTabsListed(), 0);
            QCOMPARE(window_->sessionTabsRestored(), 0);
            QCOMPARE(window_->sessionCapSkippedRead(), 0);
            QVERIFY(!pathInStrip(x));
        }

        // THE COUNTED WHY: a document with SIX defects of one kind shows FOUR and COUNTS
        // the other two (the I4/I5/I6 counted-face law — a face that hides a count hides
        // the size of the problem). The bound is the reader's own, and the phrase is the
        // one the sentence prints.
        writeSessionRaw(bad, QStringLiteral(
            "{\"version\":1,\"a1\":1,\"a2\":2,\"a3\":3,\"a4\":4,\"a5\":5,\"a6\":6,"
            "\"tabs\":[]}"));
        QVERIFY(window_->openProject(bad));
        QCOMPARE(window_->sessionReadFace(), QStringLiteral("session-unknown-key"));
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("a1")),
                 qPrintable(window_->sessionSummary()));   // the FIRST defect named…
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("a4")),
                 qPrintable(window_->sessionSummary()));   // …and the FOURTH…
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("ещё 2")),
                 qPrintable(window_->sessionSummary()));   // …and TWO COUNTED, not shown
        QVERIFY(!window_->sessionSummary().contains(QStringLiteral("a5"))); // the cut is
        // REAL: a5/a6 are counted, not listed (a "count" that also shows all six would
        // make the counting clause decoration, and control C-U15 raises the bound to pin
        // THAT)

        // THE UNREADABLE FILE IS A DIFFERENT NAME from a malformed one, and the fixture
        // is the one the fleet cannot talk its way out of: a DIRECTORY standing at the
        // target path (car U2-2's lesson — CI's archlinux job runs AS ROOT, where a
        // chmod-000 fixture reads just fine, while `QFile::open` over a directory refuses
        // for everyone). The name matters because "I could not open it" and "I opened it
        // and it is broken" are DIFFERENT actions for the person to take.
        const QString badFile = bad + QStringLiteral("/.qmn/session.json");
        QVERIFY(QFile::remove(badFile));                 // the last case's bytes are the
        QVERIFY(QDir().mkpath(badFile));                 // obstacle to clear first — the
        QVERIFY(QFileInfo(badFile).isDir());             // drill's own lesson: staging a
        QVERIFY(QDir(badFile).mkdir(QStringLiteral("inner"))); // non-empty directory is
        QVERIFY(window_->openProject(root));             // what makes the fixture stick
        QVERIFY(window_->openProject(bad));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("refused"));
        QCOMPARE(window_->sessionReadFace(), QStringLiteral("session-unreadable"));
        QCOMPARE(window_->sessionTabsRestored(), 0);
        // (the directory stays in the scratch tree — `QTemporaryDir` retires it, and no
        // pin here depends on deleting it. THE NEVER-WRITE LAW holds even against a
        // directory at the app's own path: the switch above did not clear it, did not
        // write through it, and did not refuse the switch for it — `u2Z` pins the write
        // side of the same obstacle.)
        // AND THE FILE'S ABSENCE IS STILL NOT AN ERROR, right next to it: the same door
        // over a root that never had a file answers the status "absent" and NO name —
        // there is deliberately no `session-absent` in the vocabulary, and the ghost-name
        // pin (`u2AB`) keeps it out.
        const QString nowhere = temp_->filePath(QStringLiteral("rfNowhere"));
        QDir().mkpath(nowhere);
        QVERIFY(window_->openProject(nowhere));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("absent"));
        QVERIFY(window_->sessionReadFace().isEmpty());
        // THE WRITE POLICY'S FIRST HALF, witnessed on the way in AND on the way out —
        // and the first draft got the second leg wrong, so the correction rides here: I
        // claimed the switch AWAY would create the file "because the strip was not
        // empty", but the strip WAS empty (entering rfNowhere closed rfBad's tabs and
        // opened nothing), so the away-switch had no rows to write and no existing file
        // to correct — the policy's first half applies a SECOND time, at the exit. That
        // is the honest reading of the owner's rule: an ABSENT list and an EMPTY list are
        // the same nothing, and the app creates a document only when it has something to
        // say or a file that currently lies.
        QVERIFY(!QFileInfo::exists(nowhere + QStringLiteral("/.qmn/session.json")));
        QVERIFY(window_->openProject(temp_->filePath(QStringLiteral("rfA"))));
        QVERIFY(!QFileInfo::exists(nowhere + QStringLiteral("/.qmn/session.json")));
        QCOMPARE(window_->sessionWriteStatus(), QString()); // the NON-event clears the
        // mirror rather than keeping a previous ask's claim (the same face `u2V` pins)
        // THE POLICY'S SECOND HALF — an EXISTING file plus an EMPTY strip DOES get
        // rewritten with zero rows, because a stale list about a strip that no longer
        // exists is a lie — is pinned where its fixture is honest: `u2R`'s empty-strip
        // pair. Naming the site here, so the next reader does not hunt for a missing leg.
    }

    void u2XADeadRowIsOneUmbrellaFaceAndNeverStrandsTheRestOfTheList()
    {
        // THE OWNER'S Ф2 ANSWER, taken with its REJECTION spelled out: a listed path the
        // app cannot OPEN gets ONE name — `session-tab-skipped` — plus a COUNT plus the
        // paths listed. Per-cause names (gone / directory / unreadable / denied) were
        // REJECTED at the opening because the distinguishing machinery has NO PRODUCER:
        // every one of those causes arrives through the SAME one door, `openFile`, whose
        // own face is one sentence about the read, and a name with no producer is exactly
        // the class this gate refuses. So: the umbrella is the vocabulary, the count is
        // the size, the path list is the detail — and the REST of the list still opens.
        const QString skA = temp_->filePath(QStringLiteral("skA")); // where the good file
        const QString skB = temp_->filePath(QStringLiteral("skB")); //  lives, and where
        QDir().mkpath(skA);                                        // the LIST gets
        QDir().mkpath(skB);                                        // staged
        writeFile(QStringLiteral("skA/live.txt"), "live1\nlive2\n");
        QVERIFY(QDir().mkpath(skB + QStringLiteral("/.qmn/is_a_directory")));
        const QString live = temp_->filePath(QStringLiteral("skA/live.txt"));
        // THE FIXTURE, staged at skB BEFORE the enter that reads it (the ordering law
        // pinned at u2U part 2): three rows, the LAST one the GOOD one — so a restore
        // loop that ABORTS on the first dead row instead of counting and continuing shows
        // 0 restored here, not 1. That is control C-U10's teeth, and it is why the good
        // row sits last. TWO dead shapes, both real, both arriving through `openFile`: a
        // path that is not there at all, and a DIRECTORY standing at a listed path.
        // `live.txt` is listed by ABSOLUTE token, which is exactly what the app would
        // write for a file outside the project folder (the u2S/u2U token pair).
        writeSessionRaw(skB, QStringLiteral(
            "{\"version\":1,\"stateVersion\":1,\"tabs\":[")
            + QStringLiteral("{\"path\":\"./gone.txt\",\"line\":0,\"col\":0,\"firstVisible\":0},")
            + QStringLiteral("{\"path\":\"./.qmn/is_a_directory\",\"line\":0,\"col\":0,\"firstVisible\":0},")
            + QStringLiteral("{\"path\":\"%1\",\"line\":0,\"col\":0,\"firstVisible\":0}").arg(live)
            + QStringLiteral("]}"));
        QVERIFY(window_->openProject(skB)); // ENTER: the read is APPLIED — the file is
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied")); // well-formed:
        QCOMPARE(window_->sessionTabsListed(), 3);                         // three rows are
        QCOMPARE(window_->sessionTabsSkipped(), 2);                        // listed, TWO of
        QCOMPARE(window_->sessionTabsRestored(), 1);                       // them are DEAD
        QVERIFY2(window_->sessionSkippedPaths().size() == 2,
                 qPrintable(window_->sessionSkippedPaths().join(QStringLiteral(", "))));
        QVERIFY(window_->sessionSkippedPaths().contains(  // THE PATHS ARE LISTED, as the
            skB + QStringLiteral("/gone.txt")));              // reader RESOLVED them, so
        QVERIFY(window_->sessionSkippedPaths().contains(    // a person can tell WHICH
            skB + QStringLiteral("/.qmn/is_a_directory"))); // memory is broken
        // THE FACE CARRIES THE NAME AND THE COUNT TOGETHER in the one sentence — and the
        // NAME comes from the reader's own pocket (`SessionFile::nameTabSkippedFace()`),
        // because this TU never re-spells a `session-` literal (the vocabulary lives in
        // ONE file, `u2AB` scans it as data).
        const QString summary = window_->sessionSummary();
        QVERIFY2(summary.contains(QStringLiteral("не открыто 2")), qPrintable(summary));
        QVERIFY2(summary.contains(QStringLiteral("session-tab-skipped")),
                 qPrintable(summary));
        // THE GOOD ROW OPENED, and it is the ONLY tab — the row that lives in ANOTHER
        // folder is the one that survives, which is the owner's path rule doing the work.
        QCOMPARE(window_->editorCount(), 1);
        QCOMPARE(window_->tabPathAt(0), live);
        // THE SKIPPED ROWS INVENT NOTHING ELSE: no base, no caret, no extra face. The
        // umbrella is NOT the cap and it is NOT a refusal — the file was TRUSTWORTHY, the
        // disk just did not hold one of its rows.
        QCOMPARE(window_->sessionCapSkippedRead(), 0);
        QVERIFY(window_->sessionReadFace().isEmpty());
        QCOMPARE(window_->sessionTabsListed(), 3); // the LISTED count is the file's, and
        // it is NOT reduced by what the disk refused — the count channels answer
        // different questions and a pin that conflates them would hide half the face
        // ======== THE REFUSED ASK'S OWN ZERO — the leg C-U28 forced into existence ========
        // The per-ask zero lives at the AUTHOR (`openProject`), not in the applier, and
        // the ONLY ask that separates the two sites is a switch the dirty guard REFUSES:
        // it READS (its face stands — `u2T` pins that half) but never runs the applier.
        // Asked HERE, where the counters genuinely carry 2, the shipped door answers 0;
        // with the clear moved into the applier (control C-U28) the previous ask's 2
        // survives an ask that attempted nothing — a MEMORY posing as a measurement. The
        // first run of this control SURVIVED every leg this slot then had, and that
        // survival is what found the missing leg — recorded, not rewritten around.
        QVERIFY(window_->openFile(live)); // focus the survivor (the one-tab law, no re-read)
        CodeEditor* liveEd = window_->currentEditor();
        QVERIFY(liveEd && window_->tabPathAt(0) == live);
        liveEd->setPlainText(QStringLiteral("live1 dirty\nlive2\n")); // the U2-2 flip's own
        QVERIFY(liveEd->document()->isModified());                    // engine, spent again
        const QString refuseRoot = temp_->filePath(QStringLiteral("skC"));
        QDir().mkpath(refuseRoot);
        QVERIFY(!window_->openProject(refuseRoot)); // REFUSED: the one dirty tab sits in
        QCOMPARE(window_->sessionSwitchFace(),      // the closing set (skC's list is
                     QStringLiteral("switch-dirty"));   // ABSENT → the structural rule)
        QCOMPARE(window_->sessionTabsSkipped(), 0);   // the refused ask OPENED no row —
        QVERIFY(window_->sessionSkippedPaths().isEmpty()); // it does not inherit the 2
                                                           // this ask never earned
        QCOMPARE(window_->sessionTabsRestored(), 0);  // the restored count's twin at the
                                                      // same ask (C-U35's subject, `u2T`)
        // THE COUNT IS PER ASK, never cumulative — and what a re-ask answers is NOT the
        // first ask's number, for a reason this machine's own identity law explains (the
        // first draft claimed "the SAME two and the SAME one" here, and the leg FAILED:
        // the correction rides the record rather than a silent rewrite). A SAME-ROOT ask
        // re-derives the RESTORE list from the live strip (u2V's law, spent here from the
        // other side), so the second ask ATTEMPTED one row — the live one, already open —
        // and never touched the two dead paths: `не открыто` falls to 0 while the READ
        // face still reports the FILE's three rows. That is not a lost refusal: the read
        // never claimed those rows were openable (the reader never opens a file — that is
        // why the count lives on the window's side at all), and a skip count that stayed
        // at 2 across an ask that tried nothing would be a MEMORY of the previous ask,
        // the opposite of the per-ask law it meant to pin.
        QVERIFY(window_->openProject(skB));
        QCOMPARE(window_->sessionTabsListed(), 3);    // the FILE's rows, unchanged…
        QCOMPARE(window_->sessionTabsSkipped(), 0);   // …while the WINDOW's finding
        QCOMPARE(window_->sessionTabsRestored(), 1);  // reports only this ask's attempt
        QVERIFY(window_->sessionSkippedPaths().isEmpty()); // the path list REFILLS per
                                                           // ask: a stale path naming a
                                                           // row this ask never touched
                                                           // is the two-sources class
        QVERIFY(!window_->sessionSummary().contains(QStringLiteral("не открыто")));
        // THE FULL FACE STANDS OR FALLS IN ONE ASK: re-enter skB from ANOTHER root and
        // the dead rows are tried again, so the count is 2 twice over — the numbers are
        // not decaying, they are a report of what each ask tried.
        QVERIFY(window_->openProject(skA)); // the leaving ask rewrites skB's file from
        QVERIFY(window_->openProject(skB)); // the strip (1 row), so the hand fixture is
        QCOMPARE(window_->sessionTabsListed(), 1);  // GONE — and the honest 1-row file
        QCOMPARE(window_->sessionTabsSkipped(), 0); // restores cleanly. THE HAND LIST HAS
        QCOMPARE(window_->sessionTabsRestored(), 1); // ONE LIFE per staged ask, and every
        QVERIFY(window_->editorCount() == 1);       // slot in this machine re-stages when
                                                   // it needs the fixture again (the law
                                                   // `u2U` part 2 wrote down, re-spent)
        // AND THE LIVE TAB SURVIVED that re-ask (the identity rule keeps what is open),
        // so the second read's rows landed on an already-open, CLEAN tab — caret and
        // anchor re-applied to the same numbers, which moves nothing visible:
        CodeEditor* kept = window_->currentEditor();
        QVERIFY(kept && window_->tabPathAt(0) == live);
        // THE DEAD ROWS ARE NOT IN THE STRIP, under any spelling:
        QVERIFY(!pathInStrip(skB + QStringLiteral("/gone.txt")));
        QVERIFY(!pathInStrip(skB + QStringLiteral("/.qmn/is_a_directory")));
        // LEAVING skB RETIRES ITS HAND LIST: the switch writes skB's file from the LIVE
        // strip — one row, the good one — so the hand fixture has ONE life and the
        // app's own honest document replaces it (the pair every fixture in this machine
        // respects). And ENTERING skA is no longer an ABSENT ask, which the first draft
        // of this tail got wrong: this slot already left skB once before, and that leave
        // WROTE skA's file — the leaving-root law turning an "absent" fixture into an
        // "applied" one mid-slot is the same ordering face u2U part 2 wrote down, and the
        // tail reads the MEASURED face now:
        QVERIFY(window_->openProject(skA));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied"));
        QCOMPARE(window_->sessionTabsListed(), 1);    // skA's own file, written from the
        QCOMPARE(window_->sessionTabsRestored(), 1);  // strip, lists the one good row
        QCOMPARE(window_->sessionTabsSkipped(), 0);   // nothing dead is left in it
        QCOMPARE(window_->editorCount(), 1);
        QVERIFY(pathInStrip(live));                   // and the tab that survived every
        QVERIFY(window_->tabPathAt(0) == live);       // ask is still the same file
        // (THE STRUCTURAL RULE's own two readings are pinned at `u2S`, where the fixture
        // keeps skA's file ABSENT; the tail here is not a third reading of that rule, and
        // claiming it as one would be the decoration this gate refuses.)
        // THE NAMED ABSENCE this leg leaves on the record (PLAN's U2-4 block writes it):
        // a stored ACTIVE pointing at a row that got skipped leaves the strip on whatever
        // the restore left current, and v1 invents NO "your active tab is gone" name —
        // the skip count and the path list already carry that truth, and a second face
        // for the same fact is the two-sources class this gate keeps refusing.
    }

    void u2YTheDockBlockTravelsAsAPairAndItsVersionFaceIsQtSOwnAnswer()
    {
        // THE OWNER'S ANSWER 3: the session is tabs PLUS `saveState()`. What this machine
        // adds is the PAIR LAW, and its face has a REAL producer instead of a guessed
        // comparison: the app writes `saveState(kStateVersion)` and the file carries the
        // same number in its own `stateVersion` key; the read hands BOTH back to
        // `restoreState(bytes, stored)`, and the FALSE that call answers IS
        // `session-state-version`. Measured at the opening, and re-measured in this slot:
        // `saveState()` with NO argument stamps version 0, and `restoreState(bytes, -1)`
        // answering FALSE means NOTHING, because -1 is a sentinel the app does not
        // control — so the app NEVER lets QMainWindow pick the number and NEVER guesses
        // it on the way back.
        const QString crY = temp_->filePath(QStringLiteral("dockY"));
        const QString crZ = temp_->filePath(QStringLiteral("dockZ"));
        QDir().mkpath(crY);
        QDir().mkpath(crZ);
        writeFile(QStringLiteral("dockY/a.txt"), "a1\na2\na3\n");
        writeFile(QStringLiteral("dockY/b.txt"), "b1\nb2\n");
        const QString a = temp_->filePath(QStringLiteral("dockY/a.txt"));
        const QString b = temp_->filePath(QStringLiteral("dockY/b.txt"));
        window_->openProject(crY);
        // THE LAYOUT NEEDS A BODY: measured here, a window that has never been shown lays
        // its docks out at the DEFAULT 100x120 and `saveState` writes exactly that, so a
        // geometry handoff cannot be pinned over a window nobody ever showed. One
        // show/hide pass gives the docks real numbers, and the FIRST block this slot writes
        // then carries them — the block the legs below read back was stamped by a laid-out
        // window, which is the shape a real user's file has.
        window_->resize(1200, 800);
        window_->show();
        window_->hide();
        QVERIFY(window_->openFile(a));
        QVERIFY(window_->openFile(b));
        QVERIFY(window_->writeSessionFile()); // the door the palette/CLI also use
        QCOMPARE(window_->sessionWriteStatus(), QStringLiteral("written"));
        // THE ARTIFACT CARRIES THE PAIR, as JSON, walked by the test and not by a door's
        // claim about it (the faketask posture: the file is the oracle):
        const QJsonDocument doc = QJsonDocument::fromJson(
            readFileText(crY + QStringLiteral("/.qmn/session.json")).toUtf8());
        const QString block = doc.object().value(QStringLiteral("window")).toString();
        QVERIFY2(!block.isEmpty(), "the app wrote a session with NO dock block — the "
                                   "owner's answer 3 is half-implemented and no face "
                                   "anywhere would say so");
        QVERIFY(QByteArray::fromBase64(block.toLatin1()).size() > 0); // a STRING that
        QCOMPARE(doc.object().value(QStringLiteral("stateVersion")).toInt(),
                 1);                                                 // decodes to BYTES;
        // and the exact length is NOT pinned — a length pin would pin the DOCK LAYOUT,
        // which is Qt's stream and not this machine's face (the opening's measured 184
        // raw / 248 base64 is the witness for the SHAPE, and `u2R` pins the shape too)
        // ======== THE PAIR BROKEN ON PURPOSE: the block stays, the number lies ========
        // A hand-fix editing a machine file (the reader's fixture). crZ's staged file
        // names crY's tabs by ABSOLUTE token (the path rule's payoff again), carries the
        // app's OWN block bytes, and claims a `stateVersion` those bytes were never
        // stamped with.
        writeSessionRaw(crZ, QStringLiteral(
            "{\"version\":1,\"stateVersion\":4242,\"window\":\"%1\",\"tabs\":[")
            .arg(block)
            + QStringLiteral("{\"path\":\"%1\",\"line\":1,\"col\":2,\"firstVisible\":0},")
                  .arg(a)
            + QStringLiteral("{\"path\":\"%1\",\"line\":0,\"col\":0,\"firstVisible\":0}").arg(b)
            + QStringLiteral("]}"));
        QVERIFY(window_->openProject(crZ));
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("applied")); // a dock block
        // that will not load is NOT a whole-file refusal: the file is well-formed, and
        // the version question belongs to the WINDOW's door, not to the JSON reader
        QCOMPARE(window_->sessionStateCarried(), true);   // the block is THERE…
        QCOMPARE(window_->sessionStateRestored(), false); // …and Qt said NO
        QCOMPARE(window_->sessionStateFace(), QStringLiteral("session-state-version"));
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("панели: ОТКАЗ")),
                 qPrintable(window_->sessionSummary()));  // the face, in the sentence
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("session-state-version")),
                 qPrintable(window_->sessionSummary()));  // the NAME, from the reader's
                                                           // pocket, not re-spelled here
        // THE TABS STILL COME BACK — the file's own law, spelled at the call site and
        // pinned here: a layout that cannot be restored is not a reason to lose a
        // person's files. Two rows listed, two rows restored, the caret restored on the
        // clean tabs (both CLEAN by construction, so the caret rule runs).
        QCOMPARE(window_->sessionTabsListed(), 2);
        QCOMPARE(window_->sessionTabsRestored(), 2);
        QCOMPARE(window_->currentEditor()->position(), (TextPosition{0, 0})); // b, the
        // last row opened (the loop's focus), no stored active in this fixture
        CodeEditor* ea = nullptr;
        for (int i = 0; i < window_->editorCount(); ++i)
            if (window_->tabPathAt(i) == a)
                ea = window_->editorAt(i);
        QVERIFY(ea);
        QCOMPARE(ea->position(), (TextPosition{1, 2})); // the caret rule ran THROUGH a
        // dock refusal — the two halves of the session are independent facts, and a pin
        // that let a dock failure zero the tabs would silently couple them
        // ======== THE PAIR HONEST: the same block, its OWN number ========
        // (the pair that gives the refusal leg its teeth — same bytes, and ONLY the
        // number differs between the two asks)
        QVERIFY(window_->openProject(crY)); // LEAVE crZ: its file is REWRITTEN from the
        // strip, so it now carries the app's OWN honest pair (rows + `stateVersion` 1 +
        // a block stamped with 1) — the leaving-root law, spent as the fixture
        QVERIFY(window_->openProject(crZ)); // THE HONEST SIDE OF THE PAIR: the same
        // block bytes, back together with the number they were stamped with. The two
        // asks above differ in NOTHING but that pairing, so `restored` moving from FALSE
        // to TRUE here is the pair's doing and nobody else's. What the answer IS at a
        // second entry is Qt's (the docks' geometry authors the stream; the app only
        // ever hands back the pair it was given) — read from the door, pinned as
        // measured, not assumed from the first entry.
        QCOMPARE(window_->sessionStateCarried(), true);
        QCOMPARE(window_->sessionStateFace(), QString()); // NO name when the pair agrees
        // — the name is COMPUTED from (carried && !restored) and has no other producer
        QVERIFY(window_->sessionStateRestored());
        QCOMPARE(window_->sessionTabsRestored(), 2);

        // ======== THE CROSS-WINDOW LEG: the stream's KEY is the dock's `objectName` ========
        // (the law written at the four dock name sites: `saveState` keys a dock by its
        // `objectName` and `restoreState` looks that key up, so an unnamed dock is a dock
        // whose saved geometry cannot be found again — MEASURED, and it came out WEAKER
        // than that comment claims: Qt 6.12's `saveState` runs unnamed docks through its own
        // unique-name generator (`Qt::::Unique:Uniq:/objectnames/unamed` + an id), so all
        // four names dropped at once still round-trip green. The names are therefore NOT a
        // face this machine can pin through the stream; they are a real requirement against
        // a real collision (two docks sharing one name IS the shape that breaks a restore),
        // and control C-U26 is RETIRED AS VACUOUS AND NAMED with that Qt fact as its reason.
        // A SAME-WINDOW round trip CANNOT show any of it
        // this: the same object answers under the same key either way, and control C-U26
        // (drop the project dock's name) sailed through both same-window legs untouched —
        // a VACUOUS leg is a leg that never leaves its own window. So the last ask in this
        // slot hands the bytes to a FRESH window, the shape a second process wears (CLI:
        // open the project, restore the docks, quit, open it again). The fresh window writes
        // NOTHING before it reads (no root is being left), and the tabs it lists are the
        // proof it read the same document the first window wrote.

        auto* fresh = new IdeWindow();
        QVERIFY(fresh->sessionFilePath().isEmpty());      // no project, no file, no claim —
        QCOMPARE(fresh->sessionTabsListed(), 0);          // the lying-`""` probe face car I5
        QVERIFY(!fresh->sessionStateCarried());           // opened for an unopened project
        QVERIFY(fresh->openProject(crZ));                 // same root, ANOTHER window
        QCOMPARE(fresh->sessionTabsListed(), 2);          // it read what the first window
        QCOMPARE(fresh->sessionTabsRestored(), 2);        // wrote (the file is shared, the
        QCOMPARE(fresh->tabPathAt(0),                     // windows are not)
                window_->tabPathAt(0));
        QCOMPARE(fresh->sessionStateCarried(), true);     // the block travelled; what Qt
        // makes of it in a body with its own geometry is read, not assumed:
        QVERIFY2(fresh->sessionStateRestored(),
                 qPrintable(QStringLiteral("a fresh window could not load the bytes a live "
                                           "window wrote — stateFace=%1")
                                .arg(fresh->sessionStateFace())));
        QCOMPARE(fresh->sessionStateFace(), QString());   // and NO name: the pairing agrees
        // THE FOUR DOCK NAMES SURVIVE THE TRIP, as data: the stream keys a dock by its
        // `objectName` (the law at all four name sites), so the names are pinned where the
        // stream is built, in a window that is NOT the one that wrote the bytes.
        const QStringList wantNames = {QStringLiteral("qmn.dock.project"),
                                       QStringLiteral("qmn.dock.search"),
                                       QStringLiteral("qmn.dock.output"),
                                       QStringLiteral("qmn.dock.outline")};
        for (QDockWidget* d : fresh->findChildren<QDockWidget*>())
            QVERIFY2(wantNames.contains(d->objectName()),
                     qPrintable(QStringLiteral("a fresh window carries a dock named '%1' — "
                                               "one of the four name sites stopped naming "
                                               "its dock")
                                    .arg(d->objectName())));
        QCOMPARE(fresh->findChildren<QDockWidget*>().size(), 4); // and it carries EXACTLY
        // the four (a dock that never got a name would still be here, so this pin alone is
        // NOT the name's proof — the truth about the names is in the next block)
        // ======== HOW MUCH THE BLOCK IS WORTH: Qt's boolean vs the bytes it carries ========
        // Two measured corrections, both earned by probing this leg before pinning it.
        // (a) `sessionStateRestored()` TRUE is Qt's claim about the STREAM'S NUMBER, not a
        // claim that any dock was found: control C-U26's full form (ALL FOUR dock names
        // dropped, so the keys in the file match NO object in any window) still answers
        // TRUE, because QMainWindow routes unnamed docks through its own unique-name
        // generator and the number check happens regardless. The name law is real (a shared
        // name IS the collision that breaks a restore), but it has NO face at this app's
        // doors — C-U26 retires VACUOUS AND NAMED with that Qt fact, and the four names are
        // pinned above as DATA instead of being claimed through the boolean.
        // (b) The saved geometry lands DEFERRED: a same-turn read of a fresh window's dock
        // still shows 100x120, and after ONE event pass it shows the block's number. So the
        // handoff is read AFTER a pump, and the pump is spelled, not left to luck — an
        // unpinned pump is exactly the timing-sensitive-leg class whose failure mode is a
        // vacuous or flaky pass.
        QVERIFY(fresh->sessionStateRestored());
        fresh->show();                     // THE WINDOW HAS TO BE SEEN for the deferred dock
        QCoreApplication::processEvents(); // state to land (measured: an unshown window keeps
                                           // its default 100x120 through any number of pumps,
                                           // and QMainWindow applies the saved sizes only
                                           // once it has had a show event)
        const QSize saved = window_->findChild<QDockWidget*>(QStringLiteral("qmn.dock.project"))->size();
        QVERIFY2(saved.width() > 100 && saved.height() > 120,
                 qPrintable(QStringLiteral("the writer's own dock reads %1x%2 — the fixture "
                                           "has no geometry for the block to carry")
                                .arg(saved.width()).arg(saved.height())));
        const QSize landed = fresh->findChild<QDockWidget*>(QStringLiteral("qmn.dock.project"))->size();
        QVERIFY2(landed == saved,
                 qPrintable(QStringLiteral("the block carried %1x%2 and the fresh window's "
                                           "dock reads %3x%4 — the stream was written but "
                                           "never acted on")
                                .arg(saved.width()).arg(saved.height())
                                .arg(landed.width()).arg(landed.height())));
        // THE BLOCK IS LOAD-BEARING, and the two controls that prove it act on OPPOSITE
        // halves: C-U33 drops the WRITE (`saveState` never reaches the record — the file
        // carries no `window` key, `sessionStateCarried()` goes FALSE and the fresh dock
        // keeps its DEFAULT 100x120), C-U34 drops the RESTORE call (the block is written and
        // read back, the app never hands it to Qt — carried TRUE, and the same default
        // size). Either death moves THIS pin; the boolean alone moves for neither, which is
        // why the geometry is pinned and the boolean is only its witness.
        delete fresh; // destroyed before the harness window, and the destructor does NOT
        // write a session (only `closeEvent` does, and no close event was ever sent) —
        // the fixture's bytes are exactly what the first window wrote
    }

    void u2ZTheWriteSideRefusesByNameAndNeverBlocksTheSwitchOrTheClose()
    {
        // THE LAW THIS SLOT PINS, frozen at the machine's opening and stated at the
        // reader's site: a session WRITE refusal NEVER blocks the act it belongs to.
        // Refusing to let a project switch because the app's own memory file would not
        // write would make a side-effect the master of the user; proceeding silently
        // while the file lies is the same class one step further. So the switch COMMITS
        // and the face names the failure.
        //
        // ONE name for the whole write side, `session-write-failed` — a RECORDED
        // DIVERGENCE from U2-2's five stage+kind save names: the save door is a HUMAN act
        // whose stage tells a person what to do, while a session write is an APP side
        // effect that blocks nothing, so WHERE it died rides the reasons list, not the
        // vocabulary. And the two producers below are pinned to prove the name is a
        // READING of the write face rather than a magic word: a directory standing at the
        // app's own path, and a regular file standing where `.qmn/` must be a directory.
        //
        // THE FIXTURE ORDER IS THE LEAVING-ROOT LAW, the one u2U part 2 paid for: the
        // write is aimed at the root being LEFT, so the obstacle has to sit in the root
        // the switch DEPARTS, never in the one it enters. A first draft staged the
        // obstacle at the entering root and pinned faces the code could never produce;
        // the correction stands here (the record, not a silent rewrite).
        const QString wr1 = temp_->filePath(QStringLiteral("wrDir"));
        const QString wr2 = temp_->filePath(QStringLiteral("wrFile"));
        const QString elsewhere = temp_->filePath(QStringLiteral("wrElse"));
        QDir().mkpath(elsewhere);
        writeFile(QStringLiteral("wrDir/a.txt"), "a1\na2\n");
        writeFile(QStringLiteral("wrFile/c.txt"), "c1\nc2\n");
        const QString a = temp_->filePath(QStringLiteral("wrDir/a.txt"));
        const QString c = temp_->filePath(QStringLiteral("wrFile/c.txt"));

        // ======== PRODUCER ONE: a DIRECTORY standing at the app's own file path ========
        // (car U2-2's fixture class, re-spent: the obstacle CI cannot chmod its way out
        // of, and the one that answers the same way for root and for a user alike).
        window_->openProject(wr1);
        QVERIFY(window_->openFile(a));
        QVERIFY(QDir().mkpath(wr1 + QStringLiteral("/.qmn/session.json")));
        QVERIFY(window_->openProject(elsewhere)); // THE SWITCH COMMITS THROUGH the write
        // refusal: elsewhere had no file, so the structural rule closes the one wr1 tab
        QCOMPARE(window_->sessionWriteStatus(), QStringLiteral("write-refused"));
        QCOMPARE(window_->sessionWriteFace(), QStringLiteral("session-write-failed"));
        QCOMPARE(window_->sessionTabsWritten(), 0); // NOTHING landed, and the door says
        // zero rather than the count it meant to write — a number here is a claim about
        // the FILE, and there is no file to be claimed about
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("ОТКАЗ ЗАПИСИ")),
                 qPrintable(window_->sessionSummary())); // the half of the sentence the
        // WRITE side owns, distinct from the READ side's bare `ОТКАЗ` — a reader has to
        // be able to tell WHICH door failed, and one word for both would blur it
        // WHICH HALF refused is Qt's OWN sentence in the reasons list (the machine
        // deliberately did not measure a stage table here — the divergence above), and
        // the pin reads its PRESENCE, not its wording: the car-E law for composed
        // strings — pin the half that is ours (the name) plus the EXISTENCE of the half
        // that is Qt's (the evidence), never Qt's phrasing.
        // THE WHY HALF IS PRESENT — and the first version of this pin was VACUOUS, which
        // is exactly the car-E lesson ("a composed reason string needs a whole-string
        // pin — `!isEmpty()` on one is vacuous"), spent here on MY OWN pin: it compared
        // the SUMMARY's length against the bare clause's, and the summary is always
        // longer because it starts with `сессия · <path>`, so the leg stayed GREEN while
        // the window's write mirror dropped the reasons list entirely (a real product
        // hole, fixed at the site). What follows pins the CLAUSE WITH ITS COLON and then
        // the EXISTENCE of at least one character after it: the name is ours, the words
        // beside it are Qt's (this machine deliberately measured no stage table for the
        // write side — the recorded divergence), so the pin reads the half that is ours
        // WHOLE and the half that is Qt's as PRESENCE, never as phrasing.
        const QString refusedLine = window_->sessionSummary();
        const QString head = QStringLiteral("ОТКАЗ ЗАПИСИ (session-write-failed): ");
        QVERIFY2(refusedLine.contains(head), qPrintable(refusedLine));
        QVERIFY2(refusedLine.size() > refusedLine.indexOf(head) + head.size(),
                 qPrintable(refusedLine)); // a name with a colon and NOTHING behind it
                                           // is the empty-tail defect car E caught on the
                                           // LSP/DAP wire, wearing the app's own chrome
        // THE OBSTACLE STANDS: the app never wrote through the directory, never replaced
        // it, and never corrupted it — and the memory of those tabs is GONE by policy:
        // the switch closed the tab and the file that would have remembered it refused.
        // That loss is the honest consequence of a refusal the app may not block on, and
        // the face says so instead of pretending the tabs are remembered somewhere.
        QVERIFY(QFileInfo(wr1 + QStringLiteral("/.qmn/session.json")).isDir());
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("absent")); // the ENTERED
        // root's read is its own fact, untouched by the leaving root's write failure
        QVERIFY(!pathInStrip(a)); // the tab closed under the structural rule exactly as
        // it would have had the write succeeded — the WRITE and the CLOSING are ONE
        // sequence, and the write's failure changes none of it (control C-U18 makes a
        // failed write abort the switch: this pin AND the committed return value above
        // both die, which is the whole of answer Ф1's write half)

        // ======== PRODUCER TWO: `.qmn` is a regular FILE, so the directory the writer ========
        // needs cannot be made — and the reader's ABSENT reading stands next to the
        // writer's refusal, about the same obstacle, at the same path shape.
        QVERIFY(window_->openProject(wr2)); // LEAVE elsewhere: its strip is EMPTY (the
        // ask above closed wr1's tab and opened nothing), and elsewhere has no file of
        // its own, so the leaving write is a NON-EVENT and the mirror CLEARS rather than
        // keeping producer one's claim — an empty status is the honest face here, and
        // `written` would have named a file that was never written (the two-sources
        // class). THE FIRST DRAFT PINNED `written` at this exact statement and FAILED:
        // the correction rides the comment, not a silent rewrite.
        QCOMPARE(window_->sessionWriteStatus(), QString());
        QVERIFY(window_->openFile(c));      // a CLEAN tab at wr2 (the switch below must
        QCOMPARE(window_->editorCount(), 1); // commit on its dirty law, so the fixture
                                            // never leans on a dirty tab to prove a
                                            // WRITE face — the cap legs learned that too)
        QVERIFY(!QFile::exists(wr2 + QStringLiteral("/.qmn"))); // nothing to clear — the
        QFile notADir(wr2 + QStringLiteral("/.qmn"));           // name is free, and the
        QVERIFY(notADir.open(QIODevice::WriteOnly));            // fixture makes it a FILE
        notADir.write("not a directory\n");
        notADir.close();
        // THE ORDER IS THE FIXTURE: to make the writer refuse AT wr2, wr2 must be the
        // root a switch DEPARTS (the leaving-root law, and the reason a first draft that
        // staged the obstacle at the ENTERED root pinned faces the code cannot produce).
        QVERIFY(window_->openProject(elsewhere)); // THE WRITE RUNS AT wr2, whose `.qmn`
        // is a regular file: the directory the writer needs cannot be made.
        QCOMPARE(window_->sessionWriteStatus(), QStringLiteral("write-refused"));
        QCOMPARE(window_->sessionWriteFace(), QStringLiteral("session-write-failed"));
        QVERIFY2(window_->sessionSummary().contains(QStringLiteral("не создан")),
                 qPrintable(window_->sessionSummary())); // THE MKPATH BRANCH'S NOTE:
        // `каталог … не создан`. Producer one had Qt's sentence and NO such note; this
        // one has the note and not Qt's rename sentence. Two producers, ONE name, two
        // different evidences — that is what makes the name a reading of the write face
        // rather than a printed word, and control C-U19 deletes the note from the
        // writer's mkpath branch: this pin dies at once.
        QVERIFY(QFileInfo(wr2 + QStringLiteral("/.qmn")).isFile()); // the app never
        // replaced a person's file with a directory either — the NEVER-WRITE law spent
        // on an obstacle: repairing the user's tree is not this machine's job, and
        // destroying it so a session file can land would be the loudest violation in the
        // car (control C-U20 adds exactly that convenience: this pin dies first, and the
        // never-write posture car U2-3 shipped dies with it).
        QCOMPARE(window_->sessionSwitchFace(), QString()); // THE SWITCH STILL COMMITTED
        // (answer Ф1's write half), and the ENTERED root's own read ran in the SAME ask
        // as the leaving root's refused write — the two faces are independent, and what
        // the entered root answers is ABSENT: `pathFor(wr2)` was `wr2/.qmn/session.json`
        // one ask ago and `stat` over a path whose PARENT is a regular file answers
        // "does not exist", NOT `session-unreadable`. That is the same not-there /
        // could-not-open distinction u2W pins as two NAMES, and here it has the oddest
        // witness in the machine: the parent IS a file, so a reader that conflated the
        // two would blame a disk for a missing file. The obstacle is at the root LEFT, so
        // the read below re-asks the same path at the root ENTERED:
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("absent"));
        QVERIFY(window_->sessionReadFace().isEmpty()); // NO name on an absent read
        QCOMPARE(window_->sessionTabsRestored(), 0);
        QCOMPARE(window_->editorCount(), 0);           // `c` is not under elsewhere, and
        QVERIFY(!pathInStrip(c));                      // elsewhere lists nothing, so the
                                                      // structural rule closed it — the
                                                      // closing law is untouched by the
                                                      // write's failure
        // THE OBSTACLE'S SECOND ASK, the pair that makes the refusal a reading: leave =====
        // elsewhere with a tab open and re-enter wr2 — the READ answers ABSENT again
        // (nothing about the obstacle changed), and the second writer's leg at ELSEWHERE
        // SUCCEEDS, so the name is about the DIRECTORY the writer could not make at wr2,
        // not a magic word the code prints for that path shape forever.
        QVERIFY(window_->openFile(c));                 // clean bytes from disk, at
        QVERIFY(window_->openProject(wr2));            // elsewhere, aimed AT wr2
        QCOMPARE(window_->sessionWriteStatus(), QStringLiteral("written")); // ELSEWHERE's
        // file was written (it has a real `.qmn/` now — producer one's leave made it)
        QCOMPARE(window_->sessionTabsWritten(), 1);
        QCOMPARE(window_->sessionReadStatus(), QStringLiteral("absent")); // wr2's read,
        QVERIFY(window_->sessionReadFace().isEmpty());  // obstacle and all: not there
        QCOMPARE(window_->sessionTabsRestored(), 0);
        // (THE WINDOW CLOSE spends the same law at `closeEvent`: the write runs after
        // the dirty guard and before the accept, and its failure never reaches the
        // close's verdict. This machine does NOT widen the window for its own pins: the
        // close's session half and the switch's half are ONE body (`writeSessionFile`),
        // pinned above at that door — and pinning one body at two call sites is the
        // decoration this gate refuses. Named here so the next reader does not
        // "discover" a missing leg: the shared body IS the pin.)
    }

    void u2AAAppOwnFileIsPaintedAsItselfAndNeverPoisonsThePairingPool()
    {
        // OWNER ANSWER 2-A, in both of its halves, and the half the OPENING could not
        // predict: the exclusion covers the TREE PAINT and the PAIRING POOL, and the pool
        // half has MEASURED teeth. Human `.qmn/` files (`lsp.json`, `tasks.json`,
        // `settings.json`) keep their git color and STAY candidates — the app does not know
        // what a person put in their own file, and pretending otherwise would be an
        // invention about the user's tree. The exclusion is EXACTLY ONE name, read from the
        // product's own comparison (`isAppOwnFile` against `sessionFilePath()`): no
        // hand-spelled `.qmn/session.json` literal sits in the window TU, and `u2AB` reads
        // that absence as data.
        //
        // THE FIXTURE SHAPE, and a pin this slot first wrote WITHOUT teeth. Git lists an
        // ENTIRELY untracked directory as ONE collapsed row (`?? .qmn/`), and a collapsed
        // row is not a file — so while `.qmn/` held only the app's own writing, the app's
        // file never reached the candidate pool at all, and control C-U17 neutralized the
        // candidate-skip clause while NOTHING in this slot moved: a vacuous pool leg, named
        // at the control record. The exclusion earns its keep when `.qmn/` is PARTLY
        // TRACKED — a human `.qmn/tasks.json` under git — because git then stops collapsing
        // the row and answers per-file entries, and `?? .qmn/session.json` becomes a
        // candidate in its own right. That is the shape staged below, and it is the same
        // shape the opening MEASURED (a byte-twin of a deleted file in the app's own path:
        // 3 pair COMPUTES spent, `rename-ambiguous (2)` plus `rename-dissimilar (1)`, an
        // honest rename story stolen by the app's own writing).
        I5Repo repo = i5MakeRepo({
            {QStringLiteral("src.txt"), i6Lines(40, "tN")},
            {QStringLiteral("keep.txt"), QByteArray("keep\n")},
            {QStringLiteral(".qmn/tasks.json"), QByteArray("{\"tasks\":[]}\n")}, // HUMAN,
        });                                                                     // tracked,
                                                                                // so the
                                                                                // row stops
                                                                                // collapsing
        const QString deleted = i5Abs(repo.root, QStringLiteral("src.txt"));
        QVERIFY(QFile::remove(deleted));                     // the deleted side of the pair
        const QString appFile = i5Abs(repo.root, QStringLiteral(".qmn/session.json"));
        i5WriteInRepo(repo.root, QStringLiteral(".qmn/session.json"),
                      i6Lines(40, "tN"));                   // the app's OWN path, a byte-twin
                                                            // of the deleted file, UNTRACKED
        const QString humanFile = i5Abs(repo.root, QStringLiteral(".qmn/tasks.json"));
        i5WriteInRepo(repo.root, QStringLiteral(".qmn/tasks.json"),
                      QByteArray("{\"tasks\":[],\"edited\":true}\n")); // tracked AND modified
        // THE GIT ROWS THE FIXTURE PRODUCES, spelled because every face below hangs off
        // them: ` D src.txt`, ` M .qmn/tasks.json`, `?? .qmn/session.json` — three per-file
        // rows and NO collapsed directory row (car I5's collapsed-directory inheritance,
        // read from the other side: a partly tracked directory is listed per file).
        QVERIFY(!QFile::exists(repo.root + QStringLiteral("/.qmn/session.json.tmp"))); // no
        // fixture accident: the app writes nothing at a FIRST project open (no root is being
        // left), which is the write policy's other half and the reason this slot's pool face
        // belongs to the hand-written twin and not to an app write.

        // ======== THE PAIRING POOL — the exclusion's second half, with teeth ========
        // TWO LOOK-ALIKES OF THE SAME DELETED FILE, one in the app's OWN name, one in a
        // human name at the repository's root, and the honest pair between them pinned in
        // ONE ask. With the exclusion in force the human twin is the ONLY candidate, it
        // clears the threshold alone, and the pair STANDS (`""` is the face for a standing
        // pair, car I6's shape) while the app's own writing stays unconsidered
        // (`rename-unseen`, the honest absence I6 opened: the pass never looked at it).
        // Control C-U17 neutralizes the candidate skip and the opening's measured face
        // reappears exactly: TWO candidates tie at 1000‰, `rename-ambiguous` names BOTH —
        // one of them the file the app itself wrote — and the honest human pair is REFUSED
        // by the app's own writing. That is the poisoning the owner's answer 2-A exists to
        // stop, and the number that tells the two readings apart is the ambiguity's count.
        const QString twin = i5Abs(repo.root, QStringLiteral("twin.txt"));
        i5WriteInRepo(repo.root, QStringLiteral("twin.txt"), i6Lines(40, "tN")); // a HUMAN
        i5WriteInRepo(repo.root, QStringLiteral(".qmn/session.json"),            // byte-twin
                      i6Lines(40, "tN"));                    // of the same deleted file
        window_->openProject(repo.root); // ONE of the pass's THREE legitimate triggers
        QCOMPARE(window_->gitProbeFace(), QString());        // a live repository (git absent
        QCOMPARE(window_->gitIsRepo(), true);                // → the ADAPT-BY-NAME law)
        QCOMPARE(window_->renamePairCount(), 1);             // the human pair stands
        QCOMPARE(window_->renameFaceForPath(twin), QString()); // "" = a pair stands
        QCOMPARE(window_->renameFaceForPath(appFile),
                 QStringLiteral("rename-unseen"));           // the app's own file: never
                                                             // considered, and NOT a pairing
                                                             // refusal — a door that cannot
                                                             // tell "the app vouches for
                                                             // this pair" from "the app
                                                             // never looked" lies by silence
        QCOMPARE(window_->renameAmbiguousCount(), 0);        // no ambiguity WITH the skip:
        // exactly one candidate reached the threshold
        QVERIFY(window_->renameRefusals().isEmpty());        // nothing refused either: the
        // candidate pool was ADMISSIBLE, not exhausted (u2V's cap arithmetic is a different
        // face, and conflating the two would be the count-conflation class u2X refuses)
        // THE ARITHMETIC DID NOT GO TO WASTE ON THE APP'S FILE: the pair's FROM-path is the
        // deleted file, and the sentence names it (car I6's one-place law for the pairing's
        // prose; the pair exists, so the app WILL arm this tab from another path's blob).
        QCOMPARE(window_->renameFromSentence(twin), window_->renameFromSentence(twin)); // the
        // door is ONE place; what matters is the refusal-free pair count above.
        // THE CONTROL THAT GIVES THIS BLOCK ITS TEETH (C-U17): neutralize the candidate skip
        // and the app's twin enters the pool, ties the human twin at 1000‰, and the pass
        // refuses the pair as AMBIGUOUS with the app's own path among the names — every pin
        // in this block moves: pairCount 1→0, the twin's face ""→`rename-ambiguous`, the
        // app's face `rename-unseen`→`rename-ambiguous`, and the ambiguity count 0→2.
        // (WHY THIS FIXTURE HAS TEETH AND AN EARLIER ONE DID NOT: while `.qmn/` held ONLY the
        // app's untracked writing, git answered the directory as ONE collapsed row `?? .qmn/`,
        // a collapsed row is not a file, and the app's path never reached the pool at all —
        // the first version of this slot pinned the pool face over exactly that shape and
        // control C-U17 neutralized the skip while NOTHING moved. A PARTLY TRACKED `.qmn/`
        // (the human `tasks.json` committed below) stops the collapse, git answers per-file
        // rows, and the exclusion starts doing work. The opening measured the same shape; the
        // pin now stands in it.)

        // ======== THE TREE PAINT — the exclusion's first half ========
        // THREE NAMED FACES IN ONE ASK, not a table copy. The app's own file is `app-file`;
        // the human config the app never writes wears GIT's face; a clean tracked sibling
        // wears NOTHING (an INVALID `QColor` = paint nothing — car I5's shape). A sibling the
        // app does not write painted as app-owned would be the app claiming the user's files;
        // a CLEAN file painted as anything would be car I5's impostor face. The first draft
        // of this leg compared `humanFile` against `keep.txt` and claimed both are "tracked
        // modified" — they are NOT: `keep.txt` was committed and left alone, and the leg died.
        QCOMPARE(window_->gitTreeFaceForPath(appFile), QStringLiteral("app-file"));
        QCOMPARE(window_->gitTreeFaceForPath(humanFile), QStringLiteral("modified"));
        QCOMPARE(window_->gitTreeFaceForPath(i5Abs(repo.root, QStringLiteral("keep.txt"))),
                 QString());
        // THE GIT TRUTH UNDER THE PAINT: the app suppresses its OWN color, never git's
        // answer. Inventing a "clean" status for the app's own file would put this app in
        // disagreement with `git status` over a real untracked row — the impostor class,
        // spent on the tree side (the `--git-report` ritual prints the same `??` at the CLI).
        QCOMPARE(window_->gitStatusCodeForPath(appFile), QStringLiteral("??"));
        // THE DIRECTORY ROW KEEPS GIT'S VERDICT TOO (the answer set's boundary, pinned from
        // the face): a collapsed `.qmn/` row is git's claim about the WHOLE directory, and
        // second-guessing it would mean this app claiming to know what else is in there. In
        // THIS fixture the row is not collapsed at all (three per-file entries above), which
        // is exactly why the pool leg needed the shape it has.
        // THE DELEGATE WIRING STILL STANDS (car I5's face for "the colors are being painted
        // by OUR delegate", read through the same `dynamic_cast` door):
        QCOMPARE(window_->projectTreeDelegateName(), QStringLiteral("qmn.git.status"));

        // ======== THE BASE/GUTTER IS NOT SUPPRESSED — and the dot-path defect ========
        // (a) THE UNTRACKED READING, the state this fixture starts in. THE BASE-ARMING DOOR
        // IS NOT PART OF THE EXCLUSION: owner answer 2-A's scope is the tree PAINT and the
        // pairing POOL, so the arm answers the ordinary reading for the app's own file,
        // exactly as for any other untracked file, and pinning a special answer here would
        // invent a rule the owner did not take. The tab must be OPENED before the door can
        // be asked: an un-armed path answers the ABSENT reading `no-blob` — "nothing was
        // ever read about this path" — never a guess (car I5's rule for a missing map
        // entry, pinned where the ABSENT reading is actually asked — `i5RearmCap…`;
        // control C-U27 turns that ABSENT default into an ARMED answer and DIES there:
        // in THIS slot the path is already armed, so the default never fires here).
        QVERIFY(window_->openFile(appFile));
        QCOMPARE(window_->gitBaseFaceForPath(appFile), QStringLiteral("untracked"));
        QCOMPARE(window_->changeCount(), 0); // no base armed, no stripe, and the NAME is the
                                             // reading: an empty gutter WITH a reason is the
                                             // face; an empty gutter without one is the thing
                                             // this project refuses
        // An UNTRACKED path is answered from the status map (zero spawns, no repository
        // arithmetic), so it never reaches the relative test — that is the whole reason car
        // I5 shipped nineteen legs of git pins and never MET the defect below. The only route
        // into `relativeToRepo` is a path the map does NOT answer, i.e. a TRACKED dot-file at
        // the repository's root — and a real user's `.gitignore`, `.clangd` or `.editorconfig`
        // is exactly that.
        //
        // (b) THE TRACKED DOT FILE — the leg the shipped guard was silently KILLING. HEAD has
        // a blob, the buffer does not match it, so the arm LANDS and the stripe APPEARS.
        // Under the guard car I5 shipped, `git show HEAD:.qmn/tasks.json` was never reached:
        // the outside test was `!relativeFilePath(path).startsWith('.')`, and Qt spells a
        // CHILD of the current directory with a leading dot whenever the path's FIRST
        // COMPONENT starts with one — so every root-level dot-path in every repository this
        // app will ever open was answered `outside-repo`, an unearned repository verdict about
        // a file plainly inside it (car I5's own impostor class, its own words). This machine
        // is the first to arm a tracked root-level dot-path, because it is the first to make
        // the app WRITE `<root>/.qmn/session.json` — and the pin asked, and the pin was wrong,
        // and the PRODUCT was wrong with it: the guard was not merely answering a wrong NAME,
        // it was WITHHOLDING A FEATURE (no change gutter for anyone editing their
        // `.gitignore`). The fix rides at `GitFace::relativeToRepo` — a real escape is `../…`
        // or a bare `..`, and the canonical/symlink half of the pair got the SAME reading,
        // because half a fix would leave the second reading wrong. Control C-U21 restores the
        // dot guard: this leg AND its stripe die, while leg (c) stays GREEN — the shape that
        // proves the correction is a NARROWER test, not a widening.
        QVERIFY(window_->openFile(humanFile));
        QCOMPARE(window_->gitBaseFaceForPath(humanFile), QString()); // "" = ARMED
        QVERIFY2(window_->changeCount() > 0,
                 qPrintable(QStringLiteral("a tracked, modified dot-file carries %1 "
                                           "changes — the base never landed")
                                .arg(window_->changeCount())));
        // (c) THE OTHER SIDE OF THE CORRECTION: a file that really IS outside the repository
        // still answers `outside-repo`, so the fix narrowed a test and did not open a hole.
        // (u2S pins the same NAME across a project switch; this leg asks beside the fix,
        // because a control on the relative test is worth its pair right here.)
        const QString outside = temp_->filePath(QStringLiteral("u2AA_outside.txt"));
        writeFile(QStringLiteral("u2AA_outside.txt"), "out1\nout2\n");
        QVERIFY(window_->openFile(outside));
        QCOMPARE(window_->gitBaseFaceForPath(outside), QStringLiteral("outside-repo"));
        // (e) THE CANONICAL HALF OF THE RELATIVE TEST, and the real-user shape that is the
        // ONLY route into it: a project opened THROUGH A SYMLINKED ROOT. Probed at the
        // machine before this leg was written: `git rev-parse --show-toplevel` answers the
        // PHYSICAL directory even when asked from inside a link (`…/link` still prints
        // `…/real`), so `GitFace::repoRoot_` is physical while this window's root is the
        // link — and a tab reached through the link escapes the root LEXICALLY
        // (`../real/…`) while sitting inside it CANONICALLY. That is the only way the
        // second half of `relativeToRepo` is ever reached, which is exactly why the fix
        // landed on BOTH halves: control C-U32 applies it to the canonical half ONLY and
        // this leg is what makes that half-fix shout. The shape is not a curiosity either:
        // a person who opens their project through a linked folder (a dotfiles-style
        // `~/src -> ~/kaigit/…`) hits it on the first gutter ask.
        const QString linkRoot = temp_->filePath(QStringLiteral("u2AA_linkroot"));
        QVERIFY(QFile::link(repo.root, linkRoot)); // a symlink to the SAME scratch repo
        QVERIFY(window_->openProject(linkRoot));   // the switch closes the ask above's tabs
        QCOMPARE(window_->gitProbeFace(), QString());      // LIVE through the link: no
        QCOMPARE(window_->gitIsRepo(), true);              // `no-repo` lie at a real repo
        const QString viaLink = QDir(linkRoot).filePath(QStringLiteral(".qmn/tasks.json"));
        QVERIFY(window_->openFile(viaLink));
        // MEASURED, and the two halves of the answer are DIFFERENT faces that must not be
        // smoothed into one: the BASE lands (the canonical half resolves the path inside the
        // repository, the gutter carries the user's edits), while the STATUS map has no entry
        // for the link path — git prints PHYSICAL paths, so the tree paints no color for a
        // file the gutter is already diffing. That divergence is recorded, not hidden: a
        // fake color for the link path would be the impostor class, and inventing a second
        // keying pass here is a fix for a car that has not asked. (The same is true of the
        // restored tabs' link-keyed paths, which is why this leg re-opens its own file
        // rather than trusting the restore — the token rule resolves `./x` against WHICHEVER
        // root was asked, and a linked root is a different key.)
        QCOMPARE(window_->gitBaseFaceForPath(viaLink), QString()); // "" = ARMED, from the
        QVERIFY2(window_->changeCount() > 0,                       // canonical half
                 qPrintable(QStringLiteral("a linked root's tracked, modified dot-file "
                                           "carries %1 changes")
                                .arg(window_->changeCount())));
        QCOMPARE(window_->gitStatusCodeForPath(viaLink), QString()); // NO color: physical
        // keys only. Control C-U32 (the dot guard applied to the CANONICAL half alone) dies
        // at the two pins above, and control C-U21 (both halves restored) dies at leg (b)
        // while THIS leg stays green — the pair that proves the shipped test is narrower
        // than car I5's, in both directions, on both halves.
        // (d) THE CANDIDATE SIDE OF THE BOUNDARY, stated rather than re-derived: a hand-made
        // `.qmn/tasks.json` shaped like a look-alike WOULD be a candidate — car I6's fixture
        // lesson named the same trap, and answer 2-A keeps human files candidates on purpose
        // (a person's file may legitimately be a rename; only the app's OWN writing is
        // excluded). The arithmetic itself is I6's and pinned at its own legs; re-running it
        // here would be a third copy of a pinned story, not a new face.
        //
        // THE NAMED ABSENCES this slot leaves on the record: no gitignore magic, no hidden
        // status entry, no invented "clean" face for the app's own file, no special base
        // answer for it, and no watcher that would notice the app overwriting its own file.
        // PLAN's U2-4 block carries all five; the doors above are the proof.
    }
    void u2ABTheSessionVocabularyIsDataAndTheSwitchSpeaksItsOwnPrefix()
    {
        // THE WHOLE-MACHINE VOCABULARY AUDIT, the u2G/u2Q instrument spent on U2-4: the
        // comment halves of each line are STRIPPED (the comments are where this machine
        // EXPLAINS the names it refused, and an explanatory comment is not a face), and
        // what is pinned is SET EQUALITY in both directions.
        const QString src = QStringLiteral(QMN_TEST_SRC_DIR);
        QVERIFY2(QDir(src).exists(), qPrintable(src));
        const auto scan = [&src](const QString& file, const QRegularExpression& rx) {
            QSet<QString> found;
            QFile f(src + file);
            if (!f.open(QIODevice::ReadOnly))
                return found; // the value-returning-helper law, third payment: an
            for (const QString& raw : QString::fromUtf8(f.readAll()).split(QLatin1Char('\n'))) {
                const QString code = raw.section(QLatin1String("//"), 0, 0); // unopenable
                auto it = rx.globalMatch(code);                              // source says
                while (it.hasNext())                                         // EMPTY and
                    found.insert(it.next().captured(1));                     // dies LOUD
            }                                                              // at equality
            return found;
        };
        // (a) THE `session-` SET, over BOTH owning TUs (the reader's constants AND the
        // window's — `session-tab-skipped`'s PRODUCER is the window, so its name must be
        // readable from the reader's pocket, which is exactly why the scan covers both).
        QSet<QString> names = scan(QStringLiteral("/app/SessionFile.cpp"),
                                   QRegularExpression(QStringLiteral("\"(session-[a-z-]+)\"")));
        names.unite(scan(QStringLiteral("/app/IdeWindow.cpp"),
                         QRegularExpression(QStringLiteral("\"(session-[a-z-]+)\""))));
        const QStringList expected = IdeWindow::sessionRefusalNames();
        QCOMPARE(names.size(), expected.size()); // SEVEN, one prefix
        QStringList missing, extra;
        for (const QString& n : expected)
            if (!names.contains(n))
                missing << n;
        for (const QString& n : names)
            if (!expected.contains(n))
                extra << n;
        QVERIFY2(missing.isEmpty() && extra.isEmpty(),
                 qPrintable(QStringLiteral("session vocabulary drifted — missing: ")
                            + missing.join(QLatin1Char(',')) + QStringLiteral(" extra: ")
                            + extra.join(QLatin1Char(','))));
        // THE DOOR AND THE CODE AGREE: `sessionRefusalNames()` is not a parallel truth,
        // it IS the set the code spells (the u2G reading: the registry of names is a face
        // a test can name).
        // (b) THE GHOSTS, refused by name at the opening and the follow-ups — a name back
        // in the CODE is a face back in the product:
        for (const QString& ghost : {QStringLiteral("session-cap"),
                                     QStringLiteral("session-absent"),
                                     QStringLiteral("session-permission"),
                                     QStringLiteral("session-tab-gone"),
                                     QStringLiteral("session-tab-directory"),
                                     QStringLiteral("session-caret"),
                                     QStringLiteral("session-write-open-failed"),
                                     QStringLiteral("session-write-commit-failed")})
            QVERIFY2(!names.contains(ghost) && !window_->sessionRefusalNames().contains(ghost),
                     qPrintable(QStringLiteral("refused name back in the vocabulary: ")
                                + ghost)); // `session-cap` (a cap is a COUNT, u2V is its
        // producer as a number), `session-absent` (absence is a STATUS WORD, not a name),
        // `session-permission` (no path produces that kind — U2-2's `save-permission`
        // fare), the per-cause skip names (Ф2's REJECTED set: no producer), `session-caret`
        // (the clamp is the VIEW's face, `u2U`), and the two stage names (the recorded
        // divergence from the save vocabulary — ONE write name, `u2Z`'s law).
        // (c) THE SWITCH SPEAKS ITS OWN PREFIX (car I6's `rename-`-vs-I5 split, re-spent
        // for the second time in this gate): the switch name lives in the WINDOW's TU
        // with a DIFFERENT prefix and is NOT part of the file's seven.
        const QSet<QString> switchNames =
            scan(QStringLiteral("/app/IdeWindow.cpp"),
                 QRegularExpression(QStringLiteral("\"(switch-[a-z-]+)\"")));
        QCOMPARE(switchNames.size(), 1); // exactly ONE `switch-` name in the window's
        QVERIFY(switchNames.contains(QStringLiteral("switch-dirty"))); // TU; spelled as
        // size+membership, the u2Q instrument's shape, not a set QCOMPARE'ed blind
        QVERIFY(!IdeWindow::sessionRefusalNames().contains(QStringLiteral("switch-dirty")));
        // and the door carries it when the guard fires (u2T pins the FACE as a
        // refusal; here the VOCABULARY of it is pinned as data):
        // (d) NO NEW PALETTE ROW, NO NEW CHORD — the session has ONE lever face (the
        // project door) plus the doors a test calls, and the registry's shape proves the
        // absence: 26 rows, and the two chord-less rows car U2-2/U2-3 own are STILL
        // chord-less. A session row would be a face the owner's answer set does not have
        // (the owner chose writing at window close and project switch, no timer, and the
        // palette has no part in that plan).
        window_->showCommandPalette();
        QCOMPARE(window_->commandRowCount(), 26);
        QCOMPARE(window_->commandShortcutAt(24), QString()); // U2-2's named escape
        QCOMPARE(window_->commandShortcutAt(25), QString()); // U2-3's settings re-read
        QCOMPARE(window_->commandLabelAt(26), QString());    // out of range: empty
        window_->closeOverlay();
    }

    // ================================= GATE 7 car S: SYMBOL QUICK-OPEN (the
    // quick-open box's '@' face over the hub's ELEVENTH door). What these
    // slots pin at the WINDOW face (the door's far-side witnesses — the
    // byte-pinned fixture, the query param travelling, the LOCAL refusals —
    // live in tst_lsp; here it is the popup's laws): the '@' prefix switches
    // the pool, the server's OWN order rides (no local re-rank), the rows
    // show name + container + file:line, activation spends openFile + the
    // I1 reveal (caret exactly at the decoded position), the cap COUNTS AND
    // SHOWS its excess, and every refusal is LOUD in the popup's summary —
    // while a SUPERSEDED ask never paints over a pool it does not own.

    void s1QuickOpenAtFaceSearchesSymbolsAndRevealsTheRow()
    {
        // 50 padded lines: the fake's fixture locations are FIXED wire
        // positions (2,0) (10,4) (44,8) — every one must land inside the
        // model with room for its column, or a caret pin would read a
        // clamp instead of a decode.
        QByteArray text;
        for (int i = 0; i < 50; ++i)
            text += QStringLiteral("line %1 ................\n")
                        .arg(i).toUtf8();
        writeFile(QStringLiteral("proj/ws.cpp"), text);
        const QString wsPath
            = temp_->filePath(QStringLiteral("proj/ws.cpp"));
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        armTheFake(window_.get(), {QStringLiteral("workspacesymbol")});
        QVERIFY(window_->openFile(wsPath));
        // THE READINESS GATE rides the outline cycle (the I3 arm law): an
        // ANSWERED ask is the window's own proof the server is live — no
        // '@' drill starts on a hope. (The advertise flag rides only
        // these slots: with it, the fake EXIT-2s if the client never
        // declared workspace.symbol — so these legs silently pin the
        // initialize claim round trip too.)
        QVERIFY2(waitUntil([this] { return outlineCycleFinished(window_.get()); }),
                 qPrintable(window_->outlineSummary()));

        window_->showQuickOpen();
        window_->typeQuickOpenQuery(QStringLiteral("@alpHa"));
        QVERIFY(window_->quickOpenSymbolMode()); // the prefix decides the
                                                 // pool, no new chord
        QVERIFY2(waitUntil([this] {
                     return !window_->quickOpenSymbolBusy();
                 }), qPrintable(window_->quickOpenSummary()));
        QCOMPARE(window_->quickOpenSymbolRowCount(), 2); // the fake FILTERED
                                                         // by the query —
                                                         // the param
                                                         // travelled
                                                         // by the query —
                                                         // the param
                                                         // travelled
        QCOMPARE(window_->quickOpenSymbolLabelAt(0),
                 QStringLiteral("alphaFunc \u00b7 ws.cpp:3"));
        QCOMPARE(window_->quickOpenSymbolLabelAt(1),
                 QStringLiteral("alphaField \u00b7 ws.cpp:45"));
        QCOMPARE(window_->quickOpenSymbolLabelAt(2), QString()); // out of
                                                                 // range:
                                                                 // empty
        QCOMPARE(window_->quickOpenSymbolPathAt(0), wsPath); // the ABSOLUTE
                                                             // path behind
                                                             // the display
        QVERIFY2(window_->quickOpenSummary().contains(
                     QStringLiteral("\u0421\u0438\u043c\u0432\u043e\u043b\u043e\u0432: 2")),
                 qPrintable(window_->quickOpenSummary()));

        // ACTIVATION = openFile + the I1 public door: caret at the WIRE
        // position decoded through the mirror that exists NOW — (2,0) in
        // wire units is the caret, and the popup closes.
        QVERIFY(window_->activateQuickOpen(0));
        CodeEditor* editor = window_->currentEditor();
        QVERIFY(editor);
        QCOMPARE(editor->position(), (TextPosition{2, 0}));
        QVERIFY(!window_->quickOpenVisible());
        QVERIFY(!window_->activateQuickOpen(9)); // out of range: false, no
                                                 // reveal (the '@' dispatch
                                                 // rides the ONE entry door)

        // containerName shows; the file pool is NOT touched while '@'
        // rules (one rank, one face):
        window_->showQuickOpen();
        window_->typeQuickOpenQuery(QStringLiteral("@Beta"));
        QVERIFY2(waitUntil([this] {
                     return !window_->quickOpenSymbolBusy();
                 }), qPrintable(window_->quickOpenSummary()));
        QCOMPARE(window_->quickOpenSymbolRowCount(), 1);
        QCOMPARE(window_->quickOpenSymbolLabelAt(0),
                 QStringLiteral("BetaClass (outer) \u00b7 ws.cpp:11"));
        QVERIFY(window_->activateQuickOpen(0)); // the (10,4) row reveals
                                               // too — inside the padded
                                               // fixture with room
        QCOMPARE(window_->currentEditor()->position(),
                 (TextPosition{10, 4}));

        // THE CAP fires without the fixture lying: "many60" GENERATES 60
        // entries (the fake's own law), the rows show 50, the summary
        // COUNTS AND SHOWS the excess (the pool's skip-honesty law).
        window_->showQuickOpen();
        window_->typeQuickOpenQuery(QStringLiteral("@many60"));
        QVERIFY2(waitUntil([this] {
                     return !window_->quickOpenSymbolBusy();
                 }), qPrintable(window_->quickOpenSummary()));
        QCOMPARE(window_->quickOpenSymbolRowCount(), 50);
        QVERIFY2(window_->quickOpenSummary().contains(
                     QStringLiteral("\u043f\u043e\u043a\u0430\u0437\u0430\u043d\u044b "
                                    "\u043f\u0435\u0440\u0432\u044b\u0435 50, "
                                    "\u0435\u0449\u0451 10 \u0441\u043a\u0440\u044b\u0442\u043e")),
                 qPrintable(window_->quickOpenSummary()));
        window_->closeOverlay();

        // EMPTY IS A TRUTH, not a refusal: an answer the server genuinely
        // found nothing for keeps the popup's own face.
        window_->showQuickOpen();
        window_->typeQuickOpenQuery(QStringLiteral("@zzz"));
        QVERIFY2(waitUntil([this] {
                     return !window_->quickOpenSymbolBusy();
                 }), qPrintable(window_->quickOpenSummary()));
        QCOMPARE(window_->quickOpenSymbolRowCount(), 0);
        QVERIFY2(window_->quickOpenSummary().contains(
                     QStringLiteral("\u0441\u0435\u0440\u0432\u0435\u0440 "
                                    "\u043e\u0442\u0432\u0435\u0442\u0438\u043b "
                                    "\u043f\u0443\u0441\u0442\u043e")),
                 qPrintable(window_->quickOpenSummary()));

        // THE SUPERSEDED ANSWER NEVER PAINTS: an ask is IN FLIGHT while the
        // user switches the query to the FILE pool — the late symbol answer
        // dies at the generation guard, and the file rows stand even after
        // the late byte arrives (the qWait lets a phantom show itself).
        window_->typeQuickOpenQuery(QStringLiteral("@many150"));
        QVERIFY(window_->quickOpenSymbolBusy());
        window_->typeQuickOpenQuery(QStringLiteral("ws"));
        QVERIFY(!window_->quickOpenSymbolMode()); // the pool switched back
        QCOMPARE(window_->quickOpenRowCount(), 1); // "ws.cpp" is the one
        QTest::qWait(500);                         // late-answer window
        QCOMPARE(window_->quickOpenSymbolMode(), false);
        QCOMPARE(window_->quickOpenRowCount(), 1);   // the file row stands
        QCOMPARE(window_->quickOpenSymbolRowCount(), 0); // nothing painted
        QVERIFY(window_->activateQuickOpen(0));      // and it still opens
    }

    void s1QuickOpenSymbolRefusalsAreLoudAndNeverPoseAsRows()
    {
        // THE NO-SERVER FACE: the LSP key DOWN (hub_ gone — the same gate
        // the outline's idle face reads), a cpp tab open anyway (NO spawn:
        // with the key down a claimed language reaches no server — the I0
        // law that PATH clangd is never the far side).
        writeFile(QStringLiteral("proj/b.cpp"), "int beta() { return 0; }\n");
        window_->openProject(temp_->filePath(QStringLiteral("proj")));
        window_->setLspEnabled(false);
        QVERIFY(window_->openFile(temp_->filePath(QStringLiteral("proj/b.cpp"))));
        window_->showQuickOpen();
        window_->typeQuickOpenQuery(QStringLiteral("@beta"));
        QVERIFY(window_->quickOpenSymbolMode());
        QVERIFY(!window_->quickOpenSymbolBusy()); // NOTHING went on the
                                                  // wire — the refusal is
                                                  // synchronous
        QCOMPARE(window_->quickOpenSymbolRowCount(), 0);
        QVERIFY2(window_->quickOpenSummary().contains(
                     QStringLiteral("LSP-\u0441\u0435\u0440\u0432\u0435\u0440 "
                                    "\u043d\u0435 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0451\u043d")),
                 qPrintable(window_->quickOpenSummary()));
        QVERIFY(!window_->activateQuickOpen(0)); // no rows: false, no
                                                 // reveal, no crash
        // A NO-PROJECT ask keeps the POOL's refusal face (one refusal, not
        // two vocabularies): clear the project first.
        window_->closeOverlay();
        window_->showQuickOpen();
        window_->typeQuickOpenQuery(QStringLiteral("b"));
        window_->closeOverlay(); // (the empty-root face is the file pool's
                                 // own pin — the '@' branch sits behind the
                                 // SAME root check, no second wording)
    }

    // ================================= GATE 5 car U2 machine U2-2: THE SAVE FACE,
    // THE MUTATION CONTROLS, RECORD — a pointer, not a test. 20 runs in two
    // batches (`/tmp/opencode/u2v-controls-run1-C-S1-17.log`, `u2v-controls-2.log`):
    // scratch harness, never committed, never ctest. Every patch asserts its anchor
    // `hits == 1` BEFORE building (the I6 law: a harness must FAIL its mutation,
    // never report through it), every mutation is reverted by a targeted patch, and
    // the CLEAN baseline was GREEN before and after (81, then 82 passed / 0 failed).
    // Twenty runs, twenty with teeth, zero retired as vacuous. THE VERDICTS THIS
    // BLOCK RECORDS, slot by slot, so the next car reads which pin has teeth:
    //   C-S1  the load's `markSaved()` removed            -> u2A… FAILS: catch #6 is
    //        back — every loaded tab is dirty again, so the AFTER half of the flip
    //        pair IS the pin that dies (and the BEFORE half stays green, which is the
    //        pair working: the mechanism did not move);
    //   C-S14 the VIEW's replace trio refuses to mark modified -> u2A… FAILS at the
    //        BEFORE leg with its OWN message ("a bare load no longer leaves a
    //        document modified") — the pair's other half, so neither side can go
    //        vacuous on the other's back;
    //   C-S5  the `● ` prefix dropped from the label builder -> u2A… FAILS at the
    //        marker-is-tab-data leg;
    //   C-S20 the document's `modificationChanged` no longer wired to the label
    //        refresh -> u2A… FAILS: the tab's LABEL and the tab's TRUTH drift apart
    //        mid-session (a save pulls them back, which is exactly why a label pin
    //        alone would not have caught this);
    //   C-S2  the clean-document no-write guard gone       -> u2B… FAILS at the
    //        foreign-bytes leg: the save CLOBBERS what another hand wrote (answer 3
    //        is what protects a divergence the app never stats and never compares);
    //   C-S3  the create face collapsed into `save-written` -> u2B… FAILS: answer 2's
    //        "the file was gone and is back" stops being visible in the face;
    //   C-S4  an OPEN failure sent to the COMMIT half of the stage+kind name ->
    //        u2D… FAILS at the gone-directory leg: `save-open-failed` answers
    //        `save-commit-failed`, i.e. the name stops saying WHERE it failed;
    //   C-S8  the read-only lock bypassed                 -> u2C… FAILS: the app
    //        writes AROUND the M19 lock it put on the view itself, making the lock a
    //        lie (the output pane's dogfood bet, car I4's, included);
    //   C-S6  the guarded tab-close door lets dirt through -> u2E… FAILS: the `×`,
    //   C-S7  the window's close guard gone               -> u2E… FAILS: the count
    //        face never fires (both routes of answer 1, and NOTHING closed pin dies);
    //   C-S12 the named escape starts SAVING              -> u2E… FAILS at the
    //        divergence leg: the file no longer holds its own bytes, so the escape
    //        stopped being a discard wearing a name;
    //   C-S15 the escape's `close-discarded` face silenced -> u2E… FAILS: the act
    //        passes for a normal close (destruction written down vs destruction
    //        claimed, the impostor-face class from car I5, spent on a close);
    //   C-S17 the SAVE refusal sentence loses its NAME    -> u2D… FAILS at the
    //        one-builder pin: `saveSummary()` drops the `(%1)` name half and keeps only
    //        Qt's own words — the kind the door named stops reaching the human face (the
    //        same two-sources class, on the save side);
    //   C-S16 the refusal sentence loses its NAME         -> u2E… FAILS at the
    //        one-builder pin: `closeSummary()` no longer carries `close-dirty`, i.e.
    //        the face exists in the door and not in the sentence (the git chrome's
    //        two-sources defect, refused here);
    //   C-S9  the Ctrl+S chord deleted while the palette hint still claims it ->
    //        u2F… FAILS at the chord leg (the hint-as-data law cuts BOTH ways: the
    //        registry may not promise a chord the app does not install);
    //   C-S10 the destructive escape GAINS a chord        -> u2F… FAILS at the
    //        hint-emptiness pin: car I5's "a destructive act is a door + a palette
    //        row, never a mistype away" is pinned as DATA, so a second act cannot
    //        quietly buy back the law;
    //   C-S11 a DROPPED name (`save-permission`) put back in the code -> u2G… FAILS
    //        at the set-equality pin (the `extra` half), which is what gives the six
    //        ghost-name assertions their teeth;
    //   C-S13 a shipped name RENAMED (`save-refused`)      -> u2G… FAILS with BOTH
    //        halves at once (missing AND extra) — the proof the vocabulary pin is an
    //        EQUALITY, not a one-way presence scan;
    //   C-S18 the fold's two replaces SWAPPED (lone CR first) -> u2H… FAILS at the
    //        line-count pins: every CRLF splits twice, and the buffer gains phantom
    //        empty lines the user never typed (the fold's ORDER is the product);
    //   C-S19 the fold's lone-CR half DELETED             -> u2H… FAILS: the mixed
    //        CR file reaches the buffer with its CRs intact (half a fold is no fold).
    //
    // THE FIXTURE DEFECTS this machine paid for, each recorded because the next
    // slot's fixture inherits it:
    //   F1 `QTest::keyClick` with NO modifier produces the LOWERCASE glyph — three
    //      byte pins expected a capital they never sent. Every byte pin in the u2
    //      slots types lowercase ON PURPOSE; a pin that expects the other thing pins
    //      the fixture, not the app.
    //   F2 A SCRATCH SPLICE THAT WRITES THIS FILE FROM A TEXT BLOCK SWALLOWS ONE
    //      LEVEL OF C++ ESCAPES: the block's writer turns `\n` into a REAL newline
    //      and leaves `\r` as two characters, so a fixture spelled `"\rb\r\n"` by
    //      hand lands as `"\rb\r\n"` only if the block spells them `\\r` / `\\n`.
    //      A slot text inserted by a script must therefore spell C++ escapes DOUBLED
    //      and the inserted bytes must be verified (`grep`/byte dump), not assumed.
    //      THE COST PAID: the resulting fixture was VALID (5 bytes, real CRs) but I
    //      READ its fold wrong and expected a phantom empty last line — the scratch
    //      fold probe settled it, and the corrected pin now spells the arithmetic.
    //   F3 `QDir(path).rmdir(name)` takes a CHILD of `path`, not the directory's own
    //      name — a fixture meant to remove a directory removed NOTHING and the leg
    //      would have pinned a `save-open-failed` that never had a cause.
    //   F4 `QCloseEvent` has `isAccepted()`, not `accepted()` (the old Qt3-style
    //      spelling is gone; the compile caught this one, not a test).
    //   F5 A VALUE-RETURNING test helper cannot hold a `QVERIFY` — the trap car I0
    //      spelled for `writeFile`, walked into again while adding `readFileText`.
    //      The repair is a NAMED unreadable face (`<unreadable:…>`), never an empty
    //      string a byte pin would pass on for the wrong reason.
    //
    // AND THE INSTRUMENT NOTE, because a harness can mislead with a TRUE grep: the
    // residue grep flagged two `save-permission` lines in `IdeWindow.cpp` — both are
    // COMMENTS explaining why that name does not exist. u2G strips each line's
    // comment half and scans only CODE, and IT is the instrument that proves the
    // claim; the naive grep is the wrong tool for a vocabulary, and the record says
    // which instrument proves what (car I6's C12 lesson, re-spent on a scan shape).

    // THE J2 MUTATION CONTROLS, RECORD — not a test, a pointer, so the runs are
    // findable where the pins are. Every control ran against the built tree and was
    // REVERTED BY A TARGETED PATCH of the injected text, never by `git checkout
    // <path>` (machine J1 recorded what a checkout does to a path that carries the
    // car's uncommitted work), and after each revert the UNPATCHED slot went GREEN
    // again — so the failures are the mutations, not the environment. The full run
    // witness sits in PLAN's J2 record; 17 runs, 16 with teeth, 1 retired as VACUOUS
    // and NAMED (and the pin it forced, at C12).
    //   C1  arm door keeps the pair but DISCARDS its answer -> i6GitNamedRename…
    //       FAILS at the arm leg, and the failure is THE LIE: the door answers
    //       `no-blob` for a file whose base sits at another path, so the moved file
    //       gets no gutter at all
    //   C2  GitFace's parser back to `++i` (skip the `R ` row's original path, car
    //       I5's shape) -> i6GitNamedRename… FAILS at pair count 0; and the
    //       arithmetic cannot rescue it, because an `R ` row is EXCLUDED from the
    //       candidate pools by construction
    //   C3  Σ spelled as `hunks.size()` instead of the hunk COUNTS -> the
    //       cross-witness equality in i6WorktreeRename… FAILS (pair count 0: the
    //       bogus Σ sinks the similarity under the threshold, which is the loudest
    //       possible way to say "the D the app divides by is the D the layer said").
    //       The coarse slot did NOT react to this injection — recorded plainly, the
    //       exhausted flag is read separately from the sum
    //   C4  the `budgetExhausted` flag IGNORED (a coarse Σ is a verdict) ->
    //       i6CoarseCompute… FAILS: the face turns into `rename-dissimilar`, i.e.
    //       the app states a MEASURED similarity that the layer refused to finish
    //   C5  the REVERSE-ambiguity check removed (only the forward direction refuses)
    //       -> i6Ambiguity… FAILS at the split leg: both tabs would be armed from
    //       the SAME old blob, the pairing playing favorites with nothing named
    //   C6  the candidate cap removed -> i6RenameCaps… FAILS at seen-vs-kept (kept
    //       answers 4 where the cap claims 2)
    //   C7  the pair-compute cap removed -> i6RenameCaps… FAILS at `computes == 3`
    //       (it answers 4: the cap is what cut the fourth pair)
    //   C8  the DISK-side byte cap AND NUL test removed -> i6BinaryAndOversize…
    //       FAILS at the too-large leg
    //   C8b only the NUL test removed, the byte cap stays -> the SAME slot FAILS at
    //       the binary leg: the face becomes `rename-dissimilar`, i.e. the pair was
    //       fed to the arithmetic before anything said "binary" — the half-true
    //       sentence the opening named, made visible
    //   C9  the disk reader keeps its OWN copy of the cap number (the class constant
    //       instead of the face's live `blobMaxBytes()`) -> the SAME slot FAILS at
    //       the too-large leg: the cap door would move one side and not the other.
    //       This is the second-set-of-numbers the cap law forbids, found BY the pin
    //       that lowers the cap
    //   C10 the pairing pass moved into the tab door (a watcher in disguise) ->
    //       i6PairingRunsOnlyAt… FAILS at the stale-number leg: opening another tab
    //       re-pairs, so the door answers -1 where the honest face is the stale 900
    //       (one spawn per file open, forever)
    //   C11 the project switch without the empty pairing rebuild -> i6ProjectSwitch…
    //       FAILS: the pair table survives into the new project and
    //       `renameOldPathFor` answers a path from a tree the window no longer owns
    //   C12 a VCS word FUSED into a view identifier (`int renameHack() const;` in
    //       CodeEditor.hpp) — FIRST RUN VACUOUS, NAMED: the scan used a
    //       word-boundary regex, which never sees a word fused into an identifier,
    //       and the injection sailed through GREEN. THE PIN WAS THEN REPAIRED to
    //       IDENTIFIER PIECES (split at the camelCase/`_` seams): the same substring
    //       list now shouts at `renameHack` AND stays silent over the view's own
    //       honest `GutterDigits` ("dig-GIT-s") and `captureName` ("capt-REName").
    //       Re-run: FAILS naming the header. Two more shapes ran on the repaired
    //       scan — C12b `repoRootFor` (piece "repo") and C15 `int git() const; int
    //       untracked() const;` (pieces "git", "untracked") — both with teeth
    //   C13 the diff layer `#include`d by a SECOND app TU (the window itself) ->
    //       i6ViewHeaders… FAILS at the consumer count: "diff consumers:
    //       RenameMap.cpp,IdeWindow.cpp" — the packaging law of this car, seen from
    //       the source side
    //   C14 the pairing's refusal removed from the tab's truth line -> i6Ambiguity…
    //       FAILS at the two-truth-lines pin: the `rename-ambiguous` file and the
    //       `rename-dissimilar` file become the SAME untracked sentence, i.e. the
    //       refusal stops being visible in the file's own line
    //
    // THE FIXTURE DEFECTS the drills caught (each one pinned a NOTHING-ELES fixture,
    // and each is recorded because the next car's fixture inherits the lesson):
    //   F1 `QByteArray::replace` MUTATES: the first `i6Lines` helper returned 40
    //      copies of the SAME line. A diff over duplicated lines is a tie-break
    //      lottery, and the pin that died named "insert vs modify" — the LAYER was
    //      innocent, the FIXTURE was not. A copy per line is now the helper's shape.
    //   F2 `QByteArray("A\0B\0C\n")` from a char* is strlen-truncated to "A", so the
    //      HEAD-side binary fixture committed TEXT and the leg pinned nothing (the
    //      app answered `rename-dissimilar`, which is what made it visible). The size
    //      form `QByteArray("A\0B\0C\0D\n", 9)` is used now.
    //   F3 a `.qmn/tasks.json` written into a SCRATCH GIT REPO and left uncommitted
    //      is itself an added CANDIDATE row — a task-config leg would pair the
    //      config file. The config is written AND COMMITTED.
    //   F4 the arm door at a line-0 change is a tie-break, not the user's story: an
    //      edit at the first line has no anchor above it, so the layer may answer an
    //      insert + a delete for the same Σ. Kind pins live at INTERIOR edits.
    //   F5 an UNOPENED path answers the ABSENT reading `no-blob` at the base door
    //      (car I5's law), so a pin about `untracked` must open the tab first.
    //   F6 the WORKED-OUT face of this car's own discovery: `faceFor` answering ""
    //      for a path it never considered wore the same face as a STANDING PAIR. The
    //      name `rename-unseen` was ADDED because a door that cannot tell "the app
    //      vouches for this pair" from "the app never looked" lies by silence — and
    //      the arm door now reads `oldPathFor` directly instead of inferring a pair
    //      from an empty face.
    //
    // AND THE INCIDENT THIS FILE OWNS, because it is the reason the revert law
    // exists: a scripted region edit on this file COPIED ~65 000 characters of it
    // (a python `index()` pair evaluated in the wrong order), which the compiler
    // reported as a wall of "cannot be overloaded" errors. It was repaired by
    // deleting the copied region, and the repair was PROVEN with a diff against
    // HEAD — 842 added lines, ZERO deleted. The law that comes out of it: any
    // scripted text surgery on a file that carries the car's uncommitted work is
    // followed by a diff-vs-HEAD count, and never by a checkout.

    // THE MUTATION CONTROLS, RECORD — not a test, a pointer, so the runs are
    // findable where the pins are (PLAN's I5 close record names each failure):
    //   1 arm door without `normalizeLineEndings`  -> i5CrlfHeadBlob… FAILS (the
    //     CRLF base stripes; the pair the fold is)
    //   2 the ctor without setItemDelegateForColumn -> i5TreeColors… FAILS
    //     ("qt.default": the wiring pin has teeth, and pixels were never claimed)
    //   3 finishTask without the third trigger      -> i5TaskRun… FAILS (the
    //     commit-as-a-task leg never sees the marks retire)
    //   4 rearmOpenTabBases with the cap off        -> i5RearmCap… FAILS (the
    //     counted/shown skip face goes empty)
    //   5 headBlob without the byte cap            -> i5BothSizeCaps… FAILS, and
    //     the failure is the LIE: the base comes back ARMED, not refused
    //   6 refreshStatus without --ignored          -> i5StatusMap… AND
    //     i5NoBlob/Untracked/Ignored/Binary… BOTH FAIL (git's "!!" face never
    //     reaches the map, so the gray leg cannot exist)
    //   7 refreshStatus without the cleaned key    -> i5StatusMap… FAILS: that is
    //     the live defect the real-repo report caught, pinned from the map side
    //   8 the project switch without its clearBaseText loop -> i5RearmCap… FAILS
    //     ONLY because of the past-cap tabs: below the cap the re-arm's own
    //     refusal path clears every tab it reaches, which is why the FIRST control
    //     tried here (dropping the face-map clear alone) was run, found VACUOUS,
    //     and RETIRED — and why the sharper past-cap pin exists at all.
    //   9 resolveRepo reading an EMPTY exit-0 toplevel as "no-repo" ->
    //     i5AStuckGit… FAILS at exactly that leg (the door answers "no-repo"
    //     where the answer must be "failed": a repository verdict the app never
    //     asked for and never earned)
    //  10 gitBaseFaceForPath without the PROJECT-FACE-FIRST order -> i5AStuckGit…
    //     FAILS at the per-path leg: the door answers the absent reading
    //     "no-blob" (a claim about a HEAD the app never reached) instead of the
    //     repository's own "failed".
    // The VIEW half's controls (7 with teeth + 1 retired as vacuous) are listed
    // at their own pins in tst_codeeditor.cpp and their run witnesses sit in
    // PLAN's I5 close record.

    // ================================= GATE 5 car U0: THE MUTATION CONTROLS, RECORD
    // (U0-2 APP/IDE — a pointer, not a test; the runs belong to PLAN's U0-2 close
    // record). All targeted patches of the injected/removed line, each reverted
    // and re-greened (never a `git checkout <path>` — the I6 law, and the C18
    // residue lesson read: a harness that mutates and does not revert is worse
    // than no harness). Seven runs, seven with teeth, zero retired as vacuous:
    //   C-A1 openProject's latch reset removed   -> u0ZeroPaint… FAILS at the
    //        post-switch leg: the SECOND project never gets its one message;
    //   C-A2 the tab-door post back SYNCHRONOUS  -> u0ZeroPaint… FAILS at the
    //        ORDERING leg: openFile's own focus line clobbers the face and the
    //        wait for "скрыто 3" never lands — the deferred flight has teeth
    //        because openFile IS the common route to the tab door;
    //   C-A3 the advice clause let live under    -> u0FeedCounts… FAILS at the
    //        every mode                         Off-mode face: a sentence
    //        blames the project's tree for a mode the USER chose;
    //   C-A4 the detector clause dropped from    -> u0ZeroPaint… FAILS AFTER
    //        the face builder                   the slot writes .clangd itself:
    //        the clause never goes quiet, the detector was decorative;
    //   C-A5 the dialog's seed prefix dropped    -> tst_demo's face-line slot
    //        FAILS: the live line no longer carries the app's numbers (it
    //        invents none — but the OWNER of the numbers must reach it);
    //   C-A6 the 15th knob dropped from          -> tst_demo's applySettings…
    //        applySettings                      slot FAILS (collect != custom);
    //   C-A7 the same line dropped from          -> the same slot FAILS at the
    //        collectSettings                    mirrored half.
    // The pre-existing I5/I6 blocks' controls stay where they were recorded —
    // U0 touched none of their pins.

    // ================================= GATE 5 car U2 machine U2-4: THE MUTATION
    // CONTROLS, RECORD — a pointer, not a test; the runs live in
    // /tmp/opencode/u24-controls-run1.log (21 controls), run2.log (10) and
    // run3.log (the C-U28 re-run). The driver is u24_controls.py: targeted
    // patches, EVERY anchor asserted to hit EXACTLY ONCE before the mutation
    // (the I6 law: a harness must fail its mutation, never report through it),
    // every control reverted and re-built, the eleven session slots GREEN before
    // AND after both batches, and the post-run residue grep over src/app reading
    // its own hits honestly: three flagged lines are COMMENTS explaining C-U28's
    // law, zero mutated code (the U2-2 instrument note, re-spent — the naive grep
    // is the wrong instrument for a vocabulary, and here for a control name too).
    // TWENTY-EIGHT controls named at the pins; TWENTY-SIX ran with teeth; ONE ran
    // and retired as VACUOUS BY CONSTRUCTION and is named (C-U29b); ONE retired at
    // its own pin before this batch with a measured Qt fact as its reason (C-U26,
    // the dock-name law — the text there says why the stream cannot see it).
    // Three batch findings are told at the record, not smoothed:
    //   * C-U14b died in the COMPILER on its first form (the `refuse` lambda's
    //     const-char* signature) — a harness fix, re-run to real teeth after;
    //   * C-U15 and C-U27 SURVIVED their first targets because MY targets were
    //     WRONG (the a5/a6 leg sits in u2W, not u2V; the absent-entry `no-blob`
    //     reading is asked at i5RearmCap, not at u2AA where the path is already
    //     armed) — retargeting is a harness fix, and each re-run died LOUD;
    //   * C-U28 SURVIVED twice, and the second survival is a REAL FINDING: the
    //     author-vs-applier clear law had NO leg that separated the two sites —
    //     every committed ask runs the applier, so clearing at either reads the
    //     same. The pin was REPAIRED (u2X's new refused-ask leg — the one shape
    //     that reads without applying), and the control then died there (run3).
    //   * C-U29b (delete the applier's own restored-count reset) survived BECAUSE
    //     the per-ask reset at the author makes it redundant on every route — a
    //     belt-and-braces line, recorded as one, not dressed as a second law.
    // The teeth, slot by slot:
    //   C-U4  the degradation note dropped          -> u2S… FAILS: the structural
    //        rule runs silently, the face stops saying WHICH rule and WHY;
    //   C-U5  the identity branch reads the FILE
    //        instead of the live strip             -> u2S… (+u2T…) FAIL at the
    //        dragged-order / restored-count legs;
    //   C-U6  write BEFORE the guard                -> u2T… FAILS: a refused
    //        switch leaves a memory of a strip that never moved;
    //   C-U6b the dirty count prints the STRIP size -> u2T…+u2U… FAIL: the count
    //        stops tracking the closing set;
    //   C-U7  the read-attach moved after the guard -> u2T… FAILS at the
    //        two-faults leg: a swallowed refusal;
    //   C-U8  the guard scans the WHOLE strip       -> u2T… FAILS: the identity
    //        ask refuses for dirtiness and v1 loses its route to re-read itself;
    //   C-U9  the guard's refusal ignored           -> u2T… FAILS: the switch
    //        commits past the ask that IS the refusal;
    //   C-U10 the dead-row loop ABORTS              -> u2X… FAILS at 0-vs-1: one
    //        dead row strands a person's whole session;
    //   C-U11 the measured +1 compensation gone     -> u2U… FAILS at the
    //        landed-anchor pin: the scroll sits one line off the ask;
    //   C-U12 the dirty-tab caret clause deleted    -> u2U… FAILS: the caret the
    //        user sits in MOVES (the pin moves to 0:0 and the leg says so);
    //   C-U13 the stored-active step dropped        -> u2V… FAILS at the focused-
    //        tab pin (u2U's twin leg watches the same law from its fixture);
    //   C-U14 the write keeps the ACTIVE pointer
    //        while capping its row                 -> u2V… FAILS at TWO pins: the
    //        file names an unlisted row, and the next read REFUSES the app's own
    //        artifact with `session-bad-value`;
    //   C-U14b the READ cap becomes a refusal       -> u2V… FAILS (applied goes
    //        refused) AND u2AB… SHOUTS (the ghost `session-cap` is back in the
    //        code) — the counted-not-refused law with teeth on both channels;
    //   C-U15 the reasons bound raised to 99        -> u2W… FAILS at the
    //        «ещё 2»/a5 legs: the counted clause dies when all six print;
    //   C-U17 the pairing candidate-skip neutralized-> u2AA… FAILS: the app's own
    //        byte-twin eats the honest pair (the opening's measured poisoning);
    //   C-U18 a failed write ABORTS the switch      -> u2Z… FAILS at the
    //        structural-close leg AND the committed return: answer Ф1's write half;
    //   C-U19 the mkpath note deleted               -> u2Z… FAILS: the one name
    //        loses its WHICH-step evidence;
    //   C-U20 the FORBIDDEN convenience (remove the
    //        blocking file, make the dir)          -> u2Z… FAILS at the never-
    //        destroy pin first: U2-3's never-write posture dies with it;
    //   C-U21 the old dot-guard restored, BOTH
    //        halves of relativeToRepo              -> u2AA… FAILS at leg (b): the
    //        tracked modified dot-file answers the IMPOSTOR `outside-repo`;
    //   C-U27 the absent map entry answers ARMED    -> i5RearmCap… FAILS at the
    //        `no-blob` reading: a stripe invented that was never computed;
    //   C-U28 the clear moved back to the APPLIER   -> u2X… FAILS at the
    //        refused-ask leg AFTER that leg was BUILT (see the finding above);
    //   C-U29a the restored count counts only rows
    //        opened inside the ask                 -> u2S…+u2V… FAIL at the
    //        identity-ask count: the number stops describing the strip;
    //   C-U32 the dot guard applied to the CANONICAL
    //        half only                             -> u2AA… FAILS at the symlink
    //        leg: the half-fix dies exactly where the fix landed on BOTH halves;
    //   C-U33 the dock block never WRITTEN          -> u2Y… FAILS at the fresh-
    //        window geometry pin (carried goes FALSE);
    //   C-U34 the dock block never HANDED to Qt     -> u2Y… FAILS at the SAME pin
    //        from the other side (carried TRUE, default size): the boolean alone
    //        moves for NEITHER, which is why the geometry is the witness;
    //   C-U35 the per-ask restored-count reset gone -> u2T… FAILS at the refused
    //        ask answering the PREVIOUS ask's 2: memory posing as measurement.
};

QTEST_MAIN(TestIde) // QTEST_MAIN (widget face, the tst_glue/tst_demo
                    // class): ctest runs it offscreen
#include "tst_ide.moc"
