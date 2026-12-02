// GATE 5 car U2 machine U2-3: THE SETTINGS CHAIN — who reads WHICH settings file,
// in what order, and what a defect in a human's file DOES to the read.
//
// WHY THIS IS ITS OWN TU (the `GitFace` precedent, car I5): the window's header stays
// free of the reader's records, `tst_ide` drives the chain through the window's doors
// alone, and the vocabulary of refusals lives in exactly ONE translation unit — the
// same reason the git refusals, the rename refusals and the save refusals each got
// their own home: a name produced in two places is a name that drifts.
//
// THE FOUR LAYERS, as the car opening's precedence table froze them (PLAN's "Car U2"
// record, answer 4, re-stated in the machine's opening record):
//   0. the VIEW's own defaults (`CodeEditorOptions` / `CodeEditorTheme`) — never
//      absent, the floor, and NOT a file: this TU starts from a default-constructed
//      `EditorSettings`, which the demo's tripwire already pins to the fresh editor's
//      live values, so the floor cannot drift here without failing CI;
//   1. the app file, ONE path: `$XDG_CONFIG_HOME/qmn-ide-demo/settings.json`, and when
//      `XDG_CONFIG_HOME` is UNSET (a state a real desktop HAS) the XDG base the
//      owner's single path implies: `$HOME/.config/qmn-ide-demo/settings.json`. The
//      path is hand-built on purpose: `QStandardPaths::standardLocations(ConfigLocation)`
//      answers a DIFFERENT location (`~/.config` + the application/organisation name),
//      i.e. using Qt's helper would silently MOVE the file out of the face the owner
//      approved (measured at this machine's opening, PLAN's U2-3 block);
//   2. the project file `.qmn/settings.json`, in the ONE config door's home the window
//      already knows (the `lsp.json`/`tasks.json` layout precedent);
//   3. an EXPLICIT `--settings <file>` from the CLI, whose absence makes the ASK
//      impossible (the `--git-report` posture) while a malformed one is a refusal.
//
// ABSENCE IS NOT AN ERROR for layers 1 and 2 (the table's own face column), so there
// is deliberately NO `settings-absent` refusal name — "the layer was not there" is a
// STATUS, and the summary says which layers RAN. A file that EXISTS but cannot be read
// is a different thing and refuses as `settings-unreadable`.
//
// THE THREE LAWS THE OWNER ANSWERED (2026-12-02, PLAN's U2-3 answer set), as code:
//   * WHOLE-FILE REFUSAL: a settings document is read whole or contributes NOTHING.
//     A half-applied template is the same lie as a half-registry of tasks (the
//     `tasks.json` posture this window already froze), so the reader builds a
//     COMPLETE layer first and only then merges it;
//   * AN UNKNOWN KEY REFUSES THE WHOLE FILE BY NAME. This is a DELIBERATE DIVERGENCE
//     from `tasks.json`, which IGNORES unknown keys (an extra task key may belong to
//     another tool; a settings key is vocabulary a HUMAN typed) — recorded as a
//     divergence, not a copy;
//   * FIELD-BY-FIELD MERGE: every layer names only the fields it carries, and the
//     merge applies those fields onto the accumulated state. A REFUSED layer
//     contributes nothing, which is a DIFFERENT claim from a valid layer
//     contributing all of it (the answer set's own sentence, because the two readings
//     are easy to conflate and impossible to un-conflate once a user's file is in play).
//
// THE FACE A DUPLICATE KEY GETS: NONE, and the ABSENCE is pinned. `{"a":1,"a":2}`
// parses with NO error and yields ONE key holding the LAST value (measured) — the
// format has no duplicate face, and inventing a refusal for it would be exactly the
// class of thing this gate refuses. What the reader owes instead is its OWN key set
// from `QJsonObject::keys()`, which is what the unknown-key scan reads.
//
// WHY THE READER NEVER TRUSTS A `toX()`: `QJsonValue` has ONE numeric kind (80, 80.0
// and 80.5 are the same kind — an integer field's wholeness is arithmetic, not a type
// check) and `toBool()`/`toInt()`/`toString()` COERCE SILENTLY (`toBool()` is false
// for a number AND for a string; `toInt(-7)` on `80.5` answers -7). Every field here
// tests the KIND it wants and refuses by name otherwise, or a file of the wrong
// shapes would "apply" as garbage (measured at this machine's opening).
//
// WHO OWNS THE RANGE OF A NUMBER: the VIEW does. `setTabStopWidth` clamps to >= 1,
// `setLongLineRulerColumn` clamps negatives to 0 ("negatives mean off, not mirror"),
// `setZoomFactor` clamps to the editor's own private bounds — so the reader refuses
// only what the FORMAT cannot mean (a non-whole value in an integer field, a
// non-positive font size, a wrong kind), and NEVER invents a range bound the view has
// not claimed: a private clamp is a cost/behaviour policy, not a number this layer is
// allowed to chase (car I5's `kBaseDebounceMs` law, spent on a settings reader).
//
// QtCore ONLY (like `GitFace`): the font half is a `QFont` DEFINITION built from
// family/pixelSize/hinting — no widget, no paint call, no view object touched. The
// APPLY half is not this TU's business at all: it rides the EXISTING
// `applySettings`/`collectSettings` doors (car U0's mirrored pair), so this machine
// adds ZERO public view API.

#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

#include "app/EditorSettings.hpp"

namespace qmn::app {

// THE CHAIN: stateless, synchronous, ONE pass. It never writes a settings file (the
// never-write law, car U0's `.clangd` posture) and never runs on a timer or a watcher
// (the owner's answer 4: the triggers are the project-open door and ONE explicit
// re-read door — the session's no-timer stance and car I5's no-watcher stance, both
// carried by name into the settings face).
class SettingsChain {
public:
    // The layers in the precedence order the table froze. The layer identity is part of
    // the face: the SAME refusal name read at a DIFFERENT layer is a different story
    // for the human, and the summary prints layer + path + name + reason together.
    enum class Layer { App, Project, Explicit };

    // A layer's OUTCOME. `Absent` is not a failure and carries no refusal name (the
    // table's "absence is not an error" column); `Skipped` means the explicit layer was
    // never ASKED for (no `--settings`), which is also not an error.
    enum class LayerStatus { Applied, Absent, Skipped, Refused };

    struct LayerReport {
        Layer layer = Layer::App;
        QString path;                       // empty when the path could not be computed
        LayerStatus status = LayerStatus::Absent;
        int fields = 0;                     // fields this layer CONTRIBUTED (counted,
                                            // shown — the counted-face law)
        QString refusal;                    // the bare NAME, e.g. "settings-unknown-key"
        QStringList reasons;                // the field/key-level truth behind the name
    };

    // THE EXPLICIT LAYER — the CLI's `--settings <file>`. An empty path means "not
    // asked" (QCommandLineParser answers an unset option as an empty string, measured;
    // `isSet` is the asked-or-not reading, and the app keeps BOTH: asked-but-missing is
    // `settings-missing-file`, never asked is `Skipped`).
    void setExplicitFile(const QString& path) { explicit_ = path; }
    QString explicitFile() const { return explicit_; }

    // The app layer's path, computed from the environment at ASK time (never cached:
    // `XDG_CONFIG_HOME` is an environment fact a test swaps, and a cached path is how a
    // swapped-and-restored leg starts pinning the wrong layer). Empty when neither
    // `XDG_CONFIG_HOME` nor `HOME` can be read — the layer is then Absent with a NAMED
    // reason and an empty path, because "we do not know where to look" is a different
    // truth from "we looked and it was not there".
    QString appSettingsPath() const;

    // THE ONE PASS. `projectSettingsPath` is the project layer's path (empty = no
    // project root, so that layer is Absent). Returns the MERGED settings built on the
    // default-constructed `EditorSettings` floor; `reports` gets one entry per layer in
    // precedence order. The return is false ONLY when the ask itself was impossible —
    // the explicit layer was asked for and is missing or unreadable; refusals of the
    // discovered layers do NOT make the ask impossible, they run on the layers below
    // (the table's "run on the layers below" column).
    bool read(const QString& projectSettingsPath,
              EditorSettings* merged,
              QVector<LayerReport>* reports) const;

    // THE SENTENCE, built in exactly ONE place (the git-summary / save-summary law:
    // the status bar, the palette printout and the test pins all read THIS string and
    // nothing else). It lists every layer with its outcome, and a refusal prints its
    // NAME plus the offending key/field — a face a test can read as data and a human
    // can act on.
    QString summary(const QVector<LayerReport>& reports) const;

    // The refusal NAMES this layer can produce, as a read door for the pin (the
    // vocabulary-as-data law: a test asserts the SET, it does not scrape a comment).
    static QStringList refusalNames();

private:
    QString explicit_;
};

} // namespace qmn::app
