#pragma once

// qmn-ide-demo main window (GATE 4 cars I0+I2, PLAN): the IDE skeleton —
// a project folder (QFileSystemModel tree dock), a tab row (ONE tab
// per path: a re-open FOCUSES, never duplicates), the Find-in-Files
// panel over the qmn::search engine (car I1), quick open (Ctrl+P, the
// file pool rides the engine's LIST face — LEDGER catch #2) and the
// command palette (Ctrl+Shift+P) over the window's own registry (car
// I2), and the status-bar truth channel the tours/tests read. The
// window compiles into a static lib (qmn_ide_app) so tst_ide drives the
// EXACT doors the UI slots call, offscreen, without exec()ing anything
// (the qmn_demo_app precedent).
//
// What I0 deliberately does NOT carry (PLAN's I0 shape): no settings
// dialog (the 15-knob template is a promotion candidate the moment a
// second user needs it — never mid-car surgery), no DAP door (the
// debug panels are I3/I4 material; the --lsp door rides the demo's
// shape UNCHANGED from day one), no terminal (owner decision: OUT).
//
// The layering law rides: this header knows the glue shelf and
// qmn::search ONLY through forward-decls behind unique_ptr members
// (AGENTS: an app header carries no glue type beyond the fwd-decls),
// so tst_ide links the static lib without ever including a
// glue/search header itself.

#include <QDockWidget> // car I3: the outline dock (a real widget member)
#include <QColor>     // car I5: the tree's status ink is a TABLE (the door reads
                      // it, the delegate paints with it — no paint-time guess)
#include <QElapsedTimer> // car I4: the run's own clock (a value member — the
                         // elapsed face is a door, and wall-clock NEVER rides
                         // a test pin)
#include <QJsonValue> // car I3: the raw feature-door items ride app-local
                      // vectors (a plain QtCore type; NO protocol/lsp type
                      // crosses this header — the I0 fwd-decl law rides)
#include <QMainWindow>
#include <QHash>    // car I5: the per-path base face table (path -> the no-base
                    // NAME) — the app's own truth, read by a door
#include <QPair>
#include <QStringList>
#include <QVector>

#include <functional>
#include <memory>

#include "EditorSettings.hpp" // the app-namespace CodeEditor alias (the
                               // MainWindow.hpp pattern: EditorSettings
                               // owns the `using qmn::view::CodeEditor`)

class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QTabWidget;
class QTimer;
class QTreeWidget;
class QTreeView;
class QDockWidget;
class QFileSystemModel;
class QProcess; // car I4: the task runner (a raw Qt-PARENTED pointer — the
                // window owns the child, and the dtor/closeEvent kill it by
                // hand BEFORE the widgets go away; no QProcess type ever
                // crosses a public door)

namespace qmn::glue {
class LspHub;         // the --lsp door (the demo's shape, unchanged)
class ProjectSession; // the ALWAYS-on document session (G2 precedent)
} // namespace qmn::glue

namespace qmn::search {
class SearchSession;
struct FileMatch;
} // namespace qmn::search

namespace qmn::app {

class GitFace; // car I5: the read-only git face (a unique_ptr member — the
               // header never sees QProcess, a git type or a diff type; the
               // window's own doors below are tst_ide's whole channel, the
               // I0 fwd-decl law riding a fourth time)

class SettingsChain; // GATE 5 car U2-3: the SETTINGS CHAIN reader (a value member;
                     // the header never sees a QJsonObject or the chain's records —
                     // the read doors below are tst_ide's whole channel, the I0
                     // fwd-decl law riding a sixth time)

class RenameMap; // car I6 J2: the rename pairing (same law — the header shows no
                 // qmn::diff type; the pairing is app policy in its own TU, and
                 // this window owns the caps and the three moments it runs)

class IdeWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit IdeWindow(QWidget* parent = nullptr);
    ~IdeWindow() override; // out of line: the unique_ptr members need the
                           // complete types at THIS point

    // The project door: the tree root, the session's workspace root and
    // the .qmn/lsp.json fold all land here (the demo set the root at the
    // first openPath; the IDE knows the root EARLIER — it IS a door).
    //
    // GATE 5 car U2 machine U2-4 FLIPS THE SECOND HALF OF THIS CONTRACT, and the
    // correction rides at the site (owner's answers 1-B and 3-B of 2026-12-03): a
    // second openProject replaces the tree AND retargets the tab strip — the strip
    // ends up holding EXACTLY the new project's session list. The leaving project's
    // tabs are CLOSED, after its own `.qmn/session.json` is written from them, and the
    // new project's list is read and restored. Car I0's pinned "open tabs stay" face
    // therefore becomes a named PAIR in `tst_ide` (the pair, never a silent edit of the
    // old pin), and the law that makes closing safe is the owner's Ф1 answer: the
    // switch REFUSES by NAME (`switch-dirty`, with the count) while any tab in its
    // closing set is DIRTY — closing a dirty tab without an ask is exactly what
    // machine U2-2's guard refuses, and v1 has no modal asker, so the REFUSAL is the
    // ask. A refused switch mutates NOTHING: no write, no close, no tree.
    //
    // The bool is the refusal channel (the door used to be `void`). It is an APP door on
    // an app class — NOT the frozen view surface — so it needs no LEDGER entry. A
    // session-file WRITE refusal does not make the switch impossible and never flips
    // this bool: a side effect that cannot land is a face, not a reason to strand a
    // person on the wrong project.
    bool openProject(const QString& dirPath);
    QString projectRoot() const { return projectRoot_; }

    // The tab door. False + a non-modal status-bar message on a failed
    // read (the demo's drivability law — no blocking dialogs here).
    // A path that is ALREADY a tab just FOCUSES it (the one-tab-per-path
    // law — car D's multi-view story is a later face; I0 pins the
    // focus-face, not a second registration).
    bool openFile(const QString& path);

    // The --lsp door: the demo's shape byte-for-byte (create/destroy the
    // hub, attach/detach through the session, sweep the view popups on
    // the way out). OFF by DEFAULT is load-bearing: tst_ide drives this
    // window offscreen and must never spawn a real server.
    void setLspEnabled(bool enabled);
    bool lspEnabled() const { return hub_ != nullptr; }

    // The editor-tab reads (tst_ide's driving surface, the demo's).
    int editorCount() const;
    CodeEditor* editorAt(int index) const;
    CodeEditor* currentEditor() const;
    // car U2-2: the close door REFUSES a DIRTY tab (answer 1 of this machine:
    // nothing throws away a user's edits silently). True = the tab is gone,
    // false = refused, and closeFace() names the face ("close-dirty").
    bool closeTabAt(int index); // the session drop + deleteLater (demo law)

    // ---- GATE 5 car U2 machine U2-2: THE SAVE FACE (LEDGER catch #6's answer) ----
    // THE ONE SAVE DOOR — Ctrl+S, the palette row and every caller share THIS door;
    // the contract the owner's six answers fix (PLAN's U2-2 block, written before the
    // code): an explicit user act only, NEVER autosave and NEVER at another trigger
    // (a task run never saves a buffer — car I4's law rides). Outcomes and refusals
    // are NAMES, readable as data: `save-written`, `save-created` (the file was gone
    // — answer 2 takes the CREATE, because a refusal would strand the edits with no
    // save-as door in v1), `save-unchanged` (a CLEAN document writes NOTHING — answer
    // 3: no mtime churn, no silent clobber of an external disk edit), and the refusals
    // `save-no-tab`, `save-readonly` (the app refuses to write AROUND its own M19
    // read-only lock rather than invent a bypass), and the FIVE STAGE+KIND names the
    // QSaveFile measurement earned (PLAN's U2-2 record carries the probe witnesses) —
    // the STAGE says WHERE the write died and Qt's OWN kind says which error answered:
    // OPEN side `save-open-failed` (OpenError: the directory the temp file needs is
    // gone or unusable) and `save-target-unwritable` (WriteError: Qt checks the
    // EXISTING file first — a read-only file, or a DIRECTORY standing at the path; the
    // opening guessed that one was a rename-side face and the probe says it answers at
    // OPEN); COMMIT side `save-rename-failed` (RenameError: the final atomic rename
    // lost), `save-write-failed` (WriteError AT COMMIT: the temp's bytes were flushed
    // and the landing failed) and `save-commit-failed` (any other kind, including the
    // measured UnspecifiedError "Unknown error" a mid-window `chmod` produces) — the
    // WHICH-kind truth, car I5's vocabulary law. SKIP HONESTY, recorded at the site:
    // the FOUR of these the door can actually reach each have their own `tst_ide` leg;
    // `save-rename-failed` and `save-commit-failed` are pinned at the LAYER by a
    // forced-race probe and are NOT reachable through the door — ONE synchronous
    // QSaveFile call cannot lose a race against itself, so pinning those two through
    // the door would build a fixture and call it a face. NO `save-permission` (no path this app walks
    // hands that kind to QSaveFile, and a name no code produces is the class of name
    // this car refuses — Qt's own "Permission denied" sentence still rides the
    // evidence half, so the truth is not lost), NO `save-dir-missing` (the opening's
    // name claimed a verdict ABOUT the directory the app does not have), NO
    // `save-outside-project` (the app has no project boundary at its OPEN door, so the
    // name would invent a rule) and NO disk-conflict name (answer 4: no stat at load,
    // no mtime compare — such a compare LIES and a refusal with no escape is a trap).
    // The write is ATOMIC (QSaveFile: a temp in the target's own dir + one rename),
    // because half-written bytes in the user's file are damage, not a face. The save
    // NEVER rides LspHub::saveDocument (answer 6: that door's willSaveWaitUntil reply
    // EDITS the document, asynchronously, possibly after our bytes are on disk — a
    // server edit nobody asked for, car I3's refused class).
    bool saveActiveFile();
    // The bare NAME of the last outcome/refusal ("" = never asked). Pinned as DATA
    // exactly the way car I5 pinned the revert's missing chord — a face a test can
    // NAME, not a sentence it has to parse.
    QString saveFace() const { return saveFace_; }
    // THE SENTENCE, built in exactly ONE place from the stored name + detail (the
    // git-summary one-builder law: the status bar, the palette printout and the pins
    // all read THIS, never a second sentence factory).
    QString saveSummary() const;
    // THE NAMED DESTRUCTIVE ESCAPE (answer 1): closes the tab DISCARDING its unsaved
    // edits, and names the act ("close-discarded"). Palette row ONLY — NO chord, car
    // I5's law for a destructive act: a door + a palette row, never a mistype away.
    bool closeTabWithoutSaving(int index);
    // THE DIRTY READS: per tab and counted (the counted-face law — a refused window
    // close names HOW MANY, never just "some"). `tabLabelAt` is the tab's visible
    // label: `● name` while dirty, `name` when clean (answer 5, pinned as data).
    bool tabDirtyAt(int index) const;
    QString tabLabelAt(int index) const;
    int dirtyTabCount() const;
    QString closeFace() const { return closeFace_; } // "" / "close-dirty" / "close-discarded"
    int closeBlockedCount() const { return closeDirtyCount_; } // what a refused close named
    // The close face's SENTENCE — the same one builder the status bar posts (no
    // second sentence factory, the git chrome law again).
    QString closeSummary() const;

    // ---- GATE 5 car U2 machine U2-3: THE SETTINGS CHAIN ------------------------
    // FOUR LAYERS, the precedence table the car opening froze as DATA (PLAN's Car U2
    // answer 4, re-stated in this machine's opening record): the VIEW's own defaults
    // (never absent, the floor, not a file — the template starts from a
    // default-constructed `EditorSettings`, which the demo's tripwire pins to a fresh
    // editor's live options()/theme()), then ONE app file
    // `$XDG_CONFIG_HOME/qmn-ide-demo/settings.json` (or `$HOME/.config/…` when
    // `XDG_CONFIG_HOME` is unset — the path is hand-built because
    // `QStandardPaths` would answer a DIFFERENT location than the one approved), then
    // the project's `.qmn/settings.json`, then an explicit `--settings <file>`. The
    // reader lives in `src/app/SettingsChain.{hpp,cpp}` and its laws — whole-file
    // refusal, unknown-key refusal (a DELIBERATE divergence from tasks.json, which
    // ignores unknown keys), field-by-field merge, five `settings-` refusal names, no
    // duplicate-key face, no `toX()` coercion, ranges owned by the VIEW — are recorded
    // there and in PLAN's U2-3 block.
    //
    // THE TRIGGERS, the owner's answer 4 as code: the project-open door (and a project
    // switch, which IS that door) PLUS ONE explicit re-read door raised by the palette.
    // NEVER a watcher, NEVER a timer, NEVER on a keystroke — car I5's no-watcher stance
    // and this car's no-timer stance for the session file, both CARRIED BY NAME here.
    // And the chain NEVER WRITES a settings file: the never-write law car U0 froze for
    // `.clangd` rides here, pinned as an absence (the scratch tree stays byte-unchanged
    // after every settings ask).
    //
    // THE APPLY LAW: a read chain becomes the window's TEMPLATE — `applySettings`
    // rides for every tab opened from now on AND for every editor already open (the
    // gate opening's law), through the EXISTING apply/collect pair — ZERO new view
    // API. The OUTPUT PANE is deliberately NOT one of those editors: it is app chrome
    // under its own M19 lock owned by the runner, not a user tab, so a template that
    // `readOnly: true` would otherwise make the pane's lock un-liftable and a `false`
    // one would unlock a running task's output. The pane keeps its own posture; the
    // pin says so out loud rather than leaving it to inference.
    void setExplicitSettingsFile(const QString& path); // the CLI's --settings layer
    QString explicitSettingsFile() const;
    // THE ONE READ: all three file layers, in precedence order, merged field by field
    // onto the view-default floor, then applied. True = the chain ran and the ASK was
    // possible; false = the ASK was impossible (an explicit `--settings` file that is
    // missing or unreadable) — a REFUSED discovered layer does not make the ask
    // impossible, it runs on the layers below (the table's own column).
    bool reloadSettings();
    // THE LAYERS AS DATA (a test NAMES a layer and a status; it never parses prose to
    // find out what happened — the save/close-face law, spent on the settings chain).
    // Indices are the precedence order: 0 = app file, 1 = project, 2 = explicit.
    enum class SettingsLayer { App, Project, Explicit };
    // `Refused` carries the NAME in settingsLayerRefusalAt(); `Absent` and `Skipped`
    // carry no refusal at all, because for the two discovered layers ABSENCE IS NOT AN
    // ERROR (the table's face column) and the explicit layer nobody asked for is not an
    // event either. The values mirror the reader's own enum; the .cpp maps reader
    // enum -> window enum through SWITCHES that write out every reader enumerator
    // (a new reader value fails to compile there — the drift guard; the opening
    // draft said "static_assert", which cannot span two different scoped enums —
    // corrected at the site, the live-record way).
    enum class SettingsStatus { Applied, Absent, Skipped, Refused };
    int settingsLayerCount() const;
    SettingsLayer settingsLayerAt(int index) const;
    SettingsStatus settingsStatusAt(int index) const;
    QString settingsLayerPathAt(int index) const; // the path the layer ACTUALLY read
    int settingsFieldCountAt(int index) const;    // fields that layer CONTRIBUTED
    QString settingsLayerRefusalAt(int index) const;   // "" unless Refused
    QString settingsLayerReasonAt(int index, int reasonIndex) const; // the per-key/field
    int settingsLayerReasonCountAt(int index) const;   // counted AND shown
    // THE SENTENCE, one builder (the git/save/close-summary law). `gitSummary()` is the
    // model for its CHANNEL too: a read door the CLI prints and the test names, not a
    // second opinion inside the caret/selection status label — that label is the caret's
    // face, and neither the git chrome nor the settings chrome belongs in it.
    QString settingsSummary() const;
    // How many layers REFUSED (the CLI's "print the refusal into the run's
    // summary" reading needs a COUNT, not a substring of prose — answer 5).
    int settingsRefusalCount() const;
    // The TEMPLATE the window applies to every tab it opens and to every already-open
    // editor at a re-read (readable so a pin can name WHAT landed, not infer it).
    QString settingsTemplateSummary() const; // one line, the template's own face

    // ---- GATE 5 car U2 machine U2-4: THE SESSION DOORS --------------------------------
    // The project's tab memory: `<project root>/.qmn/session.json`, read at the project
    // door and written at the project door and at an ACCEPTED window close — NEVER on a
    // timer (the car opening's named non-constant, `kSessionWriteDebounceMs`, still does
    // not exist) and NEVER by a watcher (car I5's no-watcher stance, re-spent by U2-3
    // for settings and by U2-4 here). The reader/writer itself lives in `SessionFile`
    // (the `GitFace`/`SettingsChain` precedent: QtCore-only, knows no widget); these
    // doors are the window's own report of the LAST read and the LAST write, so a pin
    // NAMES a status and a refusal instead of parsing prose (the save/close/settings
    // law, re-spent), and the test drives everything through them.
    //
    // THE ONE CONSTANT A TEST CAN NAME (car I4's cap law, and the owner's answer 5 of
    // 2026-12-03: the cap bites on BOTH sides, each counted). 16 was picked from the
    // POST-CACHE curve at U2-1's close — 9.3–9.6 ms per cpp tab through this window's
    // own `openFile` door, one grammar compile amortized across the tabs — NOT from the
    // no-grammar path (0.3 ms/tab, measured at this opening and never quotable as the
    // cpp figure).
    static constexpr int kSessionMaxTabs = 16;
    int sessionMaxTabs() const { return sessionMaxTabs_; }
    void setSessionMaxTabsForTest(int maxTabs); // the cap-pinning door, the shape
    // `setGitCapsForTest` set: a small number makes a cap FIRE in one slot while
    // every other slot runs the shipped constant. NOT a feature.

    // The app's OWN file for the current project ("" with no project root — "we do not
    // know where to look", which is NOT a refusal and gets no name).
    QString sessionFilePath() const;
    // THE WRITE DOOR. The project door and the accepted window close both run through
    // it; it is public because the test must be able to ask for the write without
    // killing the window (the same reason `refreshGit()` and `reloadSettings()` are
    // public doors). It has NO palette row and NO chord: a session save is not a user
    // act, and the record carries that as a named absence.
    bool writeSessionFile();
    // The two reports as DATA. Status words: "absent" (the file is not there — NOT an
    // error), "applied" (read and trusted), "refused", "written", "write-refused".
    QString sessionReadStatus() const;
    QString sessionReadFace() const;      // the bare NAME, "" when nothing refused
    QString sessionWriteStatus() const;
    QString sessionWriteFace() const;
    // The switch half — the owner's Ф1 answer. "" = no switch refusal.
    QString sessionSwitchFace() const;    // "switch-dirty"
    int sessionSwitchDirtyCount() const;
    // The counts, each its own door (counted-and-shown law): rows the file carried,
    // tabs the restore actually opened, rows it could NOT open (`session-tab-skipped`,
    // whose paths are listable), and the cap's excess on each side of the door.
    int sessionTabsListed() const;
    int sessionTabsRestored() const;
    int sessionTabsWritten() const;
    int sessionTabsSkipped() const;
    QStringList sessionSkippedPaths() const;
    int sessionCapSkippedRead() const;
    int sessionCapSkippedWrite() const;
    // The dock block. `sessionStateCarried()` = the file had a block at all;
    // `sessionStateRestored()` = QMainWindow's own restoreState said YES. A carried
    // block that said NO wears `session-state-version` — computed HERE, from those two
    // facts, so there is no second source of the face (car I5's two-sources fare).
    bool sessionStateCarried() const;
    bool sessionStateRestored() const;
    QString sessionStateFace() const;
    // THE SENTENCE, one builder over both halves (the git/save/settings-summary law).
    QString sessionSummary() const;
    // The session vocabulary as a door (the vocabulary-as-data law): the seven
    // `session-` names this machine ships. The switch name `switch-dirty` is the
    // window's OWN prefix on purpose (car I6's `rename-`-vs-I5 split is the precedent)
    // and is pinned separately.
    static QStringList sessionRefusalNames();
    // A tab's path, in the strip's order (the strip is MOVABLE and `QTabBar::moveTab`
    // carries `tabData` with `tabText` — machine U2-2's probe fact, and the reason tab
    // ORDER is session shape and not noise). Out of range: "".
    QString tabPathAt(int index) const;

    // The Find-in-Files doors (the panel IS the driver; the tst calls
    // these same doors). An empty project root is an honest refusal in
    // the summary, never a silent zero.
    void runSearch(const QString& text, bool caseSensitive = false,
                   bool wholeWord = false, bool isRegex = false);
    void cancelSearch();
    bool searchRunning() const;
    // Flattened result rows (file-major, one row per MATCHED LINE):
    int searchResultRowCount() const;
    // The row model tst_ide pins (index-aligned with the tree leaves and
    // activateSearchResult): the row's file (engine-absolute path) and
    // the 0-based engine line the caret reveal rides. Out-of-range row:
    // empty file / -1 line.
    QString searchResultFileAt(int row) const;
    int searchResultLineAt(int row) const;
    // The row's OWN text, producer-governed (car I4: the panel's third
    // producer rides the same currency and the same flattening): the
    // engine's PREVIEW under "search", the line's preview under
    // "references", the compiler's MESSAGE (code + text) under "problems".
    // Out-of-range row: empty. The search records stay untouched — this
    // reads the LineMatch's own text field, no new field anywhere.
    QString searchResultTextAt(int row) const;
    // Opens (or focuses) the row's file and moves the caret+selection to
    // the line's FIRST span (reveal through public view doors:
    // setSelection). False on a failed open (the file vanished mid-walk).
    bool activateSearchResult(int row);
    // The last finished()/refusal summary, Russian UX (the status bar
    // shows the SAME string — tst reads this door, the user reads the
    // bar; one truth, two faces).
    QString searchSummary() const { return searchSummary_; }

    // ---- car I2: quick open (Ctrl+P) + command palette (Ctrl+Shift+P) ----
    // The overlay doors are the driving surface: tst_ide drives the SAME
    // doors the chords and the popups call (the no-exec law rides — the
    // popups are plain child widgets, never modal dialogs).
    void showQuickOpen();
    void showCommandPalette();
    void closeOverlay();
    bool quickOpenVisible() const;
    bool commandPaletteVisible() const;

    // Quick-open ranking (the FROZEN law, PLAN): needle empty → the
    // pool's WALK order; else fuzzy score DESC, ties by the displayed
    // (project-relative) path CODEPOINT ASC — a total order, never a
    // vibe. Capped at kQuickOpenMaxRows rows; truncation SHOWS in the
    // summary (the skip-honesty law). The pool rides the search engine's
    // LIST face (startList — LEDGER catch #2), rebuilt at every
    // openProject; a still-filling pool is a VISIBLE face, never hidden.
    static constexpr int kQuickOpenMaxRows = 50;
    void typeQuickOpenQuery(const QString& text); // re-ranks (the door
                                                  // behind the popup's
                                                  // textChanged)
    int quickOpenRowCount() const;
    QString quickOpenPathAt(int row) const; // the ABSOLUTE path (rows
                                            // DISPLAY project-relative)
    bool activateQuickOpen(int row); // openFile + close the popup ON
                                     // SUCCESS; a false keeps the popup
                                     // open (the openFile truth rides
                                     // the status bar)
    QString quickOpenSummary() const;

    // GATE 7 car S — the quick-open box's SECOND pool: a query starting
    // with '@' searches the FOCUSED tab's LSP server for workspace symbols
    // (VS Code's prefix; NO new chord — the popup's own text, the frozen
    // view table never sees it). The laws ride the file pool's: a refusal
    // LOUD (the outline's wordings, one vocabulary for one truth), the row
    // cap NAMED with the excess COUNTED AND SHOWN, a SUPERSEDED answer
    // never paints (generation counter — the outline's law), the server's
    // OWN ranking is kept (local re-rank would fight it, v1), and
    // activation spends openFile + the I1 public setSelection door + the
    // view's own reveal — ZERO new view API. The wire position is decoded
    // at ACTIVATION against the TARGET document's CURRENT text (the file
    // may have been closed at ANSWER time — the mirror in hand then is
    // the text the decode is honest about).
    static constexpr int kQuickOpenSymbolMaxRows = 50;
    bool quickOpenSymbolMode() const;    // the CURRENT rank is the '@' face
    bool quickOpenSymbolBusy() const;    // an ask is IN FLIGHT (the test's
                                         // wait face — never a magic sleep)
    int quickOpenSymbolRowCount() const;
    QString quickOpenSymbolLabelAt(int row) const; // what the row SHOWS
    QString quickOpenSymbolPathAt(int row) const;  // the ABSOLUTE path

    // The window's OWN command registry (the palette's backend — the
    // built-ins land in the ctor). Rows are the FILTERED view: fuzzy
    // over labels, score DESC, ties by REGISTRY ORDER (the tie law).
    void typePaletteQuery(const QString& text); // the popup channel's
                                                // door twin
    // car I4's picker twin (the popup's own textChanged channel — the door and
    // the keystroke share the slot):
    void typeTaskPickerQuery(const QString& text);
    int commandRowCount() const;
    QString commandLabelAt(int row) const; // out-of-range: empty
    // car I5: the registry's DISPLAY hint as data (the I2 door set widened by
    // ONE read door — app-side, no view surface). Pinning it is what makes
    // "the revert has NO chord" a FACT a test can assert instead of a comment:
    // an empty string IS the absence. "" also means "this row never had a
    // chord", which is exactly the claim the I5 slot makes.
    QString commandShortcutAt(int row) const; // out-of-range: empty
    bool runPaletteCommand(int row);       // close-then-run; false =
                                           // the row never ran

    // The file-pool truth (tst waits on the walk; the popup reads the
    // SAME state the user sees).
    int projectFileCount() const;
    bool projectFilesWalking() const;

    // ---- car I3: LSP depth — jumps, references, rename, code actions,
    //      formatting, and the outline dock ---------------------------------
    // All SIX features ride the ten EXISTING feature doors (raw-Reply
    // FeatureHandler callbacks, C++-only by design) and the EXISTING
    // apply* applier doors — zero new glue surface (PLAN's opening
    // record). The programmatic doors below are the DRIVING SURFACE:
    // chords and palette commands are their twins, and tst_ide pins
    // them END-TO-END through a fakeserver spawn — the owner-granted
    // fakeserver-class law (2026-11-28): a CI-built deterministic far
    // side, $<TARGET_FILE:fakeserver>, the dapfake class tst_demo's
    // --dap slot already rides. The clangd/PATH law STANDS: no slot
    // without an explicit spec pin opens a claimed language.
    //
    // THE TEST ARM DOOR: install a pinned SERVER SPEC and arm the hub
    // over it. setLspEnabled alone cannot drive this window's feature
    // faces offscreen (the built-in spec claims PATH clangd, which
    // tst_ide never spawns) — an explicit program path is the legal
    // dapfake-class shape. Callers who want the built-in matrix still
    // use setLspEnabled.
    // THE SPEC NAME IS LOAD-BEARING: it picks the hub's spec slot. Passing
    // a BUILT-IN's name (clangd) REPLACES that claim whole — the only
    // deterministic way to arm a specific program over c/cpp, since the
    // built-in clangd spec already claims them and PATH clangd is never a
    // guarantee (never spawned here). A NEW name ADDS a spec, and a new
    // name's languages only reach documents no other spec claims.
    void armLspServer(const QString& specName, const QString& program,
                      const QStringList& args, const QStringList& languages);

    // Every request door's bool: was the request SENT (gate passed).
    // Refusals fire the handler SYNCHRONOUSLY (featureGate's local
    // route), so after a false the truth is ALREADY in the matching
    // summary face — the same synchronous-refusal law the search engine
    // froze at its door. Async answers ride the summary/row faces.

    // Definition jump (F12): Location[]/LocationLink[]/single decoded;
    // the FIRST answer is the target; open-or-focus rides the one-tab
    // law; the reveal SELECTS the target token with the CARET at its
    // START (the jump's reveal face — the panel's caret-at-END face
    // belongs to the panel; both pinnable through setSelection, PLAN).
    bool jumpToDefinition();
    QString jumpSummary() const;

    // References (Shift+F12) land in the SAME results panel — its second
    // producer (the row currency is the engine's own FileMatch; the
    // panel's read/activate doors are UNTOUCHED — I1's flattening paid).
    // includeDeclaration is TRUE in v1 always (the panel's law: the
    // declaration is a reference too). Rows ride the SERVER's answer
    // order, grouped per file in FIRST-APPEARANCE order (the walk-order
    // honesty the panel already pins for search).
    bool findReferences();
    // The panel's producer truth: "" (empty/idle), "search", "references".
    QString resultsProducer() const { return resultsProducer_; }

    // Rename (F2): the overlay prefills the selection word, else the
    // word at the caret (the app's own math over CodeDocument::lineText
    // — no new view door). commitRename is the Enter twin: requestRename
    // then applyReplyEdit (ONE undo group per document, the applier's
    // frozen law). A NULL answer is the server's own "cannot rename"
    // face; refusals and applier verdicts ride renameSummary VERBATIM.
    // Success CLOSES the overlay; a false-answer/failure keeps it open
    // (the quick-open failure face's sibling: the next name may yet be
    // the truth).
    bool openRenameOverlay(); // false + truth when no live document/hub
    bool renameOverlayVisible() const;
    QString renamePrefill() const; // the prefill face (the app's own
                                   // word/selection math, pinned not vibes)
    void commitRename(const QString& newName);
    QString renameSummary() const;

    // Code actions (Ctrl+.): the hub sends the zero-width range AT the
    // caret plus this document's CURRENT diagnostics in context (the
    // door's frozen shape). Rows are the answer's order, labels the
    // items' titles; run applies via applyCodeAction (its edit, or the
    // WorkspaceEdit hidden in command.arguments[0]). A row that is
    // PURELY a workspace command (no edit anywhere) is honest VISIBLE
    // and refuses through the applier's reasons — v1 never executes
    // arbitrary server commands (PLAN's v1 stance).
    bool showCodeActions();
    int codeActionRowCount() const;
    QString codeActionLabelAt(int row) const; // out-of-range: empty
    bool runCodeAction(int row);
    QString codeActionsSummary() const;

    // Whole-document formatting (Shift+Alt+F): requestFormatting →
    // applyReplyEdit. The summary carries the ApplyReport truth.
    bool formatDocument();
    QString formatSummary() const;

    // The outline dock (the tenth door's consumer): reads FLATTEN the
    // tree PREORDER; the dock's tree shows the nesting; row text is
    // "kind-label name · detail". Refresh triggers (the policy lives
    // HERE, in the outline — the door has NO hub auto-feed by design):
    // file opened, tab switched, a 600 ms document-change debounce
    // (an app-side timer over the current editor's edits), the dock's
    // own button, this manual door, and a palette command. A sloppy
    // server's FLAT answer is REBUILT from containerName (both wire
    // shapes decode — the flat transport leg is pinned far-side in
    // tst_lsp; the rebuild is pinned here). Refusals/errors CLEAR the
    // rows LOUD (the summary carries the machine reason verbatim) — a
    // stale tree never poses as current.
    void refreshOutline();
    bool outlineBusy() const { return outlineBusy_; }
    int outlineRowCount() const;
    // The nesting face (the flat-rebuild's proof): the row's ADOPTER row,
    // -1 for a root, -2 when the row is out of range.
    int outlineParentAt(int row) const;
    QString outlineTextAt(int row) const; // out-of-range: empty
    bool outlineActivate(int row); // reveal like the definition jump's
                                   // face; false = out-of-range or no
                                   // live document
    QString outlineSummary() const;

    // ---- car I4: tasks (.qmn/tasks.json) + the problem matcher ----------
    // THE CONFIG DOOR IS THE FILE: openProject() reads <root>/.qmn/tasks.json
    // (the lsp.json fold's FILE-LAYOUT precedent — the shelf owns no task
    // door; app code reads its own file, PLAN's opening record). The v1
    // schema is declared here and is NOT VS Code's:
    //   {"tasks":[{"label","command","args"?,"cwd"?,"problemMatcher"?,
    //              "default"?}]}
    // ${WORKSPACE_ROOT} expands in command/args/cwd (the lsp.json spelling);
    // cwd defaults to the project root; problemMatcher defaults to "gcc"
    // ("none" names nothing); "default": true marks the Ctrl+Shift+B target
    // and MORE THAN ONE default is a loud config refusal, never a silent
    // first-wins. Declared deviations: no group/type/dependsOn/presentation/
    // env/runOptions, and a matcher is NAMED, never configured inline.
    // THE REFUSAL LAWS (frozen at the door): unknown KEYS are IGNORED
    // (forwards-compatible); an unknown MATCHER NAME is refused (a silent
    // gcc fallback would invent problems from a language it does not speak);
    // malformed JSON, a missing label/command, a non-list args, a duplicate
    // label = loud refusals naming the file and the index. A refused config
    // reads as NOTHING (never a half-registry).
    bool tasksConfigured() const { return !tasks_.isEmpty(); }
    QString taskConfigSummary() const { return taskConfigSummary_; } // "" = clean
    int taskCount() const { return tasks_.size(); }                 // config order
    QString taskLabelAt(int index) const;    // out-of-range: empty
    QString taskMatcherAt(int index) const;  // the matcher's NAME
    bool taskIsDefaultAt(int index) const;
    QString taskWorkingDirAt(int index) const; // the EXPANDED cwd
    // The config FILE as a tab (the dogfood face: the IDE opens the file whose
    // truth it just read). False + the openFile truth on the bar (no project,
    // or the file is not there — the app never CREATES a config file in v1).
    bool openTaskConfig();

    // THE RUNNER — QProcess in the app (the app layer is where a process
    // belongs) and NEVER a terminal (the owner's no-terminal decision made
    // concrete): one-shot, run-to-completion, NO stdin (a task that waits
    // for input hangs, and STOP is its answer — the law, not a discovery),
    // no shell, no PTY (`command` is EXECUTED, not run through `sh -c`).
    // stdout+stderr arrive MERGED IN ARRIVAL ORDER (QProcess's own
    // MergedChannels — the documented answer for cross-stream order).
    // NEVER auto-run: a run starts only on an explicit act (chord, picker
    // row, palette command, the CLI door). ONE run at a time — a second ask
    // is a loud refusal, never a queue. A run NEVER saves buffers. A task
    // DIES at a project switch and at window close (the honest face).
    // The bool doors: was the run STARTED; false + the truth ALREADY in
    // taskRunSummary() (the synchronous-refusal law the search engine and
    // I3's feature doors both froze).
    bool runTask(const QString& label); // EXACT label match
    bool runDefaultTask();              // the "default": true task
    bool stopTask();                    // terminate, then kill past the grace
    bool taskRunning() const { return taskRunning_; }
    // The exit face. Sentinels are NEGATIVE and distinct from any child code:
    static constexpr int kTaskExitPending = -1000;     // never ran, or running
    static constexpr int kTaskExitCrashed = -1001;     // signal death
    static constexpr int kTaskExitFailedToStart = -1002;
    int taskExitCode() const { return taskExitCode_; }
    QString taskRunLabel() const { return taskRunLabel_; }   // "" = never ran
    QString taskRunSummary() const { return taskRunSummary_; } // Russian truth,
                                                               // status-bar twin
    qint64 taskElapsedMs() const { return taskElapsedMs_; }  // -1 while running

    // THE OUTPUT PANE — the stub's dogfood bet, ON (PLAN's opening audit):
    // the read-only surface EXISTS and is the right shape. CodeEditor's
    // M19 readOnly lock refuses EVERY USER edit gesture (typing/IME,
    // paste/cut/drop, undo/redo, the Ctrl word-delete, find/replace ACTIONS,
    // Tab indent) while the programmatic setPlainText door is NOT locked —
    // so the log still lands — and copy() is NOT locked either: a locked
    // pane stays copyable, which is the whole point of a build log.
    // THE APPEND DOOR IS NOT TAKEN (the ledger stays empty at opening): the
    // pane is a whole-text REPLACE of the log TAIL on a paced flush, newest
    // kOutputMaxLines lines kept, and the hidden count is a VISIBLE face (the
    // truncation-shows law I2 froze). Whether the replace costs too much is
    // ANSWERED BY THE CLOSE RITUAL'S MEASUREMENT, not by taste — if it hurts,
    // the ledger entry goes in before any workaround.
    static constexpr int kOutputMaxLines = 2000; // newest kept; the rest is HIDDEN
    // THE TWO PROBLEM CAPS, pinned as FACES (the skip-honesty law I2 froze for
    // quick-open, riding the panel and the feed now): more rows than a human
    // reads is a panel that LIES about its own size, so the excess is COUNTED and
    // SHOWN (the panel summary's "\u0435\u0449\u0451 N \u043d\u0435 \u043f\u043e\u043a\u0430\u0437\u0430\u043d\u044b").
    // The DIAGNOSTICS feed is NOT capped by the row cap — the gutter truth stays
    // whole — and kProblemFeedMax only keeps a pathological 200 000-line log from
    // eating the decoration table; that cap's face is the run summary's
    // "(\u043c\u0430\u0442\u0447\u0435\u0440 \u043f\u0440\u043e\u043f\u0443\u0441\u0442\u0438\u043b N)".
    static constexpr int kProblemMaxRows = 500;
    static constexpr int kProblemFeedMax = 2000;
    QString taskOutput() const;                  // the pane's VISIBLE text
    int taskOutputHiddenLines() const { return taskHiddenLines_; }
    int taskOutputLineCount() const; // the pane's visible line count
    bool taskOutputVisible() const;
    // The pane's WIDGET (the driving-surface precedent this window already
    // sets with editorAt(): tst_ide pins the M19 lock half of the dogfood bet
    // — a user edit gesture refused, the pane still copyable — and the tail-
    // follow arithmetic, all through the real editor, no separate shadow face).
    CodeEditor* outputPane() const { return outputEditor_; }
    void showTaskOutput(bool visible = true);
    void clearTaskOutput(); // also DROPS the pane's problem rows? NO — the
                            // output and the problems are two truths: this
                            // clears the pane only (clearTaskProblems() is
                            // the other one)

    // The task picker (Ctrl+Shift+R) — the THIRD popup riding the I2 overlay
    // law whole (child-scoped Esc, close-then-run, a retrigger never wiping
    // the query, empty needle = registry order, fuzzy over LABELS with ties
    // by CONFIG order). qmn::fuzzy's third user (the I2 record's "two users"
    // note gets its addendum at this close).
    void showTaskPicker();
    bool taskPickerVisible() const;
    int taskPickerRowCount() const;
    QString taskPickerLabelAt(int row) const; // the config label
    QString taskPickerSummary() const;       // the popup's own truth face (the
                                             // quick-open summary's sibling: a
                                             // refusal LOUD, never a silent
                                             // zero-row list)
    bool activateTask(int row);               // close-then-run

    // THE PROBLEM MATCHER — the panel's THIRD producer (search I1,
    // references I3, problems I4) over the SAME qmn::search currency:
    // FileMatch/LineMatch/MatchSpan, records NOT widened (no severity and no
    // message field — the row's TEXT rides the line's own text field: a
    // preview for search and references, the compiler's MESSAGE for
    // problems; the meaning is producer-governed, see searchResultTextAt).
    // Two matchers + none: "gcc" (the gcc/clang family: `path:line:col:
    // error:|warning:|note:|fatal error: message`, the no-column shape, an
    // optional `[-Wflag]` code tail; the `In file included from` header line,
    // the caret line and `collect2: error: ld returned 1 exit status` are
    // NOISE and never become rows) and "msvc" (`path(line,col): error C#### :
    // message`). NEVER a shell glob, NEVER an invented file from a non-path
    // token. An ABSOLUTE path is honored; a RELATIVE one resolves against the
    // TASK's cwd. A path that does not exist is an honest row (a compiler may
    // name a deleted file) whose REVEAL refuses loudly — the row is the
    // answer, the reveal is a separate truth. Columns are 1-based on the
    // wire, 0-based here; a missing column makes the span one cell at 0; the
    // span is CLAMPED like every other panel feed. Severity maps to the
    // view's enum (error/fatal error → Error, warning → Warning, note →
    // Information) and reaches the gutter through the M5 door with source
    // "qmn-tasks" (the DapHub merge mechanism reused whole: the app merges
    // OVER what its tag does not own, and clearing restores exactly the
    // foreign rows).
    void clearTaskProblems();
    int problemCount() const;                  // the panel's row count ONLY
                                               // while the problems producer
                                               // owns the panel; -1 otherwise
    QString problemSeverityAt(int row) const;  // "error"/"warning"/
                                               // "information"/"hint"; "" for
                                               // another producer or a bad row
    bool problemFileExistsAt(int row) const;   // the phantom-row face
    int problemFeedCount() const;              // the run's whole problem count
                                               // (panel rows may be capped)

    // ---- car I5: the git gutter (the base, the marks, the tree's status) ----
    // DESIGN A (PLAN's I5 opening record): the APP reads git — three READ-ONLY
    // subprocess calls returning plain strings, no libgit2 — and the VIEW
    // computes and paints the marks from the BASE TEXT it is handed
    // (`CodeEditor::setBaseText`, the frozen-surface widening this car earned).
    // The window owns exactly THREE things and nothing else: which path gets
    // which base (with the loud NAME of every no-base face), the project tree's
    // status color, and the two app-side commands over the view's READ doors
    // (navigation, revert). NO new view door: navigation rides the I1
    // `setSelection` widening + the view's own `revealAt`, and the revert rides
    // the ALREADY-PUBLIC `applyTextEdits`.
    // THE SPAWN LAWS, every cost measured at the opening (rev-parse 1.9-2.3 ms,
    // status --porcelain 3.7-5.0 ms, show 2.7-4.3 ms, git 2.56.1): a read lands
    // ONLY at a defined moment (project open, file open, the manual door, after
    // a TASK RUNS — a task can commit, which is why that trigger exists), NEVER
    // per keystroke (typing moves the marks INSIDE the view from the cached base,
    // zero spawns), and the face NEVER mutates a repository: every call is a
    // read, and `GIT_OPTIONAL_LOCKS=0` keeps even git's index cache alone.
    static constexpr int kGitRearmMaxTabs = 16; // the re-arm cap, a NAME a test
                                                // can pin (I4's cap law): more
                                                // spawns at one manual refresh
                                                // is a stall, so the excess is
                                                // COUNTED AND SHOWN, not dropped
    // THE READ CAPS, named by the WINDOW and handed to the face at construction
    // (`GitFace::setLimits`) — one home for the numbers, because the window owns
    // the WHEN and the HOW MUCH (the I4 cap law moved to the spawn side). A
    // refusal by a cap is a NAME + a counted, shown skip, never a silent drop.
    static constexpr int kGitBlobMaxBytes = 4 * 1024 * 1024; // a HEAD blob read
                                                             // bigger than this
                                                             // REFUSES (the
                                                             // "too-large" face)
                                                             // and the marks
                                                             // never exist for
                                                             // that file; the cap
                                                             // protects the
                                                             // UTF-16 copy, not
                                                             // the pipe — the
                                                             // opening bench read
                                                             // a real 17.3 MB /
                                                             // 530 368-line
                                                             // tracked blob in
                                                             // 13 ms, so the
                                                             // byte limit is
                                                             // about memory and
                                                             // the view's own
                                                             // kBaseMaxLines is
                                                             // the pair's OTHER
                                                             // half (both faces
                                                             // pinned in tst_ide)
    static constexpr int kGitStatusMaxEntries = 20000; // one status read's map;
                                                       // over -> counted + shown
    static constexpr int kGitWaitTimeoutMs = 5000; // every git read's bound: a
                                                   // stall is the "timeout" face,
                                                   // never a hung UI (measured
                                                   // reads are 2-5 ms, so ~1000x
                                                   // headroom — the bench's
                                                   // numbers, never a pinned
                                                   // wall-clock)
    // THE CAP DOOR FOR THE TEST ONLY (I4's `kProblemMaxRows` mutation-control
    // precedent): a pin NAMES the cap and makes it fire without a 4 MiB fixture.
    // Not a feature; it re-hands the numbers the ctor handed.
    void setGitCapsForTest(int blobMaxBytes, int statusMaxEntries, int waitTimeoutMs);

    // THE RENAME PAIRING (car I6 machine J2): the app-side arithmetic that decides
    // whether a deleted row and an added row of the status map are ONE file under a
    // new name. THE CONSUMER IS ONE VISUAL FACE — the renamed file's GUTTER — and
    // the file tree's chrome is NOT touched (the owner's opening decision: the ink
    // table `gitTreeColorFor` and `GitStatusDelegate` stay exactly as car I5 shipped
    // them, so a rename still shows as git's own red-`D` plus green-`??` pair, the
    // recorded divergence). THE VIEW STAYS VCS-BLIND: the word "rename" never
    // enters a view type; what the view gets is a plain STRING base through
    // `setBaseText`, armed from the OLD path's HEAD blob.
    //
    // THE THRESHOLD, the owner's number, decided at J2's opening (2026-11-29) and
    // NOT borrowed: 0.70 in permille. git's own 50 % rename default is the number
    // the wider world uses, and this project refuses it on purpose — a WRONGLY armed
    // base puts a story about ANOTHER file in the user's gutter, the exact invention
    // the gate refuses, so the app is stricter than git and says so BY NAME when it
    // is not sure. The measure is INTEGER PERMILLE, `1000 × (denom − D) / denom` with
    // `denom = max(lines(old), lines(new))` and `D = Σ hunk counts` (the derivation
    // machine J1 pinned from the INSTALLED headers); integers because a pin has to be
    // able to NAME the number a threshold compares, and a float near the edge is how
    // a test goes quietly true.
    static constexpr int kRenameMinSimilarityPermille = 700;
    // 20 candidates PER SIDE (deleted rows, added rows) and 100 pair COMPUTES per
    // pass — the pair chosen from the opening MEASUREMENT, not from a feeling: one
    // compute over a 4 146-line pair is 2 ms, over 10 950 lines 14 ms, and 100 heavy
    // pairs measured 272 ms (PLAN's J2 record). The caps bound the MULTIPLICATION,
    // which is the only way this work gets expensive, and every excess is COUNTED AND
    // SHOWN (the I4/I5 skip law): the numbers below come back out of the doors and
    // the summary prints them.
    static constexpr int kRenameCandidateMax = 20;
    static constexpr int kRenamePairMax = 100;
    // The test-only cap door (the same precedent as `setGitCapsForTest`): a pin
    // NAMES these caps and makes them fire without a 21-file fixture.
    void setRenameCapsForTest(int candidateMax, int pairMax, int similarityMinPermille);
    // What the pairing decided. `path` is the ADDED side (the file the user sees
    // now): "" = a PAIR stands, else one of the `rename-` NAMES ("rename-ambiguous",
    // "rename-cap", "rename-no-candidate", "rename-dissimilar", "rename-coarse",
    // "rename-binary", "rename-too-large", "rename-unreadable", "rename-empty-pair").
    // A refusal does NOT change the base face: the I5 divergence (`no-blob` /
    // `untracked`) stays exactly as shipped, because "this pairing was not sure" and
    // "this file has no base" are two different questions with two different faces.
    QString renameFaceForPath(const QString& path) const;
    // The REFUSAL sentence for one path: "" when a pair stands or when the path was
    // never part of the pass (`rename-unseen` — an absence, not a claim). This is
    // the door the tab's truth line uses, so an ordinary file never gets a sentence
    // about a question nobody asked it.
    QString renameRefusalSentenceForPath(const QString& path) const;
    QString renameOldPathFor(const QString& path) const; // "" = no pair
    int renameSimilarityPermilleFor(const QString& path) const; // -1 = no pair
    // The pass as DATA (the report's and the pins' read doors), never a sentence:
    // the pairs the walk accepted, the refusals, and the counted faces.
    int renamePairCount() const;
    int renameGitNamedCount() const;  // pairs git ALREADY named on the wire — those
                                      // get NO threshold and NO arithmetic (the
                                      // opening's find: an `R ` row carries its own
                                      // original path, and repeating a truth git
                                      // paid for is not a guess)
    int renameComputes() const;       // pair similarities actually computed
    int renameComputeSkips() const;   // the pair cap's counted excess
    int renameAmbiguousCount() const; // refusals by ambiguity (BOTH directions)
    int renameDeletedCandidates() const; // candidates SEEN per side (the caps'
    int renameAddedCandidates() const;   // excess is seen minus kept, and shown)
    int renameDeletedKept() const;       // what the caps KEPT: the excess is
    int renameAddedKept() const;         // seen minus kept, a subtraction a test
                                         // can do, not a number it must trust
    QStringList renamePairsText() const;   // "new <- old (similarity‰[, git])"
    QStringList renameRefusals() const;    // "path -> name"
    // THE FROM-PATH TRUTH, made in ONE place (the law that governs every git
    // sentence in this window): what the base of the CURRENT tab actually is, when
    // it came from a DIFFERENT path's blob. "" when the base is the file's own.
    QString renameFromSentence(const QString& path) const;
    // NAME -> sentence, the `rename-` vocabulary, in the same ONE-place shape as
    // gitFaceSentence (a test pins NAMES; the phrasing is the window's and never
    // reaches a pin). Unmapped names print themselves — silence is the refusal.
    QString renameFaceSentence(const QString& faceName) const;
    // The pairing's counted-and-shown line (the I4/I5 skip law): pairs, git-named
    // pairs, computes, the cap's excess, ambiguities, and the refusal NAMES with
    // their counts. ONE maker, read by the project dock's label and the summary
    // door alike — a second sentence-maker is the drift car I5 recorded.
    QString renameSummaryText() const;
    // The repository truth. The probe is CACHED and the manual door re-resolves
    // it — no file watcher, NO POLLING (PLAN carries that limit by NAME: a commit
    // or a branch switch made in ANOTHER terminal leaves the base STALE until
    // someone asks).
    bool gitIsRepo() const;
    QString gitRepoRoot() const;      // "" = no repository for this project
    QString gitProbeFace() const;     // "" | "no-project" | "no-git" | "no-repo"
    // THE STATUS MAP, as DATA: one project-level read, the tree's color source
    // and the source of the untracked/ignored no-base faces.
    int gitStatusCount() const;
    int gitStatusSkipped() const;     // the map cap's honest face (I2's law)
    int gitRearmSkipped() const;      // the RE-ARM cap's honest face: tabs whose
                                      // base was NOT re-read at the last refresh
                                      // (kGitRearmMaxTabs), counted and shown in
                                      // gitSummary — never dropped in silence
    // THE MAP'S OWN KEYS, in git's order, repo-relative — the DATA face of "what
    // did the one status read actually say" (the CLI's report door rides it, and
    // a pin can walk the map without knowing the fixture's spelling by heart).
    QStringList gitStatusPaths() const;
    QString gitStatusCodeForPath(const QString& path) const; // git's XY pair;
                                                             // "" = not listed
    // THE TREE FACE for a path — the thing its name column is colored BY:
    // "" = no color (clean, or not listed), else "modified" | "staged" |
    // "untracked" | "ignored" | "conflicted" | "deleted". THE DELEGATE AND THE
    // TEST READ THE SAME PAIR: the color is a TABLE, never a paint-time guess,
    // and the tree stays Qt's own (a QStyledItemDelegate recolors the base's
    // text; zero view API, and NO invented badge text — a file called "M .txt"
    // keeps its name whole, the recorded deviation from VS Code's suffix labels).
    QString gitTreeFaceForPath(const QString& path) const;
    // The delegate IS wired (a DATA face, no pixels): the class name Qt reports
    // for the tree's column-0 delegate. A pin can therefore prove the color path
    // is CONNECTED — which is the whole claim a no-vision test can make about a
    // QTreeView — without ever grabbing an image.
    QString projectTreeDelegateName() const;
    static QColor gitTreeColorFor(const QString& treeFace); // invalid = Qt's own
    // GATE 5 car U2 machine U2-4: is `path` the ONE file this app writes under `.qmn/`?
    // The answer comes from the reader's OWN path door (`sessionFilePath()`), never from a
    // second hand-spelled `.qmn/session.json` in this TU — the same reason the settings and
    // tasks readers each own their one path constant (a path written twice is a path that
    // drifts). It is the single test behind BOTH halves of the owner's answer 2-A: the tree
    // paint (`gitTreeFaceForPath` answers the name `app-file`) and the pairing candidate
    // pool, and the reason the candidate half is not a nicety is MEASURED — with `.qmn/`
    // partly tracked the rows stop being collapsed, and at this machine's opening a
    // `.qmn/session.json` byte-twin of a deleted file entered the pool and poisoned the run
    // (3 pair computes spent, `rename-ambiguous (2)` + `rename-dissimilar (1)`).
    bool isAppOwnFile(const QString& path) const;
                                                            // palette (the tree's
                                                            // colors are APP
                                                            // chrome: a QTreeView
                                                            // is not the view
                                                            // widget, so
                                                            // CodeEditorTheme is
                                                            // NOT its ink
                                                            // authority — the
                                                            // recorded deviation)
    // The per-path BASE truth: "" = a base IS armed for this path, else the
    // git-side NAME that says why there is none (the full no-base face set:
    // "no-project" | "no-git" | "no-repo" | "outside-repo" | "no-blob" |
    // "untracked" | "ignored" | "binary" | "too-large" | "timeout" | "failed").
    QString gitBaseFaceForPath(const QString& path) const; // "" = a base IS armed
    // THE CURRENT TAB's gutter face, made of BOTH truths: the git side (no base,
    // and why) and the VIEW's side (how many marks, and whether they are coarse /
    // stale / refused-for-size / in-flight). This is the sentence a user reads to
    // answer "why is there no gutter here" without guessing (PLAN's opening law).
    // COMPUTED ON ASK, never cached: the marks are the view's live derived state
    // and a cached sentence about them would be a second truth to keep honest.
    QString gitBaseSummary() const;
    // THE MANUAL DOOR — the staleness answer, the ONLY answer in v1 (palette
    // command + this door): re-probe, re-read the status map, and re-read the
    // base of every open tab (up to kGitRearmMaxTabs — the excess is the
    // summary's counted face). True = the status read succeeded.
    bool refreshGit();
    // THE MARKS AS NUMBERS (the no-vision law): the CURRENT editor's table, read
    // through the view's own doors — the app never re-derives a diff.
    int changeCount() const;
    bool changeAt(int row, int* line, int* span, int* baseLine, int* baseSpan,
                  QString* kind) const; // the NUMERIC row face: kind is
                                        // "insert" | "delete" | "modify"; false =
                                        // row out of range (the out parameters
                                        // are untouched then)
    QString changeTextAt(int row) const; // the same row as a sentence (the list
                                         // the status face prints)
    // Navigation (Alt+J / Alt+K — the view binds NO Key_J and NO Key_K, EVER, so
    // the chords are mask-FREE and the tripwire leg pins that): the caret and the
    // reveal ride the I1 widening and the view's own revealAt. WRAPPING is the
    // law (the walk is a cycle, like every other editor's); no base and no marks
    // are a false + a LOUD gitBaseSummary(), never silence.
    bool gotoNextChange();
    bool gotoPreviousChange();
    // THE REVERT — the app's command over the ALREADY-PUBLIC `applyTextEdits`:
    // ONE edit record, so the applier's frozen ONE-undo-group law is what a
    // single Ctrl+Z proves. The block nearest the caret (the caret's own block
    // first, then the next one at/after it, wrapping). NO CHORD: a destructive
    // act in v1 has a door + a palette command and is SAID, never discovered by
    // a mistype (PLAN's opening decision).
    bool revertNearestChange();
    // The project-level git face: the repo (or the probe refusal), the status
    // counts with the map cap's skip truth, and the re-arm cap's skip truth.
    QString gitSummary() const { return gitSummaryText_; }

    // ------------------------------------------------------- GATE 5 car U0
    // THE INLAY HINTS FACE (PLAN's U0 opening; the owner-answered shape: the
    // counters are SHOWN — a status message once per project-open at the
    // first zero-paint hub feed, a palette door that re-prints, a live line
    // in the settings dialog; the .clangd RECOMMENDATION is one message per
    // project-open gated on fed-bit ∧ painted==0 ∧ no .clangd in the tree,
    // and the IDE NEVER WRITES that file — an absence pin, not a promise).
    // THE TRIGGER LAWS: the app checks at its EXISTING faces — the tab door
    // (currentChanged) and the manual palette doors — NO polling, NO watcher
    // (the hub's own 300 ms feed debounce is its half). The counters ride
    // the VIEW's own count doors (the app never re-classifies a hint: same
    // law as "the app never re-derives a diff").
    // THE FACE FOR THE CURRENT TAB, composed in ONE place (the git-summary
    // law): mode name + painted/hidden, or the not-fed-yet truth, or the
    // no-tab honest no-op. The status message, the palette printouts and the
    // test pins all read THIS string — a second sentence factory is what the
    // git chrome's two-sources defect taught the ledger to refuse.
    QString inlayHintsFaceText() const;
    // THE VIEW'S NUMBERS for the active tab (-1 = no active editor): the
    // view's OWN painted/hidden doors — the panel reads the view, the app
    // never re-counts.
    int inlayHintsPaintedForActive() const;
    int inlayHintsHiddenForActive() const;
    // THE FED BIT, through the shelf's own read (hintsFedFromServer): "has a
    // server fed this editor's hints AT ALL" — the recommendation gate's
    // first clause. False when there is no hub at all (the truth, not a
    // failure — U0's opening refuses a message about hints nobody fed).
    bool inlayHintsFedForActive() const;
    // The ZERO-PAINT face's LATCH: the auto status message (the counter
    // sentence, with the advice clause appended when .clangd is missing)
    // posts ONCE per project-open — never per feed (no nag). openProject
    // resets it; a pre-project world never posts.
    bool inlayZeroFaceShown() const { return inlayZeroFaceShown_; }
    // THE DETECTOR, read-only by law: does the project root carry a .clangd?
    // One QFileInfo::exists — no fourth git call, no watcher, and the NEVER-
    // WRITE law is pinned by the test's tree-byte-unchanged leg, not here.
    bool clangdConfigPresent() const;
    // THE SNIPPET PRINTOUT for the advice door (the exact InlayHints block,
    // ONE constant — a measured subset: ParameterNames/Designators/
    // DefaultArguments off, the live-clangd legs at the gate opening). A
    // single YAML flow line: the status bar is one row and the snippet must
    // be COPYABLE from what is SHOWN, so the shown form is the file form.
    QString inlayAdviceSnippet() const;

protected:
    // car I4: a running task DIES at window close (the honest face of the
    // runner's law — no orphan child outliving the pane that printed it).
    void closeEvent(QCloseEvent* event) override;

private:
    void addEditorTab(const QString& path, const QString& text);
    void updateStatusLabel();
    void onSearchFinished(int scanned, int matchedFiles, int totalMatches,
                          int skipped, const QString& stopReason);
    void appendResultRows(const qmn::search::FileMatch& match);

    // car I2 internals:
    void registerBuiltInCommands();           // the ctor registry
    void closeActiveTabCommand();             // chord + palette share it
    // GATE 5 car U2 machine U2-2, answer 1's escape row (palette ONLY — no chord).
    void closeActiveTabWithoutSavingCommand();
    void kickPoolWalk(const QString& root);   // the LIST-face pool refresh
    void onPoolFileListed(const QString& filePath);
    void onPoolFinished(int scanned, int matched, int total, int skipped,
                        const QString& stopReason);
    void rankQuickOpen(const QString& needle);
    void rankQuickOpenSymbols(const QString& query); // GATE 7 car S: the
                                                     // '@' pool's branch
    void onSymbolAnswer(int generation, const QJsonValue& result,
                        bool isError, int code, const QString& message);
    bool activateQuickOpenSymbol(int row); // the '@' row's reveal (openFile
                                           // + setSelection, no new view
                                           // API)
    void rankPalette(const QString& needle);
    void showOverlay(QWidget* popup, QLineEdit* edit);
    QWidget* makeOverlay(QLineEdit*& editOut, QListWidget*& listOut,
                         const QString& placeholder);

    struct Command { // the registry record (app-local — std::function is
                     // FINE here: nothing of this crosses a public door)
        QString id;
        QString label;
        QString shortcutText; // DISPLAY hint only; the QShortcut itself
                              // is the binding
        std::function<void()> run;
    };

    // car I3 internals (file-local decode helpers live in the .cpp; NO
    // protocol/lsp type ever appears in THIS header — the I0 fwd-decl
    // law rides; PositionConverter is used inside the .cpp only):
    struct JumpTarget { // MODEL frame (line/col, UTF-16 units) — decoded
                        // through PositionConverter against the SYNCER's
                        // mirror (the text the server saw), then applied
                        // to the CURRENT text with the converter's own
                        // total clamping (an edit racing the reply drifts
                        // a reveal, it never corrupts — PLAN)
        QString path;
        int startLine = 0, startCol = 0, endLine = 0, endCol = 0;
    };
    struct OutlineNode { // the outline's flat record (both wire shapes
                         // decode INTO this; the tree widget mirrors it)
        QString name, detail, kindLabel;
        int startLine = 0, startCol = 0, endLine = 0, endCol = 0; // the SELECTION range
        QVector<int> childRows; // indices into outlineRows_
    };
    bool revealJumpTarget(const JumpTarget& target, bool caretAtStart); // open-or-focus +
                                                                       // select
    static QString wordAtColumn(const QString& line, int col); // prefill math
    void decodeOutline(const QString& mirrorFrame, const QString& wireEncoding,
                       const QJsonValue& result); // tree or flat->rebuild
    void rebuildOutlineTree();
    void showActionsOverlay(); // the Ctrl+. list popup (its own show face —
                               // no line edit to focus)
    void clearOutlineRows(const QString& why); // a LOUD clear (the refusal
                                               // face: a stale tree never
                                               // poses as current)
    void buildOutlineDock();
    void showResultsFor(const QVector<qmn::search::FileMatch>& grouped,
                        const QString& producer, const QString& summary);
    QVector<JumpTarget> decodeJumpTargets(const QJsonValue& result,
                                          const QString& mirrorFrame,
                                          const QString& wireEncoding) const;
    // THE SHARED LOCATION DECODE (definition + references + the outline all
    // read the SAME wire Location/DocumentSymbol shapes through these):
    // wire (line, character) -> the MODEL frame through PositionConverter
    // against the text the SERVER holds, then clamped into the CURRENT text.
    QVector<qmn::search::FileMatch> groupReferences(
        const QJsonValue& result, const QString& mirrorFrame,
        const QString& wireEncoding) const;
    // The six answer sinks. PLAIN Qt params by law: no protocol/lsp type
    // ever enters this header (the I0 fwd-decl law) — the FeatureHandler
    // lambdas in the .cpp unpack RpcClient::Reply into these.
    void onDefinitionAnswer(const QJsonValue& result, bool isError, int code,
                            const QString& message,
                            const QString& mirrorFrame,
                            const QString& wireEncoding);
    void onReferencesAnswer(const QJsonValue& result, bool isError, int code,
                            const QString& message,
                            const QString& mirrorFrame,
                            const QString& wireEncoding);
    void onRenameAnswer(const QJsonValue& result, bool isError, int code,
                        const QString& message, const QString& docUri);
    void onCodeActionsAnswer(const QJsonValue& result, bool isError, int code,
                             const QString& message);
    void onFormatAnswer(const QJsonValue& result, bool isError, int code,
                        const QString& message, const QString& docUri);
    void onOutlineAnswer(int generation, const QJsonValue& result,
                         bool isError, int code, const QString& message,
                         const QString& mirrorFrame,
                         const QString& wireEncoding);

    // car I4 internals (the matcher stays APP CODE — one user, and its test
    // surface already rides tst_ide's link of qmn_ide_app through the
    // window's own doors: the promotion question is answered at the door,
    // not deferred, PLAN's opening record).
    struct TaskDef { // the config record (app-local; nothing crosses a door)
        QString label, command, cwd; // cwd is EXPANDED at read time
        QStringList args;
        QString matcher; // "gcc" | "msvc" | "none"
        bool isDefault = false;
    };
    struct ProblemRow { // the matcher's record (app-local — the SEARCH
                        // records are deliberately NOT widened)
        QString filePath; // absolute, resolved against the task's cwd
        int line = 0, startCol = 0, endCol = 0; // 0-based model frame
        QString severity; // "error" | "warning" | "information" (the door's
                          // plain-Qt face; the view's enum is built from it)
        QString message;  // the compiler's text, the flag/code face folded in
        QString matcher;  // which matcher produced it
        bool fileExists = false; // the phantom face
    };
    bool readTasksConfig(); // openProject's task half (the file IS the door)
    bool startTask(const TaskDef& def); // the ONE start path (every ask face
                                        // funnels here: chord, picker, palette,
                                        // CLI — the never-auto-run law)
    bool killRunningTask(); // the project-switch / window-close death: returns
                            // TRUE when a LIVE run was ended HERE (the caller's
                            // face question at openProject — see the kill's body)
    QString expandRoots(const QString& text) const; // ${WORKSPACE_ROOT} (the
                                                    // lsp.json spelling; the
                                                    // hub's expand() is
                                                    // PRIVATE, so the runner
                                                    // has its own — TWO homes
                                                    // today, recorded as a
                                                    // third-home promotion
                                                    // candidate, NOT refactored
                                                    // mid-car)
    static bool parseGccLine(const QString& line, ProblemRow* out);
    static bool parseMsvcLine(const QString& line, ProblemRow* out);
    void ingestTaskLine(const QString& line); // the matcher rides ARRIVAL — a
                                              // tail-capped pane never hides a
                                              // problem from the feed
    void resolveProblemPath(ProblemRow* row) const; // relative → the TASK's cwd
    void consumeTaskBytes(); // the pending-bytes line split (UTF-8 safe)
    void appendTaskLine(const QString& line); // log tail + the paced flush
    void flushTaskOutput(); // the whole-text replace + the tail follow
    void finishTask(int exitCode, bool crashed, const QString& startError);
    void buildProblemFeed(); // panel rows + the diagnostics merge, one pass
    void mergeTaskDiagnostics(CodeEditor* editor, const QString& path); // the
                                                                        // DapHub
                                                                        // merge
                                                                        // idiom
    void clearProblemFeed(const QString& why); // rows + every tagged feed
    void registerTaskCommands(); // the registry APPEND (the palette tie law)
    void rankTaskPicker(const QString& needle);

    void registerGitCommands();  // car I5: the registry APPEND (the palette's tie
                                 // law rides — an append never disturbs the
                                 // frozen rows; the REVERT is in this list and
                                 // has NO chord, by the opening decision)
    void registerInlayCommands(); // GATE 5 car U0: the registry APPEND again
                                  // (three rows: the face printout, the advice
                                  // printout, the mode cycle — NONE carries a
                                  // chord: the transient modifier IS Ctrl and
                                  // the mode is a settings knob, so the frozen
                                  // chord table changes not at all)
    // GATE 5 car U2 machine U2-2: the registry APPEND again — TWO rows. The save
    // carries its Ctrl+S DISPLAY hint (and the chord's PRESENCE is pinned as data,
    // the way car I5 pinned the revert's ABSENCE: the view's frozen table binds NO
    // Key_S EVER, and the mask audit runs as a leg with its negative control that a
    // bare `s` MUST type). The destructive close-without-saving carries NO chord.
    void registerSaveCommands();
    // GATE 5 car U2-3: the palette's ONE settings row (the re-read door) and the
    // chain->template plumbing. NO chord for the re-read row: a settings reload is not
    // destructive, but it is also not something a mistyped keystroke should be able to
    // do under the cursor — car I5's law cut the other way (a NON-destructive act still
    // earns its chord only when a user would reach for one, and the row is the face the
    // record can pin as data).
    void registerSettingsCommands();
    // The tab label builder (ONE place): `● name` while the tab's document is
    // modified, `name` when clean (answer 5). It rides the DOCUMENT's own
    // modificationChanged signal — the app never re-derives dirtiness — and it is
    // keyed by the EDITOR, not by an index, because indexes SHIFT when a tab closes.
    void refreshTabLabelFor(CodeEditor* editor);
    // The shared close body: allowDirty = false is the GUARDED door (a dirty tab is
    // refused by name and nothing closes), true is the palette's named escape.
    bool closeTabAtAllowingDirty(int index, bool allowDirty);
    // The face stores (one store, one sentence builder — see saveSummary()).
    void noteSaveFace(const QString& name, const QString& detail = QString());
    bool refuseSaveFace(const QString& name, const QString& detail = QString());
    void noteCloseFace(const QString& name, int dirtyCount,
                       const QString& detail = QString());
    // The close face reaches the user through ONE line: the status bar posts
    // closeSummary(), and closeSummary() is the only place that sentence exists
    // (the tab door and the window close would otherwise be two writers).
    void postCloseFace();
    // The tab door's half of the U0 face: at every currentChanged, if the
    // recommendation's three clauses hold (fed ∧ painted==0 ∧ no .clangd)
    // and the latch is down, post the ONE message and raise the latch.
    // Everything else stays silent — a face at the tab door that repeats is
    // the nag the opening names.
    void noteInlayFaceAtTabDoor();
    // The palette's mode door: cycle the ACTIVE tab's knob (the view stores
    // it per editor; new tabs get the shipped default). With no tab it is a
    // loud no-op (the close-tab precedent), and every cycle ends by printing
    // the face under the NEW mode — feedback is the same one builder.
    void cycleInlayHintsMode();
    QString currentTabPath() const; // the tab row's path currency (tabData), the
                                    // channel every per-path git face reads

    // car I5 internals. THE GIT FACE IS A SEPARATE OBJECT BEHIND A FWD-DECL
    // (the I0 law, a fourth time): tst_ide never includes GitFace.hpp, never
    // names QProcess, and never sees a git record — every git fact reaches the
    // test through the window's own read doors. The DIFF arithmetic is not here
    // at all: the marks are the VIEW's, computed from the base string, and the
    // app reads them through baseChanges() (ledger catch #3's answer — the app
    // never asks qmn::diff, an internal link-only seam it could not link without
    // breaking the "exported surface only" law).
    // THE PAIRING PASS, run at the SAME three triggers the git chrome already has
    // (project open / the manual door / after a task runs — a task can COMMIT, which
    // is why that one exists), NEVER per keystroke and NEVER on a timer. It reads
    // NOTHING new from git: the candidate rows are the status map it already read,
    // and the git-named pairs are the `R ` rows that same read carried. It does read
    // the WORKING side of a candidate pair from disk — the same two gates the HEAD
    // side has always had (the byte cap, then the NUL-bytes binary test), because
    // today only `headBlob` refused a binary and an untracked file comes from the
    // disk, not from git; an ungated disk side would make "binary refuses BEFORE any
    // compute" half true.
    void rebuildRenameMap();
    void armGitBaseForPath(CodeEditor* editor, const QString& path); // the ONE
                                                // arm site: the tab door and the
                                                // re-arm loop both funnel here,
                                                // so a face can never be armed
                                                // one way and read another
    int rearmOpenTabBases();                    // returns the SKIPPED-tab count
    bool stepChange(bool forward);              // the ONE walk site BOTH
                                                // navigation doors share (a
                                                // second copy of the cycle law
                                                // is how wrap and no-marks would
                                                // drift apart)
    void rebuildGitSummary();                   // the project-level face text
                                                // (repo / probe refusal / status
                                                // counts + both skip truths)
    void refreshGitChrome();                    // the dock label's face + a
                                                // repaint ask for the tree
    static QString treeFaceForCode(const QString& xy); // git's XY -> the tree
                                                       // face NAME (one table,
                                                       // the delegate reads it too)
    static QString gitFaceSentence(const QString& faceName); // NAME -> the
                                             // sentence the user reads (ONE home,
                                             // so the test pins names and the UI
                                             // phrasing never leaks into a pin)
    QString baseFaceForPath(const QString& path) const; // the CACHED face NAME
                                                        // (a read, never a spawn)

    // car I5 state. git_ is a plain unique_ptr (NO Qt parent): the member dies
    // in ~IdeWindow's member phase, i.e. BEFORE the Qt-parented children (the
    // tree, its delegate) go away in the QObject base dtor — the delegate holds
    // a raw window pointer and must never outlive the object it asks.
    std::unique_ptr<GitFace> git_;
    QLabel* gitSummaryLabel_ = nullptr; // the project dock's LOUD face (the
                                        // outline label's precedent — the SHARED
                                        // status bar is never a dock's home, the
                                        // tst_ide pin car I3 froze)
    QHash<QString, QString> gitBaseFaceByPath_; // path -> the no-base NAME (an
                                                // EMPTY value = a base IS armed)
    QString gitSummaryText_;            // the project-level face (the door above)
    std::unique_ptr<RenameMap> renames_; // car I6 J2 (kept behind a fwd-decl: the
                                         // header never shows a diff type, and the
                                         // pairing is app policy, not a face of the
                                         // promoted layer)
    QHash<QString, QString> renameArmedFrom_; // armed tab path -> the OLD path its
                                              // base came from (the from-path truth;
                                              // cleared with every project switch)
    int gitRearmSkipped_ = 0;           // the re-arm cap's counted face
    // GATE 5 car U0: the zero-paint status face's once-per-project-open latch
    // (openProject lowers it; the tab door raises it — see noteInlayFaceAtTabDoor).
    bool inlayZeroFaceShown_ = false;
    // GATE 5 car U2 machine U2-2: the save face and the close face. ONE store each —
    // the bare NAME plus the evidence half (Qt's own error text for a write failure,
    // or a dirty count) — because the SENTENCE must live in one builder (the git
    // chrome's two-sources defect is the reason this shape exists at all).
    QString saveFace_;                    // "" = never asked; else a save- NAME
    QString saveDetail_;                  // the evidence half, never a verdict
    QString closeFace_;                   // "" / "close-dirty" / "close-discarded"
    QString closeDetail_;                 // the close face's evidence (the tab's name)
    int closeDirtyCount_ = 0;             // the count a refused close NAMED

    // GATE 5 car U2 machine U2-3: the settings chain, behind a fwd-decl like GitFace
    // and RenameMap before it (the I0 law, a sixth time): the reader's header would
    // name nothing forbidden — the reader is QtCore-only — but keeping the fwd-decl
    // keeps the window's OWN record types (below) as the only channel, and tst_ide
    // drives the chain through the window's read doors exactly like it drives git.
    std::unique_ptr<SettingsChain> settings_;

    // THE WINDOW'S MIRROR OF THE CHAIN. `SettingsChain::LayerReport` lives in the
    // reader's TU; this is the window's own copy of the same truth, spelled with the
    // window's OWN nested enums (a static_assert-free mirror would drift, so the .cpp
    // maps reader enum -> window enum through switches, and the switch's `default`
    // arm can never answer with a wrong value silently — every arm is named). One
    // entry per layer in precedence order; the read doors index it.
    struct SettingsLayerFace {
        SettingsLayer layer = SettingsLayer::App;
        SettingsStatus status = SettingsStatus::Absent;
        QString path;                    // the path the layer ACTUALLY read (empty =
                                         // no path computable / never asked)
        int fields = 0;                  // fields the layer CONTRIBUTED (counted)
        QString refusal;                 // "" unless Refused; then a `settings-` NAME
        QStringList reasons;             // the per-key/field truth, counted AND shown
    };
    QVector<SettingsLayerFace> settingsFaces_;
    QString settingsSummaryText_;      // ONE sentence from the reader's OWN summary
                                       // builder (the one-place law), refreshed at
                                       // every read; "" = never read
    EditorSettings settingsTemplate_;    // the TEMPLATE every new tab rides, and what a
                                         // re-read pushed onto every open editor
    bool settingsReadOnce_ = false;      // the chain has run at least once (the summary's
                                         // "цепочка ещё не читалась" face is a FACT this
                                         // bool carries, not a string to guess at)

    // ---- GATE 5 car U2 machine U2-4: the session's LAST ACTS, as DATA --------------
    // The window owns the POLICY (which tabs, when, which cap) and `SessionFile` owns
    // the FILE; these fields are the window's own report of the last read, the last
    // write and the last switch guard, so a pin NAMES a status and a refusal rather
    // than parsing prose (the save/close/settings law, re-spent). The reports are NOT
    // cached text: `sessionSummary()` composes from them on every call, which is what
    // keeps the one-place law honest (a cached sentence plus a live report is the
    // two-sources defect car I5 found in the git chrome).
    //
    // THE MIRROR SHAPE IS CAR U2-3's `SettingsLayerFace`, re-spent deliberately: the
    // reader's own record types (`SessionFile::Report`, `::Data`, `::Tab`) stay in the
    // .cpp and this header carries only the window's plain-Qt mirror. Not decoration —
    // the I0 law that a test never names a layer's records stops being a promise and
    // becomes STRUCTURAL: there is nothing here for `tst_ide` to name. The single
    // mapping function in the .cpp writes out EVERY reader status enumerator on purpose,
    // so a new reader state fails to compile AT THE MAP (U2-3's drift guard, re-spent).
    struct SessionReadFace {
        QString status;      // "absent" | "applied" | "refused" — the three readings a
                             // caller must not conflate, as WORDS, never as prose
        QString refusal;     // the bare NAME (e.g. "session-unknown-key"); "" = none
        QStringList reasons; // the row/key-level truth behind the NAME (bounded by the
                             // reader — the I4/I5/I6 counted-face law)
        int listed = 0;      // trusted rows the file carried (post-cap)
        int capSkipped = 0;  // rows dropped by the cap ON THE READ SIDE
        int tabSkipped = 0;  // `session-tab-skipped` — rows the restore could not open
        QStringList skippedPaths; // the paths of those rows, in the file's order
        bool stateCarried = false;  // the file had a dock block at all
        bool stateRestored = false; // and QMainWindow's own restoreState said YES
        QStringList notes;          // non-refusal truths the reader chose to tell
    };
    struct SessionWriteFace {
        QString status;      // "written" | "write-refused" | "" (a NON-event: nothing was
                             // asked, or the policy said there was nothing to say)
        QString refusal;     // "session-write-failed", or "" when nothing refused
        QStringList reasons;
        int written = 0;
        int capSkipped = 0;  // tabs dropped by the cap ON THE WRITE SIDE
        QStringList notes;
    };

    int sessionMaxTabs_ = kSessionMaxTabs; // re-handable by the cap-pinning door
    SessionReadFace sessionRead_;          // the restore half of the last switch
    SessionWriteFace sessionWrite_;        // the write half (project door / window close)
    QString sessionSwitchFace_;            // "" or "switch-dirty" (the Ф1 answer)
    int sessionSwitchDirty_ = 0;           // the COUNT in that face
    int sessionTabsRestored_ = 0;          // tabs the restore actually OPENED

    // The switch's closing set + the dirty guard (the owner's Ф1 answer: a switch that
    // REFUSES mutates NOTHING — and this helper is the ONLY thing that decides which
    // tabs are in the closing set, so the guard and the closing cannot disagree). It is
    // NOT const on purpose: it writes the window's own switch face, which is the single
    // place that name gets written.
    bool guardSessionSwitch(const QStringList& keepPaths, QVector<int>* closingIndexes);
    // THE STRIP AS DATA, in the strip's ORDER: absolute paths plus the caret and scroll
    // anchor read off each view and the active path. Plain Qt types ONLY, so the header
    // never names the reader's records; the .cpp hands these to `SessionFile::write`.
    // Returns the row count.
    int collectSessionTabs(QStringList* paths, QVector<int>* lines, QVector<int>* cols,
                           QVector<int>* firstVisible, QString* activePath) const;
    // Opens what the list is MISSING, then restores caret + anchor through the
    // ALREADY-PUBLIC doors (catch #1's `setSelection`, spent by a third car — zero new
    // view API), counts an unopenable row as `session-tab-skipped`, and focuses the
    // stored active. All plain Qt, same reason as above.
    //
    // WHY THERE IS NO "ALREADY APPLIED" CURRENCY HERE (car I4's `outlineTabsCurrency_`
    // is the precedent that WOULD have suggested one): MEASURED, not assumed. A caret
    // door's cost is 1.4–5.6 µs and `revealAt`'s is 11.5–12.4 µs, so the most a restore
    // can waste by letting the tab door stamp a caret the restore then re-answers is
    // `revealAt` + `setSelection` per restored tab — 47–66 µs for the cap's 16 rows, the
    // size of a hundredth of ONE grammar compile. The seam's record would be a pin about
    // a cost nobody feels, so the order of this function does the work instead: caret
    // FIRST, anchor SECOND (measured: a caret after a reveal moves the scroll again —
    // reveal 47 then `setSelection(320)` answers 315), the active tab focused LAST, and
    // every number a pin reads is the reader's clamp read-back, never the file's hope.
    void applySessionRestore(const QStringList& paths, const QVector<int>& lines,
                             const QVector<int>& cols, const QVector<int>& firstVisible,
                             const QString& activePath);
    // The composed line the project door posts (the root, then the session face when
    // there is one — ONE builder, so no caller guesses the order).
    QString projectLineText() const;

    // car I4 state. The runner's process is Qt-parented (the window owns it)
    // and killed by hand in the dtor/closeEvent BEFORE the widgets go away.
    QProcess* taskProc_ = nullptr;
    bool taskRunning_ = false;
    bool taskStopRequested_ = false; // the terminate→kill escalation rides it
    int taskExitCode_ = kTaskExitPending;
    QString taskRunLabel_, taskRunSummary_;
    qint64 taskElapsedMs_ = -1;
    QElapsedTimer taskClock_;
    QTimer* taskStopTimer_ = nullptr; // the terminate→kill grace
    QByteArray taskPendingBytes_;     // an undecoded partial line
    QStringList taskLog_;             // the log TAIL (newest kOutputMaxLines)
    int taskHiddenLines_ = 0;
    QTimer* taskFlushTimer_ = nullptr; // the paced pane replace
    int taskRunGeneration_ = 0;        // retires a dead run's stragglers

    // The problems feed (the panel's third producer). `problems_` is the
    // WHOLE set (a panel row cap never hides a problem from the diagnostics
    // feed); `resultSeverity_` is the panel-row-parallel severity face.
    QVector<TaskDef> tasks_;       // the config registry (CONFIG order = the
                                   // picker's order; a refused config reads as
                                   // NOTHING — never a half-registry)
    QString taskConfigSummary_;    // "" clean/no file; the loud refusal VERBATIM
    QString taskMatcher_, taskCwd_;// the RUNNING run's matcher + cwd (the
                                   // relative-path frame of every row)
    QVector<ProblemRow> problems_;
    QString problemTaskLabel_;     // who produced the current feed
    int problemSkipped_ = 0;       // the row cap's honest face
    int problemFeedSkipped_ = 0;   // the FEED cap's honest face
    QVector<int> problemRowMap_; // PANEL row → problems_ index, only filled
                                 // under the "problems" producer (the severity
                                 // and the phantom face read through it)

    // car I3 state. THE ORDER BELOW IS LOAD-BEARING: these land BEFORE
    // the hub's unique_ptr so member destruction (reverse order) kills
    // the hub — and with it any in-flight FeatureHandler — WHILE these
    // are still alive: a handler invoked inside ~LspHub touches only
    // live state (the car E teardown-safety posture, spelled here).
    QWidget* renamePop_ = nullptr;   // the F2 overlay (edit in, list
    QLineEdit* renameEdit_ = nullptr; //     parked unused)
    QWidget* actionsPop_ = nullptr;  // the Ctrl+. overlay (list in,
    QListWidget* actionsList_ = nullptr; //      edit parked unused)
    QDockWidget* outlineDock_ = nullptr;
    QTreeWidget* outlineTree_ = nullptr;
    QPushButton* outlineRefreshBtn_ = nullptr; // the MANUAL trigger
    QLabel* outlineSummaryLabel_ = nullptr;    // the dock's LOUD truth face
                                               // (the outlineSummary() door
                                               // reads the same string)
    // car I4's output dock (the dogfood pane: a CodeEditor under the M19
    // readOnly lock + its own LOUD label face, the outline precedent — the
    // pane never poses as a document tab):
    QDockWidget* outputDock_ = nullptr;
    CodeEditor* outputEditor_ = nullptr;
    QLabel* outputSummaryLabel_ = nullptr;
    // car I4's task picker overlay (the third popup on the I2 law):
    QWidget* taskPickerPop_ = nullptr;
    QLineEdit* taskPickerEdit_ = nullptr;
    QListWidget* taskPickerList_ = nullptr;
    QVector<int> taskPickerRows_; // task indices, list-row-aligned
    QString taskPickerSummary_;   // the popup's truth face (the I2
                                  // quickOpenSummary_ precedent)

    QVector<JumpTarget> jumpTarget_;           // the last decoded list
    QString jumpSummary_;
    QString renameSummary_;
    QString formatSummary_;
    QString actionsSummary_;
    QString resultsProducer_;
    QVector<QJsonValue> codeActions_; // raw answer items (row-aligned)
    QVector<OutlineNode> outlineRows_;
    QVector<int> outlineFlat_;        // preorder row order (the READ order)
    QString outlineSummary_;
    bool outlineBusy_ = false;
    int outlineRetry_ = 0;              // the bounded still-starting wait
    int outlineGeneration_ = 0;       // retires SUPERSEDED outline pulls
    QTimer* outlineDebounce_ = nullptr; // app-side, 600 ms (the refresh
                                        // policy belongs to the outline)

    QTabWidget* tabs_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QTreeView* projectTree_ = nullptr;
    QFileSystemModel* fileModel_ = nullptr; // Qt-parented (the window owns
                                            // it; fwd-decl suffices in the
                                            // header)
    QTreeWidget* resultsTree_ = nullptr;
    QLineEdit* searchEdit_ = nullptr;
    QDockWidget* searchDock_ = nullptr;

    // The car I2 overlays (plain children; hidden until a chord/door
    // raises them — see the ranking law above the doors):
    QWidget* quickOpenPop_ = nullptr;
    QLineEdit* quickOpenEdit_ = nullptr;
    QListWidget* quickOpenList_ = nullptr;
    QWidget* palettePop_ = nullptr;
    QLineEdit* paletteEdit_ = nullptr;
    QListWidget* paletteList_ = nullptr;
    QVector<int> quickOpenRows_;  // pool indices, list-row-aligned
    QVector<int> paletteRows_;    // registry indices, list-row-aligned
    QString quickOpenSummary_;
    QVector<Command> commands_;

    // The quick-open file pool — the engine's LIST face (startList).
    std::unique_ptr<qmn::search::SearchSession> pool_;
    QStringList poolFiles_;   // absolute, walk order
    QStringList poolDisplay_; // project-relative display strings (the
                              // fuzzy haystack rides THIS — what the
                              // user reads is what the scorer scores)
    bool poolWalking_ = false;
    QString poolPendingRoot_; // a restart requested mid-walk (openProject
                              // during a running walk)

    // GATE 7 car S — the quick-open box's '@' face (the SYMBOL pool). The
    // rows are the server's answer in WIRE units; the decode to model
    // positions happens at ACTIVATION, against the target document's then
    // current mirror (the file may have been closed at answer time, and a
    // decode against a mirror that no longer exists would pose stale
    // geometry as current — the outline's honesty law, spent at the click).
    struct SymbolRow {
        QString uri;      // the answer's location uri (file:// — the fake
                          // and the hub both speak file paths as uris)
        QString name;     // the symbol name (the server's OWN order rides)
        QString container;// containerName when the answer carried one
        int wireLine = 0; // location.range.start, WIRE units — decoded
        int wireChar = 0; // at activation, never at answer time
    };
    bool quickOpenSymbolMode_ = false; // the CURRENT rank is the '@' face
    bool symbolBusy_ = false;          // an ask is on the wire
    QVector<SymbolRow> symbolRows_;    // list-row-aligned, server order
    int symbolGeneration_ = 0;         // retires SUPERSEDED '@' asks
    int symbolRetry_ = 0;              // the bounded still-starting wait

    std::unique_ptr<qmn::glue::ProjectSession> session_;
    std::unique_ptr<qmn::glue::LspHub> hub_;
    std::unique_ptr<qmn::search::SearchSession> search_;

    QString projectRoot_;
    QString searchSummary_;
    // The flattened (fileIndex, lineIndex-in-that-file) per result row,
    // index-aligned with resultsTree_ leaves and activateSearchResult:
    QVector<QPair<int, int>> resultRows_;
    QVector<qmn::search::FileMatch> results_; // the FileMatch set the
                                              // rows index
};

} // namespace qmn::app
