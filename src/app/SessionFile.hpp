// GATE 5 car U2 machine U2-4: THE SESSION FILE — what a project remembers about
// the tabs it had, who writes it, when, and what a broken one DOES to the restore.
//
// WHY THIS IS ITS OWN TU (the `GitFace` and `SettingsChain` precedent): the window's
// header stays free of the reader's records, `tst_ide` drives the session through the
// window's doors alone, and the vocabulary of refusals lives in exactly ONE
// translation unit — a name produced in two places is a name that drifts. QtCore
// ONLY: no widget, no view object, no `IdeWindow` type. THIS TU NEVER touches a tab:
// it turns a project root + a list of plain records into bytes and back. The window
// owns the policy (which tabs, when, which caps) and the arithmetic of applying the
// answer; this TU owns the FILE and its faces.
//
// THE FILE: `<project root>/.qmn/session.json`, the ONE file the app writes in `.qmn/`
// (car U2 answer 3; the other three `.qmn/` names — `lsp.json`, `tasks.json`,
// `settings.json` — are HUMAN files the app only reads, and the U2-3 never-write law
// keeps it that way). It is deliberately NOT gitignored: the app hides its OWN file
// from the tree paint and from the rename-pairing candidates instead (the gate's law,
// "the status face knows its own file and does not paint it"), and the exclusion's
// NARROW scope — only what the app writes — is the owner's answer 2 of 2026-12-03.
//
// WHAT A TAB RECORD CARRIES, and nothing else (the owner's Ф4 answer at this
// machine's opening): path, order, caret, scroll anchor, and ONE `active` flag for the
// window. NO fold state, deliberately: a fold list written yesterday can be invalid
// over today's bytes, and `toggleFold` asks the view to hide one boundary, so
// restoring folds would manufacture state that no longer exists (the absence is
// pinned by the round-trip pins — the record carries the reason).
//
// THE PATH FACE, the owner's own words (answer 4, 2026-12-03): «Относительные для
// файлов внутри папки проекта. Для остальных абсолютные. Различать по префиксу "./"».
// So a path under the project root is stored root-relative carrying a leading `./`, a
// path outside it is stored absolute, and the PREFIX is how the reader tells the two
// apart. The reader never guesses: a `./` token is joined to the root and cleaned, and
// if it lands outside the root after cleaning (`../` tricks) that is a FORMAT defect
// — `session-bad-value` — because the machine never writes one; a token that is
// neither `./…` nor `/…` is the same name.
//
// THE TWO VERSIONS ARE DIFFERENT THINGS and neither is borrowed:
//   * `kFormatVersion` — THIS FILE's schema, our own number, refuse-by-name when a
//     file carries a different one (an unreadable future schema must not be half-read);
//   * `kStateVersion` — the `QMainWindow` dock-state STREAM version, written INTO the
//     file and handed back as a PAIR to `restoreState(bytes, kStateVersion)`. The
//     face was measured at this opening (PLAN's U2-4 block): `saveState()` stamps
//     version 0 of its own accord, and `restoreState(stream, -1)` answers FALSE and
//     restores NOTHING — so a version test that passes a sentinel it does not control
//     reads a FALSE that means nothing. The app writes an EXPLICIT version and hands the
//     file's OWN stored number back to `restoreState` against the bytes that came with
//     it, and `restoreState` returning FALSE is the whole reading of the dock block:
//     `session-state-version`. The app never decodes Qt's stream.
//
// THE READ POSTURE, one law shared with the settings chain (the owner's Q4 answer set,
// the U2-3 answers ride here unchanged): ABSENCE IS NOT AN ERROR (a project that was
// never opened has no file, and there is deliberately NO `session-absent` name — the
// status IS the face); a file that exists but cannot be read refuses as
// `session-unreadable`; a malformed document refuses WHOLE-FILE by name
// (`session-malformed-json` for a parse error or a non-object root — ONE name for both
// halves, exactly as settings), and an UNKNOWN KEY refuses the WHOLE FILE
// (`session-unknown-key`), because the file is machine-written and a human hand-fix
// that invents a key is a defect, not a dialect. A DUPLICATE key gets NO name (JSON has
// no duplicate face — car U2-3's measured law, re-spent here).
//
// THE WRITE POSTURE, deliberately SIMPLER than the save face's (a RECORDED
// DIVERGENCE, not an oversight): the save door is a HUMAN act, so U2-2 keyed its
// refusals by STAGE plus Qt's own error kind (five names, each measured). A session
// write is an APP side effect that NEVER blocks the switch it belongs to, so it carries
// ONE name — `session-write-failed` — with Qt's own sentence riding the reasons list.
// `session-permission` and the four stage names are deliberately ABSENT: no producer
// here, and a name with no producer is exactly the class this gate refuses (U2-2's
// `save-permission` lesson).
//
// THE CAPS (the owner's answer 5: the cap bites on BOTH sides, each counted): the
// number itself is NOT this TU's to own — the window hands `maxTabs` in (the
// `kSessionMaxTabs` constant lives where the cost is paid, car I4's cap law) and this
// TU counts and reports what it dropped, on the write side AND on the read side. A cap
// is a COUNTED NUMBER in the summary, deliberately NOT a refusal NAME, and the ghost
// name `session-cap` stays out (I4's skip-face posture: "ещё N не восстановлено" is a
// count, not a verdict).
//
// THE ONE UMBRELLA FACE for a listed tab that cannot be opened — gone from disk, a
// directory, unreadable, a broken path: `session-tab-skipped`, COUNTED with its paths
// listed (the owner's Ф2 answer, which REJECTED per-cause names because part of that
// machinery has no producer). The restore proceeds over the rest: one dead row never
// strands a person's whole session.

#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

namespace qmn {
namespace app {

class SessionFile {
public:
    // THIS FILE's schema version. Written always; read refuses LOUDLY for any other
    // value (`session-bad-value`, with the number in the reasons list).
    inline static constexpr int kFormatVersion = 1;

    // The dock-state stream version, written into the file and handed BACK to
    // `restoreState(bytes, stored)` as the PAIR that belongs to those exact bytes. It
    // rides INSIDE the file so the pairing survives the round trip: the app NEVER lets
    // `QMainWindow` pick this number itself (the default form stamps whatever Qt wants
    // and the reader cannot tell a stale stream from a fresh one), and the app never
    // GUESSES it on the way back either — the file says which version wrote the bytes,
    // and the FALSE `restoreState` answers against that pairing IS the face
    // (`session-state-version`), with no future-Qt lore baked in.
    inline static constexpr int kStateVersion = 1;

    // ONE TAB as the file stores it. `token` is the owner's path form (`./rel` inside
    // the project folder, absolute outside it); the caret is line/col (0-based UTF-16
    // units, the whole project's convention) and `firstVisible` is the SCROLL ANCHOR:
    // the model line that was at the top of the view (the view's OWN read door
    // `firstVisibleLine()`, stored as a LINE because the exported surface has no way
    // to SET a pixel offset — the named absence in PLAN's U2-4 record).
    struct Tab {
        QString token;
        QString path; // the ABSOLUTE path this token resolves to (read side: filled in;
                      // write side: supplied by the window, and this TU turns it into
                      // `token`)
        int line = 0;
        int col = 0;
        int firstVisible = 0;
    };

    // The whole document. The READ side fills `activeToken` (the file's own token
    // form); the WRITE side fills `activePath` (absolute, straight from the tab strip)
    // and this TU turns it into a token. Both are empty when the project has no tabs.
    // Keeping the two forms apart is what stops a writer from feeding the reader's
    // spelling back into itself and calling the round trip a proof.
    struct Data {
        QVector<Tab> tabs;
        QString activeToken; // read side
        QString activePath;  // write side
        int stateVersion = kStateVersion;
        QByteArray dockState; // raw Qt stream bytes (base64 in the file)
    };

    // A read's or a write's OUTCOME, one row of the face. `status` distinguishes the
    // three readings a caller must not conflate: the file was NOT THERE (not an
    // error), it was READ and trusted, or it REFUSED.
    enum class Status { Absent, Applied, Refused, Written, WriteRefused };

    struct Report {
        Status status = Status::Absent;
        QString path;
        QString refusal;          // the bare NAME, e.g. "session-unknown-key"; "" = none
        QStringList reasons;      // the key/row-level truth behind the name (bounded)
        int tabs = 0;             // tabs read (trusted) / tabs written
        int capSkipped = 0;       // dropped by `maxTabs`, on THIS side of the door
        // NOTE WHAT IS NOT HERE: a `tabSkipped` count. `session-tab-skipped` is the face
        // for a row the APP could not OPEN, and only the window can learn that — this TU
        // never opens a file, so a skip field here would be a number this reader could
        // only guess at. The count and the paths live in `IdeWindow`'s own mirror.
        bool stateCarried = false;   // the file had a dock block at all
        bool stateRestored = false;  // and the window's restoreState said YES
        QStringList notes;           // non-refusal truths (e.g. "0 tabs", "active: …")
    };

    // THE FILE'S PATH for a project root ("" when the root is empty — "we do not know
    // where to look" is a different truth from "we looked and it was not there").
    static QString pathFor(const QString& projectRoot);

    // THE ONE READ. Returns TRUE when the file's content is TRUSTWORTHY (which
    // includes an ABSENT file: an empty `Data` with `Status::Absent`), FALSE when it
    // REFUSED — the caller acts on `report.status`, because the bool alone cannot tell
    // "nothing to restore" from "the file refused". Tokens are resolved against
    // `projectRoot` and every resolved path lands in `out->tabs[i].path` absolute.
    // `maxTabs` clamps the read and the excess is COUNTED into `capSkipped`.
    static bool read(const QString& projectRoot, int maxTabs, Data* out, Report* report);

    // THE ONE WRITE. The window supplies absolute paths plus the caret/anchor numbers
    // and the dock block; this TU builds the tokens (owner's `./` rule), caps the list
    // (`capSkipped` counts what was dropped) and writes ATOMICALLY — temp file in the
    // target's own directory + one rename (car U2-2's `QSaveFile` shape, because a half
    // written session file is a broken session file). Returns TRUE on `Status::Written`,
    // FALSE on `Status::WriteRefused` with `session-write-failed`.
    static bool write(const QString& projectRoot, int maxTabs, const Data& data,
                      Report* report);

    // The refusal NAMES this TU can produce, as a read door for the pin (the
    // vocabulary-as-data law: a test asserts the SET, it does not scrape a comment).
    static QStringList refusalNames();

    // The token form of `absPath` under `projectRoot` (exposed for the pins: this is
    // the owner's rule, and a pin that only round-trips it cannot tell a token bug from
    // a reader bug).
    static QString tokenFor(const QString& projectRoot, const QString& absPath);

    // THE NAMES THE WINDOW MUST WEAR without re-spelling them. The window computes
    // WHETHER a face applies (it holds `restoreState`'s bool, and it counts the rows it
    // could not open) and reads the NAME from HERE — a name spelled in two places is a
    // name that drifts (car I5's two-sources fare, paid in advance).
    static QString nameStateVersionFace();
    static QString nameTabSkippedFace();

    // NOTE WHAT THIS TU DELIBERATELY DOES NOT OWN: the SENTENCES. The reader ships NAMES
    // and the window composes the phrase, exactly as car I5 split the git face
    // (`GitFace` names, `gitFaceSentence`/`gitSummary` phrase). A phrase builder in BOTH
    // places is the two-sources defect that car paid for, so there is no `summary` door
    // here and the reader has no `faceSentence` door either — the one sentence lives in
    // `IdeWindow::sessionSummary()`.
};

} // namespace app
} // namespace qmn
