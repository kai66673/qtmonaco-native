#include "IdeWindow.hpp"

#include "GitFace.hpp" // car I5: the read-only git face (the header shows only a
                       // fwd-decl, so QProcess and every git record stay inside
                       // THIS TU — the I0 fwd-decl law, a fourth time)
#include "RenameMap.hpp" // car I6 J2: the rename pairing (the same law — this TU
                         // is where the promoted `qmn::diff` layer is CONSUMED,
                         // and the header shows no diff type)
#include "SettingsChain.hpp" // GATE 5 car U2 machine U2-3: the settings chain reader
                             // (the GitFace/RenameMap law, a third time: the refusal
                             // vocabulary `settings-*` lives in ONE TU, and this
                             // window is its only owner)
#include "SessionFile.hpp" // GATE 5 car U2 machine U2-4: the SESSION file reader/writer
                           // (the same law a fourth time: the `session-` vocabulary lives
                           // in ONE TU, the window owns the POLICY, and the header names
                           // none of this reader's records — its mirror structs are the
                           // window's own, so a test cannot name a session record even by
                           // accident)
#include "fuzzy/FuzzyMatcher.hpp"
#include "glue/LspHub.hpp"
#include "glue/ProjectSession.hpp"
#include "lsp/DocumentSyncer.hpp" // car I3: the ENCODED decode — wire
#include "lsp/LspClient.hpp"      //   positions reconcile through the
#include "lsp/PositionConverter.hpp" // shelf's PUBLIC qmn_lsp link, and no
                                  // protocol/lsp value is ever STORED (the
                                  // header shows none: the I0 law stands)
#include "protocol/RpcClient.hpp" // the FeatureHandler's Reply unpacking,
                                  // inside this TU's lambdas only
#include "search/SearchEngine.hpp"
#include "view/CodeDocument.hpp" // car I3: the clamp math reads the model
#include "view/CodeEditor.hpp"
#include "view/CodeEditorOptions.hpp" // car I4: the output pane's knobs (readOnly
                                      // and soft wrap are OPTIONS doors — the
                                      // view keeps those setters private)

#include <QAction>
#include <QCheckBox>
#include <QCloseEvent> // car I4: the runner's window-close death
#include <QDir>
#include <QDockWidget>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument> // car I4: .qmn/tasks.json (the app reads its OWN
                         // config file — the shelf owns no task door)
#include <QJsonObject>
#include <QProcess> // car I4: the runner (QProcess is QtCore and the app
                    // layer is where a process belongs; the type NEVER
                    // crosses a public door — the I0 law rides; car I5's git
                    // face keeps its OWN QProcess use inside GitFace.cpp)
#include <QPainter> // car I5: the tree's status ink (a delegate paints over Qt's
#include <QStyledItemDelegate> // own tree — zero view API, and the color is a
                               // table the doors read, never a paint-time guess)
#include <QRegularExpression> // car I4: the problem matcher
#include <QSaveFile> // car U2-2: THE SAVE DOOR WRITES ATOMICALLY (a temp in the
                     // target's own directory + ONE rename): half-written bytes in
                     // the user's file are damage, not a face, and its error() is the
                     // WHICH-kind evidence the save- vocabulary is built from
#include <QSet>
#include <QUrl>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QShortcut>
#include <QStatusBar>
#include <QTimer> // car U0: the tab door's zero-delay face post. This TU has
                  // built QTimers since car I4 on a TRANSITIVE include; spelled
                  // out now that singleShot is load-bearing at a new site (the
                  // portability-trap habit this repo records everywhere).
#include <QTabBar>
#include <QTabWidget>
#include <QTreeWidget>
#include <QTreeView>
#include <QVBoxLayout>

#include <algorithm>
#include <functional>

namespace qmn::app {

using qmn::view::TextPosition; // the header's EditorSettings.hpp already
                               // carries the CodeEditor `using` (the
                               // MainWindow pattern)

namespace {

// THE LINE-ENDING FOLD, ONE HOME IN THIS TU (GATE 4 car I5 grew it from a
// loader detail into a NAMED helper — the git base needs the SAME fold, see
// armGitBaseForPath, and two spellings of one fold is how a gutter starts
// lying about a Windows checkout). THIS IS NOT A PROMOTION: both users live in
// this file, and the promotion law (car boundaries, own record, second-user
// tripwire across files) is untouched — the demo's own copy stays its own.
QString normalizeLineEndings(QString text)
{
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    return text;
}

// The demo's loader law, replicated (UTF-8, CRLF/CR normalized to LF):
// the two app copies are deliberate at I0 size — this helper earning a
// THIRD home (or a bug-fix divergence) is the second-user tripwire that
// promotes it to an app-level util. Promotion only ever happens at a
// car boundary with its own record (the GATE 4 promotion law).
QString readTextFile(const QString& path, QString* error)
{
    QFileInfo info(path);
    if (!info.isFile()) {
        *error = QStringLiteral("это не файл");
        return {};
    }
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = file.errorString();
        return {};
    }
    return normalizeLineEndings(QString::fromUtf8(file.readAll()));
}

// car I5: the project tree's status ink, a delegate over QT's own plumbing (the
// I0 law of this dock — the tree stays QFileSystemModel + QTreeView, the app
// only ever ADDS a color):
//
// WHAT IT DOES: asks the window for the path's TREE FACE (a name from git's XY
// pair, see IdeWindow::gitTreeFaceForPath) and recolors the base style's text
// with the table behind that name. NOTHING ELSE: no invented label, no invented
// icon, no suffix text. The recorded deviation from VS Code's tree is exactly
// that — a file literally named "M .txt" keeps its name whole here, because a
// suffix the app appends to a NAME is a lie waiting to be edited back in.
//
// NO Q_OBJECT, and that is deliberate: this class has no signal or slot, and a
// .cpp-local Q_OBJECT class would drag in an #include "IdeWindow.moc" at the end
// of the TU for nothing. THE COST IS PINNED, NOT HIDDEN: metaObject() would
// report the BASE class for a Q_OBJECT-less subclass, so the "is the color path
// wired?" data face (IdeWindow::projectTreeDelegateName) proves the wiring with
// a dynamic_cast through QObject's own virtual table instead of a class NAME
// Qt never got to know.
class GitStatusDelegate : public QStyledItemDelegate {
public:
    GitStatusDelegate(IdeWindow* window, QFileSystemModel* model, QObject* parent)
        : QStyledItemDelegate(parent), window_(window), model_(model) {}

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
               const QModelIndex& index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        const QColor ink =
            IdeWindow::gitTreeColorFor(window_->gitTreeFaceForPath(model_->filePath(index)));
        if (ink.isValid()) { // invalid = the DEFAULT palette: a clean or
            opt.palette.setColor(QPalette::WindowText, ink); // unranked file
            opt.palette.setColor(QPalette::Text, ink);      // paints exactly as
        }                                                   // Qt's tree did
        QStyledItemDelegate::paint(painter, opt, index); // the BASE draws the
    }                                                   // icon, the name and the
                                                        // selection — the app
                                                        // adds an INK, nothing
                                                        // more
    // TEARDOWN: the delegate is Qt-PARENTED to the tree, so it dies in the
    // QObject base dtor — AFTER ~IdeWindow's member phase destroyed git_. A
    // paint during that window is impossible (no event loop runs inside a
    // destructor), and the pointer it asks is the window itself, still alive as
    // a QMainWindow base. Recorded here because the ORDER is the reason.
private:
    IdeWindow* window_;
    QFileSystemModel* model_;
};

constexpr int kRowRole = Qt::UserRole + 1; // the leaf item's row index
constexpr int kOutlineMaxRetries = 10;     // car I3: the outline's bounded
                                           // wait for a server still finishing
                                           // its handshake

// car I3: the outline's OWN refresh policy (the shelf's tenth door has no
// auto-feed by design — the app owns the WHEN; PLAN's opening record).
constexpr int kOutlineDebounceMs = 600;

// ---- car I4: the runner's + the matcher's frozen numbers (PLAN's opening
// record; tst_ide pins the CAPS and the faces, never a wall-clock) ----
// terminate → kill escalation grace. Short enough to be a UI truth the user
// waits through, long enough for a child that handles SIGTERM to answer.
constexpr int kStopGraceMs = 1500;
// The pane's paced whole-text replace (a build log arrives in bursts; one
// replace per burst, and a FINAL one at the run's end).
constexpr int kOutputFlushMs = 60;
// THE TWO PROBLEM CAPS are CLASS constants next to the pane's kOutputMaxLines
// in the header — the same posture that lets a test NAME the cap it pins. Their
// faces (the panel summary's "ещё N не показаны" and the
// run summary's "(матчер пропустил N)") are pinned
// in tst_ide::i4ProblemRowAndFeedCapsCountAndShowTheSkipped.
// THE PRODUCER TAG on every task-fed diagnostic (the post-1.8.0 opaque
// `source` field is exactly a producer label — the DapHub merge mechanism
// keys by it, and the app rides the same idiom with its own tag).
constexpr char kTaskSourceTag[] = "qmn-tasks";
// The config file's home (the lsp.json fold's layout precedent, ONE door
// deeper: .qmn/<name>.json under the project root).
constexpr char kTasksConfigName[] = ".qmn/tasks.json";
// GATE 5 car U2 machine U2-3: the settings file's home in the SAME config door
// (the layout precedent, spelled once — a path written twice is a path that drifts).
constexpr char kSettingsConfigName[] = ".qmn/settings.json";
constexpr char kWorkspaceRootToken[] = "${WORKSPACE_ROOT}";

// GATE 5 car U2 machine U2-2: the honest no-op face of a CLOSE ask with no tab open
// (the F7-outside-diff precedent — a loud status line, never a silent shrug). TWO
// close commands now make that ask (the guarded one and the palette's named escape),
// so the sentence lives HERE, in one place, instead of being typed twice (the git
// chrome's two-sources defect is the reason this shape exists at all).
QString noOpenTabFace()
{
    return QStringLiteral("Нет открытой вкладки");
}

// GATE 5 car U2 machine U2-4: THE SESSION STATUS WORDS — the reader's enum turned into
// the WORD a pin names. One switch, EVERY reader enumerator written out on purpose (the
// car U2-3 drift guard re-spent: a new reader state fails to compile HERE rather than
// falling through to a default that would pose as a reading). The words are face
// vocabulary, not prose: `sessionReadStatus()`/`sessionWriteStatus()` hand them out and
// `tst_ide` compares them as strings, exactly as it compares the `save-`/`close-`/
// `settings-` names. `session-absent` is deliberately NOT a refusal name (the settings
// table's face column: absence is a STATUS), and the ghost-name leg keeps it out.
QString sessionStatusWord(SessionFile::Status status)
{
    switch (status) {
    case SessionFile::Status::Absent: return QStringLiteral("absent");
    case SessionFile::Status::Applied: return QStringLiteral("applied");
    case SessionFile::Status::Refused: return QStringLiteral("refused");
    case SessionFile::Status::Written: return QStringLiteral("written");
    case SessionFile::Status::WriteRefused: return QStringLiteral("write-refused");
    }
    return QStringLiteral("unknown"); // unreachable while the enum is what it is; named
                                      // so the switch above stays the whole reading
}

} // namespace

IdeWindow::IdeWindow(QWidget* parent)
    : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("qtmonaco-native \u2014 \u0418\u0414\u0415 (\u0434\u0435\u043c\u043e)"));
    resize(1200, 760);

    tabs_ = new QTabWidget(this);
    tabs_->setTabsClosable(true);
    tabs_->setMovable(true);
    connect(tabs_, &QTabWidget::tabCloseRequested, this, &IdeWindow::closeTabAt);
    setCentralWidget(tabs_);

    // G2 law inherited whole: the document session is ALWAYS on, hub or
    // no hub (registry + suffix table + config fold are the app's own
    // needs; the tabs are its presentation).
    session_ = std::make_unique<qmn::glue::ProjectSession>();

    // car I5: the git face, created HERE and empty until a project door runs.
    // Every git fact reaches the outside world through this window's read doors;
    // the object itself never escapes the header (a fwd-decl member, the I0 law).
    git_ = std::make_unique<GitFace>();
    // ONE HOME FOR THE READ CAPS: the window names them, the face enforces them
    // (I4's cap law — a constant a test can NAME, enforced where the cost is
    // paid). setGitCapsForTest re-hands smaller numbers so a pin can make a cap
    // FIRE without a 4 MiB fixture on disk.
    git_->setLimits(kGitBlobMaxBytes, kGitStatusMaxEntries, kGitWaitTimeoutMs);

    // car I6 J2: the rename pairing, created next to the face it reads its rows
    // from. It is NOT part of GitFace — the face stays a client of NO qmn layer
    // (three read-only calls, plain strings); this is the window's consumer of the
    // PROMOTED diff layer, holding the policy the layer must not own (threshold,
    // caps, refusal names). Same cap law: the window names the numbers, the map
    // enforces them, and `setRenameCapsForTest` re-hands smaller ones so a pin can
    // make a cap FIRE without a 21-file scratch repo.
    renames_ = std::make_unique<RenameMap>();
    renames_->setLimits(kRenameCandidateMax, kRenamePairMax,
                        kRenameMinSimilarityPermille);

    // GATE 5 car U2 machine U2-3: the settings chain, created HERE like the git face
    // and the rename map before it (fwd-decl member, the I0 law). The chain is
    // stateless between reads; the window keeps the merged TEMPLATE and the per-layer
    // faces, and the chain reads the environment (XDG_CONFIG_HOME / HOME) at EVERY
    // ask, never cached — a cached path is how a swapped-and-restored test leg starts
    // pinning the wrong layer (car I5's PATH-swap law, spent on an env var).
    settings_ = std::make_unique<SettingsChain>();

    // The project dock: Qt's OWN tree plumbing (QFileSystemModel +
    // QTreeView) — the only qmn code here is the open-on-double-click.
    // Nothing to promote: the tree is a view of the filesystem, the
    // engine's the engine's. Car I5 adds ONE thing and it is app code, not
    // qmn code: a delegate that recolors the base text by git's status (the
    // face and the color are TABLES behind doors — the test pins those, and the
    // wiring itself through projectTreeDelegateName(); no pixels anywhere).
    fileModel_ = new QFileSystemModel(this);
    fileModel_->setReadOnly(true);
    projectTree_ = new QTreeView(this);
    projectTree_->setModel(fileModel_);
    projectTree_->setHeaderHidden(true);
    projectTree_->setItemDelegateForColumn(
        0, new GitStatusDelegate(this, fileModel_, projectTree_));
    connect(projectTree_, &QTreeView::doubleClicked, this, [this](const QModelIndex& index) {
        const QString path = fileModel_->filePath(index);
        if (!path.isEmpty() && QFileInfo(path).isFile())
            openFile(path);
    });
    auto* projectDock = new QDockWidget(QStringLiteral("Проект"), this);
    // THE OBJECT NAME IS LOAD-BEARING, not decoration, and it joined this dock at car
    // U2 machine U2-4 for one reason: `QMainWindow::saveState()` keys each dock by its
    // objectName, and an unnamed dock gets a warning plus a state entry that
    // `restoreState()` cannot find again. The session file's `window` block IS that
    // stream (owner answer 3: tabs + `saveState()`), so an unnamed dock would be saved
    // as a fact and restored as a guess. Names are stable for the same reason the file
    // format's version is: renaming one retires every old session's dock block.
    projectDock->setObjectName(QStringLiteral("qmn.dock.project"));
    // car I5's LOUD face, the outline label's shape: the project dock carries
    // its OWN truth line, because the SHARED status bar is not a dock's home
    // (tst_ide's project-message pin from car I3 is the reason this never
    // posts there), and "why is there no gutter on this file" must be readable
    // without a guess.
    auto* projectPanel = new QWidget(projectDock);
    auto* projectLayout = new QVBoxLayout(projectPanel);
    projectLayout->setContentsMargins(4, 4, 4, 4);
    projectLayout->setSpacing(2);
    gitSummaryLabel_ = new QLabel(projectPanel);
    gitSummaryLabel_->setWordWrap(true);
    projectLayout->addWidget(gitSummaryLabel_);
    projectLayout->addWidget(projectTree_, 1);
    projectDock->setWidget(projectPanel);
    addDockWidget(Qt::LeftDockWidgetArea, projectDock);
    // THE LABEL AND THE DOOR ARE ONE SOURCE FROM THE FIRST PAINT: the text is
    // the no-project NAME's sentence, made by rebuildGitSummary like every other
    // face — a hand-written literal here would be a second truth to keep honest
    // (and the door would answer EMPTY while the label claimed something, which
    // is exactly the silence the car's refusal law refuses).
    rebuildGitSummary();
    refreshGitChrome();

    // The Find-in-Files dock (I1's panel): query row + options + the
    // result tree (file groups, matched-LINE leaves — a leaf row is one
    // activateSearchResult target).
    searchDock_ = new QDockWidget(QStringLiteral("Поиск по проекту"), this);
    searchDock_->setObjectName(QStringLiteral("qmn.dock.search")); // the SAME load-
    // bearing name law as the project dock (car U2-4): `saveState` keys a dock by its
    // objectName and `restoreState` looks it up by that key, so an unnamed dock is a
    // dock whose saved geometry cannot be found again — and the session file's `window`
    // block is exactly that stream
    auto* searchPanel = new QWidget(searchDock_);
    auto* searchLayout = new QVBoxLayout(searchPanel);
    auto* queryRow = new QHBoxLayout();
    searchEdit_ = new QLineEdit(searchPanel);
    searchEdit_->setPlaceholderText(QStringLiteral("\u0447\u0442\u043e \u0438\u0441\u043a\u0430\u0442\u044c"));
    auto* findButton = new QPushButton(QStringLiteral("\u041d\u0430\u0439\u0442\u0438"), searchPanel);
    queryRow->addWidget(searchEdit_, 1);
    queryRow->addWidget(findButton);
    searchLayout->addLayout(queryRow);
    auto* optionRow = new QHBoxLayout();
    auto* caseCheck = new QCheckBox(QStringLiteral("\u0420\u0435\u0433\u0438\u0441\u0442\u0440"), searchPanel);
    auto* wordCheck = new QCheckBox(QStringLiteral("\u0421\u043b\u043e\u0432\u043e \u0446\u0435\u043b\u0438\u043a\u043e\u043c"), searchPanel);
    auto* regexCheck = new QCheckBox(QStringLiteral("\u0420\u0435\u0433. \u0432\u044b\u0440\u0430\u0436\u0435\u043d\u0438\u0435"), searchPanel);
    optionRow->addWidget(caseCheck);
    optionRow->addWidget(wordCheck);
    optionRow->addWidget(regexCheck);
    optionRow->addStretch(1);
    searchLayout->addLayout(optionRow);
    resultsTree_ = new QTreeWidget(searchPanel);
    resultsTree_->setHeaderLabels({QStringLiteral("\u0424\u0430\u0439\u043b"),
                                   QStringLiteral("\u0421\u0442\u0440\u043e\u043a\u0430"),
                                   QStringLiteral("\u0421\u043e\u0434\u0435\u0440\u0436\u0438\u043c\u043e\u0435")});
    resultsTree_->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    resultsTree_->setRootIsDecorated(true);
    connect(resultsTree_, &QTreeWidget::itemDoubleClicked, this,
            [this](QTreeWidgetItem* item, int) {
                if (item->parent() && item->data(0, kRowRole).isValid())
                    activateSearchResult(item->data(0, kRowRole).toInt());
            });
    searchLayout->addWidget(resultsTree_, 1);
    searchDock_->setWidget(searchPanel);
    addDockWidget(Qt::BottomDockWidgetArea, searchDock_);

    // CONNECT-BEFORE-ANY-START (car E's law, paid at this door once):
    // the engine's refusal faces land synchronously inside start(), so
    // these connections exist from the ctor, before any runSearch.
    search_ = std::make_unique<qmn::search::SearchSession>(this);
    connect(search_.get(), &qmn::search::SearchSession::fileMatched, this,
            [this](const qmn::search::FileMatch& match) {
                appendResultRows(match);
            });
    connect(search_.get(), &qmn::search::SearchSession::finished, this,
            &IdeWindow::onSearchFinished);
    connect(findButton, &QPushButton::clicked, this, [this, caseCheck, wordCheck, regexCheck] {
        runSearch(searchEdit_->text(), caseCheck->isChecked(),
                  wordCheck->isChecked(), regexCheck->isChecked());
    });
    connect(searchEdit_, &QLineEdit::returnPressed, this,
            [findButton] { findButton->click(); }); // click() RE-EMITS
                                                    // clicked() — one slot
                                                    // serves both faces

    // ---- car I2: the file pool, the overlays, the chords, the registry.
    // POOL: the engine's LIST face (startList — LEDGER catch #2): names
    // only, contents never read. CONNECT-BEFORE-START rides THIS door
    // too — the pool's root refusals land synchronously inside
    // startList, and openProject can run before the window is shown.
    pool_ = std::make_unique<qmn::search::SearchSession>(this);
    connect(pool_.get(), &qmn::search::SearchSession::fileListed, this,
            &IdeWindow::onPoolFileListed);
    connect(pool_.get(), &qmn::search::SearchSession::finished, this,
            &IdeWindow::onPoolFinished);

    // The overlays are plain child widgets (never modal, never exec()ed —
    // the no-exec law): a QLineEdit + a QListWidget, hidden until a
    // chord/door raises them. itemActivated covers Enter AND double
    // click (one face, one slot); Esc closes through a child-scoped
    // shortcut so it never collides with the view's frozen Escape
    // (Escape = the view's own dismiss chord — it only reaches the
    // popup while the POPUP subtree has focus).
    quickOpenPop_ = makeOverlay(quickOpenEdit_, quickOpenList_,
                                QStringLiteral("\u0438\u043c\u044f \u0444\u0430\u0439\u043b\u0430"));
    palettePop_ = makeOverlay(paletteEdit_, paletteList_,
                              QStringLiteral("\u043a\u043e\u043c\u0430\u043d\u0434\u0430"));
    connect(quickOpenEdit_, &QLineEdit::textChanged, this,
            [this](const QString& text) { rankQuickOpen(text); });
    connect(paletteEdit_, &QLineEdit::textChanged, this,
            [this](const QString& text) { rankPalette(text); });
    connect(quickOpenList_, &QListWidget::itemActivated, this,
            [this](QListWidgetItem* item) { activateQuickOpen(quickOpenList_->row(item)); });
    connect(paletteList_, &QListWidget::itemActivated, this,
            [this](QListWidgetItem* item) { runPaletteCommand(paletteList_->row(item)); });

    // THE THREE CHORDS — car I2's chord-table audit against the VIEW's
    // frozen keymap (the I2-stub law: never re-bind a frozen view
    // chord): the view binds Ctrl+A/C/V/X/Z/Y, Ctrl+D, Ctrl+Return,
    // Tab/BackTab, Escape, the arrows/Home/End/PageUp-PageDown (plain
    // and with Shift/Ctrl) and Delete/Backspace — NO Key_P and NO Key_W
    // ever appear in its table (tst_ide pins the mask face: the chords
    // reach the WINDOW while the EDITOR keeps focus and the document
    // text stays byte-identical). F7/Shift+F7 stay S1's diff-nav chords
    // — the IDE has no diff mode yet, so they ride UNBOUND here.
    auto* scQuickOpen = new QShortcut(QKeySequence(QStringLiteral("Ctrl+P")), this);
    connect(scQuickOpen, &QShortcut::activated, this, &IdeWindow::showQuickOpen);
    auto* scPalette = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+P")), this);
    connect(scPalette, &QShortcut::activated, this, &IdeWindow::showCommandPalette);
    auto* scCloseTab = new QShortcut(QKeySequence(QStringLiteral("Ctrl+W")), this);
    connect(scCloseTab, &QShortcut::activated, this, &IdeWindow::closeActiveTabCommand);

    // ---- GATE 5 car U2 machine U2-2: THE SAVE CHORD. Ctrl+S is the one chord this
    // car adds, and the CHORD-MASK AUDIT ran on it (the I2 law, one more leg): the
    // view's frozen keymap binds NO `Qt::Key_S` EVER — a scan of its table for the
    // `S` identifier piece finds only `Key_Shift` and `Key_ScrollLock`, never a
    // `Key_S` case label, bare or with modifiers — so Ctrl+S reaches the WINDOW with
    // the editor's own state untouched. tst_ide pins that leg WITH its negative
    // control (a bare `s` MUST type into the document, or "the view typed nothing"
    // is vacuous), and this chord's PRESENCE is pinned as data the way car I5 pinned
    // the revert's ABSENCE. THE CLOSE-WITHOUT-SAVING ESCAPE ADDS NO CHORD AT ALL: a
    // destructive act is a door + a palette row, never a mistype away (I5's law,
    // spent a second time).
    auto* scSave = new QShortcut(QKeySequence(QStringLiteral("Ctrl+S")), this);
    connect(scSave, &QShortcut::activated, this, [this] { saveActiveFile(); });

    // ---- car I3: the outline dock, its refresh policy, the LSP chords and
    // the two feature overlays. The overlays are plain children again (the
    // I2 no-exec law), and their Esc is CHILD-scoped (WidgetWithChildren-
    // Shortcut) so the view's frozen Escape chord stays the editor's own.
    buildOutlineDock();
    outlineDebounce_ = new QTimer(this);
    outlineDebounce_->setSingleShot(true);
    outlineDebounce_->setInterval(kOutlineDebounceMs);
    connect(outlineDebounce_, &QTimer::timeout, this,
            [this] { refreshOutline(); });
    // THE OUTLINE'S REFRESH LAW: a tab switch or a file-open-then-focus
    // rides currentChanged (addTab sets the index), an edit re-arms the
    // debounce per tab (addEditorTab), the dock button + the palette
    // command + the manual door are the explicit asks. NOTHING auto-pulls
    // per keystroke (the tenth door carries the ask, the outline owns the
    // WHEN — PLAN's opening decision, spelled in code here).
    connect(tabs_, &QTabWidget::currentChanged, this,
            [this] { refreshOutline();
                     noteInlayFaceAtTabDoor(); }); // GATE 5 U0: the tab door
                                                  // is the app's face trigger
                                                  // (the hub's 300 ms feed
                                                  // debounce is its half)
    const auto addEsc = [this](QWidget* pop) {
        auto* esc = new QAction(pop);
        esc->setShortcut(QKeySequence(Qt::Key_Escape));
        esc->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        connect(esc, &QAction::triggered, this, &IdeWindow::closeOverlay);
        pop->addAction(esc);
    };
    renamePop_ = new QWidget(this);
    renamePop_->setVisible(false);
    {
        auto* lay = new QVBoxLayout(renamePop_);
        lay->setContentsMargins(6, 6, 6, 6);
        renameEdit_ = new QLineEdit(renamePop_);
        renameEdit_->setPlaceholderText(
            QStringLiteral("\u043d\u043e\u0432\u043e\u0435 \u0438\u043c\u044f \u00b7 Enter \u2014 \u043f\u0440\u0438\u043c\u0435\u043d\u0438\u0442\u044c"));
        lay->addWidget(renameEdit_);
        connect(renameEdit_, &QLineEdit::returnPressed, this,
                [this] { commitRename(renameEdit_->text()); });
        addEsc(renamePop_);
    }
    actionsPop_ = new QWidget(this);
    actionsPop_->setVisible(false);
    {
        auto* lay = new QVBoxLayout(actionsPop_);
        lay->setContentsMargins(6, 6, 6, 6);
        actionsList_ = new QListWidget(actionsPop_);
        lay->addWidget(actionsList_, 1);
        connect(actionsList_, &QListWidget::itemActivated, this,
                [this](QListWidgetItem* item) {
                    runCodeAction(actionsList_->row(item));
                });
        addEsc(actionsPop_);
    }

    // THE FIVE NEW CHORDS (the I2 chord-table audit rides: the view's frozen
    // keymap binds F7/Shift+F7 among function keys — Key_F12 and Key_F2
    // NEVER appear in it — and Ctrl+letters, so plain Ctrl+period is free
    // too; the I2 trio and S1's F7 pair are untouched, and tst_ide's
    // chord-mask tripwire grows these five legs).
    auto* scDefinition = new QShortcut(QKeySequence(Qt::Key_F12), this);
    connect(scDefinition, &QShortcut::activated, this,
            [this] { jumpToDefinition(); });
    auto* scReferences = new QShortcut(QKeySequence(Qt::SHIFT | Qt::Key_F12),
                                       this);
    connect(scReferences, &QShortcut::activated, this,
            [this] { findReferences(); });
    auto* scRename = new QShortcut(QKeySequence(Qt::Key_F2), this);
    connect(scRename, &QShortcut::activated, this,
            [this] { openRenameOverlay(); });
    auto* scFormat = new QShortcut(
        QKeySequence(QStringLiteral("Shift+Alt+F")), this);
    connect(scFormat, &QShortcut::activated, this,
            [this] { formatDocument(); });
    auto* scActions = new QShortcut(QKeySequence(QStringLiteral("Ctrl+.")), this);
    connect(scActions, &QShortcut::activated, this,
            [this] { showCodeActions(); });

    // ---- car I4: the output pane (the stub's dogfood bet, ON), the task
    // picker, the runner's two timers, and the two task chords.
    //
    // THE OUTPUT PANE IS AN EDITOR — CodeEditor under the M19 readOnly lock.
    // The lock refuses every USER edit gesture at the front door (typing/IME,
    // paste/cut/drop, undo/redo, the Ctrl word-delete, find/replace ACTIONS,
    // Tab indent) while the PROGRAMMATIC setPlainText door stays unlocked —
    // that is how the log lands — and copy() is unlocked too: a locked pane
    // is still copyable, which is the whole point of a build log. The pane is
    // NOT a document tab (no session registration: it names no file), and the
    // tail follow is app-side arithmetic over the I1 public setSelection door
    // + the view's OWN public reveal channel, revealAt(…, Minimal): ZERO new
    // view API and no ledger entry (the opening audit's answer, PLAN). Soft
    // wrap ON because a build line is long; line numbers OFF because a log's
    // line numbers mean nothing.
    outputDock_ = new QDockWidget(QStringLiteral("Вывод задач"), this);
    outputDock_->setObjectName(QStringLiteral("qmn.dock.output")); // the same name law
    // (car U2-4), and here it matters twice: the pane is a REAL editor whose geometry a
    // person may have resized on purpose
    {
        auto* panel = new QWidget(outputDock_);
        auto* lay = new QVBoxLayout(panel);
        lay->setContentsMargins(4, 4, 4, 4);
        auto* head = new QHBoxLayout();
        auto* clearBtn = new QPushButton(QStringLiteral("Очистить"), panel);
        outputSummaryLabel_ = new QLabel(
            QStringLiteral("задачи: ни одна ещё не запускалась"), panel);
        outputSummaryLabel_->setWordWrap(true);
        head->addWidget(clearBtn);
        head->addWidget(outputSummaryLabel_, 1);
        lay->addLayout(head);
        outputEditor_ = new CodeEditor(panel);
        // THE LOCK rides its M19 door — readOnly is an OPTIONS knob (the view
        // keeps setReadOnly private), which is also how the 15-knob settings
        // template spells it: the app owns this editor, so the app sets the
        // knob on its own options object.
        outputEditor_->options()->setReadOnly(true);
        outputEditor_->options()->setSoftWrapEnabled(true); // a build line is
                                                            // long
        outputEditor_->setLineNumbersMode(CodeEditor::LineNumbersMode::Off);
        outputEditor_->setOverviewRulerEnabled(false);
        lay->addWidget(outputEditor_, 1);
        outputDock_->setWidget(panel);
        connect(clearBtn, &QPushButton::clicked, this,
                [this] { clearTaskOutput(); });
        addDockWidget(Qt::BottomDockWidgetArea, outputDock_);
    }

    // THE PICKER: the third popup on the I2 overlay law whole (a plain child,
    // never exec()ed; Esc CHILD-scoped so the view's frozen Escape stays the
    // editor's own; itemActivated covers Enter AND double click).
    taskPickerPop_ = makeOverlay(taskPickerEdit_, taskPickerList_,
                                 QStringLiteral("имя задачи"));
    connect(taskPickerEdit_, &QLineEdit::textChanged, this,
            [this](const QString& text) { rankTaskPicker(text); });
    connect(taskPickerList_, &QListWidget::itemActivated, this,
            [this](QListWidgetItem* item) {
                activateTask(taskPickerList_->row(item));
            });
    // NO addEsc HERE — and that is a bug the drill caught, not a style choice:
    // makeOverlay ALREADY wires the child-scoped Esc QAction (the quick-open and
    // palette popups are built by it), and adding a SECOND QAction with the same
    // shortcut in the same context makes the shortcut map AMBIGUOUS — Qt then
    // matches NEITHER, the Escape falls through to the QLineEdit (which consumes
    // it as its own undo/clear), and the popup never closes. The picker's Esc leg
    // in tst_ide is the tripwire for this. (renamePop_/actionsPop_ call addEsc
    // because they are hand-built, not makeOverlay popups — each ends up with
    // exactly ONE Esc action, which is the invariant.)

    // THE RUNNER'S TIMERS (created in the CTOR, before any run — the
    // connect-before-any-start law car E paid at this window's door): the
    // paced pane replace, and the terminate→kill escalation grace.
    taskFlushTimer_ = new QTimer(this);
    taskFlushTimer_->setSingleShot(true);
    taskFlushTimer_->setInterval(kOutputFlushMs);
    connect(taskFlushTimer_, &QTimer::timeout, this,
            [this] { flushTaskOutput(); });
    taskStopTimer_ = new QTimer(this);
    taskStopTimer_->setSingleShot(true);
    taskStopTimer_->setInterval(kStopGraceMs);
    connect(taskStopTimer_, &QTimer::timeout, this, [this] {
        if (taskProc_ && taskProc_->state() != QProcess::NotRunning)
            taskProc_->kill(); // the escalation's witness is the app's OWN
    });                        // stopped face — a stubborn child has no voice

    // THE TWO NEW CHORDS, mask-free and audited AT OPENING (the I2/I3
    // precedent; the tripwire grows two legs): the view's frozen keymap binds
    // NO Key_B and NO Key_R EVER (its Ctrl switch's cases are Home/End/
    // Left/Right/Delete/Down/Up/A/D/Return/Enter and its `default:` IGNORES
    // the event — the exact mechanism that let I2's Ctrl+P/Ctrl+W and I3's
    // Ctrl+. through) and its QKeySequence:: matches carry an EXACT modifier
    // set. Ctrl+Shift+B runs the default task; Ctrl+Shift+R raises the picker.
    auto* scRunDefault = new QShortcut(
        QKeySequence(QStringLiteral("Ctrl+Shift+B")), this);
    connect(scRunDefault, &QShortcut::activated, this,
            [this] { runDefaultTask(); });
    auto* scTaskPicker = new QShortcut(
        QKeySequence(QStringLiteral("Ctrl+Shift+R")), this);
    connect(scTaskPicker, &QShortcut::activated, this,
            [this] { showTaskPicker(); });

    // ---- car I5: the change-navigation chords. Alt+J / Alt+K are VS Code's own
    // gutter-navigation pair, and the CHORD-MASK AUDIT ran on them (the I2 law,
    // two more legs): the view's frozen keymap has NO `case Qt::Key_J` and NO
    // `case Qt::Key_K` ANYWHERE in it — not bare, not with modifiers — and its
    // modifier catch-all ignores anything it does not name, so both chords reach
    // the WINDOW with the editor's own state intact. tst_ide's tripwire pins
    // that, the same shape as the I2/I3/I4 legs.
    // THE REVERT HAS NO CHORD. A destructive act gets a door + a palette command
    // in v1 and is SAID out loud, never discovered by a mistype (PLAN's opening
    // decision, spelled here so the next reader looks for a chord and finds the
    // reason instead of an oversight).
    auto* scNextChange = new QShortcut(QKeySequence(QStringLiteral("Alt+J")), this);
    connect(scNextChange, &QShortcut::activated, this, [this] { gotoNextChange(); });
    auto* scPrevChange = new QShortcut(QKeySequence(QStringLiteral("Alt+K")), this);
    connect(scPrevChange, &QShortcut::activated, this, [this] { gotoPreviousChange(); });

    registerBuiltInCommands();

    statusLabel_ = new QLabel(this);
    statusBar()->addPermanentWidget(statusLabel_);
    updateStatusLabel();
}

// Out of line: the unique_ptr members (LspHub, SearchSession) need the
// complete types HERE, and the header deliberately never shows them
// (the AGENTS app-header law: fwd-decls only). car I4 adds a BODY: a
// running task must die HERE, before ~QObject takes the child away and
// before the widgets a finished-run handler would touch go away (the same
// teardown-safety posture car E spelled around the hub).
IdeWindow::~IdeWindow()
{
    killRunningTask();
}

// car I4: the window-close half of the runner's death law (the dtor above
// covers a delete; a real close goes through HERE).
void IdeWindow::closeEvent(QCloseEvent* event)
{
    // GATE 5 car U2 machine U2-2, answer 1: THE WINDOW NEVER DISCARDS DIRTY BUFFERS.
    // A close with any dirty tab is IGNORED and named, with the COUNT shown (the
    // counted-face law) — the user resolves each tab through the save door or the
    // palette's named escape, and the count is what makes that actionable. The
    // consequence is recorded, not hidden: quitting with N dirty tabs takes the
    // escape N times, because v1 has no "close all" door and inventing one would be
    // a destruction with no ask behind it.
    const int dirty = dirtyTabCount();
    if (dirty > 0) {
        noteCloseFace(QStringLiteral("close-dirty"), dirty);
        postCloseFace();
        event->ignore();
        return; // a REFUSED close kills NOTHING either: a running task stays running
                // (car I4's death rides an ACCEPTED close only, and the user who sees
                // "не закрывается" still has their build going)
    }
    // GATE 5 car U2 machine U2-4: THE SESSION WRITE AT THE CLOSE. It sits AFTER the
    // dirty guard above, which is the whole reason a written session can assume an ALL-
    // CLEAN tab set — machine U2-2's guard already refused to close a single dirty tab,
    // so the file never stores a caret into an unsaved buffer (the law PLAN's U2-4
    // opening record wrote BEFORE the code). It sits BEFORE the task kill so the task's
    // own death testimony is the last word in the status channel, and it can fail:
    // `session-write-failed` is a face the read doors carry, and a close is never
    // blocked by it — refusing to let a window close because its session file would not
    // write would make the file the master of the user.
    writeSessionFile();
    killRunningTask();
    event->accept();
}

bool IdeWindow::openProject(const QString& dirPath)
{
    const QString newRoot = QDir(dirPath).absolutePath();

    // ======== GATE 5 car U2 machine U2-4: THE SESSION HALF OF THIS SAME DOOR ========
    // The one-door law this window has held since car I0 (the tree, the pool, the
    // outline, the git face, the tasks file and — since U2-3 — the settings chain ALL
    // re-arm here and nowhere else) now carries its tab memory too. Four laws, each the
    // owner's answer at this machine's opening (2026-12-03), and the ORDER of this
    // function is the face:
    //
    //  1. NOTHING MUTATES BEFORE THE GUARD (Ф1-a). The switch CLOSES tabs; closing a
    //     dirty tab without an ask is exactly the act machine U2-2's guard refuses, and
    //     v1 has no modal asker — so THE REFUSAL IS THE ASK: `switch-dirty` plus the
    //     COUNT, and no write, no close, no tree change. (THE READ IS NOT A MUTATION,
    //     which is why it runs early and not after the guard: the closing set cannot be
    //     decided without knowing the list, and reading a file changes nothing. Car I5's
    //     "refused burst keeps its marks" posture is the same shape — a read that refused
    //     is a FACE, not an act.)
    //  2. THE LEAVING ROOT'S FILE IS WRITTEN BEFORE ITS TABS CLOSE — the tabs are the
    //     only place its truth still lives (answers 1-B + 3-B: the strip ends up holding
    //     EXACTLY the new project's list, so everything else closes and would be lost).
    //     A session WRITE refusal never blocks the switch: a side effect that cannot
    //     land is a face, not a reason to strand a person on the wrong project.
    //  3. THE READ'S REPORT IS ATTACHED EVEN WHEN THE SWITCH REFUSES (the reason is
    //     spelled where the attach happens: the read HAPPENED, so its face is true, and
    //     a switch that found two faults showing only one of them swallows a refusal).
    //  4. THE DOCK BLOCK IS RESTORED BEFORE THE TABS AND THE TABS BEFORE GIT — spelled
    //     where it happens, with the measurement that makes it load-bearing (the
    //     viewport is the DOCKS' size here, and `refreshGit()` arms the marks of the
    //     tabs that are OPEN when it runs).
    SessionFile::Data restore;
    SessionFile::Report readRep;
    const bool sameRoot = (!projectRoot_.isEmpty() && projectRoot_ == newRoot);
    // THE ONE MIRRORING SITE for the read half (the `SettingsLayerFace` map's role,
    // re-spent): a lambda inside the member's body, because the window's mirror struct is
    // PRIVATE and `SessionFile`'s records are visible only in this TU — the header names
    // neither, which is what makes "a test never names a reader record" structural. The
    // status WORD comes from the file-local map below, whose switch writes out every
    // reader enumerator so a new reader state fails to compile HERE (U2-3's drift guard).
    auto attachRead = [&](const SessionFile::Report& r) {
        sessionRead_.status = sessionStatusWord(r.status);
        sessionRead_.refusal = r.refusal;
        sessionRead_.reasons = r.reasons; // THE WHY HALF. This line was MISSING when the
        // first pins ran, and the drill caught it as a PRODUCT defect, not a pin defect:
        // the sentence builder already wrote `ОТКАЗ (name): <reasons>` and the counted
        // `ещё N` clause rides the same list, but an empty mirror made that whole half
        // UNPRINTABLE — a refusal that names the kind and hides the row/key-level truth
        // is exactly the "a face that hides a count hides the size of the problem" class
        // car I4/I5/I6 refuse. The mirror carries every field the report ships, and a
        // field with no mirror channel is a field that does not exist to the user.
        sessionRead_.listed = r.tabs;
        sessionRead_.capSkipped = r.capSkipped;
        // NO `tabSkipped` HERE, and that is not an omission: a row the app could not OPEN
        // is a finding only the WINDOW can make (this reader never opens a file), so the
        // count and the path list belong to the mirror and are produced at the one place
        // that tries — `applySessionRestore`, which clears and refills them per read.
        sessionRead_.stateCarried = r.stateCarried;
        sessionRead_.stateRestored = r.stateRestored;
        sessionRead_.notes = r.notes;
    };
    SessionFile::read(newRoot, sessionMaxTabs_, &restore, &readRep);
    // THE READ REPORT IS ATTACHED BEFORE THE GUARD RUNS, and that placement is a law of
    // its own, not tidiness: the app DID read that file, so its face is true whether or
    // not the switch commits. A switch that refuses while ALSO finding a broken session
    // file would otherwise show only its own half and swallow the other — and a swallowed
    // refusal is exactly what this whole gate refuses. So these doors report the LAST
    // READ, wherever it was aimed (the door's own comment says that to a test writer),
    // while a refused switch still changes no tab, no file and no tree.
    attachRead(readRep);
    sessionTabsRestored_ = 0; // the pair moves together: a fresh read next to a stale
                              // restore count would let a test add two switches' numbers
    // THE WINDOW'S OWN SKIP COUNTERS, RESET HERE AND NOWHERE ELSE — the same one-author
    // law as the line above, and a control's subject (C-U28 puts the clear back inside
    // `applySessionRestore`, where it used to sit, and u2X's per-ask leg dies with it).
    // A row the app could not OPEN is this door's finding, not the reader's, so the
    // reader's `attachRead` cannot reset it; and resetting it in the applier made the
    // number belong to an ACT instead of an ASK, which the identity round trip exposed:
    // a same-root ask re-derives its list from the strip and never touches the dead rows,
    // so it must answer «не открыто 0», not the previous ask's 2. A count that survives
    // an ask that attempted nothing is a MEMORY posing as a measurement.
    sessionRead_.tabSkipped = 0;
    sessionRead_.skippedPaths.clear();

    // ---- WHICH TABS SURVIVE, decided before anything mutates ----
    // The strip's new invariant is «the strip holds exactly the current project's
    // session list», so a tab survives iff the list names it. Two fallbacks are named,
    // not guessed:
    //   * the SAME root asked again: the live strip IS that root's list (this door is
    //     about to write it), so nothing closes and nothing opens twice — the switch is
    //     an identity round trip, and the pins read it that way;
    //   * a REFUSED read degrades the closing rule to the STRUCTURAL one (paths under
    //     the new root). An unreadable list cannot vouch for a set of tabs, and
    //     pretending it did would close tabs on the strength of a file the app just
    //     refused. The degradation is a pinned face, never a silence.
    QStringList keepPaths;
    if (sameRoot) {
        for (int i = 0; i < tabs_->count(); ++i)
            keepPaths << tabPathAt(i);
    } else if (readRep.status == SessionFile::Status::Applied) {
        for (const SessionFile::Tab& t : restore.tabs)
            keepPaths << t.path;
    } else {
        for (int i = 0; i < tabs_->count(); ++i) {
            const QString p = tabPathAt(i);
            if (!p.isEmpty() && p.startsWith(newRoot + QLatin1Char('/')))
                keepPaths << p;
        }
        if (readRep.status == SessionFile::Status::Refused) {
            // THE DEGRADATION, named in the face rather than left to a reader's
            // inference: the sentence says WHICH rule closed the tabs and WHY the list
            // could not be trusted, and u2S's leg pins it beside its own control (the
            // file made REFUSED while the same tree made it APPLIED).
            readRep.notes << QStringLiteral(
                "закрытие по правилу корня: список не заслуживает доверия");
            attachRead(readRep); // the degradation is part of the FACE, not a comment:
                                  // u2S's control leg reads this note and the refusal
                                  // NAME together, in one sentence
        }
    }
    QVector<int> closing;
    if (!guardSessionSwitch(keepPaths, &closing))
        return false;

    // ---- THE LEAVING PROJECT'S FILE, from the tabs that still carry its truth ----
    // The strip's invariant means EVERY open tab belongs to the project being left, so
    // the whole strip is its list — including a tab whose path sits OUTSIDE the root,
    // which the owner's rule stores as an ABSOLUTE token (that is what gives the
    // absolute half of the path rule a PRODUCER instead of leaving it dead code).
    // `projectRoot_` is still the OLD root here — the re-target happens below — so this
    // one door writes exactly one file, in exactly the right place.
    if (!projectRoot_.isEmpty()) {
        writeSessionFile(); // the policy + the write + the mirror, ONE body
        if (sameRoot) {
            // THE IDENTITY ROUND TRIP: the file just written IS the strip's truth, so
            // the restore half re-applies the strip's own numbers rather than the file's
            // — the same values, read back from the strip rather than re-parsed. The
            // pin that gives this leg teeth is u2R's (a tab dragged out of order keeps
            // its NEW position across the same-root ask).
            QStringList p;
            QVector<int> l, c, f;
            QString active;
            const int rows = collectSessionTabs(&p, &l, &c, &f, &active);
            restore.tabs.clear();
            for (int i = 0; i < rows; ++i) {
                SessionFile::Tab t;
                t.path = p[i];
                t.line = l[i];
                t.col = c[i];
                t.firstVisible = f[i];
                restore.tabs.append(t);
            }
            restore.activePath = active;
            restore.stateVersion = SessionFile::kStateVersion;
            restore.dockState = saveState(SessionFile::kStateVersion);
        }
    }

    // ---- CLOSE the closing set, DESCENDING so the surviving indices stay honest ----
    // Every tab in this set is CLEAN — the guard above refused otherwise — so the
    // ORDINARY guarded door is the route: the app never reaches past `close-dirty`, and
    // if the guarded door ever refused here, the guard and the closer would be two
    // opinions about dirtiness (the two-sources class) instead of one.
    // THE LOOP COUNTS DOWN, THE DOOR GETS THE SAVED INDEX — and the difference is a
    // defect the drill caught with teeth (u2S's structural-rule leg): a closing set is
    // NOT always a prefix of the strip, so closing `i` instead of `closing[i]` closed a
    // tab the rule had just SAVED and left one it had judged to close. Descending over
    // the saved indexes is what keeps the earlier indexes valid as tabs disappear.
    for (int i = closing.size() - 1; i >= 0; --i)
        closeTabAt(closing.at(i));

    // The switch COMMITTED: the switch face is cleared (a stale refusal never poses as
    // this switch's truth) and the restore count starts at zero for the list about to be
    // applied. The READ report stays as attached above: this switch is the read's author.
    sessionSwitchFace_.clear();
    sessionSwitchDirty_ = 0;

    projectRoot_ = newRoot;
    fileModel_->setRootPath(dirPath);
    projectTree_->setRootIndex(fileModel_->index(dirPath));
    // The session's root + config fold ride the SAME door (the demo set
    // the root at the first openPath because it had no project concept;
    // the IDE knows the root earlier — openProject IS the concept).
    session_->setWorkspaceRoot(projectRoot_);
    session_->loadConfig(); // no .qmn/lsp.json: silent, the tables stand
    // GATE 5 car U2 machine U2-3: the SETTINGS half of the SAME one-config-door law
    // (openProject IS the project concept — the tree, the pool, the outline, the git
    // face and the tasks file all re-arm here, and now the settings chain does too,
    // answer 4: the project-open door PLUS the palette's ONE re-read row, NEVER a
    // watcher and NEVER a timer). The read lands EARLY — before git, the outline or
    // any later face can act on a stale template — and reloadSettings() pushes the
    // merged template onto every already-open tab exactly like a re-read does. The
    // project-open read does NOT post to the shared status bar: the summary DOOR is
    // its face, and the project's own message owns that bar at this moment (car I3's
    // outline-steal lesson, riding every chrome that has joined since).
    reloadSettings();
    // car I4: the task half of the SAME door (the config FILE is the door —
    // app code reads its own file, the shelf owns nothing here). THE LAW OF
    // THIS SEAM: a running task DIES at a project switch (the pool-replacement
    // seam's process sibling), and its pane + problems + diagnostics retire
    // with it — a task from the old root never poses as this project's truth.
    // THE ORDER IS THE FACE: retire the finished run's faces FIRST, then kill —
    // a LIVE run's death overwrites them with its own testimony (kTaskExitCrashed
    // + "прервана", killRunningTask's comment spells why). A switch that killed
    // and then reset to "pending" would erase the very face that proves the kill.
    clearProblemFeed(QStringLiteral("смена проекта"));
    taskLog_.clear();
    taskHiddenLines_ = 0;
    taskExitCode_ = kTaskExitPending;
    taskElapsedMs_ = -1;
    taskPendingBytes_.clear();
    if (outputEditor_)
        outputEditor_->setPlainText(QString());
    // (the label is NOT reset here — killRunningTask names the run in its own
    // testimony; a finished run's label retires in the branch below)
    const bool killedLive = killRunningTask(); // writes the killed run's face
    if (!killedLive)
        taskRunLabel_.clear(); // a FINISHED run's label retires with the run;
                               // a KILLED one stays named in the summary —
                               // "задача «build» прервана" is the switch's own
                               // testimony that a live process was ended here
    readTasksConfig();
    // ======== THE SESSION RESTORE, and its ORDER is measured, not stylistic ========
    // THE DOCK BLOCK FIRST. Measured at this machine's opening: the tab's VIEWPORT in
    // this window is set by the dock layout, not by the window size (the editor showed
    // 27 slots while the window was resized from 400 to 600 px tall — the extra height
    // went to the docks). A scroll anchor is a number of SLOTS, so restoring it before
    // the docks would apply it to a viewport that stops existing one statement later.
    // `restoreState(bytes, storedVersion)` hands back the PAIR the file carried, and the
    // FALSE it answers is `session-state-version`'s only producer (measured: `saveState`
    // stamps its own version; restoring under a different number answers FALSE and
    // restores NOTHING). The tabs still restore in that case — a dock block that will
    // not load is not a reason to lose a person's files.
    if (!restore.dockState.isEmpty())
        sessionRead_.stateRestored = restoreState(restore.dockState, restore.stateVersion);
    // THEN THE TABS, before the git half: `refreshGit()` arms the base marks of the OPEN
    // tabs, so a tab that arrives after it would sit without a gutter until the next git
    // ask — the car I5 arming door is the reason this sits HERE and not at the end.
    {
        QStringList rp;
        QVector<int> rl, rc, rf;
        for (const SessionFile::Tab& t : restore.tabs) {
            rp << t.path;
            rl << t.line;
            rc << t.col;
            rf << t.firstVisible;
        }
        applySessionRestore(rp, rl, rc, rf, restore.activePath);
    }
    // car I5: the GIT half of the SAME door — the one-config-door law moved from
    // a file the app reads to a repository the app asks (openProject IS the
    // project concept; the tree, the pool, the outline and the git face all
    // re-arm here and nowhere else). Three laws in one block:
    //  - re-targeting RETIRES everything the old root produced: setProjectRoot
    //    clears the probe, the status map and the whole base cache (an old
    //    repository never poses as this project's truth — the killed task's
    //    sibling law, spelled a few lines above);
    //  - the MARKS of already-open tabs go too: a stripe computed against another
    //    project's base is a lie about this one. (WHICH tabs are open at this point is
    //    CAR U2-4's business, and this is the site where car I5's wording got corrected
    //    rather than quietly kept: I5 wrote «the tabs SURVIVE a project switch (document
    //    lifetimes are the session's business, not the tree's)», and that half is now
    //    FALSE — the switch writes the leaving root's session file and CLOSES its tabs,
    //    so at this line the strip already holds the NEW root's restored list. What
    //    survives a switch is unchanged (the hub, its feeds, the documents it still
    //    owns); what changes is WHICH tabs the strip carries, and the flip is pinned as a
    //    NAMED PAIR in `tst_ide`, never as a silent edit of I5's pin.);
    //  - then the ONE project-level status read (measured 3.7-5.0 ms, git
    //    2.56.1) and the base re-arm of the open tabs, cap and all.
    git_->setProjectRoot(projectRoot_);
    gitBaseFaceByPath_.clear();
    renameArmedFrom_.clear(); // car I6 J2: a base armed from ANOTHER project's
                              // path is the same lie, one level deeper (the
                              // from-path truth is per-project like the rest)
    inlayZeroFaceShown_ = false; // GATE 5 car U0: the zero-paint status face is
                                 // ONE message per PROJECT-open — a new project
                                 // re-arms the right to one. THE FACE READ AS
                                 // WRITTEN HERE (and corrected at the drill): the
                                 // hub and its feeds SURVIVE a switch (documents
                                 // are the session's business — car I5's tab law,
                                 // spelled a few lines above for the git marks),
                                 // so this latch reset is the nag's ONLY guard,
                                 // not a retirement of any hint truth; the advice
                                 // clause's detector, by contrast, reads the NEW
                                 // root (a .clangd of the old project never
                                 // quiets a message about the new one).
    for (int i = 0; i < tabs_->count(); ++i)
        if (CodeEditor* editor = editorAt(i))
            editor->clearBaseText(); // silence, not a refusal: a base the app
                                     // armed is the app's to take away
    refreshGit();
    // The quick-open pool re-arms at the SAME door the tree re-arms
    // (openProject IS the project concept): cancel-and-restart lands in
    // onPoolFinished — the engine retires walk_ BEFORE the emit, so a
    // restart inside that signal is the engine's own sanctioned face.
    kickPoolWalk(projectRoot_);
    // THE PROJECT LINE, one builder (`projectLineText`): the root, plus the session's
    // face WHEN it has one. Composing it here in one place is the cure for car I5's
    // two-sources defect — a caller that assembles the sentence by hand is a second
    // opinion about what the switch did.
    statusBar()->showMessage(projectLineText());
    // car I3: a project switch may have folded a NEW server in — the
    // outline re-asks at the same door the tree and the pool re-arm at (and
    // with no hub yet it clears LOUD, which is the honest pre-lsp face).
    refreshOutline();
    return true; // THE COMMITTED SWITCH. Two faces, no third: `false` means the guard
                 // refused and NOTHING mutated (no write, no close, no tree), and `true`
                 // means the strip now carries this root's list — with a session WRITE
                 // refusal possibly standing inside the face, because a side effect that
                 // could not land never made the switch impossible (the owner's answer to
                 // follow-up Ф1, spelled at the door). THIS LINE HAD A HISTORY: the first
                 // build after the machine's surgery left it OFF — `control reaches end of
                 // non-void function` — and the very next thing that happened was a
                 // SIGSEGV inside `openProject` at the fleet's FIRST slot, before any
                 // session pin existed. A missing return on a door that grew a bool is
                 // exactly the class of defect the void→bool widening invites, so the
                 // fleet gets the warning as a law: when a door's return type changes,
                 // grep its `return` set before anything else. (The compiler said it out
                 // loud the moment the TU was re-built with warnings visible; the Release
                 // build's own output had scrolled past it.)
}

bool IdeWindow::openFile(const QString& path)
{
    const QString absolute = QFileInfo(path).absoluteFilePath();

    // The one-tab-per-path law: a re-open FOCUSES (never a second
    // registration, never a second didOpen — car D's JOIN story needs
    // TWO views first, and the IDE does not offer that face yet; when
    // it does, that is a recorded feature, not a silent duplicate).
    for (int i = 0; i < tabs_->count(); ++i) {
        if (tabs_->tabBar()->tabData(i).toString() == absolute) {
            tabs_->setCurrentIndex(i);
            statusBar()->showMessage(QStringLiteral("\u0412\u043a\u043b\u0430\u0434\u043a\u0430 \u0443\u0436\u0435 \u043e\u0442\u043a\u0440\u044b\u0442\u0430 \u2014 \u0444\u043e\u043a\u0443\u0441: %1")
                                         .arg(QFileInfo(absolute).fileName()));
            return true;
        }
    }

    QString error;
    const QString text = readTextFile(path, &error);
    if (!error.isEmpty()) {
        // Non-modal, the demo's drivability law whole.
        statusBar()->showMessage(QStringLiteral("\u041d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c \u043e\u0442\u043a\u0440\u044b\u0442\u044c \u00ab%1\u00bb: %2")
                                     .arg(path, error));
        return false;
    }
    addEditorTab(absolute, text);
    return true;
}

void IdeWindow::setLspEnabled(bool enabled)
{
    if (enabled == (hub_ != nullptr))
        return;
    if (!enabled) {
        // The demo's order byte-for-byte: sweep the view-side popups by
        // hand (nobody is left to hide them), detach the session's raw
        // pointer BEFORE the hub dies, ~LspHub does the honest wire
        // teardown.
        for (int i = 0; i < tabs_->count(); ++i) {
            if (CodeEditor* editor = editorAt(i)) {
                editor->hideCompletionList();
                editor->hideHover();
            }
        }
        session_->attachHub(nullptr);
        hub_.reset();
        // car I3: with the key down, NOTHING can answer — the outline goes
        // empty LOUDLY (a stale tree never poses as current) and the six
        // feature summaries retire with the key. The generation bump
        // retires an answer still on the wire (its handler now drops it).
        outlineDebounce_->stop();
        ++outlineGeneration_;
        clearOutlineRows(QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u044b: LSP-\u0441\u0435\u0440\u0432\u0435\u0440 \u043d\u0435 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0451\u043d"));
        jumpSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0445\u043e\u0434: LSP-\u043a\u043b\u044e\u0447 \u043e\u043f\u0443\u0448\u0435\u043d");
        renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435: LSP-\u043a\u043b\u044e\u0447 \u043e\u043f\u0443\u0448\u0435\u043d");
        formatSummary_ = QStringLiteral("\u0444\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435: LSP-\u043a\u043b\u044e\u0447 \u043e\u043f\u0443\u0448\u0435\u043d");
        actionsSummary_ = QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u044f: LSP-\u043a\u043b\u044e\u0447 \u043e\u043f\u0443\u0448\u0435\u043d");
        statusBar()->showMessage(QStringLiteral("LSP: \u0441\u0435\u0440\u0432\u0435\u0440\u044b \u043e\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d\u044b"));
        return;
    }
    hub_ = std::make_unique<qmn::glue::LspHub>(); // built-in specs; the
                                                  // session replays its
                                                  // already-read config
    session_->attachHub(hub_.get());
    statusBar()->showMessage(QStringLiteral("LSP: \u0432\u043a\u043b\u044e\u0447\u0451\u043d (\u0441\u043f\u0435\u043a\u0438 \u0438\u0437 \u043a\u043e\u0440\u043e\u0431\u043a\u0438)"));
}

int IdeWindow::editorCount() const
{
    return tabs_->count(); // addEditorTab only ever makes CodeEditor tabs
}

CodeEditor* IdeWindow::editorAt(int index) const
{
    return qobject_cast<CodeEditor*>(tabs_->widget(index));
}

CodeEditor* IdeWindow::currentEditor() const
{
    return qobject_cast<CodeEditor*>(tabs_->currentWidget());
}

void IdeWindow::addEditorTab(const QString& path, const QString& text)
{
    auto editor = std::make_unique<CodeEditor>();
    editor->setPlainText(text);
    // GATE 5 car U2 machine U2-2 — LEDGER CATCH #6'S OTHER HALF. `setPlainText`
    // DOES leave a document modified (the replace bracket closes through the
    // document's edit trio — pinned at the view layer by
    // tst_codeeditor::documentModifiedLifecycleIsMarkSavedBounded), so a LOADED tab
    // has to be told it is saved, or every tab in the IDE is dirty forever and the
    // dirty marker, the save door and the session's dirty flag all mean nothing.
    // `markSaved()` is the document's OWN public door (no API widening — the catch's
    // own prescription), and the load pattern is the documented set-then-markSaved.
    // NO autosave anywhere rides on this: the app writes ONLY at the save door, at
    // the settings door and at the session door (U2-3/U2-4), never on a timer.
    editor->document()->markSaved();

    // GATE 7 car P (the owner's RULE A in app vocabulary): the gutter face
    // ranks the SOURCE first — the build's marks outrank the debugger's,
    // which outrank every language server's (an unlisted label shares one
    // last rank); severity orders inside one source. The labels are the
    // buckets' names: "qmn-tasks" is the app's own tag, "dap" is the
    // shelf's bucket label (DapHub stamps it) — a third producer joins the
    // rank list here or simply lands last, which is the honest default.
    editor->setDiagnosticSourcePriority(
        {QString::fromLatin1(kTaskSourceTag), QStringLiteral("dap")});

    CodeEditor* raw = editor.release(); // the tab owns it from here

    // GATE 5 car U2 machine U2-3: every new tab rides the window's TEMPLATE, applied
    // through the EXISTING `applySettings` door (car U0's mirrored pair — ZERO new
    // view API). The gate opening's law reads "project settings apply to all open
    // editors AND later ones": the open half is reloadSettings' loop, THIS line is
    // the "later ones" half. It lands before the session open and the git arm so the
    // first frame already carries the font/zoom/theme. And U0's
    // TEMPLATE-then-live-act law rides this exact seam: a palette cycle of
    // `inlayHintsMode` done a minute ago is a live act NEW tabs do not inherit (they
    // ride the FILE's value), and a settings re-read overwrites the live cycle with
    // the file's value — the file is the template, the cycle is on top of it, and the
    // reverse never happens because the chain never writes (U0's never-write law).
    applySettings(raw, settingsTemplate_);

    // CAR I3 ORDER LAW (the outline's first ask depends on it): the SESSION
    // open lands BEFORE the tab becomes current. tabs_->addTab() emits
    // currentChanged, and the outline refresh riding that signal asks the hub
    // about the CURRENT document — an ask that reaches the hub before the
    // document is registered is a "not registered" refusal the outline's
    // retry law cannot tell apart from a real one (no syncer to wait on).
    // Register first, then raise the tab: the first ask then rides either a
    // Ready server or the bounded still-starting wait.
    const QString language = session_->languageForSuffix(QFileInfo(path).suffix());
    if (!language.isEmpty())
        raw->setLanguage(language);
    if (!session_->openDocument(raw, path)) {
        const QString retry = session_->languageForSuffix(QFileInfo(path).suffix());
        if (!retry.isEmpty())
            raw->setLanguage(retry); // the demo's honest duplicate face
                                     // (grammar rides, registry stays)
    }
    // car I4: a standing task feed CATCHES UP on a newly opened tab (the
    // DapHub join analogue, app-side): the problems are the RUN's truth, not
    // the tab's, so opening the file a compiler complained about shows the
    // squiggle immediately — no re-run asked. The merge reads THIS view's own
    // decoration table (a foreign producer may already own rows in it).
    if (!problems_.isEmpty())
        mergeTaskDiagnostics(raw, path);

    // car I5: THE BASE IS ARMED AT THE TAB DOOR, before the tab is added — the
    // first paint of a new tab either has its stripes or says out loud why it
    // has none; nothing flashes. This is ONE blob read per file-open (measured
    // 2.7-4.3 ms), the second of the car's "at most two spawns per file open",
    // and the ONLY route to a base: `GitFace::headBlob` is a read, the marks are
    // the view's own arithmetic from here on, and no keystroke ever spawns again.
    armGitBaseForPath(raw, path);

    const int index = tabs_->addTab(raw, QFileInfo(path).fileName());
    tabs_->tabBar()->setTabData(index, path);
    // car U2-2: the label is the SAME builder's output from the first frame (the
    // document is clean at this point, so the tab shows its plain name — and this is
    // the ONE place a tab label is ever written, so "clean" is never a second
    // opinion elsewhere).
    refreshTabLabelFor(raw);

    connect(raw, &CodeEditor::cursorMoved, this, &IdeWindow::updateStatusLabel);
    connect(raw, &CodeEditor::selectionChanged, this, &IdeWindow::updateStatusLabel);
    // car U2-2 answer 5: the DIRTY MARKER rides the DOCUMENT's own transition signal
    // (modificationChanged fires ONLY on transitions, so a keystroke in an already
    // dirty tab costs no label write). Keyed by the EDITOR, never by an index —
    // indexes SHIFT when a tab closes, and a stale index would relabel a stranger.
    connect(raw->document(), &qmn::view::CodeDocument::modificationChanged, this,
            [this, raw] { refreshTabLabelFor(raw); });
    // car I3's refresh law: an edit re-arms the outline's debounce (the ask
    // lands a beat after the last keystroke — never per keystroke).
    connect(raw, &CodeEditor::textChanged, this, [this] {
        if (hub_)
            outlineDebounce_->start();
    });

    tabs_->setCurrentIndex(index);
}

bool IdeWindow::closeTabAt(int index)
{
    return closeTabAtAllowingDirty(index, false);
}

bool IdeWindow::closeTabWithoutSaving(int index)
{
    return closeTabAtAllowingDirty(index, true);
}

// GATE 5 car U2 machine U2-2, answer 1: CLOSING NEVER DISCARDS QUIETLY. The guarded
// door refuses a DIRTY tab BY NAME (`close-dirty`) and closes NOTHING — the same
// shape car I5 built for a destructive act: the ask is refused loudly, the face is a
// NAME a test can read, and the ONLY route past it is the explicit escape below (a
// palette row, NO chord, so a mistype can never throw work away). The count is part
// of the face (the counted-face law): "закрыть нельзя, есть N несохранённых" is more
// actionable than "нельзя".
bool IdeWindow::closeTabAtAllowingDirty(int index, bool allowDirty)
{
    CodeEditor* page = qobject_cast<CodeEditor*>(tabs_->widget(index));
    if (!page)
        return false; // no such tab: NO face invented for a non-event
    const bool dirty = page->document() && page->document()->isModified();
    if (dirty && !allowDirty) {
        noteCloseFace(QStringLiteral("close-dirty"), dirtyTabCount());
        postCloseFace();
        return false;
    }
    if (dirty) {
        // The NAMED escape ran (the palette row / closeTabWithoutSaving). The act is
        // still recorded in the face — a destruction nobody writes down is the class
        // of invention this train refuses — and the tab's OWN name rides the sentence.
        noteCloseFace(QStringLiteral("close-discarded"), 1,
                      QFileInfo(tabs_->tabBar()->tabData(index).toString()).fileName());
        postCloseFace();
    }
    tabs_->removeTab(index); // does NOT delete: the editor does, now
    session_->closeDocument(page);
    page->deleteLater();
    updateStatusLabel();
    return true;
}

// ---- GATE 5 car U2 machine U2-2: THE SAVE FACE (LEDGER catch #6's answer) ----

namespace {

// THE WHICH-KIND MAPPING (car I5's vocabulary law: a refusal names WHICH failure,
// never a bare "failed") — AND THESE NAMES CAME FROM A MEASUREMENT, not from the
// enum's spelling. A scratch probe over Qt 6.12's `QSaveFile` (uid 1000, never
// root, so a chmod actually bites) walked the paths the IDE can reach and read
// WHICH kind Qt reports AT THE STAGE that failed. The witnesses ride PLAN's U2-2
// record; the shape of the table comes from them:
//   the target's directory is gone          -> OpenError   "No such file or directory"
//   the target's directory is not writable  -> OpenError   "Permission denied"
//   a path component is a file              -> OpenError   "Not a directory"
//   the existing file is read-only          -> WriteError  "Existing file … is not writable"
//   a DIRECTORY stands at the target path   -> WriteError  "Filename refers to a directory"
//   the final rename loses a forced race    -> RenameError "Is a directory"
// So an app name carries the STAGE plus Qt's kind, and Qt's own sentence rides the
// evidence half of the summary: the user reads WHICH thing refused in the system's
// own words beside the kind this app named. THREE corrections this measurement made
// AT THE SITE, all recorded in PLAN's U2-2 block: the opening's
// `unreadable-dir`/`save-dir-missing` became `save-open-failed` (the app sees an
// OPEN failure, not a verdict ABOUT the directory); `save-permission` DROPPED — no
// path this app can walk hands it that kind, and a name no code produces is exactly
// the class this car refuses (the kind is not lost: it rides the evidence half);
// and `save-rename-failed` does NOT cover "a directory stands at the path" — that
// face answers `save-target-unwritable`, measured, not assumed.
QString saveFaceForFailure(bool atCommit, QFileDevice::FileError err)
{
    if (!atCommit) {
        // open() said no. The observed kinds are OpenError (the directory the temp
        // file needs is gone or unusable) and WriteError (Qt checks the EXISTING
        // target first: a read-only file, a directory standing in the way).
        switch (err) {
        case QFileDevice::WriteError: return QStringLiteral("save-target-unwritable");
        default: return QStringLiteral("save-open-failed");
        }
    }
    // commit() said no: the bytes were handed over and the LANDING failed.
    switch (err) {
    case QFileDevice::RenameError: return QStringLiteral("save-rename-failed");
    case QFileDevice::WriteError: return QStringLiteral("save-write-failed");
    default: return QStringLiteral("save-commit-failed");
    }
}

} // namespace

bool IdeWindow::saveActiveFile()
{
    CodeEditor* editor = currentEditor();
    const QString path = currentTabPath();
    if (!editor || path.isEmpty())
        return refuseSaveFace(QStringLiteral("save-no-tab"), QStringLiteral("нет активной вкладки с файлом"));
    // THE READ-ONLY LOCK IS RESPECTED, not bypassed (the M19 lock is an OPTIONS knob,
    // read back through options()->isReadOnly()): writing around a lock the app itself
    // put on the view would make the lock a lie.
    if (editor->options()->isReadOnly())
        return refuseSaveFace(QStringLiteral("save-readonly"), QFileInfo(path).fileName());
    // ANSWER 3: A CLEAN DOCUMENT WRITES NOTHING. No bytes, no mtime change, and no
    // silent clobber of whatever the disk holds right now; the face says so.
    if (!editor->document()->isModified()) {
        noteSaveFace(QStringLiteral("save-unchanged"), QFileInfo(path).fileName());
        statusBar()->showMessage(saveSummary());
        return true;
    }
    // ANSWER 2: a VANISHED file is WRITTEN, and the outcome calls itself a CREATE.
    // (A refusal would strand the edits: v1 has no save-as door.) The create is
    // bounded to the path this tab already read — the app never invents a path.
    const bool existed = QFileInfo(path).exists();
    QSaveFile out(path); // ATOMIC: temp in the target's own dir + one rename. Half a
                         // file in the user's tree is damage, not a face.
    if (!out.open(QIODevice::WriteOnly))
        return refuseSaveFace(saveFaceForFailure(false, out.error()), out.errorString());
    out.write(editor->toPlainText().toUtf8());
    if (!out.commit())
        return refuseSaveFace(saveFaceForFailure(true, out.error()), out.errorString());
    noteSaveFace(existed ? QStringLiteral("save-written") : QStringLiteral("save-created"),
                 QFileInfo(path).fileName());
    // ANSWER 6: the document's OWN door, NOT LspHub::saveDocument. The hub's door
    // would also run willSaveWaitUntil, whose reply EDITS the document —
    // asynchronously, i.e. possibly after our bytes are already on disk, splitting
    // buffer from file and making the tab dirty again. A server edit nobody asked for
    // is car I3's refused class ("v1 never runs a server's arbitrary will"); the
    // server already holds every keystroke through didChange, so nothing is lost.
    editor->document()->markSaved();
    refreshTabLabelFor(editor); // the marker goes away with the saved state
    statusBar()->showMessage(saveSummary());
    return true;
}

// THE SENTENCE, built in exactly ONE place from the stored name + evidence (the git
// chrome's two-sources defect is the reason this shape exists: the status bar, the
// palette printout and the test pins all read THIS string).
QString IdeWindow::saveSummary() const
{
    if (saveFace_.isEmpty())
        return QStringLiteral("сохранение: ещё не спрашивали");
    if (saveFace_ == QLatin1String("save-written"))
        return QStringLiteral("сохранено: %1").arg(saveDetail_);
    if (saveFace_ == QLatin1String("save-created"))
        return QStringLiteral("файла не было — создан заново: %1").arg(saveDetail_);
    if (saveFace_ == QLatin1String("save-unchanged"))
        return QStringLiteral("писать нечего (уже сохранено): %1").arg(saveDetail_);
    if (saveFace_ == QLatin1String("save-no-tab"))
        return QStringLiteral("сохранение отказано (save-no-tab): %1").arg(saveDetail_);
    if (saveFace_ == QLatin1String("save-readonly"))
        return QStringLiteral("сохранение отказано (save-readonly): вкладка «%1» под блокировкой только-для-чтения")
                   .arg(saveDetail_);
    // THE FOUR WRITE-SIDE NAMES (save-open-failed / save-target-unwritable /
    // save-rename-failed / save-commit-failed) all carry Qt's OWN sentence as the
    // evidence half — this app names the KIND and the stage, the system supplies the
    // reason, in one line. That is also why the mapping has no `save-permission`
    // name: the kind ("Permission denied") rides THIS half, and a name no path in
    // this app produces is the class of name this car refuses (see the probe
    // witnesses above).
    return QStringLiteral("сохранение отказано (%1): %2").arg(saveFace_, saveDetail_);
}

QString IdeWindow::closeSummary() const
{
    if (closeFace_ == QLatin1String("close-dirty"))
        return QStringLiteral("закрыть нельзя (close-dirty): несохранённых вкладок — %1")
                   .arg(closeDirtyCount_);
    if (closeFace_ == QLatin1String("close-discarded"))
        return QStringLiteral("закрыто без сохранения (close-discarded): %1").arg(closeDetail_);
    return QStringLiteral("закрытие: отказа не было");
}

void IdeWindow::postCloseFace()
{
    statusBar()->showMessage(closeSummary());
}

void IdeWindow::noteSaveFace(const QString& name, const QString& detail)
{
    saveFace_ = name;
    saveDetail_ = detail;
}

bool IdeWindow::refuseSaveFace(const QString& name, const QString& detail)
{
    noteSaveFace(name, detail);
    statusBar()->showMessage(saveSummary());
    return false;
}

void IdeWindow::noteCloseFace(const QString& name, int dirtyCount, const QString& detail)
{
    closeFace_ = name;
    closeDirtyCount_ = dirtyCount;
    closeDetail_ = detail;
}

bool IdeWindow::tabDirtyAt(int index) const
{
    CodeEditor* editor = editorAt(index);
    return editor && editor->document() && editor->document()->isModified();
}

QString IdeWindow::tabLabelAt(int index) const
{
    return index >= 0 && index < tabs_->count() ? tabs_->tabBar()->tabText(index) : QString();
}

int IdeWindow::dirtyTabCount() const
{
    int n = 0;
    for (int i = 0; i < tabs_->count(); ++i)
        if (tabDirtyAt(i))
            ++n;
    return n;
}

// THE ONE LABEL BUILDER (answer 5's face pinned as data): `● name` while the tab's
// document is modified, plain `name` when it is not. Every writer of a tab label
// goes through here, so there is no second opinion about what "dirty" looks like.
void IdeWindow::refreshTabLabelFor(CodeEditor* editor)
{
    if (!editor)
        return;
    const int index = tabs_->indexOf(editor);
    if (index < 0)
        return; // the view is already off the tab strip (a close in flight)
    const QString path = tabs_->tabBar()->tabData(index).toString();
    const QString name = path.isEmpty() ? tabs_->tabBar()->tabText(index)
                                        : QFileInfo(path).fileName();
    const bool dirty = editor->document() && editor->document()->isModified();
    const QString label = dirty ? QStringLiteral("\u25cf ") + name : name;
    if (tabs_->tabBar()->tabText(index) != label)
        tabs_->tabBar()->setTabText(index, label);
}

void IdeWindow::runSearch(const QString& text, bool caseSensitive,
                          bool wholeWord, bool isRegex)
{
    if (search_->running())
        search_->cancel(); // the engine's reentry law: one walk at a
                           // time; the cancelled walk's partial rows
                           // stay (the panel's truth up to that stop)

    results_.clear();
    resultRows_.clear();
    resultsTree_->clear();
    problemRowMap_.clear(); // car I4: a new producer takes the panel whole
    resultsProducer_ = QStringLiteral("search"); // the panel's producer
                                                 // truth (I3: the same panel
                                                 // is the references face)

    if (projectRoot_.isEmpty()) {
        searchSummary_ = QStringLiteral(
            "\u041f\u043e\u0438\u0441\u043a: \u0441\u043d\u0430\u0447\u0430\u043b\u0430 \u043e\u0442\u043a\u0440\u043e\u0439\u0442\u0435 \u043f\u0440\u043e\u0435\u043a\u0442");
        statusBar()->showMessage(searchSummary_);
        return;
    }

    qmn::search::SearchQuery query;
    query.text = text;
    query.caseSensitive = caseSensitive;
    query.wholeWord = wholeWord;
    query.isRegex = isRegex;
    search_->start(projectRoot_, query);
    // Refusal faces land SYNCHRONOUSLY right here (onSearchFinished has
    // been connected since the ctor — car E's connect-before-start law).
}

void IdeWindow::cancelSearch()
{
    search_->cancel(); // the truth lands through onSearchFinished
}

bool IdeWindow::searchRunning() const
{
    return search_->running();
}

void IdeWindow::appendResultRows(const qmn::search::FileMatch& match)
{
    const int fileIndex = results_.size();
    results_.append(match);

    const QString shown = projectRoot_.isEmpty()
        ? match.filePath
        : QDir(projectRoot_).relativeFilePath(match.filePath);
    auto* fileItem = new QTreeWidgetItem(resultsTree_);
    fileItem->setText(0, shown);
    fileItem->setText(2, QStringLiteral("\u0441\u0442\u0440\u043e\u043a: %1")
                            .arg(match.lines.size()));
    for (int li = 0; li < match.lines.size(); ++li) {
        const qmn::search::LineMatch& line = match.lines.at(li);
        auto* lineItem = new QTreeWidgetItem(fileItem);
        lineItem->setText(1, QString::number(line.line + 1)); // 1-based
                                                              // DISPLAY;
                                                              // the row's
                                                              // engine
                                                              // line is
                                                              // 0-based
        lineItem->setText(2, line.lineText);
        lineItem->setData(0, kRowRole, resultRows_.size());
        resultRows_.append({fileIndex, li});
    }
    fileItem->setExpanded(true);
}

void IdeWindow::onSearchFinished(int scanned, int matchedFiles, int totalMatches,
                                 int skipped, const QString& stopReason)
{
    // The Russian UX, one truth two faces (status bar + the searchSummary()
    // door tst_ide reads). The engine's MACHINE reason rides verbatim
    // inside the refusal/limit faces — the human text never erases the
    // truth the engine told.
    if (stopReason.isEmpty()) {
        searchSummary_ = QStringLiteral(
            "\u041d\u0430\u0439\u0434\u0435\u043d\u043e %1 \u0441\u043e\u0432\u043f\u0430\u0434\u0435\u043d\u0438\u0439 \u0432 %2 \u0444\u0430\u0439\u043b\u0430\u0445 (\u043f\u0440\u043e\u0441\u043c\u043e\u0442\u0440\u0435\u043d\u043e %3, \u043f\u0440\u043e\u043f\u0443\u0449\u0435\u043d\u043e %4)")
                           .arg(totalMatches).arg(matchedFiles).arg(scanned).arg(skipped);
    } else if (stopReason.startsWith(QStringLiteral("query:"))
               || stopReason.startsWith(QStringLiteral("root:"))) {
        searchSummary_ = QStringLiteral("\u041f\u043e\u0438\u0441\u043a \u043e\u0442\u043a\u043b\u043e\u043d\u0451\u043d: %1").arg(stopReason);
    } else if (stopReason == QLatin1String("cancelled")) {
        searchSummary_ = QStringLiteral(
            "\u041f\u043e\u0438\u0441\u043a \u043e\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d \u00b7 \u0447\u0430\u0441\u0442\u0438\u0447\u043d\u044b\u0439 \u0440\u0435\u0437\u0443\u043b\u044c\u0442\u0430\u0442: %1 \u0441\u043e\u0432\u043f\u0430\u0434\u0435\u043d\u0438\u0439 \u0432 %2 \u0444\u0430\u0439\u043b\u0430\u0445")
                           .arg(totalMatches).arg(matchedFiles);
    } else {
        searchSummary_ = QStringLiteral("\u041f\u043e\u0438\u0441\u043a \u043e\u0441\u0442\u0430\u043d\u043e\u0432\u043b\u0435\u043d: %1").arg(stopReason);
    }
    statusBar()->showMessage(searchSummary_);
}

int IdeWindow::searchResultRowCount() const
{
    return resultRows_.size();
}

QString IdeWindow::searchResultFileAt(int row) const
{
    if (row < 0 || row >= resultRows_.size())
        return {};
    return results_.at(resultRows_.at(row).first).filePath;
}

int IdeWindow::searchResultLineAt(int row) const
{
    if (row < 0 || row >= resultRows_.size())
        return -1;
    const auto [fileIndex, lineIndex] = resultRows_.at(row);
    return results_.at(fileIndex).lines.at(lineIndex).line;
}

bool IdeWindow::activateSearchResult(int row)
{
    if (row < 0 || row >= resultRows_.size())
        return false;
    const auto [fileIndex, lineIndex] = resultRows_.at(row);
    const qmn::search::FileMatch& match = results_.at(fileIndex);
    if (lineIndex < 0 || lineIndex >= match.lines.size())
        return false;

    if (!openFile(match.filePath))
        return false; // the file vanished mid-walk (deleted after the
                      // scan): the honest false + the openFile status
    CodeEditor* editor = currentEditor(); // openFile focuses/opens; the
                                          // current tab IS this file
    if (!editor)
        return false;

    const qmn::search::LineMatch& line = match.lines.at(lineIndex);
    if (line.spans.isEmpty())
        return false;
    // The reveal through PUBLIC view doors only (the tour law): caret +
    // selection ride setSelection; the view scrolls itself to the caret.
    const TextPosition start{line.line, line.spans.first().startCol};
    const TextPosition end{line.line, line.spans.first().endCol};    editor->setPosition(start);
    editor->setSelection(start, end);
    editor->setFocus();
    return true;
}

// ================= car I2: quick open + command palette =================

QWidget* IdeWindow::makeOverlay(QLineEdit*& editOut, QListWidget*& listOut,
                                const QString& placeholder)
{
    auto* pop = new QWidget(this);
    pop->setVisible(false); // shown only by the doors/chords below
    auto* lay = new QVBoxLayout(pop);
    lay->setContentsMargins(6, 6, 6, 6);
    lay->setSpacing(4);
    editOut = new QLineEdit(pop);
    editOut->setPlaceholderText(placeholder);
    listOut = new QListWidget(pop);
    lay->addWidget(editOut);
    lay->addWidget(listOut, 1);
    // Esc closes the POPUP — and only while the popup subtree has focus
    // (WidgetWithChildrenShortcut): the view's frozen Escape chord stays
    // the editor's own while the editor holds focus (the chord-mask law).
    auto* esc = new QAction(pop);
    esc->setShortcut(QKeySequence(Qt::Key_Escape));
    esc->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    connect(esc, &QAction::triggered, this, &IdeWindow::closeOverlay);
    pop->addAction(esc);
    return pop;
}

void IdeWindow::registerBuiltInCommands()
{
    commands_.clear(); // the registry is the palette's backend: built-ins
                       // land in the ctor, ONCE, in a frozen order (the
                       // tie law rides registry order)
    const auto reg = [this](const QString& id, const QString& label,
                            const QString& shortcutText, std::function<void()> fn) {
        commands_.append(Command{ id, label, shortcutText, std::move(fn) });
    };
    reg(QStringLiteral("quick-open"),
        QStringLiteral("\u0411\u044b\u0441\u0442\u0440\u043e\u0435 \u043e\u0442\u043a\u0440\u044b\u0442\u0438\u0435 \u0444\u0430\u0439\u043b\u043e\u0432"),
        QStringLiteral("Ctrl+P"), [this] { showQuickOpen(); });
    reg(QStringLiteral("command-palette"),
        QStringLiteral("\u041f\u0430\u043b\u0438\u0442\u0440\u0430 \u043a\u043e\u043c\u0430\u043d\u0434"),
        QStringLiteral("Ctrl+Shift+P"), [this] { showCommandPalette(); });
    reg(QStringLiteral("find-in-files"),
        QStringLiteral("\u041f\u043e\u0438\u0441\u043a \u043f\u043e \u043f\u0440\u043e\u0435\u043a\u0442\u0443 \u2014 \u0444\u043e\u043a\u0443\u0441 \u043f\u0430\u043d\u0435\u043b\u0438"),
        QString(), [this] {
            searchDock_->show();
            searchEdit_->setFocus();
        });
    reg(QStringLiteral("close-tab"),
        QStringLiteral("\u0417\u0430\u043a\u0440\u044b\u0442\u044c \u0430\u043a\u0442\u0438\u0432\u043d\u0443\u044e \u0432\u043a\u043b\u0430\u0434\u043a\u0443"),
        QStringLiteral("Ctrl+W"), [this] { closeActiveTabCommand(); });
    // car I3: the six LSP commands APPEND to the frozen registry order (the
    // palette's tie law rides registry order — an append never disturbs the
    // I2 four).
    reg(QStringLiteral("goto-definition"),
        QStringLiteral("\u041f\u0435\u0440\u0435\u0445\u043e\u0434 \u043a \u043e\u043f\u0440\u0435\u0434\u0435\u043b\u0435\u043d\u0438\u044e"),
        QStringLiteral("F12"), [this] { jumpToDefinition(); });
    reg(QStringLiteral("find-references"),
        QStringLiteral("\u041d\u0430\u0439\u0442\u0438 \u0441\u0441\u044b\u043b\u043a\u0438 \u2014 \u043f\u0430\u043d\u0435\u043b\u044c \u0440\u0435\u0437\u0443\u043b\u044c\u0442\u0430\u0442\u043e\u0432"),
        QStringLiteral("Shift+F12"), [this] { findReferences(); });
    reg(QStringLiteral("rename-symbol"),
        QStringLiteral("\u041f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u0442\u044c \u0441\u0438\u043c\u0432\u043e\u043b"),
        QStringLiteral("F2"), [this] { openRenameOverlay(); });
    reg(QStringLiteral("format-document"),
        QStringLiteral("\u0424\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u0442\u044c \u0434\u043e\u043a\u0443\u043c\u0435\u043d\u0442"),
        QStringLiteral("Shift+Alt+F"), [this] { formatDocument(); });
    reg(QStringLiteral("code-actions"),
        QStringLiteral("\u0411\u044b\u0441\u0442\u0440\u044b\u0435 \u043f\u0440\u0430\u0432\u043a\u0438 \u043e\u0442 \u0441\u0435\u0440\u0432\u0435\u0440\u0430"),
        QStringLiteral("Ctrl+."), [this] { showCodeActions(); });
    reg(QStringLiteral("outline-refresh"),
        QStringLiteral("\u041e\u0431\u043d\u043e\u0432\u0438\u0442\u044c \u0441\u043f\u0438\u0441\u043e\u043a \u0441\u0438\u043c\u0432\u043e\u043b\u043e\u0432"),
        QString(), [this] { refreshOutline(); });
    registerTaskCommands(); // car I4: the task commands APPEND (the palette's
                            // tie law rides registry order — an append never
                            // disturbs the frozen rows)
    registerGitCommands();  // car I5: the git commands APPEND (the same law; the
                            // revert row is the only route besides the door —
                            // the destructive act has no chord by decision. The
                            // tie law rides registry order: an append never
                            // disturbs the I2 four, the I3 six or the I4 six)
    registerInlayCommands(); // GATE 5 car U0: three more rows APPEND (the same
                             // tie law; NONE carries a chord — the transient
                             // modifier is Ctrl itself and the mode is a
                             // settings knob, so the frozen chord table is
                             // untouched and the mask audit rides unchanged)
    registerSaveCommands();  // GATE 5 car U2 machine U2-2: TWO rows APPEND (the
                             // same tie law). The save row carries its Ctrl+S
                             // DISPLAY hint; the destructive close-without-saving
                             // row carries NONE, pinned as an empty string.
    registerSettingsCommands(); // GATE 5 car U2 machine U2-3: ONE row APPEND (the
                                // settings re-read — answer 4's ONE explicit door).
                                // NO chord: the act is not destructive, but a
                                // keystroke under the cursor must never be able to
                                // pull files out from under the live template; the
                                // chord ABSENCE is pinned as data (car I5 pinned
                                // revert's absence, U2-2 pinned the escape row's —
                                // this is the same reading a third time).
}

void IdeWindow::closeActiveTabCommand()
{
    if (tabs_->count() == 0) {
        // The honest no-op face (the F7-outside-diff precedent): a loud
        // status line, never a silent shrug.
        statusBar()->showMessage(noOpenTabFace());
        return;
    }
    // U2-2 answer 1: this is the GUARDED door — a dirty tab is refused BY NAME and
    // nothing closes. The chord, the tab's `×` and this palette row all share it, so
    // there is exactly one place where a close can be refused and one name for it.
    closeTabAt(tabs_->currentIndex());
}

// GATE 5 car U2 machine U2-2, answer 1's ESCAPE: the palette's named destructive row
// (NO chord — car I5's law for a destructive act, spent a second time). The ask is
// unmistakable because it is a row the user aims at, and the ACT is written down in
// the close face (`close-discarded`) rather than left silent.
void IdeWindow::closeActiveTabWithoutSavingCommand()
{
    if (tabs_->count() == 0) {
        statusBar()->showMessage(noOpenTabFace());
        return;
    }
    closeTabWithoutSaving(tabs_->currentIndex());
}

void IdeWindow::kickPoolWalk(const QString& root)
{
    if (pool_->running()) {
        poolPendingRoot_ = root; // the restart lands in onPoolFinished
        pool_->cancel();         // (never a silent second session)
        return;
    }
    poolFiles_.clear();
    poolDisplay_.clear();
    poolWalking_ = true;
    pool_->startList(root); // root refusals land SYNCHRONOUSLY here
                            // (the ctor's connects were FIRST)
}

void IdeWindow::onPoolFileListed(const QString& filePath)
{
    if (!poolWalking_)
        return; // the cancelled-then-replaced walk's late legs belong
                // to the OLD project; the fresh start clears the pool
    poolFiles_.append(filePath);
    poolDisplay_.append(QDir(projectRoot_).relativeFilePath(filePath));
}

void IdeWindow::onPoolFinished(int, int, int, int, const QString& stopReason)
{
    poolWalking_ = false;
    if (!poolPendingRoot_.isEmpty()) {
        const QString root = std::move(poolPendingRoot_);
        poolPendingRoot_.clear();
        kickPoolWalk(root); // running() is false HERE (the engine
                            // retired walk_ before THIS emit)
        return;
    }
    // The pool's own faces are LOUD too (the never-erase-the-engine's-
    // truth law): a refused/budget-capped pool says so in the bar.
    if (stopReason.startsWith(QLatin1String("root:"))
        || stopReason.startsWith(QLatin1String("budget:"))) {
        statusBar()->showMessage(QStringLiteral("\u0424\u0430\u0439\u043b\u044b \u043f\u0440\u043e\u0435\u043a\u0442\u0430: %1").arg(stopReason));
    }
}

void IdeWindow::showQuickOpen()
{
    // Idempotence face: the chord (or a palette command) reaching an
    // ALREADY-open quick-open is a NO-OP — a retriger must never wipe
    // the query the user is typing. (The OTHER popup still switches:
    // showOverlay's closeOverlay handles palette→quick-open in order.)
    if (quickOpenVisible())
        return;
    quickOpenEdit_->setText(QString()); // a FRESH query each open (the
                                        // deterministic face; a stale
                                        // textChanged may or may not
                                        // fire, so rank EXPLICITLY):
    rankQuickOpen(quickOpenEdit_->text());
    showOverlay(quickOpenPop_, quickOpenEdit_);
}

void IdeWindow::showCommandPalette()
{
    if (commandPaletteVisible())
        return; // the same idempotence law
    paletteEdit_->setText(QString());
    rankPalette(paletteEdit_->text());
    showOverlay(palettePop_, paletteEdit_);
}

void IdeWindow::showOverlay(QWidget* popup, QLineEdit* edit)
{
    closeOverlay(); // one overlay at a time
    const int w = qMax(320, qMin(640, static_cast<int>(width() * 0.6)));
    const int h = qMax(200, qMin(420, static_cast<int>(height() * 0.5)));
    popup->setGeometry((width() - w) / 2, static_cast<int>(height() * 0.15), w, h);
    popup->show();
    popup->raise();
    edit->setFocus();
}

void IdeWindow::closeOverlay()
{
    quickOpenPop_->hide();
    palettePop_->hide();
    if (renamePop_) // car I3's overlays share the ONE close face (the Esc
        renamePop_->hide(); //   twins and the doors both route here)
    if (actionsPop_)
        actionsPop_->hide();
    if (taskPickerPop_) // car I4's picker joins the ONE close face (the third
        taskPickerPop_->hide(); // popup on the I2 law — one overlay at a time)
}

bool IdeWindow::quickOpenVisible() const
{
    return quickOpenPop_ && quickOpenPop_->isVisible();
}

bool IdeWindow::commandPaletteVisible() const
{
    return palettePop_ && palettePop_->isVisible();
}

void IdeWindow::typeQuickOpenQuery(const QString& text)
{
    quickOpenEdit_->setText(text); // textChanged → rankQuickOpen (the
                                   // popup's OWN channel — the door and
                                   // the keystroke share the slot)
}

void IdeWindow::typePaletteQuery(const QString& text)
{
    paletteEdit_->setText(text);
}

void IdeWindow::typeTaskPickerQuery(const QString& text)
{
    taskPickerEdit_->setText(text); // textChanged → rankTaskPicker (the popup's
}                                   // OWN channel — the door and the keystroke
                                    // share the slot, the I2 shape)

void IdeWindow::rankQuickOpen(const QString& needle)
{
    quickOpenRows_.clear();
    quickOpenList_->clear();
    // GATE 7 car S: ANY rank retires an in-flight '@' answer (the
    // generation law lives at the ONE entry point — a late answer for a
    // query the user already replaced can never paint over ANY pool), and
    // the symbol rows rebuild with every rank, never stale across a mode
    // switch.
    ++symbolGeneration_;
    symbolBusy_ = false;
    symbolRows_.clear();
    quickOpenSymbolMode_ = needle.startsWith(QLatin1Char('@'));

    if (projectRoot_.isEmpty()) {
        // The loud refusal (the search panel's law, sibling face): an
        // empty pool is never a silent zero-hit list.
        quickOpenSummary_ = QStringLiteral(
            "\u0411\u044b\u0441\u0442\u0440\u043e\u0435 \u043e\u0442\u043a\u0440\u044b\u0442\u0438\u0435: \u0441\u043d\u0430\u0447\u0430\u043b\u0430 \u043e\u0442\u043a\u0440\u043e\u0439\u0442\u0435 \u043f\u0440\u043e\u0435\u043a\u0442");
        return;
    }

    if (quickOpenSymbolMode_) { // GATE 7 car S: the '@' face is a SECOND
        rankQuickOpenSymbols(needle); // pool with its OWN ask policy; the
        return;                       // file pool is NOT re-ranked under
    }                                // a symbol query (one rank, one face)

    const int total = poolDisplay_.size();
    struct Row { int poolIndex; int score; };
    QVector<Row> rows;
    if (needle.isEmpty()) {
        for (int i = 0; i < total; ++i) // the POOL WALK ORDER rides (the
            rows.append({ i, 0 });      // frozen empty-needle face — no
                                        // scorer call at all
    } else {
        rows.reserve(total);
        for (int i = 0; i < total; ++i) {
            // The scorer scores the DISPLAY string — what the user
            // reads is what gets matched (the absolute path's shared
            // root would dilute every boundary seam).
            const auto m = qmn::fuzzy::match(needle, poolDisplay_.at(i));
            if (m.matched)
                rows.append({ i, m.score });
        }
        std::stable_sort(rows.begin(), rows.end(), [this](const Row& a, const Row& b) {
            if (a.score != b.score)
                return a.score > b.score;
            return poolDisplay_.at(a.poolIndex) < poolDisplay_.at(b.poolIndex);
        });
    }

    const int shown = qMin(rows.size(), kQuickOpenMaxRows);
    for (int r = 0; r < shown; ++r) {
        quickOpenRows_.append(rows[r].poolIndex);
        quickOpenList_->addItem(poolDisplay_.at(rows[r].poolIndex));
    }

    // Russian UX, the SAME truth laws: truncation VISIBLE (the skip-
    // honesty law), a still-filling pool VISIBLE, a refusal LOUD.
    const QString partialSuffix = poolWalking_
        ? QStringLiteral(" \u00b7 \u0441\u043f\u0438\u0441\u043e\u043a \u0444\u0430\u0439\u043b\u043e\u0432 \u0435\u0449\u0451 \u0441\u0442\u0440\u043e\u0438\u0442\u0441\u044f")
        : QString();
    if (needle.isEmpty()) {
        quickOpenSummary_ = total > kQuickOpenMaxRows
            ? QStringLiteral("\u041f\u043e\u043a\u0430\u0437\u0430\u043d\u044b \u043f\u0435\u0440\u0432\u044b\u0435 %1 \u0438\u0437 %2 \u0444\u0430\u0439\u043b\u043e\u0432").arg(kQuickOpenMaxRows).arg(total)
            : QStringLiteral("\u0412\u0441\u0435\u0433\u043e \u0444\u0430\u0439\u043b\u043e\u0432: %1").arg(total);
    } else if (rows.isEmpty()) {
        quickOpenSummary_ = poolWalking_
            ? QStringLiteral("\u041d\u0435\u0442 \u0441\u043e\u0432\u043f\u0430\u0434\u0435\u043d\u0438\u0439 \u2014 \u0441\u043f\u0438\u0441\u043e\u043a \u0444\u0430\u0439\u043b\u043e\u0432 \u0435\u0449\u0451 \u0441\u0442\u0440\u043e\u0438\u0442\u0441\u044f")
            : QStringLiteral("\u041d\u0435\u0442 \u0441\u043e\u0432\u043f\u0430\u0434\u0435\u043d\u0438\u0439 (%1 \u0444\u0430\u0439\u043b\u043e\u0432 \u0432 \u043f\u0443\u043b\u0435)").arg(total);
    } else if (rows.size() > kQuickOpenMaxRows) {
        quickOpenSummary_ = QStringLiteral("\u041f\u043e\u043a\u0430\u0437\u0430\u043d\u044b \u043f\u0435\u0440\u0432\u044b\u0435 %1, \u0435\u0449\u0451 %2 \u0441\u043a\u0440\u044b\u0442\u043e")
                                .arg(kQuickOpenMaxRows).arg(rows.size() - kQuickOpenMaxRows)
                            + partialSuffix;
    } else {
        quickOpenSummary_ = QStringLiteral("\u0421\u043e\u0432\u043f\u0430\u0434\u0435\u043d\u0438\u0439: %1").arg(rows.size()) + partialSuffix;
    }
}

int IdeWindow::quickOpenRowCount() const
{
    return quickOpenRows_.size();
}

QString IdeWindow::quickOpenPathAt(int row) const
{
    if (row < 0 || row >= quickOpenRows_.size())
        return {}; // the out-of-range honesty face (the search rows' law)
    return poolFiles_.at(quickOpenRows_.at(row));
}

bool IdeWindow::activateQuickOpen(int row)
{
    if (quickOpenSymbolMode_) // GATE 7 car S: Enter/click on the '@' face
        return activateQuickOpenSymbol(row); // spends the SYMBOL row, not
                                             // a pool index (ONE entry
                                             // point — the popup never
                                             // knows which pool it shows)
    if (row < 0 || row >= quickOpenRows_.size())
        return false;
    const QString path = poolFiles_.at(quickOpenRows_.at(row));
    if (!openFile(path))
        return false; // the popup STAYS open (another row may still be
                      // the truth); openFile's status message carries
                      // the failure (the file vanished after the list)
    closeOverlay();
    return true;
}

QString IdeWindow::quickOpenSummary() const
{
    return quickOpenSummary_;
}

// ---------------------------------------------------------------------
// GATE 7 car S — the quick-open box's '@' face: WORKSPACE SYMBOLS over the
// focused tab's server. The laws ride the FILE pool's and the outline's:
// the ask is the hub's eleventh door (never a local index — the SERVER
// answers, the server RANKS, and a local re-rank would fight it, v1); the
// refresh policy lives HERE (no auto-feed was born with the door); a
// SUPERSEDED answer never paints (the generation counter is bumped at the
// ONE rank entry point); the row cap is a NAMED constant with the excess
// COUNTED AND SHOWN; every refusal is LOUD in the popup's own summary, in
// the outline's vocabulary ("символы" is one truth with one word set); and
// activation spends openFile + the I1 public setSelection reveal — ZERO
// new view API. The rows keep WIRE units and decode at ACTIVATION against
// the target's then-current mirror: the answer outlives nothing it is not
// honest about.
constexpr int kQuickOpenSymbolMaxRetries = 10; // the still-starting wait,
                                               // the outline's cap, one
                                               // sibling's number spent
                                               // by the sibling that asks

namespace { // the outline's wire readers, defined further down — the
            // '@' rows decode the SAME shapes (all anonymous namespaces
            // of one TU are ONE namespace, so these are declarations of
            // the same functions, not a second copy; no default args
            // here — the definition carries them, re-declaring a
            // default is a compile error)
QString wireStr(const QJsonObject& obj, const QString& key);
QJsonObject wireObj(const QJsonObject& obj, const QString& key);
QPair<QPoint, QPoint> wireRange(const QJsonObject& holder, const QString& key);
}

void IdeWindow::rankQuickOpenSymbols(const QString& needle)
{
    const QString query = needle.mid(1); // everything after '@' — the
                                         // server's own matching is the
                                         // server's business (the query
                                         // param travels, unparsed)
    CodeEditor* editor = currentEditor();
    if (!hub_ || !editor) {
        // Same face words as the outline's idle state (one vocabulary):
        // the '@' pool has no local fallback — no server, no symbols.
        quickOpenSummary_ = QStringLiteral(
            "\u0421\u0438\u043c\u0432\u043e\u043b\u044b: LSP-\u0441\u0435\u0440\u0432\u0435\u0440 \u043d\u0435 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0451\u043d");
        return;
    }
    const int generation = symbolGeneration_;
    const qint64 tag = hub_->requestWorkspaceSymbol(
        editor, query,
        [this, generation](const qmn::protocol::RpcClient::Reply& r) {
            onSymbolAnswer(generation, r.result, r.isError, r.code,
                           r.message);
        });
    if (tag == 0)
        return; // the refusal fired the handler SYNCHRONOUSLY inside the
                // call above — either the bounded still-starting wait
                // re-posted, or the LOUD refusal face is already set
    symbolRetry_ = 0; // an ask that MADE IT onto the wire resets the wait
    symbolBusy_ = true;
    quickOpenSummary_ = QStringLiteral(
        "\u0421\u0438\u043c\u0432\u043e\u043b\u044b: \u0437\u0430\u043f\u0440\u043e\u0448\u0435\u043d\u044b\u2026");
}

void IdeWindow::onSymbolAnswer(int generation, const QJsonValue& result,
                               bool isError, int code, const QString& message)
{
    if (generation != symbolGeneration_)
        return; // SUPERSEDED: the query moved or the popup moved on while
                // the wire was in flight — painting this would pose an old
                // answer as the current one
    symbolBusy_ = false;
    // THE STILL-STARTING FACE, the outline's policy spent here: a CLAIMED
    // document whose server has not finished its handshake wears the same
    // -32002 face as a dead spawn at the hub's door, so the wait is
    // BOUNDED and the face SAYS which attempt this is. The re-post reads
    // the popup's OWN current text — a query typed while waiting asks
    // THAT query, never the old one.
    if (code == int(qmn::lsp::LspClient::kWireServerNotInitialized)
        && hub_ && currentEditor() && hub_->syncerFor(currentEditor())
        && symbolRetry_ < kQuickOpenSymbolMaxRetries) {
        ++symbolRetry_;
        quickOpenSummary_ = QStringLiteral(
            "\u0421\u0438\u043c\u0432\u043e\u043b\u044b: \u0441\u0435\u0440\u0432\u0435\u0440 \u0435\u0449\u0451 \u043f\u043e\u0434\u043d\u0438\u043c\u0430\u0435\u0442\u0441\u044f \u00b7 \u043f\u043e\u043f\u044b\u0442\u043a\u0430 %1")
                                .arg(symbolRetry_);
        QTimer::singleShot(outlineDebounce_->interval(), this,
                           [this, generation] {
                               if (generation != symbolGeneration_
                                   || !quickOpenSymbolMode_
                                   || !quickOpenVisible())
                                   return; // retired while waiting
                               rankQuickOpenSymbols(
                                   quickOpenEdit_->text());
                           });
        return;
    }
    if (isError) {
        symbolRows_.clear();
        quickOpenList_->clear();
        quickOpenSummary_ = QStringLiteral(
            "\u0421\u0438\u043c\u0432\u043e\u043b\u044b \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u044b: \u043a\u043e\u0434 %1 \u00b7 %2")
                                .arg(code).arg(message);
        return;
    }
    if (!result.isArray()) {
        symbolRows_.clear();
        quickOpenList_->clear();
        quickOpenSummary_ = result.isNull()
            ? QStringLiteral(
                  "\u0421\u0438\u043c\u0432\u043e\u043b\u044b: \u0441\u0435\u0440\u0432\u0435\u0440 \u043e\u0442\u0432\u0435\u0442\u0438\u043b \u043f\u0443\u0441\u0442\u043e") // null = the spec's
                                                                            // "no results" face
            : QStringLiteral(
                  "\u0421\u0438\u043c\u0432\u043e\u043b\u044b: \u043d\u0435\u043e\u0436\u0438\u0434\u0430\u043d\u043d\u044b\u0439 \u043e\u0442\u0432\u0435\u0442 \u2014 \u043d\u0435 \u0441\u043f\u0438\u0441\u043e\u043a");
        return;
    }
    symbolRows_.clear();
    quickOpenList_->clear();
    const QJsonArray items = result.toArray();
    if (items.isEmpty()) {
        quickOpenSummary_ = QStringLiteral(
            "\u0421\u0438\u043c\u0432\u043e\u043b\u044b: \u0441\u0435\u0440\u0432\u0435\u0440 \u043e\u0442\u0432\u0435\u0442\u0438\u043b \u043f\u0443\u0441\u0442\u043e");
        return;
    }
    for (const QJsonValue& v : items) {
        if (!v.isObject())
            continue; // non-object entries carry no row face (the door
                      // carried them, the row has nothing to show)
        const QJsonObject obj = v.toObject();
        SymbolRow row;
        row.name = wireStr(obj, QStringLiteral("name"));
        row.container = wireStr(obj, QStringLiteral("containerName"));
        const QJsonObject loc = wireObj(obj, QStringLiteral("location"));
        row.uri = loc.value(QStringLiteral("uri")).toString();
        const QPair<QPoint, QPoint> r = wireRange(loc, QStringLiteral("range"));
        row.wireLine = r.first.y();
        row.wireChar = r.first.x();
        if (row.name.isEmpty() || row.uri.isEmpty())
            continue; // no name or no location = no row, no reveal face
        symbolRows_.append(row);
    }
    // The cap (the pool's law, restated): rows are LIST-ALIGNED, so the
    // excess TRIMS the record too and the summary COUNTS AND SHOWS it.
    const int total = symbolRows_.size();
    if (total > kQuickOpenSymbolMaxRows)
        symbolRows_.resize(kQuickOpenSymbolMaxRows);
    for (const SymbolRow& row : symbolRows_) {
        QString path = QUrl(row.uri).toLocalFile();
        if (!path.isEmpty() && path.startsWith(projectRoot_ + '/'))
            path = path.mid(projectRoot_.size() + 1); // project-relative
                                                      // display (the pool
                                                      // face)
        const QString label = QStringLiteral("%1%2 \u00b7 %3:%4")
                                  .arg(row.name,
                                       row.container.isEmpty()
                                           ? QString()
                                           : QStringLiteral(" (%1)")
                                                 .arg(row.container),
                                       path.isEmpty() ? row.uri : path,
                                       QString::number(row.wireLine + 1));
        quickOpenList_->addItem(label);
    }
    quickOpenSummary_ = total > kQuickOpenSymbolMaxRows
        ? QStringLiteral(
              "\u0421\u0438\u043c\u0432\u043e\u043b\u043e\u0432: %1 \u00b7 \u043f\u043e\u043a\u0430\u0437\u0430\u043d\u044b \u043f\u0435\u0440\u0432\u044b\u0435 %2, \u0435\u0449\u0451 %3 \u0441\u043a\u0440\u044b\u0442\u043e")
              .arg(total).arg(kQuickOpenSymbolMaxRows)
              .arg(total - kQuickOpenSymbolMaxRows)
        : QStringLiteral("\u0421\u0438\u043c\u0432\u043e\u043b\u043e\u0432: %1").arg(total);
}

bool IdeWindow::activateQuickOpenSymbol(int row)
{
    if (row < 0 || row >= symbolRows_.size())
        return false; // out of range: NOTHING happened (the pool's face)
    const SymbolRow r = symbolRows_.at(row);
    const QString path = QUrl(r.uri).toLocalFile();
    if (path.isEmpty() || !openFile(path))
        return false; // the popup STAYS open; openFile's own refusal face
                      // is the answer (a vanished file is a NAME, not a
                      // silent false)
    CodeEditor* editor = currentEditor();
    if (!editor)
        return false;
    // THE DECODE IS AT THE CLICK, against the mirror that EXISTS NOW (the
    // honesty the answer time cannot offer): the syncer's mirror when a
    // server serves this document, the document's own text otherwise.
    qmn::lsp::DocumentSyncer* syncer =
        hub_ ? hub_->syncerFor(editor) : nullptr;
    const QString frame =
        syncer ? syncer->mirrorText() : editor->document()->toPlainText();
    qmn::lsp::LspClient* client =
        hub_ ? hub_->clientForUri(session_->uriForEditor(editor)) : nullptr;
    const auto enc = qmn::lsp::PositionConverter::fromWire(
        client ? client->positionEncoding() : QString());
    const qmn::lsp::ModelPosition m = qmn::lsp::PositionConverter::
        toModelPosition(frame, r.wireLine, r.wireChar, enc);
    editor->setSelection(TextPosition(m.line, m.col),
                         TextPosition(m.line, m.col)); // I1's public door
                                                       // — and its own
                                                       // reveal rides
    closeOverlay();
    return true;
}

bool IdeWindow::quickOpenSymbolMode() const
{
    return quickOpenSymbolMode_;
}

bool IdeWindow::quickOpenSymbolBusy() const
{
    return symbolBusy_;
}

int IdeWindow::quickOpenSymbolRowCount() const
{
    return symbolRows_.size();
}

QString IdeWindow::quickOpenSymbolLabelAt(int row) const
{
    if (row < 0 || row >= quickOpenList_->count())
        return {}; // the out-of-range honesty face (the pool rows' law)
    return quickOpenList_->item(row)->text();
}

QString IdeWindow::quickOpenSymbolPathAt(int row) const
{
    if (row < 0 || row >= symbolRows_.size())
        return {};
    return QUrl(symbolRows_.at(row).uri).toLocalFile();
}

void IdeWindow::rankPalette(const QString& needle)
{
    paletteRows_.clear();
    paletteList_->clear();
    if (needle.isEmpty()) {
        for (int i = 0; i < commands_.size(); ++i) // REGISTRY ORDER is
            paletteRows_.append(i);                // the frozen empty-
    } else {                                       // needle face
        struct Row { int index; int score; };
        QVector<Row> rows;
        for (int i = 0; i < commands_.size(); ++i) {
            const auto m = qmn::fuzzy::match(needle, commands_.at(i).label);
            if (m.matched)
                rows.append({ i, m.score });
        }
        std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
            if (a.score != b.score)
                return a.score > b.score;
            return a.index < b.index; // ties ride the REGISTRY order
        });
        for (const Row& r : rows)
            paletteRows_.append(r.index);
    }
    for (int index : paletteRows_) {
        const Command& c = commands_.at(index);
        paletteList_->addItem(c.shortcutText.isEmpty()
                                  ? c.label
                                  : QStringLiteral("%1  \u00b7  %2").arg(c.label, c.shortcutText));
    }
}

int IdeWindow::commandRowCount() const
{
    return paletteRows_.size();
}

QString IdeWindow::commandLabelAt(int row) const
{
    if (row < 0 || row >= paletteRows_.size())
        return {};
    return commands_.at(paletteRows_.at(row)).label;
}

QString IdeWindow::commandShortcutAt(int row) const
{
    // THE HINT AS DATA (the I5 addition to the I2 door set): "" = this row has no
    // chord, which is the assertion the revert's pin needs. The DISPLAY hint only
    // — the QShortcut is the binding, and the chord-mask tripwire pins the
    // binding side by pressing the keys.
    if (row < 0 || row >= paletteRows_.size())
        return {};
    return commands_.at(paletteRows_.at(row)).shortcutText;
}

bool IdeWindow::runPaletteCommand(int row)
{
    if (row < 0 || row >= paletteRows_.size())
        return false; // out of range: NOTHING ran (pinned face)
    const Command c = commands_.at(paletteRows_.at(row)); // COPY: the
                                                         // popup-closing
                                                         // handler must
                                                         // not dangle
    closeOverlay(); // close BEFORE running: a command that opens the
                    // other overlay lands clean, not under a hide
    c.run();
    return true;
}

int IdeWindow::projectFileCount() const
{
    return poolFiles_.size();
}

bool IdeWindow::projectFilesWalking() const
{
    return poolWalking_; // true from the kick until the finished leg
                         // (a pending restart keeps it true across the
                         // cancel seam)
}

void IdeWindow::updateStatusLabel()
{
    const CodeEditor* editor = currentEditor();
    if (!editor) {
        statusLabel_->clear();
        return;
    }
    QString text = QStringLiteral("\u0421\u0442\u0440. %1, \u043a\u043e\u043b. %2")
                       .arg(editor->position().line + 1)
                       .arg(editor->position().col + 1);
    if (editor->hasSelection())
        text += QStringLiteral(" \u00b7 \u0432\u044b\u0434\u0435\u043b\u0435\u043d\u043e %1")
                    .arg(editor->selectedLength());
    statusLabel_->setText(text);
}


// ================= GATE 4 car I3: LSP depth =============================
// Six features (PLAN's I3 shape) ON TOP of what the shelf already ships:
// definition, references, rename, code actions, formatting, and the OUTLINE
// dock. New glue surface: exactly ONE door (requestDocumentSymbol, the tenth
// feature sibling). Everything else rides the nine existing request doors,
// the four apply* appliers, and the I1 public setSelection reveal channel —
// zero workarounds, zero new shelf surface beyond the ledger's own entry.
//
// THE POSITION LAW all three location-bearing features share: a wire
// Location/DocumentSymbol position is decoded through
// qmn::lsp::PositionConverter against THE TEXT THE SERVER HOLDS — the
// syncer's mirror for an OPEN document, the file ON DISK for a closed one
// (that IS the text a server holds for a closed file) — and the decode-frame
// coordinates are then CLAMPED at reveal time into whatever the document
// became meanwhile. An edit racing an answer drifts a reveal; it never
// corrupts (the converter's total clamping is the posture M4's diagnostics
// feeding froze). PositionConverter is reached through qmn_glue's PUBLIC
// qmn_lsp link — the app stores no protocol/lsp type anywhere (the header
// never shows one), it only decodes through free statics in this TU.
//
// THE SYNC-REFUSAL LAW the six doors share (the hub's featureGate route, the
// search engine's frozen face): a refusal fires the FeatureHandler
// SYNCHRONOUSLY inside the call, so after a `false` return the summary face
// ALREADY carries the machine reason VERBATIM — a door never overwrites what
// its own handler just said, and a refusal never needs an answer poll.
namespace {

constexpr int kOutlineMaxDepth = 64;    // a hostile nesting cannot blow the
                                        // decode recursion, and the cut says
                                        // so in the summary (skip honesty)
constexpr int kOutlineRowRole = Qt::UserRole + 3; // tree item -> outline row

QString kindLabelFor(int kind)
{
    switch (kind) {
    case 1: return QStringLiteral("file");
    case 2: return QStringLiteral("module");
    case 3: return QStringLiteral("namespace");
    case 4: return QStringLiteral("package");
    case 5: return QStringLiteral("class");
    case 6: return QStringLiteral("method");
    case 7: return QStringLiteral("property");
    case 8: return QStringLiteral("field");
    case 9: return QStringLiteral("constructor");
    case 10: return QStringLiteral("enum");
    case 11: return QStringLiteral("interface");
    case 12: return QStringLiteral("function");
    case 13: return QStringLiteral("variable");
    case 14: return QStringLiteral("constant");
    case 15: return QStringLiteral("string");
    case 16: return QStringLiteral("number");
    case 17: return QStringLiteral("boolean");
    case 18: return QStringLiteral("array");
    case 19: return QStringLiteral("object");
    case 20: return QStringLiteral("key");
    case 21: return QStringLiteral("null");
    case 22: return QStringLiteral("enum member");
    case 23: return QStringLiteral("struct");
    case 24: return QStringLiteral("event field");
    case 25: return QStringLiteral("operator");
    case 26: return QStringLiteral("type parameter");
    default: return QStringLiteral("symbol(%1)").arg(kind); // an out-of-range
                                                            // claim rides
                                                            // VISIBLY — it
                                                            // is never
                                                            // renamed away
    }
}

qint64 wireInt(const QJsonObject& obj, const QString& key, qint64 fallback = 0)
{
    const QJsonValue v = obj.value(key);
    if (v.isDouble())
        return qint64(v.toDouble());
    if (v.isBool())
        return v.toBool() ? 1 : 0;
    if (v.isString()) {
        bool ok = false;
        const qint64 parsed = v.toString().toLongLong(&ok);
        if (ok)
            return parsed;
    }
    return fallback;
}

QString wireStr(const QJsonObject& obj, const QString& key)
{
    const QJsonValue v = obj.value(key);
    return v.isString() ? v.toString() : QString();
}

QJsonObject wireObj(const QJsonObject& obj, const QString& key)
{
    const QJsonValue v = obj.value(key);
    return v.isObject() ? v.toObject() : QJsonObject();
}

// One wire Range -> its Positions as QPoint(x = character, y = line), still
// the WIRE frame (the encoding is reconciled by the caller, per frame).
QPair<QPoint, QPoint> wireRange(const QJsonObject& holder, const QString& key)
{
    const QJsonObject range = wireObj(holder, key);
    auto side = [&range](const QString& name) {
        const QJsonObject p = wireObj(range, name);
        return QPoint(int(wireInt(p, QStringLiteral("character"))),
                      int(wireInt(p, QStringLiteral("line"))));
    };
    return {side(QStringLiteral("start")), side(QStringLiteral("end"))};
}

// THE ONE Location decode — definition, references and the outline's flat
// rows all read it (the reply-shape law frozen at the hub's definition door:
// Location | Location[] | LocationLink[] | null, plus SymbolInformation's
// {location} holder). Selection-range preference:
// targetSelectionRange > selectionRange > location > targetRange > range.
// An entry with no uri is INVALID — and invalid NEVER degrades into a zero
// position posing as (0,0).
struct WireLocation {
    QString uri;     // the raw wire uri ("" = invalid)
    QPoint selStart; // (character, line) — the wire frame
    QPoint selEnd;   //   "   "
    bool valid = false;
};

WireLocation decodeWireLocation(const QJsonValue& value)
{
    WireLocation out;
    if (!value.isObject())
        return out;
    const QJsonObject obj = value.toObject();
    out.uri = wireStr(obj, QStringLiteral("uri"));
    if (out.uri.isEmpty())
        out.uri = wireStr(obj, QStringLiteral("targetUri"));
    if (out.uri.isEmpty())
        return out; // no frame to decode in at all
    const QJsonObject location = wireObj(obj, QStringLiteral("location"));
    const QJsonObject selection
        = wireObj(obj, QStringLiteral("targetSelectionRange"));
    const QJsonObject plainSel = wireObj(obj, QStringLiteral("selectionRange"));
    const QJsonObject target = wireObj(obj, QStringLiteral("targetRange"));
    const QJsonObject plain = wireObj(obj, QStringLiteral("range"));
    QPair<QPoint, QPoint> range;
    if (!selection.isEmpty())
        range = wireRange(obj, QStringLiteral("targetSelectionRange"));
    else if (!plainSel.isEmpty())
        range = wireRange(obj, QStringLiteral("selectionRange"));
    else if (!location.isEmpty())
        range = wireRange(location, QStringLiteral("range"));
    else if (!target.isEmpty())
        range = wireRange(obj, QStringLiteral("targetRange"));
    else
        range = wireRange(obj, QStringLiteral("range"));
    out.selStart = range.first;
    out.selEnd = range.second;
    out.valid = true;
    return out;
}

// A file:// uri -> a local path (`localOut` set); any other scheme keeps the
// uri as the DISPLAY string and leaves localOut empty (a foreign location
// still SHOWS its row; it just cannot be opened — the reveal says so).
QString pathFromUri(const QString& uri, QString* localOut)
{
    const QUrl url(uri);
    if (url.isLocalFile()) {
        *localOut = url.toLocalFile();
        return *localOut;
    }
    localOut->clear();
    return uri;
}

// A preview of one line of a decode frame, truncated at the SEARCH engine's
// own cap with the same trailing ellipsis: the results panel's rows are ONE
// currency (FileMatch/LineMatch), so a reference row never dresses better
// than a search row.
QString previewOfLine(const QString& frame, int line)
{
    const QString text = frame.section(QLatin1Char('\n'), line, line);
    if (text.size() <= qmn::search::kPreviewCap)
        return text;
    return text.left(qmn::search::kPreviewCap - 1) + QChar(0x2026);
}

} // namespace

// ------------------------------------------------------------ the arm door
void IdeWindow::armLspServer(const QString& specName, const QString& program,
                             const QStringList& args,
                             const QStringList& languages)
{
    // The TEST-ARM door — the owner-granted fakeserver-class shape (2026
    // 11 28): an explicit program path, the far side's feature flags as
    // args, and the hub raised over it. setLspEnabled alone cannot drive
    // these faces offscreen: the built-in spec claims PATH clangd, which
    // tst_ide never spawns (that law STANDS for every other slot). Built-in
    // matrix users still call setLspEnabled; this door is additive app-side
    // only — the shelf saw nothing new.
    if (!hub_)
        setLspEnabled(true);
    qmn::glue::LspHub::ServerSpec spec;
    spec.name = specName;
    spec.program = program;
    spec.args = args;
    spec.languages = languages;
    hub_->setServerSpec(spec); // the hub's language map routes the claim
    statusBar()->showMessage(QStringLiteral("LSP: \u0442\u0435\u0441\u0442\u043e\u0432\u044b\u0439 \u0441\u043f\u0435\u043a ")
                                 + program);
}

// ------------------------------------------------------ I3-3: definition
bool IdeWindow::jumpToDefinition()
{
    CodeEditor* editor = currentEditor();
    jumpTarget_.clear();
    if (!hub_ || !editor) {
        jumpSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0445\u043e\u0434: \u043d\u0435\u0442 \u0430\u043a\u0442\u0438\u0432\u043d\u043e\u0433\u043e \u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0430 \u0438\u043b\u0438 LSP-\u043a\u043b\u044e\u0447\u0430");
        statusBar()->showMessage(jumpSummary_);
        return false;
    }
    qmn::lsp::DocumentSyncer* syncer = hub_->syncerFor(editor);
    const QString frame = syncer ? syncer->mirrorText() : QString();
    qmn::lsp::LspClient* client = hub_->clientForUri(session_->uriForEditor(editor));
    const QString wireEncoding = client ? client->positionEncoding() : QString();
    const qint64 tag = hub_->requestDefinition(
        editor, editor->position(),
        [this, frame, wireEncoding](const qmn::protocol::RpcClient::Reply& r) {
            onDefinitionAnswer(r.result, r.isError, r.code, r.message,
                               frame, wireEncoding);
        });
    if (tag == 0) {
        // The refusal fired the handler SYNCHRONOUSLY above: jumpSummary_
        // already holds the machine reason. Re-showing it is fine; writing
        // a fresh text over it is not.
        statusBar()->showMessage(jumpSummary_);
        return false;
    }
    jumpSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0445\u043e\u0434: \u0437\u0430\u043f\u0440\u043e\u0448\u0435\u043d\u2026");
    statusBar()->showMessage(jumpSummary_);
    return true;
}

void IdeWindow::onDefinitionAnswer(const QJsonValue& result, bool isError,
                                   int code, const QString& message,
                                   const QString& mirrorFrame,
                                   const QString& wireEncoding)
{
    if (isError) {
        jumpSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0445\u043e\u0434 \u043e\u0442\u043a\u043b\u043e\u043d\u0451\u043d: \u043a\u043e\u0434 %1 \u00b7 %2").arg(code).arg(message);
        statusBar()->showMessage(jumpSummary_);
        return;
    }
    if (result.isNull()) {
        jumpSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0445\u043e\u0434: \u0441\u0435\u0440\u0432\u0435\u0440 \u043e\u0442\u0432\u0435\u0442\u0438\u043b \u043f\u0443\u0441\u0442\u043e");
        statusBar()->showMessage(jumpSummary_);
        return;
    }
    jumpTarget_ = decodeJumpTargets(result, mirrorFrame, wireEncoding);
    if (jumpTarget_.isEmpty()) {
        jumpSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0445\u043e\u0434: \u0432 \u043e\u0442\u0432\u0435\u0442\u0435 \u043d\u0435\u0442 \u043c\u0435\u0441\u0442\u043e\u043f\u043e\u043b\u043e\u0436\u0435\u043d\u0438\u0439");
        statusBar()->showMessage(jumpSummary_);
        return;
    }
    const bool revealed = revealJumpTarget(jumpTarget_.first(), true);
    jumpSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0445\u043e\u0434: %1:%2")
                       .arg(QFileInfo(jumpTarget_.first().path).fileName())
                       .arg(jumpTarget_.first().startLine + 1);
    if (jumpTarget_.size() > 1)
        jumpSummary_ += QStringLiteral(" \u00b7 \u0432\u0430\u0440\u0438\u0430\u043d\u0442\u043e\u0432: %1").arg(jumpTarget_.size());
    if (!revealed)
        jumpSummary_ += QStringLiteral(" \u00b7 \u043e\u0442\u043a\u0440\u044b\u0442\u044c \u043d\u0435 \u0443\u0434\u0430\u043b\u043e\u0441\u044c");
    statusBar()->showMessage(jumpSummary_);
}

QVector<IdeWindow::JumpTarget>
IdeWindow::decodeJumpTargets(const QJsonValue& result,
                             const QString& mirrorFrame,
                             const QString& wireEncoding) const
{
    const auto enc = qmn::lsp::PositionConverter::fromWire(wireEncoding);
    const QString currentPath
        = tabs_->currentIndex() >= 0
              ? tabs_->tabBar()->tabData(tabs_->currentIndex()).toString()
              : QString();
    QHash<QString, QString> frames;
    frames.insert(currentPath, mirrorFrame);
    auto frameFor = [&frames, &mirrorFrame](const QString& path) {
        if (frames.contains(path))
            return frames.value(path);
        if (path.isEmpty())
            return mirrorFrame;
        QString error;
        // A CLOSED file: the disk IS the text the server holds — decoding
        // its positions against anything else would drift every column
        // after a non-ASCII character on the line (clangd answers utf-8).
        const QString disk = readTextFile(path, &error);
        frames.insert(path, disk); // an unreadable file decodes against ""
        return disk;               // (a total clamp, never a crash)
    };
    QVector<JumpTarget> out;
    const auto addOne = [&](const QJsonValue& v) {
        const WireLocation w = decodeWireLocation(v);
        if (!w.valid)
            return;
        QString localPath;
        pathFromUri(w.uri, &localPath); // "" for an external scheme
        const QString frame = frameFor(localPath);
        JumpTarget t;
        t.path = localPath;
        const qmn::lsp::ModelPosition s = qmn::lsp::PositionConverter::
            toModelPosition(frame, w.selStart.y(), w.selStart.x(), enc);
        const qmn::lsp::ModelPosition e = qmn::lsp::PositionConverter::
            toModelPosition(frame, w.selEnd.y(), w.selEnd.x(), enc);
        t.startLine = s.line;
        t.startCol = s.col;
        t.endLine = e.line;
        t.endCol = e.col;
        out.append(t);
    };
    if (result.isArray()) {
        for (const QJsonValue& v : result.toArray())
            addOne(v);
    } else {
        addOne(result);
    }
    return out;
}

bool IdeWindow::revealJumpTarget(const JumpTarget& target, bool caretAtStart)
{
    if (!target.path.isEmpty()) {
        if (!QFileInfo(target.path).isFile())
            return false; // the answer named a file that is gone (or a
                          // foreign path) — loud via the jump summary
        if (!openFile(target.path))
            return false; // openFile says its own truth in the bar
    }
    CodeEditor* editor = currentEditor();
    if (!editor)
        return false;
    qmn::view::CodeDocument* doc = editor->document();
    const int lines = doc->lineCount();
    auto clampTo = [doc, lines](int line, int col) {
        line = qBound(0, line, lines - 1);
        TextPosition pos;
        pos.line = line;
        pos.col = qBound(0, col, int(doc->lineText(line).size()));
        return pos;
    };
    const TextPosition start = clampTo(target.startLine, target.startCol);
    const TextPosition end = clampTo(target.endLine, target.endCol);
    // THE TWO CARET FACES, one public door (the I1 widening): a JUMP puts
    // the caret at the token START — the next keystroke belongs to the
    // symbol's front; a PANEL/OUTLINE reveal puts it at the END (I1's
    // frozen shape). Reversed ends are legal — setSelection sorts them.
    if (caretAtStart) {
        editor->setPosition(start);
        editor->setSelection(end, start);
    } else {
        editor->setPosition(start);
        editor->setSelection(start, end);
    }
    editor->setFocus();
    return true;
}

QString IdeWindow::wordAtColumn(const QString& line, int col)
{
    auto isWord = [](QChar c) {
        return c.isLetterOrNumber() || c == QLatin1Char('_')
               || c == QLatin1Char('$');
    };
    if (col < 0 || col >= line.size() || !isWord(line.at(col)))
        return {};
    int start = col;
    while (start > 0 && isWord(line.at(start - 1)))
        --start;
    int end = col;
    while (end < line.size() && isWord(line.at(end)))
        ++end;
    return line.mid(start, end - start);
}

// ------------------------------------------------------ I3-3: references
bool IdeWindow::findReferences()
{
    CodeEditor* editor = currentEditor();
    if (!hub_ || !editor) {
        resultsProducer_.clear();
        searchSummary_ = QStringLiteral("\u0441\u0441\u044b\u043b\u043a\u0438: \u043d\u0435\u0442 \u0430\u043a\u0442\u0438\u0432\u043d\u043e\u0433\u043e \u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0430 \u0438\u043b\u0438 LSP-\u043a\u043b\u044e\u0447\u0430");
        statusBar()->showMessage(searchSummary_);
        return false;
    }
    qmn::lsp::DocumentSyncer* syncer = hub_->syncerFor(editor);
    const QString frame = syncer ? syncer->mirrorText() : QString();
    qmn::lsp::LspClient* client = hub_->clientForUri(session_->uriForEditor(editor));
    const QString wireEncoding = client ? client->positionEncoding() : QString();
    const qint64 tag = hub_->requestReferences(
        editor, editor->position(), true,
        [this, frame, wireEncoding](const qmn::protocol::RpcClient::Reply& r) {
            onReferencesAnswer(r.result, r.isError, r.code, r.message,
                               frame, wireEncoding);
        });
    if (tag == 0) {
        resultsProducer_ = QStringLiteral("references");
        statusBar()->showMessage(searchSummary_); // the refusal, verbatim
        return false;
    }
    resultsProducer_ = QStringLiteral("references");
    searchSummary_ = QStringLiteral("\u0441\u0441\u044b\u043b\u043a\u0438: \u0437\u0430\u043f\u0440\u043e\u0448\u0435\u043d\u044b\u2026");
    statusBar()->showMessage(searchSummary_);
    return true;
}

void IdeWindow::onReferencesAnswer(const QJsonValue& result, bool isError,
                                   int code, const QString& message,
                                   const QString& mirrorFrame,
                                   const QString& wireEncoding)
{
    resultsProducer_ = QStringLiteral("references");
    if (isError) {
        showResultsFor({}, QStringLiteral("references"),
                       QStringLiteral("\u0441\u0441\u044b\u043b\u043a\u0438 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u044b: \u043a\u043e\u0434 %1 \u00b7 %2").arg(code).arg(message));
        return;
    }
    if (result.isNull()) {
        showResultsFor({}, QStringLiteral("references"),
                       QStringLiteral("\u0441\u0441\u044b\u043b\u043e\u043a \u043d\u0435\u0442: \u0441\u0435\u0440\u0432\u0435\u0440 \u043e\u0442\u0432\u0435\u0442\u0438\u043b \u043f\u0443\u0441\u0442\u043e"));
        return;
    }
    const QVector<qmn::search::FileMatch> grouped
        = groupReferences(result, mirrorFrame, wireEncoding);
    int hits = 0;
    for (const qmn::search::FileMatch& fm : grouped)
        hits += fm.lines.size();
    if (grouped.isEmpty()) {
        showResultsFor({}, QStringLiteral("references"),
                       QStringLiteral("\u0441\u0441\u044b\u043b\u043e\u043a \u043d\u0435\u0442 \u00b7 \u043d\u0435\u0433\u043e\u0434\u043d\u044b\u0445 \u0437\u0430\u043f\u0438\u0441\u0435\u0439 \u043e\u0442\u0432\u0435\u0442\u0430: %1")
                           .arg(result.isArray() ? result.toArray().size()
                                                 : 0));
        return;
    }
    showResultsFor(grouped, QStringLiteral("references"),
                   QStringLiteral("\u0421\u0441\u044b\u043b\u043e\u043a: %1 \u0432 %2 \u0444\u0430\u0439\u043b\u0430\u0445")
                       .arg(hits)
                       .arg(grouped.size()));
}

QVector<qmn::search::FileMatch>
IdeWindow::groupReferences(const QJsonValue& result,
                           const QString& mirrorFrame,
                           const QString& wireEncoding) const
{
    const auto enc = qmn::lsp::PositionConverter::fromWire(wireEncoding);
    const QString currentPath
        = tabs_->currentIndex() >= 0
              ? tabs_->tabBar()->tabData(tabs_->currentIndex()).toString()
              : QString();
    QHash<QString, QString> frames;
    frames.insert(currentPath, mirrorFrame);
    auto frameFor = [&frames, &mirrorFrame](const QString& path) {
        if (frames.contains(path))
            return frames.value(path);
        if (path.isEmpty())
            return mirrorFrame;
        QString error;
        const QString disk = readTextFile(path, &error);
        frames.insert(path, disk);
        return disk;
    };
    // Files in FIRST-APPEARANCE order of the server's own list; rows inside
    // a file keep the SERVER's order (the panel's walk-order honesty, the
    // I1 shape: the producer's order is the row order, never a re-sort).
    QVector<qmn::search::FileMatch> out;
    QHash<QString, int> fileRow;
    const auto addOne = [&](const QJsonValue& v) {
        const WireLocation w = decodeWireLocation(v);
        if (!w.valid)
            return; // a location that names no frame: it never becomes a
                    // (0,0) phantom row
        QString localPath;
        pathFromUri(w.uri, &localPath);
        const QString frame = frameFor(localPath);
        const qmn::lsp::ModelPosition s = qmn::lsp::PositionConverter::
            toModelPosition(frame, w.selStart.y(), w.selStart.x(), enc);
        const qmn::lsp::ModelPosition e = qmn::lsp::PositionConverter::
            toModelPosition(frame, w.selEnd.y(), w.selEnd.x(), enc);
        const QString key = localPath.isEmpty() ? w.uri : localPath;
        int index = -1;
        auto it = fileRow.constFind(key);
        if (it == fileRow.constEnd()) {
            index = out.size();
            fileRow.insert(key, index);
            qmn::search::FileMatch fm;
            fm.filePath = localPath.isEmpty() ? w.uri : localPath;
            out.append(fm);
        } else {
            index = it.value();
        }
        qmn::search::LineMatch lm;
        lm.line = s.line;
        qmn::search::MatchSpan span;
        span.startCol = s.col;
        span.endCol = e.col;
        lm.spans.append(span);
        lm.lineText = previewOfLine(frame, s.line);
        out[index].lines.append(lm);
    };
    if (result.isArray()) {
        for (const QJsonValue& v : result.toArray())
            addOne(v);
    } else {
        addOne(result);
    }
    return out;
}

void IdeWindow::showResultsFor(const QVector<qmn::search::FileMatch>& grouped,
                               const QString& producer, const QString& summary)
{
    resultsProducer_ = producer;
    results_.clear();
    resultRows_.clear();
    resultsTree_->clear();
    problemRowMap_.clear(); // car I4: the row→problem map is the PRODUCER's
                            // business (only the problems feed fills it)
    for (const qmn::search::FileMatch& fm : grouped)
        appendResultRows(fm); // the I1 door: file groups + per-line leaves,
                              // row-aligned with resultRows_ — a reference
                              // row activates through the SAME
                              // activateSearchResult as a search row
    searchSummary_ = summary;
    statusBar()->showMessage(summary);
}

// ---------------------------------------------------------- I3-4: rename
bool IdeWindow::openRenameOverlay()
{
    CodeEditor* editor = currentEditor();
    if (!hub_ || !editor) {
        renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435: \u043d\u0435\u0442 \u0430\u043a\u0442\u0438\u0432\u043d\u043e\u0433\u043e \u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0430 \u0438\u043b\u0438 LSP-\u043a\u043b\u044e\u0447\u0430");
        statusBar()->showMessage(renameSummary_);
        return false;
    }
    // The prefill is the app's own math over public model doors: the
    // selection if there is one, else the word AT the caret (no new view
    // door — the LEDGER stays clean).
    QString prefill;
    if (editor->hasSelection())
        prefill = editor->selectedText();
    if (prefill.isEmpty()) {
        const TextPosition caret = editor->position();
        prefill = wordAtColumn(editor->document()->lineText(caret.line),
                               caret.col);
    }
    renameEdit_->setText(prefill);
    renameEdit_->selectAll();
    showOverlay(renamePop_, renameEdit_);
    renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435: \u0432\u0432\u0435\u0434\u0438\u0442\u0435 \u0438\u043c\u044f \u0438 Enter");
    statusBar()->showMessage(renameSummary_);
    return true;
}

bool IdeWindow::renameOverlayVisible() const
{
    return renamePop_ && renamePop_->isVisible();
}

QString IdeWindow::renamePrefill() const
{
    return renameEdit_ ? renameEdit_->text() : QString();
}

void IdeWindow::commitRename(const QString& newName)
{
    CodeEditor* editor = currentEditor();
    if (!hub_ || !editor) {
        renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435: \u043d\u0435\u0442 \u0430\u043a\u0442\u0438\u0432\u043d\u043e\u0433\u043e \u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0430 \u0438\u043b\u0438 LSP-\u043a\u043b\u044e\u0447\u0430");
        statusBar()->showMessage(renameSummary_);
        return;
    }
    if (newName.trimmed().isEmpty()) {
        // LOUD, and the overlay STAYS open: the name is the user's, not
        // ours to invent (the quick-open empty-query face's sibling).
        renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435: \u043f\u0443\u0441\u0442\u043e\u0435 \u0438\u043c\u044f \u2014 \u0437\u0430\u043f\u0440\u043e\u0441 \u043d\u0435 \u043e\u0442\u043f\u0440\u0430\u0432\u043b\u0435\u043d");
        statusBar()->showMessage(renameSummary_);
        return;
    }
    const QString uri = session_->uriForEditor(editor);
    const qint64 tag = hub_->requestRename(
        editor, editor->position(), newName,
        [this, uri](const qmn::protocol::RpcClient::Reply& r) {
            onRenameAnswer(r.result, r.isError, r.code, r.message, uri);
        });
    if (tag == 0) {
        statusBar()->showMessage(renameSummary_); // the refusal, verbatim
        return;                                   // the overlay stays open
    }
    renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435: \u0437\u0430\u043f\u0440\u043e\u0448\u0435\u043d\u043e\u2026");
    statusBar()->showMessage(renameSummary_);
}

void IdeWindow::onRenameAnswer(const QJsonValue& result, bool isError, int code,
                               const QString& message, const QString& docUri)
{
    if (isError) {
        renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e: \u043a\u043e\u0434 %1 \u00b7 %2")
                             .arg(code).arg(message);
        statusBar()->showMessage(renameSummary_); // the overlay stays OPEN —
                                                  // the next name may yet be
                                                  // the truth
        return;
    }
    if (result.isNull()) {
        // The server's OWN cannot-rename face (prepareRename's null): no
        // applier runs, nothing changes.
        renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435: \u0441\u0435\u0440\u0432\u0435\u0440 \u043e\u0442\u0432\u0435\u0442\u0438\u043b \u043e\u0442\u043a\u0430\u0437\u043e\u043c null");
        statusBar()->showMessage(renameSummary_);
        return;
    }
    qmn::lsp::LspClient* client = hub_->clientForUri(docUri);
    const qmn::glue::LspHub::ApplyReport report
        = hub_->applyReplyEdit(result, client); // ONE undo group per document
                                                // (the applier's frozen law —
                                                // the app never hand-rolls
                                                // the edit walk)
    if (report.applied) {
        renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435: \u043f\u0440\u0438\u043c\u0435\u043d\u0435\u043d\u043e \u00b7 \u043f\u0440\u0430\u0432\u043e\u043a: %1 \u00b7 \u0434\u043e\u043a\u0443\u043c\u0435\u043d\u0442\u043e\u0432: %2")
                             .arg(report.editsApplied)
                             .arg(report.documentsChanged);
        closeOverlay();
    } else {
        renameSummary_ = QStringLiteral("\u043f\u0435\u0440\u0435\u0438\u043c\u0435\u043d\u043e\u0432\u0430\u043d\u0438\u0435 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e: %1")
                             .arg(report.refused.join(QStringLiteral("; ")));
    }
    statusBar()->showMessage(renameSummary_);
}

// --------------------------------------------------- I3-4: code actions
bool IdeWindow::showCodeActions()
{
    CodeEditor* editor = currentEditor();
    if (!hub_ || !editor) {
        actionsSummary_ = QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u044f: \u043d\u0435\u0442 \u0430\u043a\u0442\u0438\u0432\u043d\u043e\u0433\u043e \u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0430 \u0438\u043b\u0438 LSP-\u043a\u043b\u044e\u0447\u0430");
        statusBar()->showMessage(actionsSummary_);
        return false;
    }
    codeActions_.clear();
    actionsList_->clear();
    const qint64 tag = hub_->requestCodeActions(
        editor, editor->position(),
        [this](const qmn::protocol::RpcClient::Reply& r) {
            onCodeActionsAnswer(r.result, r.isError, r.code, r.message);
        });
    if (tag == 0) {
        statusBar()->showMessage(actionsSummary_); // the refusal, verbatim
        return false;
    }
    actionsSummary_ = QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u044f: \u0437\u0430\u043f\u0440\u043e\u0448\u0435\u043d\u044b\u2026");
    statusBar()->showMessage(actionsSummary_);
    return true;
}

void IdeWindow::onCodeActionsAnswer(const QJsonValue& result, bool isError,
                                    int code, const QString& message)
{
    if (isError) {
        actionsSummary_ = QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u044f \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u044b: \u043a\u043e\u0434 %1 \u00b7 %2")
                              .arg(code).arg(message);
        statusBar()->showMessage(actionsSummary_);
        return;
    }
    if (!result.isArray()) {
        actionsSummary_ = result.isNull()
                              ? QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u0439 \u043d\u0435\u0442: \u0441\u0435\u0440\u0432\u0435\u0440 \u043e\u0442\u0432\u0435\u0442\u0438\u043b \u043f\u0443\u0441\u0442\u043e")
                              : QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u044f: \u043d\u0435\u043e\u0436\u0438\u0434\u0430\u043d\u043d\u044b\u0439 \u043e\u0442\u0432\u0435\u0442 \u2014 \u043d\u0435 \u0441\u043f\u0438\u0441\u043e\u043a");
        statusBar()->showMessage(actionsSummary_);
        return;
    }
    for (const QJsonValue& v : result.toArray()) {
        codeActions_.append(v);
        const QString title
            = v.isObject() ? wireStr(v.toObject(), QStringLiteral("title"))
                           : QString();
        actionsList_->addItem(title.isEmpty()
                                  ? QStringLiteral("\u0437\u0430\u043f\u0438\u0441\u044c \u0431\u0435\u0437 \u043d\u0430\u0437\u0432\u0430\u043d\u0438\u044f")
                                  : title);
    }
    actionsSummary_ = QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u0439: %1").arg(codeActions_.size());
    statusBar()->showMessage(actionsSummary_);
    if (!codeActions_.isEmpty())
        showActionsOverlay(); // the rows EXIST even with no popup — the
                              // count/label/run doors are the driving face
}

void IdeWindow::showActionsOverlay()
{
    closeOverlay(); // one overlay at a time
    const int w = qMax(360, qMin(680, static_cast<int>(width() * 0.6)));
    const int h = qMax(220, qMin(460, static_cast<int>(height() * 0.55)));
    actionsPop_->setGeometry((width() - w) / 2,
                             static_cast<int>(height() * 0.2), w, h);
    actionsPop_->show();
    actionsPop_->raise();
    actionsList_->setFocus();
}

int IdeWindow::codeActionRowCount() const
{
    return codeActions_.size();
}

QString IdeWindow::codeActionLabelAt(int row) const
{
    if (row < 0 || row >= codeActions_.size()
        || !codeActions_.at(row).isObject())
        return {};
    const QString title
        = wireStr(codeActions_.at(row).toObject(), QStringLiteral("title"));
    return title; // "" for an untitled entry — the row still RANKS, it is
                  // just honest about having no label
}

bool IdeWindow::runCodeAction(int row)
{
    if (row < 0 || row >= codeActions_.size())
        return false;
    if (!hub_) {
        actionsSummary_ = QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u0435: LSP-\u043a\u043b\u044e\u0447 \u0443\u0436\u0435 \u043e\u043f\u0443\u0449\u0435\u043d");
        statusBar()->showMessage(actionsSummary_);
        return false;
    }
    const QJsonValue v = codeActions_.at(row);
    if (!v.isObject()) {
        actionsSummary_ = QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u0435 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e: \u0437\u0430\u043f\u0438\u0441\u044c \u043e\u0442\u0432\u0435\u0442\u0430 \u043d\u0435 \u043e\u0431\u044a\u0435\u043a\u0442");
        statusBar()->showMessage(actionsSummary_);
        return false;
    }
    const QJsonObject action = v.toObject();
    const QString docUri = wireStr(action, QStringLiteral("documentUri"));
    const QString uri = docUri.isEmpty()
        ? (currentEditor() ? session_->uriForEditor(currentEditor()) : QString())
        : docUri;
    qmn::lsp::LspClient* client = hub_->clientForUri(uri);
    // applyCodeAction is the applier's own door: the item's `edit`, or the
    // WorkspaceEdit hidden in command.arguments[0] (clangd's tweak shape).
    // An item that is PURELY a workspace command refuses THROUGH THE
    // APPLIER with its reason — v1 never executes a server's arbitrary
    // command (PLAN's v1 stance, and the refusal text is the record).
    const qmn::glue::LspHub::ApplyReport report
        = hub_->applyCodeAction(action, client);
    if (report.applied) {
        actionsSummary_ = QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u0435 \u043f\u0440\u0438\u043c\u0435\u043d\u0435\u043d\u043e: \u043f\u0440\u0430\u0432\u043e\u043a %1 \u00b7 \u0434\u043e\u043a\u0443\u043c\u0435\u043d\u0442\u043e\u0432 %2")
                              .arg(report.editsApplied)
                              .arg(report.documentsChanged);
        closeOverlay();
    } else {
        actionsSummary_ = QStringLiteral("\u0434\u0435\u0439\u0441\u0442\u0432\u0438\u0435 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e: %1")
                              .arg(report.refused.join(QStringLiteral("; ")));
    }
    statusBar()->showMessage(actionsSummary_);
    return report.applied;
}

// ------------------------------------------------------- I3-4: formatting
bool IdeWindow::formatDocument()
{
    CodeEditor* editor = currentEditor();
    if (!hub_ || !editor) {
        formatSummary_ = QStringLiteral("\u0444\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435: \u043d\u0435\u0442 \u0430\u043a\u0442\u0438\u0432\u043d\u043e\u0433\u043e \u0440\u0435\u0434\u0430\u043a\u0442\u043e\u0440\u0430 \u0438\u043b\u0438 LSP-\u043a\u043b\u044e\u0447\u0430");
        statusBar()->showMessage(formatSummary_);
        return false;
    }
    const QString uri = session_->uriForEditor(editor);
    const qint64 tag = hub_->requestFormatting(
        editor, [this, uri](const qmn::protocol::RpcClient::Reply& r) {
            onFormatAnswer(r.result, r.isError, r.code, r.message, uri);
        });
    if (tag == 0) {
        statusBar()->showMessage(formatSummary_); // the refusal, verbatim
        return false;
    }
    formatSummary_ = QStringLiteral("\u0444\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435: \u0437\u0430\u043f\u0440\u043e\u0448\u0435\u043d\u043e\u2026");
    statusBar()->showMessage(formatSummary_);
    return true;
}

void IdeWindow::onFormatAnswer(const QJsonValue& result, bool isError, int code,
                               const QString& message, const QString& docUri)
{
    if (isError) {
        formatSummary_ = QStringLiteral("\u0444\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e: \u043a\u043e\u0434 %1 \u00b7 %2")
                             .arg(code).arg(message);
        statusBar()->showMessage(formatSummary_);
        return;
    }
    if (result.isNull()) {
        formatSummary_ = QStringLiteral("\u0444\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435: \u0441\u0435\u0440\u0432\u0435\u0440 \u043e\u0442\u0432\u0435\u0442\u0438\u043b \u043f\u0443\u0441\u0442\u043e");
        statusBar()->showMessage(formatSummary_);
        return;
    }
    if (!result.isArray()) {
        formatSummary_ = QStringLiteral("\u0444\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435: \u043d\u0435\u043e\u0436\u0438\u0434\u0430\u043d\u043d\u044b\u0439 \u043e\u0442\u0432\u0435\u0442 \u2014 \u043d\u0435 \u0441\u043f\u0438\u0441\u043e\u043a");
        statusBar()->showMessage(formatSummary_);
        return;
    }
    // The document is resolved BY URI at answer time (never a captured view
    // pointer): a tab closed mid-flight leaves a null here, not a dangling
    // CodeEditor the applier would write into.
    CodeEditor* target = session_->editorForUri(docUri);
    if (!target) {
        formatSummary_ = QStringLiteral("\u0444\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435: \u0432\u043a\u043b\u0430\u0434\u043a\u0430 \u0434\u043e\u043a\u0443\u043c\u0435\u043d\u0442\u0430 \u0437\u0430\u043a\u0440\u044b\u0442\u0430, \u043f\u043e\u043a\u0430 \u0448\u0451\u043b \u043e\u0442\u0432\u0435\u0442");
        statusBar()->showMessage(formatSummary_);
        return;
    }
    qmn::lsp::LspClient* client = hub_->clientForUri(docUri);
    const qmn::glue::LspHub::ApplyReport report
        = hub_->applyTextEditList(target, result, client); // a BARE TextEdit[]
                                                           // (the formatting
                                                           // shape) — the
                                                           // applier's door,
                                                           // not a hand walk
    if (report.applied) {
        formatSummary_ = QStringLiteral("\u0444\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435: \u043f\u0440\u0438\u043c\u0435\u043d\u0435\u043d\u043e \u00b7 \u043f\u0440\u0430\u0432\u043e\u043a: %1")
                             .arg(report.editsApplied);
    } else {
        formatSummary_ = QStringLiteral("\u0444\u043e\u0440\u043c\u0430\u0442\u0438\u0440\u043e\u0432\u0430\u043d\u0438\u0435 \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u043e: %1")
                             .arg(report.refused.join(QStringLiteral("; ")));
    }
    statusBar()->showMessage(formatSummary_);
}

// --------------------------------------------------------- I3-5: outline
void IdeWindow::buildOutlineDock()
{
    outlineDock_ = new QDockWidget(QStringLiteral("\u0421\u0438\u043c\u0432\u043e\u043b\u044b"), this);
    outlineDock_->setObjectName(QStringLiteral("qmn.dock.outline")); // the same name
    // law (car U2-4): four docks, four stable keys, and the session's dock block stops
    // being a guess about which dock is which
    auto* panel = new QWidget(outlineDock_);
    auto* lay = new QVBoxLayout(panel);
    auto* head = new QHBoxLayout();
    outlineRefreshBtn_ = new QPushButton(QStringLiteral("\u041e\u0431\u043d\u043e\u0432\u0438\u0442\u044c"), panel);
    outlineSummaryLabel_ = new QLabel(QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u044b: LSP-\u0441\u0435\u0440\u0432\u0435\u0440 \u043d\u0435 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0451\u043d"), panel);
    outlineSummaryLabel_->setWordWrap(true);
    head->addWidget(outlineRefreshBtn_);
    head->addWidget(outlineSummaryLabel_, 1);
    lay->addLayout(head);
    outlineTree_ = new QTreeWidget(panel);
    outlineTree_->setHeaderLabels({QStringLiteral("\u0421\u0438\u043c\u0432\u043e\u043b"), QStringLiteral("\u0421\u0442\u0440\u043e\u043a\u0430")});
    outlineTree_->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    outlineTree_->setRootIsDecorated(true);
    connect(outlineTree_, &QTreeWidget::itemDoubleClicked, this,
            [this](QTreeWidgetItem* item, int) {
                const QVariant row = item->data(0, kOutlineRowRole);
                if (row.isValid())
                    outlineActivate(row.toInt());
            });
    lay->addWidget(outlineTree_, 1);
    outlineDock_->setWidget(panel);
    addDockWidget(Qt::RightDockWidgetArea, outlineDock_);
    connect(outlineRefreshBtn_, &QPushButton::clicked, this,
            [this] {
                outlineDebounce_->stop(); // a manual pull outranks a pending
                                          // debounce — one ask, no queue
                refreshOutline();
            });
}

void IdeWindow::refreshOutline()
{
    ++outlineGeneration_; // EVERY refresh retires the pulls already on the
                          // wire (a late answer for another tab or an older
                          // text never paints over the newest ask)
    outlineBusy_ = false;
    CodeEditor* editor = currentEditor();
    if (!hub_ || !editor) {
        clearOutlineRows(QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u044b: LSP-\u0441\u0435\u0440\u0432\u0435\u0440 \u043d\u0435 \u043f\u043e\u0434\u043a\u043b\u044e\u0447\u0451\u043d"));
        return;
    }
    qmn::lsp::DocumentSyncer* syncer = hub_->syncerFor(editor);
    const QString frame = syncer ? syncer->mirrorText() : QString();
    qmn::lsp::LspClient* client =
        hub_->clientForUri(session_->uriForEditor(editor));
    const QString wireEncoding = client ? client->positionEncoding() : QString();
    const int generation = outlineGeneration_;
    const qint64 tag = hub_->requestDocumentSymbol(
        editor, [this, generation, frame, wireEncoding](
                    const qmn::protocol::RpcClient::Reply& r) {
            onOutlineAnswer(generation, r.result, r.isError, r.code,
                            r.message, frame, wireEncoding);
        });
    if (tag == 0) {
        // The refusal fired the handler SYNCHRONOUSLY above (either it
        // re-armed the debounce — the still-starting face — or it cleared
        // the rows LOUDLY; a stale tree never poses as current).
        return;
    }
    outlineRetry_ = 0; // an ask that MADE IT onto the wire resets the wait
    outlineBusy_ = true;
    outlineSummary_ = QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u044b: \u0437\u0430\u043f\u0440\u043e\u0448\u0435\u043d\u044b\u2026");
    outlineSummaryLabel_->setText(outlineSummary_);
}

void IdeWindow::onOutlineAnswer(int generation, const QJsonValue& result,
                                bool isError, int code, const QString& message,
                                const QString& mirrorFrame,
                                const QString& wireEncoding)
{
    if (generation != outlineGeneration_)
        return; // SUPERSEDED: the tab moved or the document moved on while
                // the wire was in flight — painting this would pose an old
                // text as the current one
    outlineBusy_ = false;
    // THE STILL-STARTING FACE (the outline's OWN policy — the tenth door
    // only answers): a CLAIMED document whose server has not finished its
    // handshake is not a truth the user should eat, so the outline re-arms
    // its debounce, bounded by kOutlineMaxRetries, and the face SAYS so. A
    // document NO spec claims never reaches this branch (no syncer), and the
    // cap bounds even a server that never becomes ready — past the cap the
    // refusal face is the honest one.
    if (code == int(qmn::lsp::LspClient::kWireServerNotInitialized)
        && hub_ && currentEditor() && hub_->syncerFor(currentEditor())
        && outlineRetry_ < kOutlineMaxRetries) {
        ++outlineRetry_;
        outlineSummary_ = QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u044b: \u0441\u0435\u0440\u0432\u0435\u0440 \u0435\u0449\u0451 \u043f\u043e\u0434\u043d\u0438\u043c\u0430\u0435\u0442\u0441\u044f \u00b7 \u043f\u043e\u043f\u044b\u0442\u043a\u0430 %1")
                              .arg(outlineRetry_);
        outlineSummaryLabel_->setText(outlineSummary_);
        outlineDebounce_->start();
        return;
    }
    if (isError) {
        clearOutlineRows(QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u044b \u043e\u0442\u043a\u043b\u043e\u043d\u0435\u043d\u044b: \u043a\u043e\u0434 %1 \u00b7 %2")
                             .arg(code).arg(message));
        return;
    }
    decodeOutline(mirrorFrame, wireEncoding, result);
}

void IdeWindow::clearOutlineRows(const QString& why)
{
    outlineRows_.clear();
    outlineFlat_.clear();
    if (outlineTree_)
        outlineTree_->clear();
    if (why.isEmpty())
        return;
    outlineSummary_ = why;
    if (outlineSummaryLabel_)
        outlineSummaryLabel_->setText(outlineSummary_);
    // The outline NEVER posts to the status bar: that channel is the SHARED
    // one the project/tab/search faces already own (tst_ide's project-
    // message pin is the tripwire that caught this at the car), while the
    // dock's OWN label is where an outline truth lives — one face, no steal.

}

void IdeWindow::decodeOutline(const QString& mirrorFrame,
                              const QString& wireEncoding,
                              const QJsonValue& result)
{
    outlineRows_.clear();
    outlineFlat_.clear();
    if (!result.isArray()) {
        clearOutlineRows(result.isNull()
                             ? QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u043e\u0432 \u043d\u0435\u0442: \u0441\u0435\u0440\u0432\u0435\u0440 \u043e\u0442\u0432\u0435\u0442\u0438\u043b \u043f\u0443\u0441\u0442\u043e")
                             : QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u044b: \u043d\u0435\u043e\u0436\u0438\u0434\u0430\u043d\u043d\u044b\u0439 \u043e\u0442\u0432\u0435\u0442 \u2014 \u043d\u0435 \u0441\u043f\u0438\u0441\u043e\u043a"));
        return;
    }
    const QJsonArray items = result.toArray();
    if (items.isEmpty()) {
        clearOutlineRows(QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u043e\u0432 \u043d\u0435\u0442: \u0441\u0435\u0440\u0432\u0435\u0440 \u043e\u0442\u0432\u0435\u0442\u0438\u043b \u043f\u0443\u0441\u0442\u043e"));
        return;
    }
    const auto enc = qmn::lsp::PositionConverter::fromWire(wireEncoding);
    // THE TWO WIRE SHAPES, decoded per ENTRY (a conforming server answers
    // DocumentSymbol[] with selectionRange/children; a sloppy one answers
    // SymbolInformation[] with location + containerName DESPITE the client's
    // hierarchicalDocumentSymbolSupport claim — tst_lsp's flat leg proves the
    // door carries that whole shape, this is where it becomes a tree):
    //   * tree entry  -> recursion, children nest UNDER the parent;
    //   * flat entry  -> a parent-less row, adopted by the LAST earlier row
    //     whose name equals containerName (a flat SymbolInformation[] is
    //     preorder, so the parent always precedes its children — the LAST
    //     such row is the innermost one; no containerName match = a root).
    auto decodePos = [this, enc, &mirrorFrame](const QJsonObject& obj,
                                               const QString& key,
                                               int* startLine, int* startCol,
                                               int* endLine, int* endCol) {
        const QPair<QPoint, QPoint> r = wireRange(obj, key);
        const qmn::lsp::ModelPosition s = qmn::lsp::PositionConverter::
            toModelPosition(mirrorFrame, r.first.y(), r.first.x(), enc);
        const qmn::lsp::ModelPosition e = qmn::lsp::PositionConverter::
            toModelPosition(mirrorFrame, r.second.y(), r.second.x(), enc);
        *startLine = s.line;
        *startCol = s.col;
        *endLine = e.line;
        *endCol = e.col;
    };
    bool sawTree = false, sawFlat = false, depthCut = false;
    std::function<int(const QJsonValue&, int)> addTree =
        [&](const QJsonValue& value, int depth) -> int {
        if (!value.isObject())
            return -1;
        const QJsonObject obj = value.toObject();
        OutlineNode node;
        node.name = wireStr(obj, QStringLiteral("name"));
        node.detail = wireStr(obj, QStringLiteral("detail"));
        const int kind = int(wireInt(obj, QStringLiteral("kind"), -1));
        node.kindLabel = kindLabelFor(kind);
        decodePos(obj, QStringLiteral("selectionRange"), &node.startLine,
                  &node.startCol, &node.endLine, &node.endCol);
        const int row = outlineRows_.size();
        outlineRows_.append(node);
        outlineFlat_.append(row); // PREORDER is the read order (row i of the
                                  // read faces IS outlineFlat_[i])
        if (depth < kOutlineMaxDepth) {
            for (const QJsonValue& child :
                 obj.value(QStringLiteral("children")).toArray())
                if (const int childRow = addTree(child, depth + 1);
                    childRow >= 0)
                    outlineRows_[row].childRows.append(childRow);
        } else {
            depthCut = true;
        }
        return row;
    };
    for (const QJsonValue& v : items) {
        if (!v.isObject())
            continue;
        const QJsonObject obj = v.toObject();
        if (obj.contains(QStringLiteral("selectionRange"))
            || obj.contains(QStringLiteral("children"))) {
            sawTree = true;
            addTree(v, 0);
            continue;
        }
        sawFlat = true;
        OutlineNode node;
        node.name = wireStr(obj, QStringLiteral("name"));
        const QJsonObject loc = wireObj(obj, QStringLiteral("location"));
        const int kind = int(wireInt(obj, QStringLiteral("kind"), -1));
        node.kindLabel = kindLabelFor(kind);
        decodePos(loc, QStringLiteral("range"), &node.startLine, &node.startCol,
                  &node.endLine, &node.endCol);
        // The FLAT answer carries no detail; a non-spec extra member (the
        // fake's "hover" witness) is simply NOT read — the door carried it,
        // the outline has no use for it, and nothing about it is invented.
        const int row = outlineRows_.size();
        outlineRows_.append(node);
        outlineFlat_.append(row);
        const QString parentName = wireStr(obj, QStringLiteral("containerName"));
        if (!parentName.isEmpty()) {
            for (int i = row - 1; i >= 0; --i) {
                if (outlineRows_.at(i).name == parentName) {
                    outlineRows_[i].childRows.append(row); // LAST match wins:
                                                           // the innermost
                                                           // earlier namesake
                    break;
                }
            }
        }
    }
    rebuildOutlineTree();
    if (outlineRows_.isEmpty()) {
        clearOutlineRows(QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u043e\u0432 \u043d\u0435\u0442: \u043d\u0438 \u043e\u0434\u043d\u0430 \u0437\u0430\u043f\u0438\u0441\u044c \u043e\u0442\u0432\u0435\u0442\u0430 \u043d\u0435 \u0440\u0430\u0437\u043e\u0431\u0440\u0430\u043d\u0430"));
        return;
    }
    QString mode;
    if (sawTree && sawFlat)
        mode = QStringLiteral(" \u00b7 \u0432 \u043e\u0442\u0432\u0435\u0442\u0435 \u0441\u043c\u0435\u0448\u0430\u043d\u044b \u043e\u0431\u0435 \u0444\u043e\u0440\u043c\u044b");
    else if (sawFlat)
        mode = QStringLiteral(" \u00b7 \u043e\u0442\u0432\u0435\u0442 \u0441\u0435\u0440\u0432\u0435\u0440\u0430 \u043f\u043b\u043e\u0441\u043a\u0438\u0439, \u0438\u0435\u0440\u0430\u0440\u0445\u0438\u044f \u0441\u043e\u0431\u0440\u0430\u043d\u0430 \u043f\u043e containerName");
    else
        mode = QStringLiteral(" \u00b7 \u0438\u0435\u0440\u0430\u0440\u0445\u0438\u044f");
    if (depthCut)
        mode += QStringLiteral(" \u00b7 \u0441\u0440\u0435\u0437\u0430\u043d\u043e \u043f\u043e \u0433\u043b\u0443\u0431\u0438\u043d\u0435 %1").arg(kOutlineMaxDepth);
    outlineSummary_ = QStringLiteral("\u0441\u0438\u043c\u0432\u043e\u043b\u043e\u0432: %1%2")
                          .arg(outlineRows_.size())
                          .arg(mode);
    outlineSummaryLabel_->setText(outlineSummary_); // the dock's face, never
                                                   // the shared bar
}

void IdeWindow::rebuildOutlineTree()
{
    outlineTree_->clear();
    // The QTreeWidget MIRRORS outlineRows_ with the SAME row order the read
    // doors expose (outlineFlat_ is preorder, so a parent row is always
    // built before its children — one pass, no recursion).
    QVector<int> parentOf(outlineRows_.size(), -1);
    for (int row = 0; row < outlineRows_.size(); ++row)
        for (int child : outlineRows_.at(row).childRows)
            parentOf[child] = row;
    QVector<QTreeWidgetItem*> items(outlineRows_.size(), nullptr);
    for (int row : outlineFlat_) {
        const OutlineNode& node = outlineRows_.at(row);
        const int parentRow = parentOf.value(row, -1);
        QTreeWidgetItem* parentItem
            = (parentRow >= 0 && items.value(parentRow)) ? items.at(parentRow)
                                                         : nullptr;
        // A stranded row (its adopter is gone — adoption only ever points
        // BACK to an earlier row, so a cycle is impossible and the miss is a
        // belt, never a routine) still GETS A ROW at the top level: dropping
        // a symbol would erase the server's truth.
        auto* item = parentItem ? new QTreeWidgetItem(parentItem)
                                : new QTreeWidgetItem(outlineTree_);
        QString text = node.kindLabel + QLatin1Char(' ') + node.name;
        if (!node.detail.isEmpty())
            text += QStringLiteral(" \u00b7 ") + node.detail;
        item->setText(0, text);
        item->setText(1, QString::number(node.startLine + 1)); // 1-based
                                                               // DISPLAY (the
                                                               // panel's law)
        item->setData(0, kOutlineRowRole, row);
        items[row] = item;
    }
    outlineTree_->expandAll();
}

int IdeWindow::outlineParentAt(int row) const
{
    // THE NESTING FACE (the flat rebuild's proof: an adoption that never
    // happened shows up here as nothing but -1 rows): the row's ADOPTER,
    // -1 for a root, -2 when the row itself is out of range.
    if (row < 0 || row >= outlineRows_.size())
        return -2; // OUT of range — a value no real row can carry
    for (int candidate = 0; candidate < outlineRows_.size(); ++candidate)
        if (outlineRows_.at(candidate).childRows.contains(row))
            return candidate;
    return -1;
}

int IdeWindow::outlineRowCount() const
{
    return outlineFlat_.size();
}

QString IdeWindow::outlineTextAt(int row) const
{
    if (row < 0 || row >= outlineFlat_.size())
        return {};
    const OutlineNode& node = outlineRows_.at(outlineFlat_.at(row));
    QString text = node.kindLabel + QLatin1Char(' ') + node.name;
    if (!node.detail.isEmpty())
        text += QStringLiteral(" \u00b7 ") + node.detail;
    return text;
}

bool IdeWindow::outlineActivate(int row)
{
    if (row < 0 || row >= outlineFlat_.size())
        return false;
    if (!currentEditor())
        return false; // the outline always describes the CURRENT document —
                      // its rows never claim another file to open
    const OutlineNode& node = outlineRows_.at(outlineFlat_.at(row));
    JumpTarget target;
    target.path = tabs_->tabBar()->tabData(tabs_->currentIndex()).toString();
    target.startLine = node.startLine;
    target.startCol = node.startCol;
    target.endLine = node.endLine;
    target.endCol = node.endCol;
    return revealJumpTarget(target, false); // caret at the END (the panel's
                                            // face; a jump is the START face)
}

QString IdeWindow::outlineSummary() const
{
    return outlineSummary_;
}

QString IdeWindow::jumpSummary() const { return jumpSummary_; }
QString IdeWindow::renameSummary() const { return renameSummary_; }
QString IdeWindow::formatSummary() const { return formatSummary_; }
QString IdeWindow::codeActionsSummary() const { return actionsSummary_; }


// ================= car I4: tasks + the problem matcher =================
//
// The layering note this section has to state (PLAN's opening record): the
// matcher stays APP CODE — one user, and its test surface already rides
// tst_ide's link of qmn_ide_app through the window's own doors, exactly like
// the I1 panel's rows did. No new library, and no search-record widening: the
// rows ride qmn::search's OWN FileMatch/LineMatch/MatchSpan currency and the
// I1 flattening door (appendResultRows) plus the I3 owner door (showResultsFor)
// unchanged.

namespace {

// THE TWO MATCHER SHAPES (v1: the gcc/clang family and MSVC — the declared
// pair; "none" names nothing). tst_ide pins them against tests/faketask's
// TEXT: each mode prints its own family's rows, the noise a real build prints,
// and the OTHER family's line, which must be refused.
//
// gcc:  ^\S.*? : LINE : [COL :] SEVERITY : MESSAGE $
//   * ^\S is load-bearing: an indented caret/continuation line
//     ("      |          ^") never becomes a row;
//   * requiring ":DIGITS:" refuses BOTH "collect2: error: ld returned 1 exit
//     status" (no digits after the colon) and the MSVC shape (whose colon is
//     followed by a space) — the never-invent-a-row law decided by regex
//     arithmetic, not by a name table;
//   * the column group is optional (the no-column gcc shape is real).
constexpr char kGccProblemPattern[] =
    R"(^(\S.*?):(\d+):(?:(\d+):)?\s*(fatal error|error|warning|note):\s*(.*)$)";
// msvc: path(LINE[,COL]): SEVERITY CODE : MESSAGE — the parens and the code
// token are what make a gcc line refuse under THIS pattern (a symmetric
// refusal: the pair never reads each other's shape).
constexpr char kMsvcProblemPattern[] =
    R"(^(\S*?)\((\d+)(?:,(\d+))?\):\s*(fatal error|error|warning|note)\s+([A-Za-z]+\d*)\s*:\s*(.*))";

const QRegularExpression& gccProblemRe()
{
    static const QRegularExpression re(QString::fromLatin1(kGccProblemPattern));
    return re;
}

const QRegularExpression& msvcProblemRe()
{
    static const QRegularExpression re(QString::fromLatin1(kMsvcProblemPattern));
    return re;
}

// The severity table (recorded at the door, PLAN): error AND fatal error are
// the view's Error, warning is Warning, note is Information. The door's face
// is a plain QString; the enum is built only where the M5 feed is written.
QString severityFromWord(const QString& word)
{
    if (word == QLatin1String("warning"))
        return QStringLiteral("warning");
    if (word == QLatin1String("note"))
        return QStringLiteral("information");
    return QStringLiteral("error"); // "error" | "fatal error"
}

CodeEditor::Severity severityToView(const QString& name)
{
    if (name == QLatin1String("warning"))
        return CodeEditor::Severity::Warning;
    if (name == QLatin1String("information"))
        return CodeEditor::Severity::Information;
    return CodeEditor::Severity::Error;
}

} // namespace

bool IdeWindow::parseGccLine(const QString& line, ProblemRow* out)
{
    const QRegularExpressionMatch m = gccProblemRe().match(line);
    if (!m.hasMatch())
        return false;
    bool ok = false;
    const int wireLine = m.captured(2).toInt(&ok);
    if (!ok || wireLine < 1)
        return false; // line 0 is a structural lie, never a row
    out->filePath = m.captured(1);
    out->line = wireLine - 1; // wire 1-based -> model 0-based (the whole
                              // project's convention)
    bool colOk = false;
    const int wireCol = m.captured(3).toInt(&colOk); // absent -> 0, colOk false
    out->startCol = colOk && wireCol >= 1 ? wireCol - 1 : 0;
    // ONE CELL, never an invented extent: the compiler pointed at a COLUMN,
    // and the caret line that WOULD show the extent is noise we refuse to
    // parse. A missing column marks the line's start. The panel's span and the
    // Diagnostic's range both ride their doors' total clamping (a column past
    // the line's length is a drifting reveal, never a corruption — the
    // clamping law the panel already pins).
    out->endCol = out->startCol + 1;
    out->severity = severityFromWord(m.captured(4));
    out->message = m.captured(5); // verbatim, the gcc '[-Wflag]' tail and all
    return true;
}

bool IdeWindow::parseMsvcLine(const QString& line, ProblemRow* out)
{
    const QRegularExpressionMatch m = msvcProblemRe().match(line);
    if (!m.hasMatch())
        return false;
    bool ok = false;
    const int wireLine = m.captured(2).toInt(&ok);
    if (!ok || wireLine < 1)
        return false;
    out->filePath = m.captured(1);
    out->line = wireLine - 1;
    bool colOk = false;
    const int wireCol = m.captured(3).toInt(&colOk);
    out->startCol = colOk && wireCol >= 1 ? wireCol - 1 : 0;
    out->endCol = out->startCol + 1;
    out->severity = severityFromWord(m.captured(4));
    // The MSVC code token (C2065 & friends) is STRUCTURAL — it is folded back
    // into the message rather than dropped (no separate code face in v1).
    out->message = m.captured(5) + QStringLiteral(": ") + m.captured(6);
    return true;
}

void IdeWindow::resolveProblemPath(ProblemRow* row) const
{
    // An ABSOLUTE path is honored; a RELATIVE one resolves against the TASK's
    // cwd (the compiler's own frame of reference — usually the process's, and
    // the task's cwd is exactly what we set and what the far side prints back).
    QString path = row->filePath;
    path = QDir::isAbsolutePath(path)
        ? QDir::cleanPath(path)
        : QDir::cleanPath(QDir(taskCwd_).filePath(path));
    row->filePath = path;
    // A compiler may name a file that is GONE. The row is the answer; the
    // reveal is a separate truth (openFile's own law), so a phantom row stays
    // VISIBLE with this face carrying the difference.
    row->fileExists = QFileInfo(path).isFile();
}

void IdeWindow::ingestTaskLine(const QString& line)
{
    if (taskMatcher_ == QLatin1String("none"))
        return; // "none" names NOTHING: the run still prints, it just claims
                // no problems
    ProblemRow row;
    const bool hit = taskMatcher_ == QLatin1String("msvc")
        ? parseMsvcLine(line, &row)
        : parseGccLine(line, &row);
    if (!hit)
        return; // the pane's text keeps the line (it is output); it is simply
                // not a problem row
    row.matcher = taskMatcher_;
    resolveProblemPath(&row);
    if (problems_.size() >= kProblemFeedMax) {
        ++problemFeedSkipped_; // the FEED cap's honest face: a pathological
        return;                // 200 000-line log never eats the decoration
    }                          // table
    problems_.append(row);
}

// ---------------- the config face (the file IS the door) ----------------

QString IdeWindow::expandRoots(const QString& text) const
{
    QString out = text;
    out.replace(QLatin1String(kWorkspaceRootToken), projectRoot_);
    return out;
}

bool IdeWindow::readTasksConfig()
{
    tasks_.clear();
    taskConfigSummary_.clear();
    if (projectRoot_.isEmpty())
        return false; // no root: nothing to read, nothing to say

    const QString path = QDir(projectRoot_).filePath(QLatin1String(kTasksConfigName));
    if (!QFileInfo(path).isFile())
        return false; // NO FILE is not a refusal — nothing is configured, and
                      // an empty summary is the honest face (the lsp.json
                      // fold's own precedent at this same door)

    QString error;
    const QString text = readTextFile(path, &error);
    if (!error.isEmpty()) {
        taskConfigSummary_ = QStringLiteral("задачи: не прочитать %1 — %2")
                                 .arg(path, error);
        return false;
    }
    QJsonParseError parse{};
    const QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8(), &parse);
    if (doc.isNull() || !doc.isObject()) {
        taskConfigSummary_ = QStringLiteral("задачи: %1 — %2")
                                 .arg(path,
                                      parse.error != QJsonParseError::NoError
                                          ? parse.errorString()
                                          : QStringLiteral("ожидался объект-корень"));
        return false;
    }
    const QJsonObject root = doc.object();
    const auto refuse = [this, &path](const QString& reason) {
        // ONE refusal shape, naming the FILE, and the config reads as NOTHING:
        // a half-registry of tasks is the lie a silent partial read tells (the
        // loud-refusal law this window already froze for the search engine's
        // query and the I3 feature gates).
        taskConfigSummary_ = QStringLiteral("задачи: %1 — %2").arg(path, reason);
        tasks_.clear();
        return false;
    };

    const QJsonValue tasksValue = root.value(QStringLiteral("tasks"));
    if (!tasksValue.isArray())
        return refuse(QStringLiteral("ключ \"tasks\" должен быть списком"));

    QVector<TaskDef> read;
    const QJsonArray arr = tasksValue.toArray();
    for (int i = 0; i < arr.size(); ++i) {
        const QJsonValue value = arr.at(i);
        if (!value.isObject())
            return refuse(QStringLiteral("элемент %1 — не объект").arg(i));
        const QJsonObject obj = value.toObject();
        TaskDef def;
        const QJsonValue label = obj.value(QStringLiteral("label"));
        const QJsonValue command = obj.value(QStringLiteral("command"));
        if (!label.isString() || label.toString().trimmed().isEmpty())
            return refuse(QStringLiteral("элемент %1: нет \"label\"").arg(i));
        if (!command.isString() || command.toString().trimmed().isEmpty())
            return refuse(QStringLiteral("элемент %1 (\"%2\"): нет \"command\"")
                              .arg(i)
                              .arg(label.toString()));
        def.label = label.toString();
        def.command = expandRoots(command.toString());

        const QJsonValue args = obj.value(QStringLiteral("args"));
        if (!args.isUndefined()) {
            if (!args.isArray())
                return refuse(QStringLiteral("элемент %1: \"args\" — не список").arg(i));
            for (const QJsonValue& arg : args.toArray()) {
                if (!arg.isString())
                    return refuse(QStringLiteral("элемент %1: аргумент — не строка").arg(i));
                def.args << expandRoots(arg.toString());
            }
        }
        const QJsonValue cwd = obj.value(QStringLiteral("cwd"));
        if (!cwd.isUndefined()) {
            if (!cwd.isString())
                return refuse(QStringLiteral("элемент %1: \"cwd\" — не строка").arg(i));
            def.cwd = expandRoots(cwd.toString());
        }
        if (def.cwd.isEmpty())
            def.cwd = projectRoot_; // the declared default

        // THE MATCHER IS NAMED, NEVER CONFIGURED INLINE. An unknown name is
        // REFUSED (a silent gcc fallback would invent problems from a language
        // the task does not speak); unknown KEYS elsewhere are IGNORED (the
        // declared forwards-compatibility face).
        const QJsonValue matcherValue = obj.value(QStringLiteral("problemMatcher"));
        def.matcher = QStringLiteral("gcc"); // the declared default
        if (!matcherValue.isUndefined()) {
            if (!matcherValue.isString())
                return refuse(QStringLiteral("элемент %1: \"problemMatcher\" — v1 "
                                             "принимает имя строкой (не список, не "
                                             "объект)")
                                  .arg(i));
            def.matcher = matcherValue.toString();
        }
        if (def.matcher != QLatin1String("gcc")
            && def.matcher != QLatin1String("msvc")
            && def.matcher != QLatin1String("none"))
            return refuse(QStringLiteral("элемент %1 (\"%2\"): неизвестный матчер "
                                         "\"%3\" (есть: gcc, msvc, none)")
                              .arg(i)
                              .arg(def.label, def.matcher));

        const QJsonValue defaultValue = obj.value(QStringLiteral("default"));
        if (!defaultValue.isUndefined()) {
            if (!defaultValue.isBool())
                return refuse(QStringLiteral("элемент %1: \"default\" — не bool").arg(i));
            def.isDefault = defaultValue.toBool();
        }
        for (const TaskDef& done : read) {
            if (done.label == def.label)
                return refuse(QStringLiteral("повторяющаяся метка \"%1\"").arg(def.label));
        }
        read.append(def);
    }

    int defaults = 0;
    for (const TaskDef& def : read)
        defaults += def.isDefault ? 1 : 0;
    if (defaults > 1)
        return refuse(QStringLiteral("более одной задачи по умолчанию (\"default\" "
                                     "стоит на %1 задачах)")
                          .arg(defaults)); // never a silent first-wins

    tasks_ = read;
    return true;
}

QString IdeWindow::taskLabelAt(int index) const
{
    if (index < 0 || index >= tasks_.size())
        return {}; // the out-of-range honesty face (every row door's law)
    return tasks_.at(index).label;
}

QString IdeWindow::taskMatcherAt(int index) const
{
    if (index < 0 || index >= tasks_.size())
        return {};
    return tasks_.at(index).matcher;
}

bool IdeWindow::taskIsDefaultAt(int index) const
{
    return index >= 0 && index < tasks_.size() && tasks_.at(index).isDefault;
}

QString IdeWindow::taskWorkingDirAt(int index) const
{
    if (index < 0 || index >= tasks_.size())
        return {};
    return tasks_.at(index).cwd;
}

bool IdeWindow::openTaskConfig()
{
    if (projectRoot_.isEmpty()) {
        taskRunSummary_ = QStringLiteral("задачи: сначала откройте проект");
        statusBar()->showMessage(taskRunSummary_);
        return false;
    }
    // The app never CREATES a config file in v1 — opening one that is not
    // there is openFile's honest refusal, and the bar carries its message.
    return openFile(QDir(projectRoot_).filePath(QLatin1String(kTasksConfigName)));
}

// ---------------- the runner (never a terminal) ----------------

bool IdeWindow::runTask(const QString& label)
{
    if (projectRoot_.isEmpty()) {
        taskRunSummary_ = QStringLiteral("задачи: сначала откройте проект");
        statusBar()->showMessage(taskRunSummary_);
        return false;
    }
    if (taskRunning_) {
        // ONE run at a time — never a queue (the search/pool reentry law's
        // process sibling).
        taskRunSummary_ = QStringLiteral("задача «%1» ещё выполняется — "
                                         "одна за раз (остановите раньше)")
                              .arg(taskRunLabel_);
        statusBar()->showMessage(taskRunSummary_);
        return false;
    }
    for (const TaskDef& def : tasks_) {
        if (def.label == label)
            return startTask(def); // the ONE start path
    }
    QString known;
    for (int i = 0; i < tasks_.size(); ++i) {
        if (i)
            known += QStringLiteral(", ");
        known += tasks_.at(i).label;
    }
    if (!taskConfigSummary_.isEmpty())
        taskRunSummary_ = taskConfigSummary_; // a refused config speaks with
                                              // ITS own face, verbatim
    else if (known.isEmpty())
        taskRunSummary_ = QStringLiteral("нет настроенных задач — %1")
                              .arg(QLatin1String(kTasksConfigName));
    else
        taskRunSummary_ = QStringLiteral("нет задачи «%1» (настроено: %2)")
                              .arg(label, known);
    statusBar()->showMessage(taskRunSummary_);
    return false;
}

bool IdeWindow::runDefaultTask()
{
    if (projectRoot_.isEmpty()) {
        taskRunSummary_ = QStringLiteral("задачи: сначала откройте проект");
        statusBar()->showMessage(taskRunSummary_);
        return false;
    }
    for (const TaskDef& def : tasks_) {
        if (def.isDefault)
            return runTask(def.label); // the SAME door, one start path
    }
    if (tasks_.isEmpty()) {
        taskRunSummary_ = !taskConfigSummary_.isEmpty()
            ? taskConfigSummary_
            : QStringLiteral("нет настроенных задач — %1")
                  .arg(QLatin1String(kTasksConfigName));
        statusBar()->showMessage(taskRunSummary_);
        return false;
    }
    taskRunSummary_ = QStringLiteral("нет задачи по умолчанию (ключ "
                                     "\"default\": true ни у одной из %1)")
                          .arg(tasks_.size());
    statusBar()->showMessage(taskRunSummary_);
    return false;
}

bool IdeWindow::startTask(const TaskDef& def)
{
    // A NEW run replaces the LAST run's problems — panel rows AND the tagged
    // decoration rows (both directions of the shared channel).
    clearProblemFeed(QStringLiteral("новая задача"));
    // ONE run, one log: the pane resets HERE, so the tail cap and the hidden
    // count always describe a single run (mixing two runs into a capped tail
    // is the ambiguity that makes those faces untestable).
    taskLog_.clear();
    taskHiddenLines_ = 0;
    taskPendingBytes_.clear();
    if (outputEditor_)
        outputEditor_->setPlainText(QString());

    taskMatcher_ = def.matcher;
    taskCwd_ = def.cwd;
    problemTaskLabel_ = def.label;
    taskRunLabel_ = def.label;
    taskStopRequested_ = false;
    taskExitCode_ = kTaskExitPending;
    taskElapsedMs_ = -1;
    ++taskRunGeneration_; // every straggler of a PREVIOUS run dies at this bump

    taskProc_ = new QProcess(this); // Qt-parented; finishTask retires the corpse
    // ARRIVAL ORDER, the documented way: separate channels carry NO cross-
    // stream ordering guarantee, so a stderr line could otherwise land out of
    // order in the pane. MergedChannels is what a real terminal does, and it
    // costs the per-stream COUNT faces — which is why the pane has none (the
    // opening record's mark idea dies here, unused).
    taskProc_->setProcessChannelMode(QProcess::MergedChannels);
    taskProc_->setProgram(def.command);
    taskProc_->setArguments(def.args);
    taskProc_->setWorkingDirectory(def.cwd); // NO shell, NO PTY, NO stdin
                                             // writes: one-shot semantics
    connect(taskProc_, &QProcess::readyReadStandardOutput, this,
            [this, gen = taskRunGeneration_] {
                if (gen != taskRunGeneration_ || !taskProc_)
                    return; // a dead run's straggler never speaks
                consumeTaskBytes();
            });
    connect(taskProc_, &QProcess::finished, this,
            [this, gen = taskRunGeneration_](int exitCode,
                                             QProcess::ExitStatus status) {
                if (gen != taskRunGeneration_)
                    return;
                finishTask(exitCode, status == QProcess::CrashExit, QString());
            });
    connect(taskProc_, &QProcess::errorOccurred, this,
            [this, gen = taskRunGeneration_](QProcess::ProcessError error) {
                if (gen != taskRunGeneration_)
                    return;
                // FailedToStart emits NO finished() — this IS that face (the
                // only start error v1 names: nothing ever writes to the
                // child's stdin, so a write error has no home here).
                if (error == QProcess::FailedToStart) {
                    finishTask(kTaskExitFailedToStart, false,
                               taskProc_ ? taskProc_->errorString()
                                         : QStringLiteral("не удалось запустить"));
                }
            });

    taskRunning_ = true;
    taskClock_.start();
    taskProc_->start();
    taskRunSummary_ = QStringLiteral("задача «%1» запущена · cwd: %2 · матчер: %3")
                          .arg(def.label, def.cwd, def.matcher);
    statusBar()->showMessage(taskRunSummary_);
    if (outputSummaryLabel_)
        outputSummaryLabel_->setText(taskRunSummary_);
    return true;
}

bool IdeWindow::stopTask()
{
    if (!taskRunning_ || !taskProc_) {
        taskRunSummary_ = QStringLiteral("нет выполняющейся задачи");
        statusBar()->showMessage(taskRunSummary_);
        return false;
    }
    // terminate FIRST (the child gets a voice: a faketask that catches SIGTERM
    // prints its witness into the pane), kill only PAST the grace (a stubborn
    // child's witness is then our own stopped face instead).
    taskStopRequested_ = true;
    taskProc_->terminate();
    if (taskStopTimer_)
        taskStopTimer_->start();
    taskRunSummary_ = QStringLiteral("задача «%1» останавливается…").arg(taskRunLabel_);
    statusBar()->showMessage(taskRunSummary_);
    return true;
}

bool IdeWindow::killRunningTask()
{
    ++taskRunGeneration_; // the retirement bump FIRST: no signal of this run
                          // touches a dying window or a replaced project
    const bool wasRunning = taskRunning_;
    taskRunning_ = false;
    if (taskStopTimer_)
        taskStopTimer_->stop();
    if (taskFlushTimer_)
        taskFlushTimer_->stop();
    if (!taskProc_)
        return false;
    QProcess* proc = taskProc_;
    taskProc_ = nullptr;
    proc->disconnect(this); // NO finish face while the window/project dies (the
                            // widgets a finish handler would reach are leaving)
    if (proc->state() != QProcess::NotRunning) {
        proc->kill();
        proc->waitForFinished(2000);
    }
    proc->deleteLater();
    if (!wasRunning)
        return false;
    taskExitCode_ = kTaskExitCrashed; // WE ended it: the honest crashed face
    taskRunSummary_ = QStringLiteral("задача «%1» прервана").arg(taskRunLabel_);
    // THE FACE SURVIVES THE SWITCH (the caller's law, spelled at openProject):
    // the pane, the rows and the log retire, but the run's death keeps its
    // testimony — "we ended it" is a real face, and a switch that silently
    // rewrote it to "never ran" would hide the kill from the very drill that
    // pins the kill. A SIGKILL'd child has no voice, so this is the witness.
    return true;
}

void IdeWindow::consumeTaskBytes()
{
    if (!taskProc_)
        return;
    taskPendingBytes_ += taskProc_->readAllStandardOutput();
    int cut = taskPendingBytes_.indexOf('\n');
    while (cut >= 0) {
        QByteArray bytes = taskPendingBytes_.left(cut);
        taskPendingBytes_.remove(0, cut + 1);
        if (bytes.endsWith('\r'))
            bytes.chop(1); // a CRLF-shaped builder on any pipe stays clean text
        appendTaskLine(QString::fromUtf8(bytes));
        cut = taskPendingBytes_.indexOf('\n');
    }
}

void IdeWindow::appendTaskLine(const QString& line)
{
    taskLog_ << line;
    if (taskLog_.size() > kOutputMaxLines) {
        // THE TAIL CAP: newest kept, and the hidden count is a DOOR that also
        // rides the summary (the truncation-shows law I2 froze for quick-open).
        const int drop = taskLog_.size() - kOutputMaxLines;
        taskLog_.remove(0, drop);
        taskHiddenLines_ += drop;
    }
    ingestTaskLine(line); // the matcher rides ARRIVAL — a tail-capped pane
                          // never hides a problem from the FEED
    if (taskFlushTimer_ && !taskFlushTimer_->isActive())
        taskFlushTimer_->start(); // ONE whole-text replace per burst
}

void IdeWindow::flushTaskOutput()
{
    if (!outputEditor_)
        return;
    // THE PANE IS A WHOLE-TEXT REPLACE (the append door is NOT taken — PLAN's
    // opening decision; the close ritual's MEASUREMENT is what decides whether
    // it gets asked). v1's known cost, said out loud rather than discovered:
    // the replace resets the pane's selection, so a user mid-copy loses it on
    // the next burst.
    outputEditor_->setPlainText(taskLog_.join(QLatin1Char('\n')));
    // THE TAIL FOLLOW, app-side arithmetic over PUBLIC doors only:
    // setPlainText parks the caret at (0,0), so the app writes the last
    // visible line's start through the I1 public setSelection door (its
    // clamping is total) and reveals through the view's OWN reveal channel —
    // revealAt(…, Minimal) is the conditional edge-flush (the
    // ensureCaretVisible leg's public sibling: it no-ops when the tail is
    // already on screen and edge-flushes when it is not). ZERO new view API,
    // ZERO ledger entry.
    const int lastLine = taskLog_.isEmpty() ? 0 : taskLog_.size() - 1;
    const TextPosition tail{ qMax(0, lastLine), 0 };
    outputEditor_->setSelection(tail, tail);
    outputEditor_->revealAt(tail, CodeEditor::RevealMode::Minimal);
}

void IdeWindow::finishTask(int exitCode, bool crashed, const QString& startError)
{
    if (!taskRunning_)
        return; // ONE finish face per run: errorOccurred(Crashed) and
    taskRunning_ = false; // finished() BOTH fire for a signal death
    if (taskStopTimer_)
        taskStopTimer_->stop();
    consumeTaskBytes(); // whatever the pipe still holds
    if (!taskPendingBytes_.isEmpty()) {
        // a last line with NO trailing newline is still a line
        const QByteArray rest = taskPendingBytes_;
        taskPendingBytes_.clear();
        appendTaskLine(QString::fromUtf8(rest));
    }
    if (taskFlushTimer_)
        taskFlushTimer_->stop();
    taskElapsedMs_ = taskClock_.isValid() ? taskClock_.elapsed() : -1;
    taskExitCode_ = crashed ? kTaskExitCrashed : exitCode;
    if (taskProc_) {
        taskProc_->deleteLater();
        taskProc_ = nullptr;
    }
    flushTaskOutput(); // the FINAL replace: the paced flush never skips a tail
    buildProblemFeed();

    if (!startError.isEmpty()) {
        taskRunSummary_ = QStringLiteral("задача «%1»: не удалось запустить — %2")
                              .arg(taskRunLabel_, startError);
    } else {
        QString state;
        if (taskStopRequested_ && crashed)
            state = QStringLiteral("остановлена (пришлось убить)");
        else if (taskStopRequested_)
            state = QStringLiteral("остановлена");
        else if (crashed)
            state = QStringLiteral("завершилась сигналом");
        else if (taskExitCode_ == 0)
            state = QStringLiteral("успешно");
        else
            state = QStringLiteral("код %1").arg(taskExitCode_);
        taskRunSummary_ = QStringLiteral("задача «%1»: %2 · строк вывода: %3")
                              .arg(taskRunLabel_, state)
                              .arg(taskLog_.size());
        if (taskHiddenLines_ > 0)
            taskRunSummary_ += QStringLiteral(" (скрыто %1)").arg(taskHiddenLines_);
        taskRunSummary_ += QStringLiteral(" · проблем: %1").arg(problems_.size());
        if (problemFeedSkipped_ > 0)
            taskRunSummary_ +=
                QStringLiteral(" (матчер пропустил %1)").arg(problemFeedSkipped_);
        taskRunSummary_ += QStringLiteral(" · время: %1 мс").arg(taskElapsedMs_);
    }
    statusBar()->showMessage(taskRunSummary_);
    if (outputSummaryLabel_)
        outputSummaryLabel_->setText(taskRunSummary_);

    // car I5: THE RUN FINISHED — AND A TASK CAN COMMIT (that is exactly WHY the
    // status map has this third trigger: the I4 runner executes a build, a test,
    // or a `git commit` a user put in their own tasks.json, and a gutter that
    // keeps comparing against a HEAD the task just moved is a LIE about the
    // repository). So a finished run re-reads the map and re-arms the open tabs.
    // LAST in this function on purpose: a git face never disturbs the run's own
    // testimony (the summary above is the run's truth, printed before any spawn).
    // THE COST is bounded by the same caps as every other git moment here, and
    // only ever paid when a run actually ENDED.
    refreshGit();
}

// ---------------- the pane's faces ----------------

QString IdeWindow::taskOutput() const
{
    return taskLog_.join(QLatin1Char('\n'));
}

int IdeWindow::taskOutputLineCount() const
{
    return taskLog_.size();
}

bool IdeWindow::taskOutputVisible() const
{
    return outputDock_ && outputDock_->isVisible();
}

void IdeWindow::showTaskOutput(bool visible)
{
    if (!outputDock_)
        return;
    if (visible)
        outputDock_->show();
    else
        outputDock_->hide();
}

void IdeWindow::clearTaskOutput()
{
    taskLog_.clear();
    taskHiddenLines_ = 0;
    taskPendingBytes_.clear();
    if (outputEditor_)
        outputEditor_->setPlainText(QString());
    if (outputSummaryLabel_)
        outputSummaryLabel_->setText(QStringLiteral("вывод очищен"));
}

// ---------------- the problems feed (the panel's third producer) ---------

void IdeWindow::buildProblemFeed()
{
    problemSkipped_ = 0;
    if (problems_.isEmpty())
        return; // an EMPTY problem set never steals the panel from a standing
                // search/references result — resultsProducer() says who owns it

    // THE SAME CURRENCY, THE SAME FLATTENING (the I1 door appendResultRows and
    // the I3 owner door showResultsFor — a reference row and a problem row
    // activate through the SAME door): files in FIRST-APPEARANCE order, rows
    // inside a file in EMISSION order (the producer's order is the row order,
    // the walk-order honesty the panel already pins).
    QVector<qmn::search::FileMatch> grouped;
    QHash<QString, int> fileRow;
    QVector<int> rowMap;
    int rows = 0;
    for (int i = 0; i < problems_.size(); ++i) {
        const ProblemRow& p = problems_.at(i);
        if (rows >= kProblemMaxRows) {
            ++problemSkipped_; // the ROW cap's face (the FEED keeps them all)
            continue;
        }
        int index = -1;
        auto it = fileRow.constFind(p.filePath);
        if (it == fileRow.constEnd()) {
            index = grouped.size();
            fileRow.insert(p.filePath, index);
            qmn::search::FileMatch fm;
            fm.filePath = p.filePath;
            grouped.append(fm);
        } else {
            index = it.value();
        }
        qmn::search::LineMatch lm;
        lm.line = p.line;
        qmn::search::MatchSpan span; // the panel's span IS the diagnostic's
        span.startCol = p.startCol;  //   range — one record, never two truths
        span.endCol = p.endCol;
        lm.spans.append(span);
        lm.lineText = p.message; // the row's OWN text (producer-governed: the
                                 // other two producers carry a preview here —
                                 // no new field anywhere in the search records)
        grouped[index].lines.append(lm);
        rowMap.append(i);
        ++rows;
    }

    QString summary = QStringLiteral("проблемы задачи «%1»: %2 в %3 файлах")
                          .arg(problemTaskLabel_)
                          .arg(rows)
                          .arg(grouped.size());
    if (problemSkipped_ > 0)
        summary += QStringLiteral(" · ещё %1 не показаны").arg(problemSkipped_);
    showResultsFor(grouped, QStringLiteral("problems"), summary);
    problemRowMap_ = rowMap; // index-aligned with the panel's leaves (assigned
                             // AFTER showResultsFor, which clears it)
    searchDock_->show();

    // THE DECORATION FEED (the M5 door): problems whose file is an OPEN tab
    // reach the gutter NOW; a file that is not open keeps its panel rows and
    // catches up when it opens (addEditorTab's merge).
    QSet<QString> paths;
    for (const ProblemRow& p : problems_)
        paths.insert(p.filePath);
    for (int i = 0; i < tabs_->count(); ++i) {
        CodeEditor* editor = editorAt(i);
        const QString path = tabs_->tabBar()->tabData(i).toString();
        if (!editor || path.isEmpty() || !paths.contains(path))
            continue;
        mergeTaskDiagnostics(editor, path);
    }
}

void IdeWindow::mergeTaskDiagnostics(CodeEditor* editor, const QString& path)
{
    // THE DapHub MERGE IDIOM, app-side (the shelf's own coexistence answer):
    // the app replaces ONLY rows its tag owns and never a foreign producer's.
    // THE RECORDED COEXISTENCE LIMIT (PLAN's I4 close record, honest and
    // pinned-by-construction rather than pinned-by-test): `LspHub`'s published
    // paint is a WHOLE-LIST replace, not a merge — so on a hub-served document,
    // a later `textDocument/publishDiagnostics` evicts the task rows (the tag
    // survives only in the app's feed, and the next task re-run or re-open puts
    // them back). The app cannot fix that from its side without stealing the
    // hub's paint; the view has no per-producer replace door (LEDGER-adjacent,
    // NOT asked: the hub owns its own list, and the app's coexistence pair —
    // merge over foreign, restore foreign on clear — is pinned against a
    // hand-set foreign producer, which is the mechanism, not the coincidence).
    QVector<CodeEditor::Diagnostic> mine;
    for (const ProblemRow& p : problems_) {
        if (p.filePath != path)
            continue;
        CodeEditor::Diagnostic diag;
        diag.startLine = p.line;
        diag.startCol = p.startCol;
        diag.endLine = p.line;
        diag.endCol = p.endCol;
        diag.severity = severityToView(p.severity);
        diag.message = QStringLiteral("[%1] %2").arg(p.matcher, p.message);
        diag.source = QString::fromLatin1(kTaskSourceTag); // the tag IS the
        mine.append(diag);                                 // producer identity
    }
    // GATE 7 car P: the task feed REPLACES ITS OWN BUCKET in the view (was:
    // read-merge-restore over the whole list — the app had to dodge foreign
    // producers because the view stored one shared list; it no longer does).
    editor->setDiagnosticsForSource(QString::fromLatin1(kTaskSourceTag),
                                    mine); // the view sorts, the app
}                                          // never re-sorts behind its back

void IdeWindow::clearProblemFeed(const QString& why)
{
    for (int i = 0; i < tabs_->count(); ++i) {
        CodeEditor* editor = editorAt(i);
        if (!editor)
            continue;
        // The RESTORE half (GATE 7 car P): retiring OUR bucket touches no other
        // producer's marks (was: the read-keep-replace walk, which needed the
        // tag scan to know whether it owned anything).
        editor->setDiagnosticsForSource(QString::fromLatin1(kTaskSourceTag),
                                        {});
    }
    problems_.clear();
    problemSkipped_ = 0;
    problemFeedSkipped_ = 0;
    problemTaskLabel_.clear();
    if (resultsProducer_ == QLatin1String("problems")) {
        // The panel claim retires WITH the feed (a stale problem row never
        // poses as current). The bar is NOT posted here: the I3 lesson is that
        // a per-dock truth rides its own summary face, not the shared bar.
        resultsTree_->clear();
        results_.clear();
        resultRows_.clear();
        problemRowMap_.clear();
        resultsProducer_.clear();
        searchSummary_ = QStringLiteral("проблемы сняты (%1)").arg(why);
    }
}

void IdeWindow::clearTaskProblems()
{
    clearProblemFeed(QStringLiteral("вручную"));
    taskRunSummary_ = searchSummary_;
    statusBar()->showMessage(searchSummary_);
}

int IdeWindow::problemCount() const
{
    if (resultsProducer_ != QLatin1String("problems"))
        return -1; // the panel is NOT the problems producer's: an honest "no
                   // such face", never a borrowed row count
    return resultRows_.size();
}

int IdeWindow::problemFeedCount() const
{
    return problems_.size();
}

QString IdeWindow::problemSeverityAt(int row) const
{
    if (resultsProducer_ != QLatin1String("problems") || row < 0
        || row >= problemRowMap_.size())
        return {}; // another producer's row has no severity — the search
                   // records carry none, which is the whole point of the
                   // app-side face
    return problems_.at(problemRowMap_.at(row)).severity;
}

bool IdeWindow::problemFileExistsAt(int row) const
{
    if (resultsProducer_ != QLatin1String("problems") || row < 0
        || row >= problemRowMap_.size())
        return false;
    return problems_.at(problemRowMap_.at(row)).fileExists;
}

QString IdeWindow::searchResultTextAt(int row) const
{
    if (row < 0 || row >= resultRows_.size())
        return {};
    const auto [fileIndex, lineIndex] = resultRows_.at(row);
    if (fileIndex < 0 || fileIndex >= results_.size())
        return {};
    const qmn::search::FileMatch& match = results_.at(fileIndex);
    if (lineIndex < 0 || lineIndex >= match.lines.size())
        return {};
    return match.lines.at(lineIndex).lineText;
}

// ---------------- the task picker (qmn::fuzzy's third user) --------------

void IdeWindow::showTaskPicker()
{
    if (taskPickerVisible())
        return; // the I2 idempotence law: a retrigger never wipes a query
    taskPickerEdit_->setText(QString()); // a FRESH query each open
    rankTaskPicker(taskPickerEdit_->text());
    showOverlay(taskPickerPop_, taskPickerEdit_);
}

bool IdeWindow::taskPickerVisible() const
{
    return taskPickerPop_ && taskPickerPop_->isVisible();
}

void IdeWindow::rankTaskPicker(const QString& needle)
{
    taskPickerRows_.clear();
    taskPickerList_->clear();

    if (tasks_.isEmpty()) {
        // The loud refusal (the quick-open empty-pool law's sibling): zero
        // rows is never a silent list.
        taskPickerSummary_ = !taskConfigSummary_.isEmpty()
            ? taskConfigSummary_
            : QStringLiteral("нет настроенных задач — %1")
                  .arg(QLatin1String(kTasksConfigName));
        return;
    }

    struct Row { int taskIndex; int score; };
    QVector<Row> rows;
    if (needle.isEmpty()) {
        for (int i = 0; i < tasks_.size(); ++i) // CONFIG ORDER (the frozen
            rows.append({ i, 0 });              // empty-needle face, and the
                                                // registry-order tie law's twin)
    } else {
        for (int i = 0; i < tasks_.size(); ++i) {
            const auto m = qmn::fuzzy::match(needle, tasks_.at(i).label);
            if (m.matched)
                rows.append({ i, m.score });
        }
        // score DESC, ties CONFIG order — a stable sort over a config-order
        // scan gives exactly that (the palette's registry-order tie law).
        std::stable_sort(rows.begin(), rows.end(),
                         [](const Row& a, const Row& b) { return a.score > b.score; });
    }

    for (const Row& row : rows) {
        taskPickerRows_.append(row.taskIndex);
        taskPickerList_->addItem(tasks_.at(row.taskIndex).label);
    }
    taskPickerSummary_ = needle.isEmpty()
        ? QStringLiteral("задач: %1").arg(tasks_.size())
        : (rows.isEmpty() ? QStringLiteral("Нет совпадений (%1 задач настроено)")
                              .arg(tasks_.size())
                          : QStringLiteral("Совпадений: %1").arg(rows.size()));
}

int IdeWindow::taskPickerRowCount() const
{
    return taskPickerRows_.size();
}

QString IdeWindow::taskPickerLabelAt(int row) const
{
    if (row < 0 || row >= taskPickerRows_.size())
        return {};
    return tasks_.at(taskPickerRows_.at(row)).label;
}

QString IdeWindow::taskPickerSummary() const
{
    return taskPickerSummary_;
}

bool IdeWindow::activateTask(int row)
{
    if (row < 0 || row >= taskPickerRows_.size())
        return false;
    const QString label = tasks_.at(taskPickerRows_.at(row)).label;
    if (!runTask(label))
        return false; // the popup STAYS open on a refusal (the quick-open
                      // failure face's sibling); the truth is in taskRunSummary
    closeOverlay();
    return true;
}

// ---------------- the palette registry (an append) ----------------

void IdeWindow::registerTaskCommands()
{
    const auto reg = [this](const QString& id, const QString& label,
                            const QString& shortcutText, std::function<void()> fn) {
        commands_.append(Command{ id, label, shortcutText, std::move(fn) });
    };
    // Six more APPENDS after I2's four and I3's six (the palette's tie law
    // rides registry order — an append never disturbs the frozen rows). A
    // command that refuses at the ask refuses LOUDLY the way outline-refresh
    // does with no hub up: the registry is never conditional on the config.
    reg(QStringLiteral("task-run-default"),
        QStringLiteral("Запустить задачу по умолчанию"),
        QStringLiteral("Ctrl+Shift+B"), [this] { runDefaultTask(); });
    reg(QStringLiteral("task-run-picker"),
        QStringLiteral("Выбрать задачу для запуска"),
        QStringLiteral("Ctrl+Shift+R"), [this] { showTaskPicker(); });
    reg(QStringLiteral("task-stop"),
        QStringLiteral("Остановить задачу"),
        QString(), [this] { stopTask(); });
    reg(QStringLiteral("task-show-output"),
        QStringLiteral("Показать вывод задач"),
        QString(), [this] { showTaskOutput(true); });
    reg(QStringLiteral("task-clear-problems"),
        QStringLiteral("Снять проблемы задач"),
        QString(), [this] { clearTaskProblems(); });
    reg(QStringLiteral("task-open-config"),
        QStringLiteral("Открыть файл настроек задач"),
        QString(), [this] { openTaskConfig(); });
}

// ============================================================================
// car I5: the git gutter — the app's half
// ============================================================================
//
// THE SPLIT, one sentence each: GitFace READS (three subprocess calls, plain
// strings, read-only, bounded), the VIEW MARKS (it computes hunks from the base
// string with the diff layer it already PRIVATE-links — ledger catch #3's answer:
// the APP never asks qmn::diff, an internal link-only seam it could not link
// without breaking the gate's "exported surface only" law), and the window CHOOSES
// (which path gets which base, the loud NAME of every face that is not a base, the
// tree's color, and two commands over the view's read doors).

QString IdeWindow::renameFaceSentence(const QString& faceName) const
{
    // THE `rename-` VOCABULARY, ONE home for NAME -> sentence (gitFaceSentence's
    // shape, riding a new namespace on purpose): these names answer "why did the
    // PAIRING refuse to call these two rows one file", which is a DIFFERENT
    // question from car I5's "why does this file have no base" — and the pairing's
    // refusal deliberately leaves that I5 answer standing untouched.
    if (faceName.isEmpty())
        return QString(); // a PAIR stands: no sentence, nothing to explain
    if (faceName == RenameMap::kFaceAmbiguous)
        return QStringLiteral("переименование не определено: несколько подходящих "
                              "пар — угадывать не будем");
    if (faceName == RenameMap::kFaceCap)
        return QStringLiteral("переименование не проверялось: превышены пределы "
                              "%1 файлов и %2 сравнений")
            .arg(kRenameCandidateMax)
            .arg(kRenamePairMax);
    if (faceName == RenameMap::kFaceNoCandidate)
        return QStringLiteral("переименование не найдено: удалённых файлов нет");
    if (faceName == RenameMap::kFaceDissimilar)
        // THE PERMILLE NUMBER, the one a pin NAMES (700), never a rounded percent:
        // the threshold is integer permille BY DESIGN, and a sentence spelling it
        // "70 %" would be a second, softer copy of the constant. The live report
        // caught this row: the old text carried a stray backslash-`%%`, which GCC
        // swallowed as an unknown escape and PRINTED as a doubled sign — a face
        // that misprints its own number is a face a pin cannot name.
        return QStringLiteral("переименование не найдено: похожесть ниже %1‰")
            .arg(kRenameMinSimilarityPermille);
    if (faceName == RenameMap::kFaceCoarse)
        return QStringLiteral("переименование не определено: дифф не договорил "
                              "(бюджет %1 правок) — числу не доверяем")
            .arg(RenameMap::autoEditBudget());
    if (faceName == RenameMap::kFaceBinary)
        return QStringLiteral("переименование не проверялось: двоичный текст в паре");
    if (faceName == RenameMap::kFaceTooLarge)
        return QStringLiteral("переименование не проверялось: текст пары больше "
                              "предела в %1 байт")
            .arg(git_ ? git_->blobMaxBytes() : kGitBlobMaxBytes);
    if (faceName == RenameMap::kFaceUnreadable)
        return QStringLiteral("переименование не проверялось: одну из сторон пары "
                              "не прочитать");
    if (faceName == RenameMap::kFaceEmptyPair)
        return QStringLiteral("переименование не определено: обе стороны пусты — "
                              "сходство не вычисляется");
    return QStringLiteral("переименование: %1").arg(faceName); // an unmapped NAME
}

QString IdeWindow::renameSummaryText() const
{
    if (!renames_)
        return QString();
    const int pairs = renames_->pairs().size();
    const int gitNamed = renames_->gitNamedPairs();
    const int refused = int(renames_->refusals().size());
    if (pairs == 0 && refused == 0 && renames_->deletedCandidates() == 0
        && renames_->addedCandidates() == 0)
        return QString(); // nothing was asked of the pairing: the line stays
                          // absent rather than asserting "0 pairs" over a project
                          // that has no deleted and no added rows at all
    QString text = QStringLiteral(" · переименования: пар %1").arg(pairs);
    if (gitNamed > 0)
        text += QStringLiteral(" (git назвал %1)").arg(gitNamed);
    text += QStringLiteral(" · сравнено пар %1").arg(renames_->pairComputes());
    if (renames_->pairSkips() > 0)
        text += QStringLiteral(" (капка: не смотрели %1)").arg(renames_->pairSkips());
    if (renames_->deletedCandidates() > renames_->deletedKept()
        || renames_->addedCandidates() > renames_->addedKept()) {
        text += QStringLiteral(" (капка: %1 удалённых, %2 новых из %3 и %4)")
                    .arg(renames_->deletedKept())
                    .arg(renames_->addedKept())
                    .arg(renames_->deletedCandidates())
                    .arg(renames_->addedCandidates());
    }
    if (refused > 0) {
        // THE REFUSAL NAMES, SHOWN AS NAMES (the car's law: a face is a NAME, and
        // a count without the name is a number about nothing).
        QHash<QString, int> byName;
        for (const QString& row : renames_->refusals())
            byName[row.section(QStringLiteral(" -> "), 1, 1)] += 1;
        QStringList names;
        for (auto it = byName.cbegin(); it != byName.cend(); ++it)
            names << QStringLiteral("%1 (%2)").arg(it.key()).arg(it.value());
        names.sort();
        text += QStringLiteral(" · отказы: %1").arg(names.join(QStringLiteral(", ")));
    }
    return text;
}

QString IdeWindow::renameFromSentence(const QString& path) const
{
    const QString from = renameArmedFrom_.value(QDir::cleanPath(path));
    if (from.isEmpty())
        return QString();
    return QStringLiteral("база из «%1» · похожесть %2\u2030")
        .arg(QDir::cleanPath(from))
        .arg(renames_ ? renames_->similarityPermilleFor(QDir::cleanPath(path)) : -1);
}

void IdeWindow::setRenameCapsForTest(int candidateMax, int pairMax,
                                     int similarityMinPermille)
{
    if (!renames_)
        return;
    renames_->setLimits(candidateMax, pairMax, similarityMinPermille);
}

QString IdeWindow::renameFaceForPath(const QString& path) const
{
    if (path.isEmpty() || !renames_)
        return QString();
    return renames_->faceFor(QDir::cleanPath(path));
}

QString IdeWindow::renameOldPathFor(const QString& path) const
{
    if (path.isEmpty() || !renames_)
        return QString();
    return renames_->oldPathFor(QDir::cleanPath(path));
}

int IdeWindow::renameSimilarityPermilleFor(const QString& path) const
{
    if (path.isEmpty() || !renames_)
        return -1;
    return renames_->similarityPermilleFor(QDir::cleanPath(path));
}

int IdeWindow::renamePairCount() const { return renames_ ? renames_->pairs().size() : 0; }

int IdeWindow::renameGitNamedCount() const
{
    return renames_ ? renames_->gitNamedPairs() : 0;
}

int IdeWindow::renameComputes() const { return renames_ ? renames_->pairComputes() : 0; }

int IdeWindow::renameComputeSkips() const
{
    return renames_ ? renames_->pairSkips() : 0;
}

int IdeWindow::renameAmbiguousCount() const
{
    return renames_ ? renames_->ambiguousCount() : 0;
}

int IdeWindow::renameDeletedCandidates() const
{
    return renames_ ? renames_->deletedCandidates() : 0;
}

int IdeWindow::renameAddedCandidates() const
{
    return renames_ ? renames_->addedCandidates() : 0;
}

int IdeWindow::renameDeletedKept() const
{
    return renames_ ? renames_->deletedKept() : 0;
}

int IdeWindow::renameAddedKept() const
{
    return renames_ ? renames_->addedKept() : 0;
}

QStringList IdeWindow::renamePairsText() const
{
    return renames_ ? renames_->pairsAsText() : QStringList();
}

QString IdeWindow::renameRefusalSentenceForPath(const QString& path) const
{
    if (path.isEmpty() || !renames_)
        return QString();
    const QString face = renames_->faceFor(QDir::cleanPath(path));
    if (face.isEmpty() || face == RenameMap::kFaceUnseen)
        return QString(); // armed pair, or never asked: nothing to explain
    return renameFaceSentence(face);
}

QStringList IdeWindow::renameRefusals() const
{
    return renames_ ? renames_->refusals() : QStringList();
}

QString IdeWindow::gitFaceSentence(const QString& faceName)
{
    // ONE home for NAME -> sentence, so a test pins NAMES and the UI's phrasing
    // never leaks into a pin (and never drifts in two places). An UNMAPPED name
    // still speaks: a face this function does not know prints itself rather than
    // turning into silence — silence is the one answer the car refused up front.
    if (faceName.isEmpty())
        return QString();
    if (faceName == GitFace::kFaceNoProject)
        return QStringLiteral("git: проект не открыт");
    if (faceName == GitFace::kFaceNoGit)
        return QStringLiteral("git: команда git недоступна");
    if (faceName == GitFace::kFaceNoRepo)
        return QStringLiteral("git: это не git-репозиторий");
    if (faceName == GitFace::kFaceOutside)
        return QStringLiteral("git: файл вне репозитория проекта");
    if (faceName == GitFace::kFaceNoBlob)
        return QStringLiteral("git: в HEAD этого файла нет — базы нет");
    if (faceName == GitFace::kFaceUntracked)
        return QStringLiteral("git: файл не отслеживается — базы HEAD нет");
    if (faceName == GitFace::kFaceIgnored)
        return QStringLiteral("git: файл игнорируется git — базы HEAD нет");
    if (faceName == GitFace::kFaceBinary)
        return QStringLiteral("git: двоичный файл — разметка изменений не строится");
    if (faceName == GitFace::kFaceTooLarge)
        return QStringLiteral("git: blob больше предела в %1 байт — разметки нет")
            .arg(kGitBlobMaxBytes);
    if (faceName == GitFace::kFaceTimeout)
        return QStringLiteral("git: команда не ответила за %1 мс").arg(kGitWaitTimeoutMs);
    if (faceName == GitFace::kFaceFailed)
        return QStringLiteral("git: команда завершилась ошибкой");
    return QStringLiteral("git: %1").arg(faceName); // an unmapped NAME, printed
}

QString IdeWindow::treeFaceForCode(const QString& xy)
{
    // git's OWN two-character currency (index, worktree), mapped to the tree's
    // face NAMES. Unmerged codes are the git-documented set (DD, AU, UD, UA, DU,
    // AA, UU): an 'U' in either slot plus the two both-sides spellings. 'T' (a
    // type change) and every other worktree letter are "modified"; a worktree
    // 'D' is its own face because the gutter has NOTHING to stripe there (the
    // file is gone from disk — no buffer, no marks, and the tree's red is the
    // only face left). A listed-but-both-blank entry (git does not normally print
    // one) reads "clean" rather than nothing, so the map's own vocabulary stays
    // whole.
    if (xy.size() < 2)
        return {};
    const QChar x = xy.at(0), y = xy.at(1);
    if (x == QLatin1Char('!') && y == QLatin1Char('!'))
        return QStringLiteral("ignored");
    if (x == QLatin1Char('?') && y == QLatin1Char('?'))
        return QStringLiteral("untracked");
    if (x == QLatin1Char('U') || y == QLatin1Char('U')
        || (x == QLatin1Char('A') && y == QLatin1Char('A'))
        || (x == QLatin1Char('D') && y == QLatin1Char('D')))
        return QStringLiteral("conflicted");
    if (y == QLatin1Char('D'))
        return QStringLiteral("deleted");
    if (y != QLatin1Char(' '))
        return QStringLiteral("modified");
    if (x != QLatin1Char(' '))
        return QStringLiteral("staged");
    return QStringLiteral("clean");
}

QColor IdeWindow::gitTreeColorFor(const QString& treeFace)
{
    // THE TABLE, one home, and the RECORDED DEVIATION that these are APP chrome:
    // CodeEditorTheme is the ink authority of the VIEW widget, and a QTreeView is
    // Qt's own chrome — dragging the view's theme into it would make a document
    // theme own a file list. An invalid color means "the default palette", which
    // is what a clean or unlisted file gets, so a git face NEVER repaints what it
    // does not know about.
    if (treeFace == QLatin1String("modified"))
        return QColor(0xD7, 0xA5, 0x5A); // amber
    if (treeFace == QLatin1String("staged"))
        return QColor(0x8F, 0xBF, 0x6E); // green
    if (treeFace == QLatin1String("untracked"))
        return QColor(0x8F, 0xBF, 0x6E); // green too — the index-vs-worktree
                                         // difference is git's, and the tree
                                         // says "new" either way (recorded)
    if (treeFace == QLatin1String("deleted"))
        return QColor(0xC9, 0x70, 0x70); // red
    if (treeFace == QLatin1String("conflicted"))
        return QColor(0xE0, 0x5C, 0x5C); // the louder red
    if (treeFace == QLatin1String("ignored"))
        return QColor(0x8A, 0x8F, 0x98); // muted: visible, never a candidate
    if (treeFace == QLatin1String("app-file"))
        return QColor(); // THE APP'S OWN FILE, painted as NOTHING (car U2 machine
                         // U2-4, owner answer 2-A). The entry is written out EXPLICITLY
                         // rather than left to the unknown-face default on purpose: the
                         // table is DATA a pin reads, and a suppression that works only
                         // because the face happens to be unlisted is a suppression with
                         // no teeth of its own.
    return QColor();
}

QString IdeWindow::projectTreeDelegateName() const
{
    // THE WIRED-UP FACE, pinned with no pixels and no moc trap: a dynamic_cast
    // through QObject's own virtual table proves the tree's column-0 delegate IS
    // this car's class. The NAME printed is this car's OWN — Qt's metaObject()
    // would report the BASE class, because GitStatusDelegate deliberately carries
    // no Q_OBJECT (see the class: it has no signal and no slot).
    const QAbstractItemDelegate* delegate =
        projectTree_ ? projectTree_->itemDelegateForColumn(0) : nullptr;
    return dynamic_cast<const GitStatusDelegate*>(delegate)
        ? QStringLiteral("qmn.git.status")
        : QStringLiteral("qt.default");
}

QString IdeWindow::currentTabPath() const
{
    if (!tabs_ || tabs_->currentIndex() < 0)
        return {};
    return tabs_->tabBar()->tabData(tabs_->currentIndex()).toString();
}

QString IdeWindow::baseFaceForPath(const QString& path) const
{
    if (path.isEmpty())
        return GitFace::kFaceNoProject; // a tab with NO path is the output pane
                                        // or a bug; either way there is no file to
                                        // diff against a base
    // THE PROJECT-LEVEL ANSWER FIRST, and the ORDER is the whole point: when the
    // repository QUESTION itself has a face (no-git, no-repo, a stuck git, an
    // impostor that answers nothing), no per-path answer can be truer than it.
    // Falling through to the map there would report either a leftover of another
    // project or the absent reading "no-blob" — a claim about a HEAD the app never
    // reached, which is the invention this car refuses up front. The path's OWN
    // cached face still answers whenever the repository IS LIVE (the common case:
    // untracked, ignored, binary, too-large, outside-repo, or armed).
    if (git_ && !git_->projectRoot().isEmpty() && !git_->probeFace().isEmpty())
        return git_->probeFace();
    return gitBaseFaceByPath_.value(QDir::cleanPath(path), GitFace::kFaceNoBlob);
    // an ABSENT entry means the arm never ran for this path: the honest reading
    // is "no blob" (nothing was ever read), never "armed"
}

QString IdeWindow::gitBaseFaceForPath(const QString& path) const
{
    return baseFaceForPath(path);
}

QString IdeWindow::gitTreeFaceForPath(const QString& path) const
{
    if (!git_ || path.isEmpty())
        return {};
    // GATE 5 car U2 machine U2-4, owner answer 2-A of 2026-12-03: THE APP HIDES ONLY
    // ITS OWN WRITING. `.qmn/session.json` is the ONE file this app writes under `.qmn/`
    // (the U2-3 never-write law keeps `lsp.json`, `tasks.json` and `settings.json`
    // human-owned), so it is the ONLY name this rule suppresses — the user's own config
    // files KEEP their git color, because their `untracked` ink is the truth he wants in
    // order to commit them, and a renamed `lsp.json` is a legitimate rename story the
    // pairing may tell. The gate's law from its opening reads the same way: «the STATUS
    // FACE KNOWS ITS OWN FILE AND DOES NOT PAINT IT», and it is deliberately NOT
    // gitignore magic.
    //
    // THE CHECK RUNS ON THE PATH, BEFORE the status lookup, and that placement is what
    // makes car I5's COLLAPSED-DIRECTORY INHERITANCE obey it: with `.qmn/` wholly
    // untracked git lists ONE row `.qmn/`, and the inherited `??` would otherwise paint
    // the app's file like any other (measured at this machine's opening, and the pin
    // pairs it: session.json answers `app-file` while its sibling `.qmn/settings.json`
    // still answers `untracked` off the SAME inherited row).
    //
    // WHAT THIS RULE DELIBERATELY DOES NOT TOUCH, both recorded as named absences and
    // pinned as such: the STATUS MAP keeps git's truth (`??` stays in
    // `gitStatusPaths()`/`gitStatusCodeForPath` — the app does not veto what git said,
    // it declines to PAINT its own file), and the BASE/gutter is not suppressed either
    // (a session file under git can have a base like any file; the exclusion is about
    // NOISE in the tree and in the pairing pool, not about hiding the app's writes from
    // git's arithmetic). THE DIRECTORY ROW ITSELF keeps `untracked` too: a collapsed
    // `.qmn/` row is git's claim about the WHOLE directory, and second-guessing it would
    // mean this app claiming to know what else is in there.
    if (isAppOwnFile(path))
        return QStringLiteral("app-file");
    return treeFaceForCode(git_->statusCode(QDir::cleanPath(path))); // "" = not
}                                                                   // listed = no
                                                                    // color

bool IdeWindow::isAppOwnFile(const QString& path) const
{
    if (path.isEmpty() || projectRoot_.isEmpty())
        return false;
    return QDir::cleanPath(path) == sessionFilePath(); // exactly ONE name, and it comes
}                                                     // from the reader's own door — no
                                                       // second copy of `.qmn/session.json`
                                                       // spelled by hand in this TU
bool IdeWindow::gitIsRepo() const { return git_ && !git_->repoRoot().isEmpty(); }

QString IdeWindow::gitRepoRoot() const { return git_ ? git_->repoRoot() : QString(); }

QString IdeWindow::gitProbeFace() const
{
    // THE NO-PROJECT HALF OF THE CAR'S LAW: "" in GitFace's vocabulary means "a
    // repository is LIVE", so answering "" before any project door ran would be
    // a LIE, not silence. The drill caught exactly this (the first slot's first
    // assertion), which is why the guard tests the ROOT and not the pointer.
    if (!git_ || git_->projectRoot().isEmpty())
        return GitFace::kFaceNoProject;
    return git_->probeFace();
}

int IdeWindow::gitStatusCount() const { return git_ ? git_->statusCount() : 0; }

int IdeWindow::gitStatusSkipped() const { return git_ ? git_->statusSkipped() : 0; }

int IdeWindow::gitRearmSkipped() const { return gitRearmSkipped_; }

QStringList IdeWindow::gitStatusPaths() const
{
    return git_ ? git_->statusPaths() : QStringList();
}

void IdeWindow::setGitCapsForTest(int blobMaxBytes, int statusMaxEntries,
                                  int waitTimeoutMs)
{
    // NOT a feature — the cap-pinning door (I4's precedent, one step further: the
    // test can make a cap fire, not only name it). The ctor hands kGit*, and this
    // re-hands small numbers for one slot; every other slot runs the shipped ones.
    if (git_)
        git_->setLimits(blobMaxBytes, statusMaxEntries, waitTimeoutMs);
}

QString IdeWindow::gitStatusCodeForPath(const QString& path) const
{
    return git_ ? git_->statusCode(QDir::cleanPath(path)) : QString();
}

void IdeWindow::armGitBaseForPath(CodeEditor* editor, const QString& path)
{
    if (!git_ || !editor || path.isEmpty())
        return;
    const QString clean = QDir::cleanPath(path);
    gitBaseFaceByPath_.remove(clean);
    renameArmedFrom_.remove(clean);
    // CAR I6 J2 — THE PAIR IS CONSULTED BEFORE THE BLOB, and the ORDER is the
    // whole face. A file the pairing paired HAS a base: the OLD path's HEAD blob.
    // Asking `headBlob` about the NEW path first would answer `no-blob` — true of
    // the PATH, false of the FILE, and the gutter would stay empty on the one file
    // the user most needs it on (they just moved it, and their edits are the
    // history's whole point). A pairing REFUSAL changes nothing here: the path
    // goes through the ordinary door and answers the I5 face it always answered
    // (`no-blob` / `untracked`), because "this pairing was not sure" and "this
    // file has no base" are different questions with different faces.
    QString blobPath = clean;
    if (renames_) {
        // A PAIR STANDS iff there IS an old path — that is the fact the arm needs,
        // and reading it directly (rather than inferring it from an empty face) is
        // what keeps the arm safe when `faceFor` starts answering `rename-unseen`
        // for paths the pass never asked about.
        const QString oldPath = renames_->oldPathFor(clean);
        if (!oldPath.isEmpty())
            blobPath = oldPath;
    }
    const GitFace::Blob blob = git_->headBlob(blobPath);
    if (!blob.isClean()) {
        // THE NO-BASE FACE, and the marks go WITH it: a face without a stale
        // stripe is the whole point (the view's clear door takes back the base
        // the app armed, in silence). The NAME is remembered per path so a tab
        // switch, the dock label and the palette can all answer "why no gutter"
        // without a second spawn.
        gitBaseFaceByPath_.insert(
            clean, blob.face.isEmpty() ? GitFace::kFaceFailed : blob.face);
        editor->clearBaseText();
        rebuildGitSummary();
        return;
    }
    // THE LINE-ENDING FOLD, app-side and load-bearing: the loader folds CRLF/CR
    // to LF on the way INTO the buffer (normalizeLineEndings, the same helper),
    // so the base must fold the SAME way — otherwise every line of a Windows
    // checkout stripes as changed. The VIEW refuses to be clever about line
    // endings (its code-unit law, pinned byte-for-byte in tst_codeeditor); this
    // fold is what keeps that refusal honest for a real user, and tst_ide's
    // scratch-repo CRLF leg pins the pair.
    const QString base = normalizeLineEndings(blob.text);
    // THE CACHE KEY IS THE PATH THE BASE WAS ARMED FOR, not the path it was read
    // from (J2): the revert door asks for `cachedBase(<tab path>)` and must get the
    // SAME text the marks were computed from, or it reverts against a base the
    // view never saw. The from-path table is what makes that crossing VISIBLE —
    // the door and the summary sentence both read it, and the view still knows
    // nothing about it (the VCS-blind law: a base is a plain STRING here).
    git_->putCachedBase(clean, base);
    gitBaseFaceByPath_.insert(clean, QString()); // "" = ARMED
    if (blobPath != clean)
        renameArmedFrom_.insert(clean, blobPath);
    editor->setBaseText(base);
    rebuildGitSummary();
}

// ---------------- the rename pairing (car I6 machine J2) ----------------

// THE PAIRING PASS, run ONLY from refreshGit() — the one function that owns the
// three defined git triggers. It adds NO trigger, NO watcher and NO fourth git
// call: the candidate rows and the `R ` pairs are what the status read already
// returned. What it DOES spend is (a) file reads of the working side of a
// candidate — bounded by the candidate caps, never a spawn — and (b) HEAD blob
// reads of the deleted side, which is where this car's REAL cost sits: the
// opening measurement timed the arithmetic (2 ms for a 4k-line pair, 14 ms for
// 11k) and the arithmetic is the cheap half, because every deleted candidate is
// one `git show` spawn (~2.7-4.3 ms, measured at I5's opening). So the reader
// below MEMOIZES per pass: at most one blob read per deleted candidate, i.e. at
// most kRenameCandidateMax reads, however many pair similarities the walk runs.
// The memo lives in this call — a pass's table, not a cache that outlives the
// status read it came from (a base read that survives a HEAD move is the lie this
// gate refuses).
void IdeWindow::rebuildRenameMap()
{
    if (!renames_)
        return;
    if (!git_ || projectRoot_.isEmpty() || !gitIsRepo()) {
        // NO REPOSITORY, NO PAIRS — and the doors still answer: an empty pass
        // retires last project's table so a pair can never pose as this root's
        // (the project-switch law, riding the pairing).
        renames_->build({}, {}, {}, {},
                        [](const QString&) { return RenameMap::Read{}; },
                        [](const QString&) { return RenameMap::Read{}; });
        return;
    }
    QStringList deleted, added;
    // THE WALK RUNS OVER THE RELATIVE ROWS, and since car U2 machine U2-4 that placement
    // is load-bearing, not stylistic. `statusPathsAbsolute()` CLEAN-PATHS every row, and a
    // cleaned path DROPS the trailing slash that IS car I5's collapsed-directory face — so
    // the guard below, read over the absolute form, would never fire and a wholly-new
    // DIRECTORY would enter the candidate pool as if it were a file. This car is the first
    // to make one in a scratch tree (the session door writes `<root>/.qmn/session.json`,
    // and where `.qmn/` holds nothing git-tracked it arrives as the collapsed row `.qmn/`),
    // and the drill caught the hole: an added-candidate count of 5 where the tree names 4,
    // the 5th being the path `<root>/.qmn` — a DIRECTORY, pairable in arithmetic and
    // invisible in the face table. The fix is to read the rows in git's OWN form and clean
    // only when the row survived the guard.
    for (const QString& rel : git_->statusPaths()) {
        if (rel.endsWith(QLatin1Char('/')))
            continue; // A COLLAPSED-DIRECTORY ROW is not a file: git lists a new
                      // directory once and its files inherit the XY (car I5's
                      // rule), so pairing a directory would invent a text side
        const QString abs =
            QDir::cleanPath(QDir(git_->repoRoot()).absoluteFilePath(rel));
        if (isAppOwnFile(abs))
            continue; // THE APP'S OWN FILE IS NEVER A PAIRING CANDIDATE (car U2 machine
                      // U2-4, owner answer 2-A) — and the reason is MEASURED, not tidy:
                      // with `.qmn/` PARTLY tracked the rows stop being collapsed and
                      // become per-file, and at this machine's opening a
                      // `.qmn/session.json` shaped as a byte-twin of a deleted file
                      // entered the pool and poisoned the run: 3 pair COMPUTES spent,
                      // `rename-ambiguous (2)` and `rename-dissimilar (1)`, the honest
                      // pair refused by the app's own writing. A file the app wrote
                      // stealing another file's rename story is exactly the invention
                      // this gate refuses, so the candidate side of the exclusion is as
                      // load-bearing as the paint side — pinned as its own leg.
        const QString xy = git_->statusCode(abs);
        if (xy.isEmpty())
            continue;
        if (xy.startsWith(QLatin1Char('R')) || xy.startsWith(QLatin1Char('C')))
            continue; // git ALREADY named this pair — the declared side of the
                      // table, handled without any arithmetic at all
        if (xy.startsWith(QLatin1Char('D')) || xy.endsWith(QLatin1Char('D')))
            deleted << abs; // the OLD side of an unnamed pair: the file is gone
                            // from the worktree or the index, its blob is not
        else if (xy == QLatin1String("??") || xy.startsWith(QLatin1Char('A')))
            added << abs; // the NEW side: a file with no blob of its own
    }
    QHash<QString, RenameMap::Read> oldSide; // the per-pass memo (see above)
    const int blobCap = git_->blobMaxBytes();
    renames_->build(
        deleted, added, git_->renameNewPaths(), git_->renameOldPaths(),
        [&oldSide, this](const QString& abs) {
            const auto found = oldSide.find(abs);
            if (found != oldSide.end())
                return found.value();
            RenameMap::Read r;
            const GitFace::Blob b = git_->headBlob(abs); // the SAME door the arm
                                                         // uses: the SAME caps,
                                                         // the SAME refusal names
            if (!b.isClean()) {
                r.face = b.face.isEmpty() ? GitFace::kFaceFailed : b.face;
            } else {
                r.ok = true;
                r.text = normalizeLineEndings(b.text); // the loader's fold, the
                                                       // same as every base arm
            }
            oldSide.insert(abs, r);
            return r;
        },
        [blobCap](const QString& abs) {
            // THE WORKING SIDE, read from DISK (never from git — an untracked
            // file has no blob to show), behind the SAME two gates the HEAD side
            // always had: the byte cap first, then the NUL-bytes binary test.
            // Before J2 only `headBlob` refused a binary, so "binary refuses
            // BEFORE any compute" was half true; this is the other half, and it
            // reads the cap back from the face so `setGitCapsForTest` moves BOTH
            // sides at once (no second set of numbers anywhere).
            RenameMap::Read r;
            const QFileInfo info(abs);
            if (!info.isFile() || !info.isReadable()) {
                r.face = GitFace::kFaceFailed;
                return r;
            }
            if (info.size() > qint64(blobCap)) {
                r.face = GitFace::kFaceTooLarge;
                return r;
            }
            QFile file(abs);
            if (!file.open(QIODevice::ReadOnly)) {
                r.face = GitFace::kFaceFailed;
                return r;
            }
            const QByteArray bytes = file.read(blobCap + 1); // BOUNDED: a file
                                                             // that grows past
                                                             // the cap is refused
                                                             // without being read
                                                             // to the end
            if (bytes.contains('\0')) {
                r.face = GitFace::kFaceBinary;
                return r;
            }
            r.ok = true;
            r.text = normalizeLineEndings(QString::fromUtf8(bytes));
            return r;
        });
}

int IdeWindow::rearmOpenTabBases()
{
    if (!git_)
        return 0;
    int rearmed = 0, skipped = 0;
    for (int i = 0; i < tabs_->count(); ++i) {
        CodeEditor* editor = editorAt(i);
        const QString path = tabs_->tabBar()->tabData(i).toString();
        if (!editor || path.isEmpty())
            continue; // the output pane is not a document tab and names no file
        if (rearmed >= kGitRearmMaxTabs) {
            ++skipped; // THE CAP IS COUNTED AND SHOWN (I4's cap law moved to the
            continue;  // spawn side): re-arming is one blob read per tab, and an
        }             // uncapped loop at a manual refresh is a stall nobody asked
        ++rearmed;
        armGitBaseForPath(editor, path);
    }
    return skipped;
}

bool IdeWindow::refreshGit()
{
    if (!git_)
        return false;
    if (projectRoot_.isEmpty()) {
        gitRearmSkipped_ = 0;
        rebuildGitSummary();
        refreshGitChrome();
        return false;
    }
    // THE MANUAL DOOR ASKS FOR THE TRUTH NOW: the probe is normally CACHED (a
    // non-repo does not re-ask per file open), and this is the one place that
    // drops the cache — a repository that APPEARED (`git init` in a task, a
    // checkout) or DISAPPEARED must not stay invisible behind a cached no.
    git_->forgetRepo();
    const GitFace::Status status = git_->refreshStatus();
    // car I6 J2: the pairing runs HERE and nowhere else, INSIDE the one function
    // that already owns the three defined triggers (project open / the manual door
    // / after a task runs) — so the arithmetic can never grow a fourth moment, and
    // a keystroke still costs zero spawns. BEFORE the re-arm on purpose: the tabs
    // are armed from the pair table, so the table has to exist first. It reads
    // NOTHING new from git — the candidate rows and the `R ` pairs are what the
    // status read above already returned.
    rebuildRenameMap();
    gitRearmSkipped_ = status.ok ? rearmOpenTabBases() : 0;
    rebuildGitSummary();
    refreshGitChrome();
    return status.ok;
}

void IdeWindow::rebuildGitSummary()
{
    if (!git_ || projectRoot_.isEmpty()) {
        gitSummaryText_ = gitFaceSentence(GitFace::kFaceNoProject);
        return;
    }
    const GitFace::Status status = git_->lastStatus();
    if (!status.ok) {
        // The probe face is the fallback: a status read that failed because the
        // probe failed before it carries the probe's NAME ("no-git" / "no-repo"),
        // and that is the truer sentence.
        gitSummaryText_ = gitFaceSentence(
            status.face.isEmpty() ? git_->probeFace() : status.face);
        return;
    }
    gitSummaryText_ = QStringLiteral("git: репозиторий %1 · изменено по статусу: %2")
                          .arg(git_->repoRoot())
                          .arg(git_->statusCount());
    if (git_->statusSkipped() > 0)
        gitSummaryText_ += QStringLiteral(" (пропущено %1)").arg(git_->statusSkipped());
    if (gitRearmSkipped_ > 0)
        gitSummaryText_ +=
            QStringLiteral(" · вкладок без перечитывания базы: %1").arg(gitRearmSkipped_);
    // car I6 J2: the pairing reports ITSELF here — pairs, the git-named half, the
    // computes, and EVERY cap's excess plus the refusal NAMES (the counted-and-shown
    // law, and one maker for the sentence, the drift car I5 recorded is why the
    // dock label and the door are the same string).
    gitSummaryText_ += renameSummaryText();
}

void IdeWindow::refreshGitChrome()
{
    if (gitSummaryLabel_)
        gitSummaryLabel_->setText(gitSummaryText_); // the project dock's OWN face
    if (projectTree_)
        projectTree_->viewport()->update(); // THE REPAINT ASK IS THE APP'S JOB:
                                            // QFileSystemModel knows nothing about
                                            // git and emits nothing for our ink,
                                            // so a status refresh without this
                                            // would leave the tree's colors stale
                                            // until a hover happened to ask
}

QString IdeWindow::gitBaseSummary() const
{
    CodeEditor* editor = currentEditor();
    if (!editor)
        return QStringLiteral("git: нет активной вкладки");
    // THE GIT SIDE FIRST: if this path was refused a base, the marks are not the
    // story — the refusal is, and its NAME is already cached (no spawn on a read
    // door, the same discipline as every other face here).
    const QString face = baseFaceForPath(currentTabPath());
    if (!face.isEmpty()) {
        // car I6 J2: when the PAIRING refused for this path, its name rides the
        // SAME truth line — `untracked` alone would tell the user there is no base
        // and hide that the app found a candidate and was not sure, which is a
        // different fact and needs its own NAME (the two vocabularies stay
        // separate on purpose: the base question and the pairing question).
        QString text = gitFaceSentence(face);
        // THE PAIRING'S FACE, and only a REFUSAL face: an ordinary tracked file was
        // never part of the pairing's question, and its absence must not print a
        // sentence about nothing (`rename-unseen` says "not asked" and is silence
        // here on purpose — the pairing has nothing to explain).
        const QString pairSentence = renameRefusalSentenceForPath(currentTabPath());
        if (!pairSentence.isEmpty())
            text += QStringLiteral(" · ") + pairSentence;
        return text;
    }
    // THEN THE VIEW'S SIDE, read through its own doors (the app re-derives
    // NOTHING): the cap faces, the coarse face, the stale face and the in-flight
    // face all ride baseMarksStatus()/baseChangesCoarse()/baseMarksPending().
    switch (editor->baseMarksStatus()) {
    case CodeEditor::BaseMarksStatus::NoBase:
        return QStringLiteral("git: база не вооружена");
    case CodeEditor::BaseMarksStatus::TooLarge:
        return QStringLiteral("git: пары больше предела разметки (%1 строк)")
            .arg(CodeEditor::kBaseMaxLines);
    case CodeEditor::BaseMarksStatus::DiffMode:
        return QStringLiteral("git: разметка базы скрыта (режим сравнения)");
    case CodeEditor::BaseMarksStatus::Live:
    case CodeEditor::BaseMarksStatus::Stale:
        break;
    }
    const int blocks = editor->baseChanges().size();
    QString text = blocks == 0 ? QStringLiteral("git: изменений нет")
                               : QStringLiteral("git: блоков изменений: %1").arg(blocks);
    // car I6 J2: when the base came from ANOTHER path's blob, the summary says so,
    // through the one from-path truth-maker this window has. A gutter whose stripe
    // tells a story about a different file without ever saying which one is exactly
    // the kind of quiet lie this gate refuses; the door is DATA (renameOldPathFor)
    // and this sentence is the same fact in prose, in ONE place.
    const QString from = renameFromSentence(currentTabPath());
    if (!from.isEmpty())
        text += QStringLiteral(" · ") + from;
    if (editor->baseMarksPending())
        text += QStringLiteral(" · размечается…");
    else if (editor->baseMarksStatus() == CodeEditor::BaseMarksStatus::Stale)
        text += QStringLiteral(" · метки устарели — обновите");
    if (editor->baseChangesCoarse())
        text += QStringLiteral(" · приблизительно");
    return text;
}

int IdeWindow::changeCount() const
{
    CodeEditor* editor = currentEditor();
    return editor ? editor->baseChanges().size() : 0;
}

bool IdeWindow::changeAt(int row, int* line, int* span, int* baseLine, int* baseSpan,
                         QString* kind) const
{
    CodeEditor* editor = currentEditor();
    if (!editor || row < 0)
        return false;
    const QVector<CodeEditor::BaseChange> marks = editor->baseChanges();
    if (row >= marks.size())
        return false; // the out-of-range face: the out parameters stay UNTOUCHED,
    const CodeEditor::BaseChange& change = marks.at(row); // so a pin can tell
                                                          // "no row" from "row 0
                                                          // happens to be zero"
    if (line)
        *line = change.line;
    if (span)
        *span = change.span;
    if (baseLine)
        *baseLine = change.baseLine;
    if (baseSpan)
        *baseSpan = change.baseSpan;
    if (kind) {
        *kind = change.kind == CodeEditor::BaseChangeKind::Insert
                  ? QStringLiteral("insert")
                  : change.kind == CodeEditor::BaseChangeKind::Delete
                  ? QStringLiteral("delete")
                  : QStringLiteral("modify");
    }
    return true;
}

QString IdeWindow::changeTextAt(int row) const
{
    int line = 0, span = 0, baseLine = 0, baseSpan = 0;
    QString kind;
    if (!changeAt(row, &line, &span, &baseLine, &baseSpan, &kind))
        return {};
    const QString word = kind == QLatin1String("insert")   ? QStringLiteral("вставлено")
                         : kind == QLatin1String("delete") ? QStringLiteral("удалено")
                                                          : QStringLiteral("изменено");
    // A DELETE has no buffer line to count, so its number is the BASE side — the
    // record carries both, and printing the one that exists is the honest half.
    const int lines = kind == QLatin1String("delete") ? baseSpan : span;
    return QStringLiteral("%1 %2 строк на строке %3").arg(word).arg(lines).arg(line + 1);
}

bool IdeWindow::stepChange(bool forward)
{
    CodeEditor* editor = currentEditor();
    if (!editor)
        return false; // the face rides gitBaseSummary(): "нет активной вкладки"
    const QVector<CodeEditor::BaseChange> marks = editor->baseChanges();
    if (marks.isEmpty())
        return false; // and the DOOR's reader sees WHY in gitBaseSummary() — no
                      // base, a refused base, a refused-for-size pair, or simply
                      // nothing changed: four different sentences, never silence
    const int caretLine = editor->position().line;
    int row = -1;
    if (forward) {
        for (int i = 0; i < marks.size(); ++i) {
            if (marks.at(i).line > caretLine) {
                row = i;
                break;
            }
        }
        if (row < 0)
            row = 0; // WRAP: the walk is a cycle (a search panel that stopped at
                     // the end of the file would be the same lie)
    } else {
        for (int i = marks.size() - 1; i >= 0; --i) {
            // THE BLOCK THE CARET STANDS IN IS NEVER A CANDIDATE: the comparison
            // runs against the block's FAR edge (its last line), not its anchor —
            // an anchor-only test finds the block the caret is already in and the
            // key OSCILLATES on it forever (the walk must advance or wrap, and a
            // pin presses the chord twice to prove it does).
            if (marks.at(i).line + qMax(marks.at(i).span, 1) - 1 < caretLine) {
                row = i;
                break;
            }
        }
        if (row < 0)
            row = marks.size() - 1; // WRAP the other way
    }
    const CodeEditor::BaseChange& change = marks.at(row);
    // THE CARET LANDS AT THE START of the block — I3's frozen jump law (a
    // definition lands at its START, the panel and outline rows land at their
    // END), and this car's rows are definition-shaped. A mark that HAS buffer
    // lines SELECTS the block (the same setSelection widening car I1 earned as
    // the reveal channel — ZERO new view door), and a DELETE mark with span 0
    // selects nothing: its anchor is out of range by design (the view never
    // clamps its marks — the standing M5 law), so only the REVEAL clamps into
    // the last real line. THE LINE LENGTHS come from the DOCUMENT (`lineText`),
    // the exported text face the app's own math rides (car I3's precedent):
    // CodeEditor::lineLength is PRIVATE on purpose, and the exported-surface law
    // is exactly the reason — the app uses what IS public, it does not ask for a
    // door this car did not earn.
    auto* doc = editor->document(); // the DOCUMENT is the app's line-math surface
    const auto lineLen = [doc](int line) {
        return int(doc->lineText(qBound(0, line, doc->lineCount() - 1)).size());
    };
    const int targetLine = qBound(0, change.line, editor->lineCount() - 1);
    const TextPosition anchor(targetLine, 0);
    TextPosition caret = anchor;
    if (change.span > 0) {
        const int lastLine = qBound(0, change.line + change.span - 1, editor->lineCount() - 1);
        caret = TextPosition(lastLine, lineLen(lastLine));
    }
    editor->setSelection(anchor, caret);
    editor->revealAt(caret, CodeEditor::RevealMode::Minimal);
    return true;
}

bool IdeWindow::gotoNextChange() { return stepChange(true); }

bool IdeWindow::gotoPreviousChange() { return stepChange(false); }

bool IdeWindow::revertNearestChange()
{
    CodeEditor* editor = currentEditor();
    const QString path = currentTabPath();
    if (!git_ || !editor || path.isEmpty())
        return false;
    const QVector<CodeEditor::BaseChange> marks = editor->baseChanges();
    if (marks.isEmpty())
        return false; // gitBaseSummary() carries the sentence
    const QString base = git_->cachedBase(path);
    if (base.isNull())
        return false; // NO CACHED BASE = nothing to revert TO. Inventing one (the
                      // buffer as it stands, an empty string, HEAD-from-memory)
                      // would write text the repository never held: the door
                      // refuses and gitBaseSummary() says which face already
                      // refused the base
    // THE STALE FACES CHECKED BEFORE ANY MUTATION — the honesty leg of this car.
    // The marks are the view's DERIVED state: Stale says they describe text that
    // is no longer current, and an in-flight recompute says baseChanges() may
    // still be the PREVIOUS table. Reverting on either one could eat the WRONG
    // lines, so the app refuses LOUDLY (gitBaseSummary() names which face) instead
    // of doing damage with a table it knows is old.
    if (editor->baseMarksPending()
        || editor->baseMarksStatus() != CodeEditor::BaseMarksStatus::Live)
        return false;
    const QStringList baseLines = base.split(QLatin1Char('\n')); // the view's OWN
                                                                 // split law, and
                                                                 // the fold above
                                                                 // makes it the
                                                                 // SAME frame
    const int caretLine = editor->position().line;
    int row = -1;
    for (int i = 0; i < marks.size(); ++i) { // the caret's OWN block first…
        const CodeEditor::BaseChange& change = marks.at(i);
        if (caretLine >= change.line && caretLine < change.line + qMax(change.span, 1)) {
            row = i;
            break;
        }
    }
    if (row < 0) { // …else the next block at/after the caret, else WRAP to the last
        for (int i = 0; i < marks.size(); ++i) {
            if (marks.at(i).line >= caretLine) {
                row = i;
                break;
            }
        }
        if (row < 0)
            row = marks.size() - 1;
    }
    const CodeEditor::BaseChange& change = marks.at(row);
    // THE TABLE AND THE TEXT MUST AGREE before a single byte moves. The view
    // never clamps its marks; the app does the one thing it may do instead —
    // REFUSE when the record does not fit either side.
    if (change.line < 0 || change.baseLine < 0 || change.span < 0 || change.baseSpan < 0
        || change.baseLine + change.baseSpan > baseLines.size()
        || (change.span > 0 && change.line + change.span - 1 >= editor->lineCount()))
        return false;

    CodeEditor::TextEdit edit;
    const QString block = baseLines.mid(change.baseLine, change.baseSpan).join(QLatin1Char('\n'));
    // THE LINE LENGTHS ride the DOCUMENT (`lineText`, car I3's precedent for the
    // app's own math): CodeEditor::lineLength is PRIVATE, and the exported-
    // surface law is the reason this car did not just reach for it.
    auto* doc = editor->document(); // the DOCUMENT is the app's line-math surface
    const auto lineLen = [doc](int line) {
        return int(doc->lineText(qBound(0, line, doc->lineCount() - 1)).size());
    };
    if (change.span == 0) {
        // A PURE DELETE has no buffer line to overwrite, so the block goes BACK at
        // the anchor — two faces, the same pair the view's paint legs pin:
        if (change.line < editor->lineCount()) {
            //…an ordinary line to push down: insert the block plus ITS newline.
            edit.startLine = change.line;
            edit.startCol = 0;
            edit.endLine = change.line;
            edit.endCol = 0;
            edit.newText = block + QLatin1Char('\n');
        } else {
            //…the EOF anchor (line == lineCount, a line with NO slot): the block
            // joins the LAST line's end instead of conjuring a line that is not
            // there — which is also exactly how a dropped trailing newline comes
            // back ("\n" + the empty last base line).
            const int last = editor->lineCount() - 1;
            edit.startLine = last;
            edit.startCol = lineLen(last);
            edit.endLine = last;
            edit.endCol = edit.startCol;
            edit.newText = QLatin1Char('\n') + block;
        }
    } else if (change.line + change.span < editor->lineCount()) {
        // A whole-LINE-RUN replace whose region SWALLOWS the newline that ends the
        // run (that is what makes a pure insert-with-baseSpan 0 remove the lines
        // instead of leaving one empty line behind, and what makes the line count
        // change by exactly baseSpan - span). The newline BEFORE the run stays
        // outside, untouched.
        edit.startLine = change.line;
        edit.startCol = 0;
        edit.endLine = change.line + change.span;
        edit.endCol = 0;
        edit.newText = change.baseSpan > 0 ? block + QLatin1Char('\n') : QString();
    } else if (change.line > 0) {
        // The run reaches the LAST line, which has no newline after it, so the
        // consumed newline is the one BEFORE the run instead. (Getting this wrong
        // is the classic off-by-one that eats a neighbour line — the region shape
        // is why the count comes out right.)
        edit.startLine = change.line - 1;
        edit.startCol = lineLen(change.line - 1);
        edit.endLine = editor->lineCount() - 1;
        edit.endCol = lineLen(edit.endLine);
        edit.newText = change.baseSpan > 0 ? QLatin1Char('\n') + block : QString();
    } else {
        // The run IS the whole document (line 0, ending at the last line): the
        // region is the whole content and the replacement is the base block
        // verbatim — an EMPTY base becomes an empty document, which is what an
        // empty base means.
        edit.startLine = 0;
        edit.startCol = 0;
        edit.endLine = editor->lineCount() - 1;
        edit.endCol = lineLen(edit.endLine);
        edit.newText = block;
    }
    // ONE record, so the applier's FROZEN one-undo-group law is the face a test
    // pins with a single Ctrl+Z (the same proof car I3's rename rode). After it,
    // the view's own debounced re-diff retires the block from the marks — the
    // revert and the marks agree because they are the SAME computation.
    if (editor->applyTextEdits({ edit }) != 1)
        return false; // the applier's own refusal (a locked view, a range it will
                      // not take): the door never claims a mutation it did not do
    rebuildGitSummary();
    return true;
}

void IdeWindow::registerGitCommands()
{
    const auto reg = [this](const QString& id, const QString& label,
                            const QString& shortcutText, std::function<void()> fn) {
        commands_.append(Command{ id, label, shortcutText, std::move(fn) });
    };
    // THREE APPENDS (the palette's tie law rides registry order; an append never
    // disturbs the frozen rows the earlier cars registered). THE REVERT IS HERE
    // AND HAS NO CHORD — the only route besides the door is a row the user typed
    // on purpose, which is the point of the opening decision.
    reg(QStringLiteral("git-next-change"),
        QStringLiteral("Перейти к следующему изменению"),
        QStringLiteral("Alt+J"), [this] { gotoNextChange(); });
    reg(QStringLiteral("git-prev-change"),
        QStringLiteral("Перейти к предыдущему изменению"),
        QStringLiteral("Alt+K"), [this] { gotoPreviousChange(); });
    reg(QStringLiteral("git-revert-change"),
        QStringLiteral("Отменить блок изменений (вернуть к базе HEAD)"),
        QString(), [this] { revertNearestChange(); }); // NO chord — by decision
    reg(QStringLiteral("git-refresh"),
        QStringLiteral("Обновить статус git и перечитать базы"),
        QString(), [this] { refreshGit(); });
}

// ================= GATE 5 car U0: the inlay hints face ===================
// The owner-answered shape at the U0 opening, in code: the counters are
// SHOWN — one zero-paint status sentence per project-open at the app's
// EXISTING trigger faces (the tab door; the palette doors are the manual
// asks), the .clangd RECOMMENDATION is a CLAUSE of that same sentence (the
// git-summary one-place law: ONE builder for counter + clause, and the
// palette face door re-prints the very same string), and the IDE NEVER
// WRITES .clangd — the detector is one QFileInfo::exists, and the never-
// write law is pinned by the test's tree-unchanged leg, never here. The
// numbers are the VIEW's own count doors (the app never re-classifies a
// hint, exactly as it never re-derives a diff — the I5 law, ridden).
//
// A refinement the code is forced to name (recorded at the close): the
// ADVICE clause gates on mode==Always as well — under Off/WhileCtrl the
// layer paints 0 because the USER'S mode says so, and a sentence blaming
// "no room" (or advising .clangd) would be the invention this gate keeps
// refusing. The counter post itself keeps the record's three clauses
// (fed ∧ painted==0 ∧ latch); it names the mode in the sentence either way,
// and WhileCtrl/Off users reach the advice through the palette doors.

QString IdeWindow::inlayHintsFaceText() const
{
    CodeEditor* editor = currentEditor();
    if (!editor)
        return QStringLiteral("подсветки: нет активной вкладки"); // the loud
                                                        // no-op face (the
                                                        // close-tab precedent)
    using Mode = CodeEditor::InlayHintsMode;
    const Mode mode = editor->options()->inlayHintsMode();
    const QString modeName =
        mode == Mode::Off            ? QStringLiteral("выкл")
        : mode == Mode::WhileCtrl    ? QStringLiteral("пока Ctrl")
                                     : QStringLiteral("всегда");
    if (!hub_ || !hub_->hintsFedFromServer(editor))
        return QStringLiteral("подсветки (режим: %1): сервер ещё не кормил")
            .arg(modeName); // the fed bit's truth, through the SHELF's own
                            // read — the app owns no second feed accounting
    QString s = QStringLiteral("подсветки (режим: %1): показано %2, скрыто %3")
                    .arg(modeName)
                    .arg(editor->paintedInlayHintCount())
                    .arg(editor->hiddenInlayHintCount());
    if (editor->paintedInlayHintCount() == 0) {
        s += mode == Mode::Always
            ? QStringLiteral(" — мест под подписи не нашлось")
            : QStringLiteral(" — слой и не запрашивался (режим)");
        if (mode == Mode::Always && !projectRoot_.isEmpty()
            && !clangdConfigPresent())
            s += QStringLiteral("; файл .clangd с блоком InlayHints в корне "
                                "проекта помог бы (IDE его не пишет; готовый "
                                "блок печатает палитра)");
    }
    return s;
}

int IdeWindow::inlayHintsPaintedForActive() const
{
    CodeEditor* editor = currentEditor();
    return editor ? editor->paintedInlayHintCount() : -1;
}

int IdeWindow::inlayHintsHiddenForActive() const
{
    CodeEditor* editor = currentEditor();
    return editor ? editor->hiddenInlayHintCount() : -1;
}

bool IdeWindow::inlayHintsFedForActive() const
{
    CodeEditor* editor = currentEditor();
    return editor && hub_ && hub_->hintsFedFromServer(editor);
}

bool IdeWindow::clangdConfigPresent() const
{
    if (projectRoot_.isEmpty())
        return false;
    return QFileInfo(projectRoot_ + QLatin1String("/.clangd")).exists();
    // ONE read, read-only by law. THE NEVER-WRITE LAW: this class has no
    // write route to that path — and no palette door, no setting and no
    // auto-action ever gets one (the U0 test pins the scratch tree
    // byte-unchanged after every ask, which is the only honest face a
    // never-write promise can have).
}

QString IdeWindow::inlayAdviceSnippet() const
{
    // ONE constant (the gitFaceSentence law): what the door shows IS what
    // the file holds — a single YAML FLOW line, because the status bar is
    // one row and a snippet you cannot copy from where it was shown is
    // decoration. The subset is the gate's OWN live-clangd measurement
    // (ParameterNames/Designators/DefaultArguments off: 1050 -> 60 hints,
    // 0 on text, 38/60 painted), never a borrowed default.
    return QStringLiteral(
               "вот готовый .clangd для корня проекта (IDE файл не пишет, "
               "создайте сами): ")
        + QStringLiteral(
              "InlayHints: { ParameterNames: false, Designators: false, "
              "DefaultArguments: false }");
}

void IdeWindow::noteInlayFaceAtTabDoor()
{
    if (inlayZeroFaceShown_)
        return; // ONCE per project-open — never per feed, never per switch
                // (the opening's no-nag law; the latch is openProject's to
                // re-arm, the same door that re-arms every per-project truth)
    CodeEditor* editor = currentEditor();
    if (!editor || !hub_ || !hub_->hintsFedFromServer(editor))
        return; // not fed yet is the TRUTH, not a face to post
    if (editor->paintedInlayHintCount() != 0)
        return; // the paintable set is non-empty: nothing to explain
    // The latch rises at the SCHEDULE, not at the flight: a burst of rapid
    // switches posts ONCE, not twice (the guard must be synchronous with
    // the trigger, the I4 Esc-ambiguity class in miniature).
    inlayZeroFaceShown_ = true;
    // THE ORDERING FACE (found while writing the U0 pins, not after):
    // currentChanged fires INSIDE openFile, and openFile's own focus line
    // ("Вкладка уже открыта — фокус: …") writes the bar AFTER the signal
    // returns — a synchronous post here would be born clobbered, and the
    // "SHOWN" promise would be a lie exactly on the most common route to
    // the tab door. A zero-delay single flight lands the inlay truth LAST
    // and is NOT polling (no interval, no re-arm, no watcher: one timer,
    // armed at most once per latch, per project-open).
    QTimer::singleShot(0, this,
                       [this] { statusBar()->showMessage(inlayHintsFaceText()); });
}

void IdeWindow::cycleInlayHintsMode()
{
    CodeEditor* editor = currentEditor();
    if (!editor) {
        statusBar()->showMessage(QStringLiteral(
            "нет активной вкладки")); // the same loud no-op face
        return;
    }
    using Mode = CodeEditor::InlayHintsMode;
    // The enum's own order cycles: Always -> WhileCtrl -> Off -> Always.
    // (Off is only reachable from WhileCtrl or by a full turn: the shipped
    // default is Always, and the gentle first step from it is the transient
    // mode, not the hiding one — the knob's discipline, recorded at U0.)
    const Mode cur = editor->options()->inlayHintsMode();
    const Mode next = static_cast<Mode>((int(cur) + 1) % 3);
    editor->options()->setInlayHintsMode(next);
    statusBar()->showMessage(inlayHintsFaceText()); // the face under the NEW
                                                    // mode: feedback rides the
                                                    // same one builder
}

void IdeWindow::registerInlayCommands()
{
    const auto reg = [this](const QString& id, const QString& label,
                            const QString& shortcutText, std::function<void()> fn) {
        commands_.append(Command{ id, label, shortcutText, std::move(fn) });
    };
    reg(QStringLiteral("inlay-hints-face"),
        QStringLiteral("Подсветки — что показано и почему"),
        QString(), [this] { statusBar()->showMessage(inlayHintsFaceText()); });
    reg(QStringLiteral("inlay-hints-advice"),
        QStringLiteral("Подсветки — готовый блок .clangd (IDE не пишет)"),
        QString(), [this] { statusBar()->showMessage(inlayAdviceSnippet()); });
    reg(QStringLiteral("inlay-hints-mode"),
        QStringLiteral("Подсветки — переключить режим отображения"),
        QString(), [this] { cycleInlayHintsMode(); });
}

// GATE 5 car U2 machine U2-2 — the registry APPEND for the save face. TWO rows, and
// the DISTINCTION between them is the whole design: the save row carries its Ctrl+S
// DISPLAY hint (a constructive act is a chord away, and its presence is pinned as
// data the way car I5 pinned the revert's absence), while the close-without-saving
// row carries NO hint at all — a destructive act in v1 is a door + a palette row,
// never a mistype away (car I5's law, spent a second time on a second act).
void IdeWindow::registerSaveCommands()
{
    const auto reg = [this](const QString& id, const QString& label,
                            const QString& shortcutText, std::function<void()> fn) {
        commands_.append(Command{ id, label, shortcutText, std::move(fn) });
    };
    reg(QStringLiteral("save-file"),
        QStringLiteral("Сохранить активный файл"),
        QStringLiteral("Ctrl+S"), [this] { saveActiveFile(); });
    reg(QStringLiteral("close-tab-without-saving"),
        QStringLiteral("Закрыть активную вкладку БЕЗ сохранения (правки теряются)"),
        QString(), [this] { closeActiveTabWithoutSavingCommand(); });
}


// ========== GATE 5 car U2 machine U2-3: THE SETTINGS CHAIN ==================
// The laws live at the reader (SettingsChain.hpp / .cpp) and in PLAN's U2-3 block:
// FOUR layers (view defaults -> app file -> project file -> explicit --settings),
// ABSENCE IS NOT AN ERROR for the discovered layers, whole-file refusal, unknown-key
// refusal (the deliberate divergence from tasks.json), FIELD-BY-FIELD merge, five
// `settings-` names, no duplicate-key face, numbers ranged by the VIEW's own doors.
// THE TRIGGERS, exactly two (owner's answer 4): this window's project-open door
// (openProject) and the ONE chord-less palette row below. NEVER a watcher, NEVER a
// timer, NEVER a keystroke — car I5's no-watcher stance and this car's no-timer
// stance for the session file, both CARRIED BY NAME. And the chain NEVER WRITES a
// settings file — car U0's `.clangd` never-write posture, pinned as an absence: the
// scratch tree stays byte-unchanged after every settings ask.

namespace {

// THE ENUM MIRROR, mapped by NAME through switches. Every reader enumerator is
// written out, so a NEW reader-side value fails to COMPILE here — that is the drift
// guard (the header comment's first draft said "static_assert"; you cannot assert
// across two different scoped enums, and a cast would ship a wrong face silently —
// the correction is the switches, recorded at the site, the live-record way).
IdeWindow::SettingsLayer mapSettingsLayer(SettingsChain::Layer layer)
{
    switch (layer) {
    case SettingsChain::Layer::App: return IdeWindow::SettingsLayer::App;
    case SettingsChain::Layer::Project: return IdeWindow::SettingsLayer::Project;
    case SettingsChain::Layer::Explicit: return IdeWindow::SettingsLayer::Explicit;
    }
    return IdeWindow::SettingsLayer::App; // unreachable while the arms are complete
}

IdeWindow::SettingsStatus mapSettingsStatus(SettingsChain::LayerStatus status)
{
    switch (status) {
    case SettingsChain::LayerStatus::Applied: return IdeWindow::SettingsStatus::Applied;
    case SettingsChain::LayerStatus::Absent: return IdeWindow::SettingsStatus::Absent;
    case SettingsChain::LayerStatus::Skipped: return IdeWindow::SettingsStatus::Skipped;
    case SettingsChain::LayerStatus::Refused: return IdeWindow::SettingsStatus::Refused;
    }
    return IdeWindow::SettingsStatus::Absent; // unreachable while the arms are complete
}

// Token helpers for the template face — the tokens spell the FILE's OWN vocabulary
// (`tabStopWidth=8`), so a pin names what landed in the same words the file used,
// and there is no third vocabulary between file, template and pin.
const char* lineNumberModeName(CodeEditor::LineNumbersMode m)
{
    switch (m) {
    case CodeEditor::LineNumbersMode::Off: return "Off";
    case CodeEditor::LineNumbersMode::On: return "On";
    case CodeEditor::LineNumbersMode::Relative: return "Relative";
    case CodeEditor::LineNumbersMode::Interval: return "Interval";
    }
    return "?";
}

const char* currentLineModeName(CodeEditor::CurrentLineMode m)
{
    switch (m) {
    case CodeEditor::CurrentLineMode::Off: return "Off";
    case CodeEditor::CurrentLineMode::Background: return "Background";
    case CodeEditor::CurrentLineMode::BackgroundFrame: return "BackgroundFrame";
    }
    return "?";
}

const char* inlayHintsModeName(CodeEditor::InlayHintsMode m)
{
    switch (m) {
    case CodeEditor::InlayHintsMode::Off: return "Off";
    case CodeEditor::InlayHintsMode::Always: return "Always";
    case CodeEditor::InlayHintsMode::WhileCtrl: return "WhileCtrl";
    }
    return "?";
}

const char* themePresetName(CodeEditorTheme::Preset p)
{
    switch (p) {
    case CodeEditorTheme::Preset::Default: return "Default";
    case CodeEditorTheme::Preset::Light: return "Light";
    case CodeEditorTheme::Preset::Dark: return "Dark";
    case CodeEditorTheme::Preset::Custom: return "Custom"; // READ-BACK only: no file
                                                           // can ask for it (the
                                                           // reader refuses it), so
                                                           // it appears here ONLY
                                                           // when a live edit pushed
                                                           // a Custom theme into the
                                                           // collected template
    }
    return "?";
}

const char* yesNo(bool b) { return b ? "on" : "off"; }

} // namespace

void IdeWindow::setExplicitSettingsFile(const QString& path)
{
    settings_->setExplicitFile(path);
}

QString IdeWindow::explicitSettingsFile() const
{
    return settings_->explicitFile();
}

bool IdeWindow::reloadSettings()
{
    EditorSettings merged;
    QVector<SettingsChain::LayerReport> reports;
    const QString projectFile = projectRoot_.isEmpty()
        ? QString() // no project door has run: the project layer is Absent with no
                    // path — an honest status, not a refusal
        : QDir(projectRoot_).filePath(QLatin1String(kSettingsConfigName));
    const bool askPossible = settings_->read(projectFile, &merged, &reports);

    settingsFaces_.clear();
    for (const SettingsChain::LayerReport& r : reports) {
        SettingsLayerFace face;
        face.layer = mapSettingsLayer(r.layer);
        face.status = mapSettingsStatus(r.status);
        face.path = r.path;
        face.fields = r.fields;
        face.refusal = r.refusal;
        face.reasons = r.reasons;
        settingsFaces_.append(face);
    }

    settingsTemplate_ = merged;
    settingsReadOnce_ = true;
    settingsSummaryText_ = settings_->summary(reports);

    // APPLY TO EVERY OPEN TAB — the "all open editors" half of the gate opening's
    // law (addEditorTab carries the "and later ones" half). The loop walks TABS
    // only, and that IS the recorded posture, not an accident: the OUTPUT PANE
    // lives in its own dock and is never a `tabs_` widget, so `readOnly: true`
    // never makes the runner's M19 lock un-liftable and a `false` never unlocks a
    // running task's output mid-run. The pane keeps its own face; a template that
    // could reach it would be a second writer of the runner's lock.
    for (int i = 0; i < tabs_->count(); ++i) {
        if (CodeEditor* editor = editorAt(i))
            applySettings(editor, settingsTemplate_);
    }
    return askPossible;
}

int IdeWindow::settingsLayerCount() const
{
    return settingsFaces_.size();
}

IdeWindow::SettingsLayer IdeWindow::settingsLayerAt(int index) const
{
    // THE OUT-OF-RANGE FACE for the enum doors: the first/neutral value, always
    // accompanied by `settingsLayerCount()` naming the real extent — the string
    // doors below answer "" (the `commandLabelAt` idiom), and NO door here guesses
    // a truth past the extent. A test indexes through the count, exactly like every
    // other indexed surface in this window (changeAt, commandLabelAt, gitStatusPaths).
    if (index < 0 || index >= settingsFaces_.size())
        return SettingsLayer::App;
    return settingsFaces_.at(index).layer;
}

IdeWindow::SettingsStatus IdeWindow::settingsStatusAt(int index) const
{
    if (index < 0 || index >= settingsFaces_.size())
        return SettingsStatus::Absent;
    return settingsFaces_.at(index).status;
}

QString IdeWindow::settingsLayerPathAt(int index) const
{
    if (index < 0 || index >= settingsFaces_.size())
        return QString();
    return settingsFaces_.at(index).path;
}

int IdeWindow::settingsFieldCountAt(int index) const
{
    if (index < 0 || index >= settingsFaces_.size())
        return 0;
    return settingsFaces_.at(index).fields;
}

QString IdeWindow::settingsLayerRefusalAt(int index) const
{
    if (index < 0 || index >= settingsFaces_.size())
        return QString();
    return settingsFaces_.at(index).refusal;
}

int IdeWindow::settingsLayerReasonCountAt(int index) const
{
    if (index < 0 || index >= settingsFaces_.size())
        return 0;
    return settingsFaces_.at(index).reasons.size();
}

QString IdeWindow::settingsLayerReasonAt(int index, int reasonIndex) const
{
    if (index < 0 || index >= settingsFaces_.size())
        return QString();
    const QStringList& reasons = settingsFaces_.at(index).reasons;
    if (reasonIndex < 0 || reasonIndex >= reasons.size())
        return QString();
    return reasons.at(reasonIndex);
}

QString IdeWindow::settingsSummary() const
{
    return settingsSummaryText_;
}

int IdeWindow::settingsRefusalCount() const
{
    int refused = 0;
    for (const SettingsLayerFace& face : settingsFaces_)
        if (face.status == SettingsStatus::Refused)
            ++refused;
    return refused;
}

QString IdeWindow::settingsTemplateSummary() const
{
    // ONE line, spelled in the FILE's OWN key vocabulary (see the helpers above):
    // the pin reads `tabStopWidth=8` in exactly the words the file used. This is a
    // FACE, not a settings-format serializer — the chain NEVER writes a file, so
    // nothing here is ever parsed back by anyone; it exists so a human (and a pin)
    // can name the template that a re-read pushed live.
    const QFont& font = settingsTemplate_.codeFont;
    return QStringLiteral(
               "lineNumbersMode=%1 currentLineMode=%2 inlayHintsMode=%3 themePreset=%4 "
               "tabStopWidth=%5 longLineRulerColumn=%6 zoomFactor=%7 codeFont='%8'|%9px|"
               "hinting=%10 autoIndentEnabled=%11 tabChangesFocus=%12 "
               "overviewRulerEnabled=%13 scrollBeyondLastLineEnabled=%14 autoCloseEnabled=%15 "
               "readOnly=%16 indentGuidesEnabled=%17 softWrapEnabled=%18")
        .arg(lineNumberModeName(settingsTemplate_.lineNumbersMode))
        .arg(currentLineModeName(settingsTemplate_.currentLineMode))
        .arg(inlayHintsModeName(settingsTemplate_.inlayHintsMode))
        .arg(themePresetName(settingsTemplate_.themePreset))
        .arg(settingsTemplate_.tabStopWidth)
        .arg(settingsTemplate_.longLineRulerColumn)
        .arg(settingsTemplate_.zoomFactor)
        .arg(font.family())
        .arg(font.pixelSize())
        .arg(int(font.hintingPreference()))
        .arg(yesNo(settingsTemplate_.autoIndentEnabled))
        .arg(yesNo(settingsTemplate_.tabChangesFocus))
        .arg(yesNo(settingsTemplate_.overviewRulerEnabled))
        .arg(yesNo(settingsTemplate_.scrollBeyondLastLineEnabled))
        .arg(yesNo(settingsTemplate_.autoCloseEnabled))
        .arg(yesNo(settingsTemplate_.readOnly))
        .arg(yesNo(settingsTemplate_.indentGuidesEnabled))
        .arg(yesNo(settingsTemplate_.softWrapEnabled));
}

// ---- GATE 5 car U2 machine U2-4: THE SESSION (the project's tab memory) ----
//
// The window owns the POLICY — WHICH tabs, WHEN, which cap — and `SessionFile` owns the
// file and its faces. Everything below is either the window's own face report (read by
// doors a test NAMES) or the act of applying a trusted list through doors the view
// ALREADY ships: `setSelection` (LEDGER catch #1's channel, spent by a third car — car
// I1's reveal, car I5's revert, U2-4's caret) and `revealAt`. This machine adds ZERO
// public view API, and the scroll anchor's missing write door is recorded in PLAN's
// U2-4 record as a named absence rather than widened into the frozen surface.

QString IdeWindow::sessionFilePath() const
{
    return SessionFile::pathFor(projectRoot_); // "" with no project root: "we do not
                                               // know where to look", no NAME for it
}

void IdeWindow::setSessionMaxTabsForTest(int maxTabs)
{
    // The cap-pinning door (`setGitCapsForTest`'s shape, car I4's mutation-control
    // ancestor): a small number makes a cap FIRE in one slot while every other slot
    // runs the shipped `kSessionMaxTabs`. NOT a feature, and no slot that does not
    // intend to exercise a cap may call it.
    sessionMaxTabs_ = maxTabs;
}

int IdeWindow::collectSessionTabs(QStringList* paths, QVector<int>* lines, QVector<int>* cols,
                                  QVector<int>* firstVisible, QString* activePath) const
{
    // PLAIN QT TYPES ONLY — the header never names the reader's records, which is what
    // makes the I0 "a test never names a layer's records" law STRUCTURAL here (there is
    // nothing in the header for a test to name). The .cpp assembles the writer's record
    // from these, one call site, no second copy of the row shape.
    for (int i = 0; i < tabs_->count(); ++i) {
        CodeEditor* editor = editorAt(i);
        const QString path = tabPathAt(i);
        if (!editor || path.isEmpty())
            continue; // a tab with no path is not a row (the OUTPUT PANE is a dock and
                      // never enters the strip — car I4's shape is what makes this
                      // branch a guard and not a producer)
        const TextPosition pos = editor->position();
        paths->append(path);
        lines->append(pos.line);
        cols->append(pos.col);
        // THE SCROLL ANCHOR, read through the view's own door. A LINE, because the
        // exported surface can READ a pixel offset (`verticalScrollOffset()`) but has no
        // way to SET one — the named absence, and the reason the unit here is a line.
        firstVisible->append(editor->firstVisibleLine());
    }
    *activePath = currentTabPath();
    return paths->size();
}

bool IdeWindow::guardSessionSwitch(const QStringList& keepPaths,
                                   QVector<int>* closingIndexes)
{
    closingIndexes->clear();
    int dirty = 0;
    for (int i = 0; i < tabs_->count(); ++i) {
        const QString path = tabPathAt(i);
        if (keepPaths.contains(path))
            continue;
        closingIndexes->append(i);
        if (tabDirtyAt(i))
            ++dirty;
    }
    if (dirty == 0)
        return true;
    // THE FACE, the owner's Ф1 answer of 2026-12-03: the switch REFUSES by NAME with
    // the COUNT, and the refusal IS the ask (v1 has no modal asker, and the only
    // written-down route past a dirty tab is the chord-less palette row car U2-2 built).
    // The prefix is `switch-`, deliberately NOT `session-`: the file's readings and the
    // switch's readings are two vocabularies, and car I6's split between `rename-` and
    // car I5's base names is the precedent for saying so out loud.
    sessionSwitchFace_ = QStringLiteral("switch-dirty");
    sessionSwitchDirty_ = dirty;
    statusBar()->showMessage(sessionSummary());
    return false; // and NOTHING above this line mutated anything
}

void IdeWindow::applySessionRestore(const QStringList& paths, const QVector<int>& lines,
                                    const QVector<int>& cols, const QVector<int>& firstVisible,
                                    const QString& activePath)
{
    sessionTabsRestored_ = 0;
    // THE SKIP COUNTERS ARE CLEARED BY THE AUTHOR, NOT THE APPLIER — and the author is
    // `openProject`, which just READ the file. Clearing them here used to be harmless,
    // because the only route into this function was a fresh read; car U2-4's IDENTITY
    // ROUND TRIP made that false: a same-root ask RE-DERIVES the list from the strip and
    // calls this function directly, WITHOUT a reader pass, so clearing here erased a cap
    // or skip face the read had just reported — the window would state «крышка: ещё N»
    // one moment and zero the count the next, the two-sources defect class in a counter.
    // `attachRead` is the one site that resets them (it refills them from the read's own
    // report). THE TEETH OF THIS LAW WERE REPAIRED AT THE CLOSE, not shipped: the claim
    // that u2V's read-cap leg carried it was WRONG — a same-root ask runs the applier, so
    // clearing HERE and clearing at the author read identical — and control C-U28's first
    // run proved that by SURVIVING every target slot. The leg that separates the two
    // sites is u2X's REFUSED-ask leg: a guard-refused switch READS the file but never
    // runs this function, and only there does a clear that lives in the applier leave the
    // PREVIOUS ask's numbers standing. C-U28 died there on the re-run.
    for (int row = 0; row < paths.size(); ++row) {
        const QString& path = paths.at(row);
        int index = -1;
        for (int i = 0; i < tabs_->count(); ++i) {
            if (tabPathAt(i) == path) {
                index = i;
                break;
            }
        }
        if (index < 0) {
            if (!openFile(path)) {
                // THE UMBRELLA FACE, the owner's Ф2 answer: ONE name (`session-tab-
                // skipped`) plus a COUNT plus the paths listed. Per-cause names were
                // REJECTED at this machine's opening because part of that distinguishing
                // machinery has NO PRODUCER (a directory, an unreadable file and a gone
                // file all arrive through the SAME one door, `openFile`, whose own face
                // is one sentence about the read), and a name with no producer is exactly
                // the class this gate refuses. One dead row never strands the rest of a
                // person's session: the loop CONTINUES.
                ++sessionRead_.tabSkipped;
                sessionRead_.skippedPaths << path;
                continue;
            }
            for (int i = 0; i < tabs_->count(); ++i) { // openFile appended the tab at the
                if (tabPathAt(i) == path) {            // END of the strip, so the row's
                    index = i;                         // position in the file's order is
                    break;                             // NOT its index here — and the
                }                                      // anchor/caret legs below must find
            }                                          // it, not the file's row number
        }
        ++sessionTabsRestored_; // WHAT THIS COUNTS, spelled because a door a test names
                                // must not be a guess: EVERY row of the list the strip now
                                // carries, whether the tab was opened here or was already
                                // open (the same-root ask, and a row the new list kept).
                                // It is NOT "tabs newly opened" — the row was restored
                                // either way, and the caret/anchor legs below ran for it.
        CodeEditor* editor = editorAt(index);
        if (!editor || !editor->document())
            continue;
        if (editor->document()->isModified())
            continue; // NEVER move a caret the user is sitting in — the caret half of the
                      // owner's answer 3, which survived his own 3-B amendment (the
                      // CLOSED-TAB rule changed; the dirty-tab rule did not, and the pin
                      // pair says so)
        const TextPosition caret(lines.at(row), cols.at(row));
        editor->setSelection(caret, caret);
        // THE ANCHOR, with the MEASURED compensation and nothing invented: the shipped
        // door lands its ask one line ABOVE the ask (`revealAt(L, NearTop)` answered L-1
        // at every viewport height probed: 10/50/200 → 9/49/199), so the app asks for
        // L+1 to land EXACTLY on L. Near the document's end the door CLAMPS to the last
        // full page (a 401-line file asked for 380 and for 400 and both answered 376) —
        // the door's own honest face, not a defect, and the pin names THAT number rather
        // than the file's hope. THE ORDER IS LOAD-BEARING: the caret goes FIRST because a
        // caret applied AFTER a reveal moves the scroll again (measured: reveal 47, then
        // `setSelection(320)` → the top slot became 315, not 47).
        editor->revealAt(TextPosition(firstVisible.at(row) + 1, 0),
                         CodeEditor::RevealMode::NearTop);
    }
    // THE ACTIVE TAB, LAST: `openFile` posts its own focus line for every tab it opens
    // (car U0's ordering face — the last act wins the focus), so the stored active is
    // applied after the whole list, not during it. A stored active that is not on screen
    // any more (skipped, or dropped by the cap) leaves the strip on whatever the restore
    // left current — and the skip/cap counts already carry that truth, so NO second face
    // is invented for it (the named absence PLAN's U2-4 record writes down: v1 has no
    // "the active tab you remember is gone" name).
    if (!activePath.isEmpty()) {
        for (int i = 0; i < tabs_->count(); ++i) {
            if (tabPathAt(i) == activePath) {
                tabs_->setCurrentIndex(i);
                break;
            }
        }
    }
}

bool IdeWindow::writeSessionFile()
{
    if (projectRoot_.isEmpty()) {
        // NO NAME for a non-event: the close door's law (a request that cannot be made
        // at all invents no face). The window guards this at the call site, and the pin
        // for the guard is this door's answer, not a refusal string.
        sessionWrite_ = SessionWriteFace{};
        return false;
    }
    QStringList paths;
    QVector<int> lines, cols, firstVisible;
    QString active;
    const int rows = collectSessionTabs(&paths, &lines, &cols, &firstVisible, &active);
    if (rows == 0 && !QFileInfo(sessionFilePath()).exists()) {
        // NO FILE CREATED FOR A PROJECT THE APP NEVER HAD TABS IN, and this is the
        // POLICY half of the machine: the gate's never-write posture spent on the app's
        // OWN name. A zero-information document (`tabs: []`) in a person's tree is noise
        // the app has no business making, and it is exactly the untracked row a
        // `git status` reader would have to explain (car I6's fixture lesson: an
        // app-written file inside a scratch repo IS itself a candidate row).
        //
        // THE OTHER HALF OF THE CONDITION IS WHAT KEEPS THIS HONEST RATHER THAN
        // CONVENIENT: when the file ALREADY EXISTS, an empty strip IS written — a stale
        // list is a lie about the project, and writing the empty array is what retires
        // it, so a session the user emptied does not come back on the next open. The pin
        // pair is u2R (no file + no tabs → NO file appears; file + empty strip → an
        // honest empty list and NOTHING restored).
        sessionWrite_ = SessionWriteFace{}; // a NON-event: no status word, no name
        return false;
    }
    // THE WRITER'S RECORD, assembled right here — the only site where the window's plain
    // arrays and the reader's record types meet.
    SessionFile::Data data;
    data.activePath = active;
    data.stateVersion = SessionFile::kStateVersion;
    // THE PAIR: bytes stamped with this version and the file's own `stateVersion` key.
    // The app NEVER lets QMainWindow pick the number (the default form stamps whatever
    // Qt wants, and then the reader cannot tell a stale stream from a fresh one) and
    // NEVER guesses it on the way back — measured at this opening: `saveState()` with no
    // argument stamps version 0, and `restoreState(bytes, -1)` answering FALSE means
    // NOTHING, because -1 is a sentinel the app does not control.
    data.dockState = saveState(SessionFile::kStateVersion);
    for (int i = 0; i < rows; ++i) {
        SessionFile::Tab t;
        t.path = paths.at(i);
        t.line = lines.at(i);
        t.col = cols.at(i);
        t.firstVisible = firstVisible.at(i);
        data.tabs.append(t);
    }

    SessionFile::Report wrep;
    const bool ok = SessionFile::write(projectRoot_, sessionMaxTabs_, data, &wrep);
    sessionWrite_.status = sessionStatusWord(wrep.status);
    sessionWrite_.refusal = wrep.refusal;
    sessionWrite_.reasons = wrep.reasons; // THE WHY HALF AGAIN — and this line was
    // MISSING, which `u2Z`'s note pin caught as a SECOND PRODUCT DEFECT of this machine
    // (the read mirror had the same hole, five statements up): the sentence builder
    // prints `ОТКАЗ ЗАПИСИ (session-write-failed): <reasons>`, and an unfilled mirror
    // made every write refusal name the KIND and hide WHICH step died — mkpath, open or
    // commit are three different actions for a person to react to, and the reader's own
    // `каталог … не создан` note never reached the line at all. A field the mirror does
    // not carry is a field that does not exist to the user, so the fix is the mirror, not
    // the pin (and the vacuous presence pin that had been standing here got repaired too,
    // with its story at `u2Z`).
    sessionWrite_.written = wrep.tabs;
    sessionWrite_.capSkipped = wrep.capSkipped;
    sessionWrite_.notes = wrep.notes;
    // THE WRITE'S FACE NEVER POSTS TO THE STATUS BAR ON ITS OWN. Its channels are the
    // project line (`projectLineText`) and the read doors; at a window close the window
    // is dying and a message there is a face nobody reads (car I3's status-bar-steal
    // lesson, spent on the outline, re-spent by U2-3 for the settings read, re-spent
    // here).
    return ok;
}

QString IdeWindow::sessionReadStatus() const
{
    return sessionRead_.status; // the WORD came from the reader's enum at the attach
}

QString IdeWindow::sessionReadFace() const
{
    return sessionRead_.refusal;
}

QString IdeWindow::sessionWriteStatus() const
{
    return sessionWrite_.status;
}

QString IdeWindow::sessionWriteFace() const
{
    return sessionWrite_.refusal;
}

QString IdeWindow::sessionSwitchFace() const
{
    return sessionSwitchFace_;
}

int IdeWindow::sessionSwitchDirtyCount() const
{
    return sessionSwitchDirty_;
}

int IdeWindow::sessionTabsListed() const
{
    return sessionRead_.listed;
}

int IdeWindow::sessionTabsRestored() const
{
    return sessionTabsRestored_;
}

int IdeWindow::sessionTabsWritten() const
{
    return sessionWrite_.written;
}

int IdeWindow::sessionTabsSkipped() const
{
    return sessionRead_.tabSkipped;
}

QStringList IdeWindow::sessionSkippedPaths() const
{
    return sessionRead_.skippedPaths;
}

int IdeWindow::sessionCapSkippedRead() const
{
    return sessionRead_.capSkipped;
}

int IdeWindow::sessionCapSkippedWrite() const
{
    return sessionWrite_.capSkipped;
}

bool IdeWindow::sessionStateCarried() const
{
    return sessionRead_.stateCarried;
}

bool IdeWindow::sessionStateRestored() const
{
    return sessionRead_.stateRestored;
}

QString IdeWindow::sessionStateFace() const
{
    // COMPUTED from the two facts, never stored: a stored face plus live facts is the
    // two-sources defect car I5 paid for in the git chrome. The NAME itself comes from
    // the reader's own name pocket — this window never re-spells a `session-` name.
    if (!sessionRead_.stateCarried || sessionRead_.stateRestored)
        return {};
    return SessionFile::nameStateVersionFace();
}

QString IdeWindow::sessionSummary() const
{
    // THE ONE SENTENCE BUILDER for both halves — the git/save/settings/close law, and
    // deliberately in THIS class: the reader ships NAMES (its own vocabulary, one TU) and
    // the window ships the PHRASE, exactly as car I5 split the git face. A sentence
    // builder in the reader AND one here would be the two-sources defect that car I5 paid
    // for in the git chrome, so `SessionFile` has no summary door at all — its face is
    // `refusalNames()` and the name doors the window reads instead of re-spelling.
    QString text = QStringLiteral("сессия");
    const QString path = sessionFilePath();
    if (!path.isEmpty())
        text += QStringLiteral(" · %1").arg(path);
    if (sessionRead_.status == QLatin1String("absent")) {
        // THE COMMON CASE, spelled as a face and not as an alarm: a project that was
        // never opened has no session file, and that is the TRUTH, not a failure (the
        // settings table's face column, re-spent; and the reason no `session-absent`
        // name exists).
        text += QStringLiteral(" · файла нет (не ошибка)");
    } else if (sessionRead_.status == QLatin1String("applied")) {
        text += QStringLiteral(" · строк %1").arg(sessionRead_.listed);
        if (sessionRead_.capSkipped > 0)
            text += QStringLiteral(" · ещё %1 не восстановлено (крышка)").arg(sessionRead_.capSkipped);
        if (sessionRead_.tabSkipped > 0)
            text += QStringLiteral(" · не открыто %1 (%2)")
                        .arg(sessionRead_.tabSkipped)
                        .arg(SessionFile::nameTabSkippedFace()); // the NAME comes from
                                                                 // the reader's own
                                                                 // pocket — this TU never
                                                                 // re-spells a `session-`
                                                                 // literal
    } else if (sessionRead_.status == QLatin1String("refused")) {
        text += QStringLiteral(" · ОТКАЗ (%1)").arg(sessionRead_.refusal);
        if (!sessionRead_.reasons.isEmpty())
            text += QStringLiteral(": %1").arg(sessionRead_.reasons.join(QStringLiteral("; ")));
    }
    if (sessionWrite_.status == QLatin1String("written")) {
        text += QStringLiteral(" · записано %1").arg(sessionWrite_.written);
        if (sessionWrite_.capSkipped > 0)
            text += QStringLiteral(" · не записано %1 (крышка)").arg(sessionWrite_.capSkipped);
    } else if (sessionWrite_.status == QLatin1String("write-refused")) {
        text += QStringLiteral(" · ОТКАЗ ЗАПИСИ (%1)").arg(sessionWrite_.refusal);
        if (!sessionWrite_.reasons.isEmpty())
            text += QStringLiteral(": %1").arg(sessionWrite_.reasons.join(QStringLiteral("; ")));
    }
    if (sessionTabsRestored_ > 0)
        text += QStringLiteral(" · восстановлено %1").arg(sessionTabsRestored_);
    if (sessionRead_.stateCarried) {
        // THE PANEL BLOCK, computed from the two facts, never from a stored sentence —
        // and the NAME comes from the reader, not re-spelled here.
        text += sessionRead_.stateRestored
                    ? QStringLiteral(" · панели: восстановлены")
                    : QStringLiteral(" · панели: ОТКАЗ (%1)").arg(sessionStateFace());
    }
    for (const QString& n : sessionRead_.notes)
        text += QStringLiteral(" · %1").arg(n);
    for (const QString& n : sessionWrite_.notes)
        text += QStringLiteral(" · %1").arg(n);
    if (!sessionSwitchFace_.isEmpty()) {
        text += QStringLiteral(" · ОТКАЗ ПЕРЕКЛЮЧЕНИЯ (%1): несохранённых вкладок %2")
                    .arg(sessionSwitchFace_)
                    .arg(sessionSwitchDirty_);
    }
    return text;
}

QString IdeWindow::projectLineText() const
{
    QString text = QStringLiteral("\u041f\u0440\u043e\u0435\u043a\u0442: %1").arg(projectRoot_);
    // The session half joins the line ONLY when it has something to say: a normal
    // project-open with an absent file (the common case) keeps the line exactly what car
    // I0 pinned, and a refusal or a counted skip rides in front of the human instead of
    // hiding in a door no one reads.
    if (!sessionReadFace().isEmpty() || !sessionWriteFace().isEmpty()
        || !sessionStateFace().isEmpty() || sessionRead_.tabSkipped > 0
        || sessionRead_.capSkipped > 0 || sessionWrite_.capSkipped > 0) {
        text += QStringLiteral(" · ") + sessionSummary();
    }
    return text;
}

QStringList IdeWindow::sessionRefusalNames()
{
    return SessionFile::refusalNames(); // the seven `session-` names; `switch-dirty` is
                                        // the window's OWN prefix, pinned apart
}

QString IdeWindow::tabPathAt(int index) const
{
    if (!tabs_ || index < 0 || index >= tabs_->count())
        return {};
    return tabs_->tabBar()->tabData(index).toString(); // the strip is MOVABLE and
                                                       // `moveTab` carries `tabData`
                                                       // with `tabText` (machine U2-2's
                                                       // probe fact): the user's tab
                                                       // ORDER is session shape
}

void IdeWindow::registerSettingsCommands()
{
    const auto reg = [this](const QString& id, const QString& label,
                            const QString& shortcutText, std::function<void()> fn) {
        commands_.append(Command{ id, label, shortcutText, std::move(fn) });
    };
    reg(QStringLiteral("settings-reload"),
        QStringLiteral("Перечитать настройки (файл приложения, проект, --settings)"),
        QString(), [this] {
            // THE EXPLICIT ACT is the ONE moment settings chrome may post to the
            // shared status bar: the user just asked, and the openFile-refusal
            // posture says an explicit ask answers in that bar. The PROJECT-OPEN
            // read never posts — the summary DOOR is its face (the ambient-chrome
            // rule car I3 froze for the outline, riding the settings chain too).
            reloadSettings();
            statusBar()->showMessage(settingsSummaryText_);
        });
}

} // namespace qmn::app
