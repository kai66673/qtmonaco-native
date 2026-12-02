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
#include <QCloseEvent> // car U2-2: the WINDOW close's refusal face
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
        const int tabsBefore = window_->editorCount();

        QDir().mkpath(temp_->filePath(QStringLiteral("other")));
        window_->openProject(temp_->filePath(QStringLiteral("other")));
        // A task from the OLD root never poses as this project's truth:
        QVERIFY(!window_->tasksConfigured());
        QCOMPARE(window_->taskCount(), 0);
        QCOMPARE(window_->problemCount(), -1); // the panel claim retires too
        QCOMPARE(window_->problemFeedCount(), 0);
        QCOMPARE(window_->taskOutputLineCount(), 0); // the pane retires
        QVERIFY(!window_->taskRunning());
        QCOMPARE(window_->editorCount(), tabsBefore); // a TAB CLOSE is not the
        window_->closeTabAt(0);                       // task's death face —
        QCOMPARE(window_->editorCount(), tabsBefore - 1); // a live run rides it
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

        // A FOREIGN producer writes its own table (ours kept, one row added) —
        // exactly what a hub-served document carries:
        QVector<CodeEditor::Diagnostic> withForeign = editor->diagnostics();
        CodeEditor::Diagnostic foreign;
        foreign.startLine = 0;
        foreign.startCol = 0;
        foreign.endLine = 0;
        foreign.endCol = 4;
        foreign.severity = CodeEditor::Severity::Hint;
        foreign.message = QStringLiteral("someone else's mark");
        foreign.source = QStringLiteral("hand-made");
        withForeign.append(foreign);
        editor->setDiagnostics(withForeign);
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
        // killed-task law, moved to the repository). The tab SURVIVES (document
        // lifetimes are the session's business), its MARKS go SILENT, and the
        // base cache is gone — a stripe computed against another project's base
        // is a LIE about this one, so silence is the only honest face.
        const I5Repo other = i5MakeRepo(
            {{QStringLiteral("other.txt"), QByteArray("fresh repo\n")}});
        i5WriteInRepo(other.root, QStringLiteral("other.txt"), "changed again\n");
        const QString otherFile = i5Abs(other.root, QStringLiteral("other.txt"));
        window_->openProject(other.root);
        QCOMPARE(window_->gitStatusCount(), 1); // the NEW root's truth only
        QVERIFY(window_->openFile(otherFile));
        CodeEditor* newEditor = window_->currentEditor();
        QVERIFY(newEditor);
        QCOMPARE(window_->changeCount(), 1); // the NEW root's marks
        for (int i = 0; i < window_->editorCount(); ++i) {
            CodeEditor* view = window_->editorAt(i);
            if (!view || view == newEditor)
                continue;
            QCOMPARE(view->baseMarksStatus(), CodeEditor::BaseMarksStatus::NoBase);
        }
        // AND THE OLD PATH'S FACE IS THE NEW ROOT'S ANSWER, never the old
        // repository's cached one. THE MECHANISM IS THE RE-ANSWER, not the erase:
        // the switch clears the face map AND the marks, and the manual re-arm then
        // runs for the SURVIVING tab against THIS project — whose repository does
        // not contain that file, so the NAME is "outside-repo". (The mutation
        // control that proves this car's switch law is the OTHER half: remove the
        // switch's `clearBaseText` loop and the surviving tab keeps striping
        // against a base from a repository this window no longer has — the pin
        // below that asserts every surviving view is NoBase is what fails. PLAN's
        // I5 record carries the run; the first control tried here, dropping the
        // map clear alone, was VACUOUS for exactly this reason and was retired.)
        QCOMPARE(window_->gitBaseFaceForPath(work), QStringLiteral("outside-repo"));
        // THE SURVIVING TAB OWNS THE FACE AND SAYS IT: its file is not in THIS
        // project, the tab is still open, and openFile (the one-tab door) focuses it
        // without re-reading the disk — so the read door answers the refusal out
        // loud instead of showing an empty gutter with no reason.
        QVERIFY(window_->openFile(work));
        QVERIFY(window_->currentEditor() != newEditor);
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

        // THE TWO CAPS MEET, and where they meet is where the switch's own
        // mark-silencing EARNS ITS KEEP. A project switch re-arms at most
        // kGitRearmMaxTabs of these 19 tabs, so the three past the cap can only be
        // silenced by the switch's OWN `clearBaseText` loop — the re-arm's refusal
        // path never reaches them. Drop that loop and the pin below FAILS (the
        // past-cap tabs keep stripeing against a base from a repository this window
        // no longer has); drop the map clear alone and nothing fails, which is why
        // PLAN's record names THIS control and retired the other as vacuous. The
        // RECORDED LIMIT, stated rather than smoothed: a tab the cap skipped keeps
        // its marks until the next refresh or its own re-open, so after a HEAD move
        // its stripes describe the repository as of the LAST read.
        const I5Repo other = i5MakeRepo(
            {{QStringLiteral("other.txt"), QByteArray("a different project\n")}});
        window_->openProject(other.root);
        QCOMPARE(window_->editorCount(), tabs); // the TABS survive a switch (the
        for (int i = 0; i < window_->editorCount(); ++i) {  // session owns document
            CodeEditor* view = window_->editorAt(i);        // lifetimes, not the
            QVERIFY(view);                                  // tree: every one of
            QCOMPARE(view->baseMarksStatus(),               // the 19 goes silent,
                     CodeEditor::BaseMarksStatus::NoBase);  // cap-skipped ones
            QCOMPARE(view->baseChanges().size(), 0);        // included
        }
        // AND THE FACE DOOR TELLS WHY for a tab the cap never re-armed: the answer
        // is the ABSENT reading — the old entry died with the switch and the cap
        // meant nobody wrote a new one, so the door says "no-blob" ("nothing was
        // ever read for this path HERE"), NOT the old root's "armed" and NOT a
        // stripe. RECORDED LIMIT, pinned rather than smoothed: a tab the cap skipped
        // never gets the sharper "outside-repo" name that the re-armed tabs get,
        // because naming it would be a blob read the cap refused. PLAN's record
        // carries the pair: the cap bounds the spawns and buys both names a test
        // can read.
        QCOMPARE(window_->gitBaseFaceForPath(i5Abs(repo.root, names.last())),
                 QStringLiteral("no-blob"));
        QCOMPARE(window_->gitBaseFaceForPath(i5Abs(repo.root, names.first())),
                 QStringLiteral("outside-repo")); // the FIRST tab WAS re-armed
    }                                              // (inside the cap): the new
                                                   // root answers with the sharper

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
        window_->openProject(temp_->filePath(QStringLiteral("proj2")));
        QVERIFY(!window_->inlayZeroFaceShown());
        CodeEditor* afterSwitch = window_->currentEditor();
        QVERIFY(afterSwitch); // the TAB survived (car I5's project-switch law)
        // and with it the hub's fed bit: the switch retires the APP's faces,
        // not the session's registrations — the feed truth stands (openProject's
        // corrected comment names this exact reading).
        QVERIFY(window_->inlayHintsFedForActive());
        QCOMPARE(window_->inlayHintsPaintedForActive(), 0);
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
};

QTEST_MAIN(TestIde) // QTEST_MAIN (widget face, the tst_glue/tst_demo
                    // class): ctest runs it offscreen
#include "tst_ide.moc"
