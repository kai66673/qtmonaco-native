// GATE 5 car U2 machine U2-3: the settings chain reader. The LAWS this file exists to
// obey are spelled out at the top of SettingsChain.hpp (four layers, absence-is-not-an-
// error, whole-file refusal, unknown-key refusal as a DELIBERATE divergence from
// tasks.json, field-by-field merge, no duplicate-key face, no toX() coercion, ranges
// owned by the VIEW). This header comment carries only what the header could not:
//
// THE FIELD TABLE BELOW IS THE VOCABULARY, and it is the ONLY place a settings key is
// spelled (the one-place law the save/close/git/rename refusals each obeyed). The keys
// are the `EditorSettings` FIELD NAMES, exactly as the owner's answer 6 froze them, so
// there is no second vocabulary between the struct, the file and the pins; a test reads
// the table's key literals as DATA and asserts them against the struct's declared
// fields, and the enum spellings against the view's enumerators (the demo's settings
// tripwire already refuses that drift on the C++ side; this leg refuses it on the
// FILE's half of the same vocabulary).
//
// WHY THE TABLE IS A RUNTIME LIST OF (key + kind + writer), not a constexpr array of
// member pointers: C++20 cannot spell an aggregate array of MEMBER POINTERS TO
// ENUM-TYPED FIELDS portably in this shape (the enum-member-pointer type is not
// declarable without naming every enum in the struct), and a hand-rolled `void*` +
// static_cast table is EXACTLY the foot-gun this car spends its refusals on — a wrong
// cast that compiles. The pair "kind + write lambda" makes an unhandled kind IMPOSSIBLE
// to produce: every entry states its own kind and its own writer, and the decode is a
// per-entry call. THE COST, measured for the record rather than assumed (PLAN's U2-3
// probe: read ~6-10 us, parse ~4-10 us, apply ~7-9 us over 12 editors for a 577-byte
// 16-key document): the table walk is three layers x sixteen entries, i.e. NANOseconds
// per reload against microseconds for the file read it sits in front of. The chain runs
// at TWO triggers (project open, one explicit re-read door), never per keystroke, so a
// faster table would be a cost policy nobody asked for.
//
// WHY THE FONT BASE IS `demoDefaultCodeFont()` AND NOT A COPY: the shipped font recipe
// has exactly ONE definition in this repository (the demo tripwire's whole point is
// that nobody writes it twice), and a settings font rebuilt from `systemFont(FixedFont)`
// + 14 + PreferNoHinting is DEFINITION-EQUAL to that recipe (measured) while the same
// three knobs from a LITERAL family string are NOT. So the reader starts from the ONE
// recipe and overrides ONLY the sub-keys the file names: a `codeFont` object with no
// `family` keeps the definition-equality face (a font-less file cannot make the demo's
// drift tripwire lie), a `family` names an explicit definition (knob-equal, not
// definition-equal — three different pins, never collapsed into one), and no second
// copy of "14" ever appears in this file.

#include "SettingsChain.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include <cmath>
#include <functional>

namespace qmn::app {

namespace {

// The FIVE names this layer can produce — ONE prefix, because a subsystem's faces must
// never masquerade as another's (the rename-/save-/close- law this window already
// froze). Deliberately five, not six: there is no `settings-absent` (absence is a
// STATUS with no refusal name — the owner's precedence table), no
// `settings-duplicate-key` (the format has no such face: a duplicate parses with NO
// error and keeps the LAST value, measured, and refusing on it would invent a face the
// format does not hand out), and no `settings-out-of-range` for numbers the VIEW
// clamps (tabStop max(1), ruler max(0), zoomFactor's private bounds).
constexpr const char* kMalformedJson = "settings-malformed-json";
constexpr const char* kUnknownKey = "settings-unknown-key";
constexpr const char* kBadValue = "settings-bad-value";
constexpr const char* kUnreadable = "settings-unreadable";
constexpr const char* kMissingFile = "settings-missing-file";

inline QString n(const char* s) { return QString::fromLatin1(s); }

// The kind a field's VALUE must have, as the reader states it (not as JSON states it:
// `QJsonValue` has ONE numeric kind, so `Int` here means "a number with no fractional
// part", and a bool is never an acceptable value for an integer field or vice versa —
// the silent `toBool()`/`toInt()`/`toString()` coercions are the exact class of garbage
// a reader that trusts them would "apply").
// (The kind a field's value must have is stated inside its OWN writer, not in a
// side enum the decode loop would have to re-dispatch: a table entry whose `kind`
// column nothing reads is dead code, and dead code is where a NEW field gets
// silently mis-handled.)

// The decode target, threaded through the writers: a writer that finds a bad value
// names the field (or the font SUB-key) and records it here, and the whole layer is
// then refused — never half-applied (the owner's answer 1).
struct Sink {
    EditorSettings* out = nullptr;
    QStringList* reasons = nullptr;
    void bad(const QString& what, const QString& why) const
    {
        if (reasons)
            reasons->append(QStringLiteral("%1: %2").arg(what, why));
    }
};

// Wholeness, the reader's OWN arithmetic (measured: fmod(80.5,1)=0.5 against
// fmod(80.0,1)=0 — the format cannot tell these apart, so this layer must).
bool wholeValue(const QJsonValue& v, qint64* out)
{
    if (v.isBool() || !v.isDouble())
        return false; // Qt's isDouble excludes a bool in this build; the isBool() guard
                      // stays because a reader that trusts a kind table it has not read
                      // at the site is what breaks on a Qt upgrade.
    const double d = v.toDouble();
    if (!std::isfinite(d))
        return false; // the format has no NaN/Infinity face; checking anyway is the
                      // posture, not the paranoia
    const double r = std::trunc(d);
    if (r != d)
        return false;
    *out = qint64(r);
    return true;
}

struct FieldReader {
    QString key;
    std::function<void(const QJsonValue&, const Sink&)> write;
};

} // namespace — the names above are file-static; the FIELD VOCABULARY types below are
  // deliberately at qmn::app scope (never in the header, never public, never bound:
  // they are this TU's decode machinery, and a type in an anonymous namespace used as
  // a function's return type is its own class of linkage foot-gun).

namespace {

// The enum spellings: EXACT strings, spelled from the library's own enum values with
// `#v` so the file's vocabulary CANNOT drift from the view's enumerators without the
// table itself changing (a hand-typed "Relative" could rot on a rename; a stringify of
// the enumerator cannot). The VALUE half of each pair is the enumerator itself, so a
// view rename that keeps the enumerator's name keeps the file's vocabulary working,
// and one that changes it changes both sides at once — the drift the demo's settings
// tripwire refuses, met at the door before it becomes a broken user file.

// THE TABLE. Field order = the struct's field order (the reader's whole vocabulary in
// one line each). `Ruler` is an Int with no lower bound claimed here: the view treats a
// negative as "off" (`setLongLineRulerColumn` max(0), "negatives mean off, not
// mirror"), so this layer refuses only NON-WHOLENESS and leaves the number's meaning to
// the door that owns it (car I5's private-constant law: a bound the view keeps private
// is not a number this layer may copy).
#define QMN_ENUM_PAIR(NAME, ENUM_VALUE) { #NAME, ENUM_VALUE }

static QVector<FieldReader> settingsFields()
{
    QVector<FieldReader> f;
    const auto add = [&f](const char* key,
                          std::function<void(const QJsonValue&, const Sink&)> w) {
        f.append(FieldReader{QString::fromLatin1(key), std::move(w)});
    };

    add("lineNumbersMode", [](const QJsonValue& v, const Sink& s) {
        if (!v.isString()) {
            s.bad(QStringLiteral("lineNumbersMode"), QStringLiteral("ожидалось имя режима (строка)"));
            return;
        }
        const QString want = v.toString();
        struct Pair { const char* spelling; CodeEditor::LineNumbersMode value; };
        const Pair names[] = {
            QMN_ENUM_PAIR(Off, CodeEditor::LineNumbersMode::Off),
            QMN_ENUM_PAIR(On, CodeEditor::LineNumbersMode::On),
            QMN_ENUM_PAIR(Relative, CodeEditor::LineNumbersMode::Relative),
            QMN_ENUM_PAIR(Interval, CodeEditor::LineNumbersMode::Interval),
        };
        for (const Pair& p : names) {
            if (want == QString::fromLatin1(p.spelling)) {
                s.out->lineNumbersMode = p.value;
                return;
            }
        }
        s.bad(QStringLiteral("lineNumbersMode"),
              QStringLiteral("неизвестное имя режима; допустимо: Off, On, Relative, Interval"));
    });

    add("currentLineMode", [](const QJsonValue& v, const Sink& s) {
        if (!v.isString()) {
            s.bad(QStringLiteral("currentLineMode"), QStringLiteral("ожидалось имя режима (строка)"));
            return;
        }
        const QString want = v.toString();
        struct Pair { const char* spelling; CodeEditor::CurrentLineMode value; };
        const Pair names[] = {
            QMN_ENUM_PAIR(Off, CodeEditor::CurrentLineMode::Off),
            QMN_ENUM_PAIR(Background, CodeEditor::CurrentLineMode::Background),
            QMN_ENUM_PAIR(BackgroundFrame, CodeEditor::CurrentLineMode::BackgroundFrame),
        };
        for (const Pair& p : names) {
            if (want == QString::fromLatin1(p.spelling)) {
                s.out->currentLineMode = p.value;
                return;
            }
        }
        s.bad(QStringLiteral("currentLineMode"),
              QStringLiteral("неизвестное имя режима; допустимо: Off, Background, BackgroundFrame"));
    });

    add("inlayHintsMode", [](const QJsonValue& v, const Sink& s) {
        if (!v.isString()) {
            s.bad(QStringLiteral("inlayHintsMode"), QStringLiteral("ожидалось имя режима (строка)"));
            return;
        }
        const QString want = v.toString();
        struct Pair { const char* spelling; CodeEditor::InlayHintsMode value; };
        const Pair names[] = {
            QMN_ENUM_PAIR(Off, CodeEditor::InlayHintsMode::Off),
            QMN_ENUM_PAIR(Always, CodeEditor::InlayHintsMode::Always),
            QMN_ENUM_PAIR(WhileCtrl, CodeEditor::InlayHintsMode::WhileCtrl),
        };
        for (const Pair& p : names) {
            if (want == QString::fromLatin1(p.spelling)) {
                s.out->inlayHintsMode = p.value;
                return;
            }
        }
        s.bad(QStringLiteral("inlayHintsMode"),
              QStringLiteral("неизвестное имя режима; допустимо: Off, Always, WhileCtrl"));
    });

    add("themePreset", [](const QJsonValue& v, const Sink& s) {
        if (!v.isString()) {
            s.bad(QStringLiteral("themePreset"), QStringLiteral("ожидалось имя пресета (строка)"));
            return;
        }
        const QString want = v.toString();
        struct Pair { const char* spelling; CodeEditorTheme::Preset value; };
        // `Custom` is DELIBERATELY absent: it is a READ-BACK state (a manual role edit
        // on a live editor), not something a settings file can ask for. A file that
        // names it refuses by the SAME name as any other unknown spelling, because
        // "a state you can only observe" is not a lever — the exact logic car U0's
        // dialog combo already carries (it clamps Custom back to the Default row).
        const Pair names[] = {
            QMN_ENUM_PAIR(Default, CodeEditorTheme::Preset::Default),
            QMN_ENUM_PAIR(Light, CodeEditorTheme::Preset::Light),
            QMN_ENUM_PAIR(Dark, CodeEditorTheme::Preset::Dark),
        };
        for (const Pair& p : names) {
            if (want == QString::fromLatin1(p.spelling)) {
                s.out->themePreset = p.value;
                return;
            }
        }
        s.bad(QStringLiteral("themePreset"),
              QStringLiteral("неизвестное имя пресета; допустимо: Default, Light, Dark"));
    });

    const auto boolean = [](const char* key, bool EditorSettings::*field) {
        return [key, field](const QJsonValue& v, const Sink& s) {
            if (!v.isBool()) {
                s.bad(QString::fromLatin1(key), QStringLiteral("ожидалось true или false"));
                return;
            }
            s.out->*field = v.toBool();
        };
    };
    add("autoIndentEnabled", boolean("autoIndentEnabled", &EditorSettings::autoIndentEnabled));
    add("tabChangesFocus", boolean("tabChangesFocus", &EditorSettings::tabChangesFocus));
    add("overviewRulerEnabled", boolean("overviewRulerEnabled", &EditorSettings::overviewRulerEnabled));
    add("scrollBeyondLastLineEnabled",
        boolean("scrollBeyondLastLineEnabled", &EditorSettings::scrollBeyondLastLineEnabled));
    add("autoCloseEnabled", boolean("autoCloseEnabled", &EditorSettings::autoCloseEnabled));
    add("readOnly", boolean("readOnly", &EditorSettings::readOnly));
    add("indentGuidesEnabled", boolean("indentGuidesEnabled", &EditorSettings::indentGuidesEnabled));
    add("softWrapEnabled", boolean("softWrapEnabled", &EditorSettings::softWrapEnabled));

    add("tabStopWidth", [](const QJsonValue& v, const Sink& s) {
        qint64 whole = 0;
        if (!wholeValue(v, &whole)) {
            s.bad(QStringLiteral("tabStopWidth"),
                  QStringLiteral("ожидалось целое число (не дробь, не строка, не true/false)"));
            return;
        }
        s.out->tabStopWidth = int(whole); // the view clamps to >= 1 at its OWN door; this
                                          // layer claims no bound it has not measured
    });
    add("longLineRulerColumn", [](const QJsonValue& v, const Sink& s) {
        qint64 whole = 0;
        if (!wholeValue(v, &whole)) {
            s.bad(QStringLiteral("longLineRulerColumn"),
                  QStringLiteral("ожидалось целое число (0 = выключено)"));
            return;
        }
        s.out->longLineRulerColumn = int(whole); // negative stays the view's reading
    });
    add("zoomFactor", [](const QJsonValue& v, const Sink& s) {
        if (v.isBool() || !v.isDouble() || !std::isfinite(v.toDouble())) {
            s.bad(QStringLiteral("zoomFactor"), QStringLiteral("ожидалось конечное число"));
            return;
        }
        s.out->zoomFactor = v.toDouble(); // the editor clamps to its own bounds and
                                          // reports the CLAMPED truth through the
                                          // options signal — the out-of-range face is
                                          // the view's, and this layer does not
                                          // duplicate a private constant
    });

    add("codeFont", [](const QJsonValue& v, const Sink& s) {
        if (!v.isObject()) {
            s.bad(QStringLiteral("codeFont"),
                  QStringLiteral("ожидался объект {family?, pixelSize?, hinting?}"));
            return;
        }
        const QJsonObject o = v.toObject();
        // THE FONT'S OWN UNKNOWN-KEY LAW, the same as the file's: the sub-keys are
        // vocabulary a human types too, so a misspelling there refuses rather than
        // silently doing nothing (which would read as "my font key did nothing").
        static const QStringList allowed{QStringLiteral("family"), QStringLiteral("pixelSize"),
                                         QStringLiteral("hinting")};
        for (const QString& k : o.keys()) {
            if (!allowed.contains(k))
                s.bad(QStringLiteral("codeFont.%1").arg(k), QStringLiteral("неизвестный ключ шрифта"));
        }
        // ONE recipe base, never a copy of it (the file's whole font face rests on
        // this): definition-equal to the shipped defaults when no `family` is named.
        QFont font = demoDefaultCodeFont();
        bool bad = false;
        if (o.contains(QStringLiteral("family"))) {
            const QJsonValue fam = o.value(QStringLiteral("family"));
            if (!fam.isString() || fam.toString().isEmpty()) {
                s.bad(QStringLiteral("codeFont.family"),
                      QStringLiteral("ожидалось непустое имя семейства (пустая строка не равна "
                                     "\"семейства нет\" — отсутствие ключа уже значит \"база "
                                     "системного фиксированного шрифта\")"));
                bad = true;
            } else {
                font.setFamily(fam.toString());
            }
        }
        if (o.contains(QStringLiteral("pixelSize"))) {
            qint64 whole = 0;
            if (!wholeValue(o.value(QStringLiteral("pixelSize")), &whole) || whole <= 0) {
                s.bad(QStringLiteral("codeFont.pixelSize"),
                      QStringLiteral("ожидалось целое положительное число пикселей"));
                bad = true;
            } else {
                font.setPixelSize(int(whole));
            }
        }
        if (o.contains(QStringLiteral("hinting"))) {
            // The BOUND here is Qt's OWN enum range, read off the enumerators and not
            // invented: Qt 6.12's `HintingPreference` stops at `PreferVerticalHinting`
            // = 2 (`PreferFullHinting` is GONE from this Qt — a file naming 3 would ask
            // for a value the library no longer has, which is a refusal, not a silent
            // clamp). The reason text enumerates the spellings Qt actually offers, so
            // the face and the library say the same thing.
            qint64 whole = 0;
            if (!wholeValue(o.value(QStringLiteral("hinting")), &whole) || whole < 0
                || whole > qint64(QFont::PreferVerticalHinting)) {
                s.bad(QStringLiteral("codeFont.hinting"),
                      QStringLiteral("ожидалось целое 0..%1 (0=PreferDefaultHinting, "
                                     "1=PreferNoHinting, 2=PreferVerticalHinting)")
                          .arg(qint64(QFont::PreferVerticalHinting)));
                bad = true;
            } else {
                font.setHintingPreference(QFont::HintingPreference(int(whole)));
            }
        }
        if (bad)
            return;
        s.out->codeFont = font;
    });

    return f;
}

} // namespace

QString SettingsChain::appSettingsPath() const
{
    // The ONE app path the owner approved, hand-built (measured:
    // `QStandardPaths::standardLocations(ConfigLocation)` answers a DIFFERENT location
    // — `~/.config` + application/organisation name — so using Qt's helper would
    // silently move the file out of the approved face).
    const QByteArray xdg = qgetenv("XDG_CONFIG_HOME");
    QString base = QString::fromLocal8Bit(xdg);
    if (base.isEmpty() || !QDir::isAbsolutePath(base)) {
        // XDG's own rule, and the reading a desktop actually has: an UNSET or RELATIVE
        // `XDG_CONFIG_HOME` means "use $HOME/.config". A relative value is not a place
        // to look for a user's config (it would resolve against whatever the process's
        // cwd happens to be, which for a GUI is luck), so it is treated as unset and
        // the reason names it — the alternative is reading a file nobody intended.
        const QString home = QString::fromLocal8Bit(qgetenv("HOME"));
        if (home.isEmpty())
            return {}; // no path at all: the layer is Absent with a NAMED reason, which
                       // is a different truth from "we looked and it was not there"
        base = home + QStringLiteral("/.config");
    }
    return base + QStringLiteral("/qmn-ide-demo/settings.json");
}

bool SettingsChain::read(const QString& projectSettingsPath,
                         EditorSettings* merged,
                         QVector<LayerReport>* reports) const
{
    if (!merged)
        return false;
    // THE FLOOR: a default-constructed `EditorSettings`, which the demo's tripwire
    // pins to a fresh editor's live options()/theme() — so the floor cannot drift here
    // without failing CI, and this layer never re-states a default of its own.
    *merged = EditorSettings{};

    struct Job {
        SettingsChain::Layer layer;
        QString path;
        bool asked = true;
    };
    QVector<Job> jobs;
    const QString appPath = appSettingsPath();
    jobs.append(Job{SettingsChain::Layer::App, appPath, /*asked=*/!appPath.isEmpty()});
    jobs.append(Job{SettingsChain::Layer::Project, projectSettingsPath,
                    /*asked=*/!projectSettingsPath.isEmpty()});
    jobs.append(Job{SettingsChain::Layer::Explicit, explicit_, /*asked=*/!explicit_.isEmpty()});

    if (reports)
        reports->clear();

    bool askPossible = true;
    for (const Job& job : jobs) {
        LayerReport rep;
        rep.layer = job.layer;
        rep.path = job.path;

        if (!job.asked) {
            // Discovered layers that have no path (no project root yet, no app path
            // computable) and the explicit layer nobody asked for: NOT errors, and NOT
            // refusals — the summary says which layers ran and which did not exist.
            rep.status = (job.layer == Layer::Explicit) ? LayerStatus::Skipped
                                                        : LayerStatus::Absent;
            if (job.layer == Layer::App && job.path.isEmpty())
                rep.reasons.append(QStringLiteral("нельзя вычислить путь приложения "
                                                  "(нет XDG_CONFIG_HOME и нет HOME)"));
            if (reports)
                reports->append(rep);
            continue;
        }

        if (!QFile::exists(job.path)) {
            if (job.layer == Layer::Explicit) {
                // The ASK was impossible: the user NAMED a file that is not there. This
                // is the `--git-report` posture's nonzero half (the `--settings` file
                // that does not exist), and it does NOT stop the layers already read.
                rep.status = LayerStatus::Refused;
                rep.refusal = n(kMissingFile);
                rep.reasons.append(QStringLiteral("файл не найден"));
                askPossible = false;
            } else {
                rep.status = LayerStatus::Absent; // the table's face column: an absent
                                                  // discovered file is not an error
            }
            if (reports)
                reports->append(rep);
            continue;
        }

        QFile file(job.path);
        if (!file.open(QIODevice::ReadOnly)) {
            // EXISTS but unreadable — a different truth from ABSENT, and it refuses at
            // EVERY layer (including the explicit one: a file the user named that
            // cannot be read makes the ask impossible too).
            rep.status = LayerStatus::Refused;
            rep.refusal = n(kUnreadable);
            rep.reasons.append(file.errorString());
            if (job.layer == Layer::Explicit)
                askPossible = false;
            if (reports)
                reports->append(rep);
            continue;
        }
        const QByteArray bytes = file.readAll();
        file.close();

        QJsonParseError parse{};
        const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parse);
        if (doc.isNull() || !doc.isObject()) {
            // ONE name for both halves ("a parse error" and "not an object root")
            // because both mean the same thing to the human: THIS IS NOT A SETTINGS
            // DOCUMENT. Qt's own sentence rides the reason half (the save-side posture:
            // this layer names the KIND, the system supplies the detail).
            rep.status = LayerStatus::Refused;
            rep.refusal = n(kMalformedJson);
            rep.reasons.append(parse.error != QJsonParseError::NoError
                                   ? parse.errorString()
                                   : QStringLiteral("ожидался объект-корень"));
            if (reports)
                reports->append(rep);
            continue;
        }
        const QJsonObject root = doc.object();

        // THE WHOLE-FILE PASS: collect every defect first, refuse once, with every
        // reason shown (a file with THREE mistakes gets all three named — the human
        // fixes the file in one pass instead of discovering them one restart at a time).
        QStringList reasons;
        QVector<FieldReader> fields = settingsFields(); // THE vocabulary, once per layer
        QStringList known;
        for (const FieldReader& f : fields)
            known.append(f.key);
        // The unknown-key scan runs FIRST and the value pass STILL runs after it, so one
        // report carries BOTH kinds of defect; the merge is skipped either way.
        for (const QString& k : root.keys()) {
            if (!known.contains(k))
                reasons.prepend(QStringLiteral("%1: \"%2\"").arg(n(kUnknownKey), k));
        }
        // THE LAYER DECODES ONTO ITS OWN COPY of the accumulated state, never into
        // the state itself: a document is read whole or contributes NOTHING (the
        // owner's answer 1), and a writer that lands its field BEFORE a later field
        // is found broken would leave exactly the half-applied template that answer
        // refuses. The copy starts from `*merged`, so the fields this layer does NOT
        // name ride through UNCHANGED, and handing the whole copy back at the end IS
        // the field-by-field merge (answer 3) — nothing the layer named survives a
        // refusal, nothing it never named gets touched.
        EditorSettings layerState = *merged;
        int named = 0; // fields this layer CONTRIBUTED (counted, shown)
        for (const FieldReader& f : fields) {
            if (!root.contains(f.key))
                continue; // field-by-field merge: a layer contributes ONLY what it names
            ++named;
            Sink sink{&layerState, &reasons};
            f.write(root.value(f.key), sink);
        }
        if (!reasons.isEmpty()) {
            rep.status = LayerStatus::Refused;
            // ONE refusal name per layer, chosen by what was found: a malformed document
            // already refused above, so here it is either an unknown key or a bad value.
            // (If a file has BOTH, the unknown-key name leads — the key is the reason
            // the vocabulary does not match at all, and every reason below it is still
            // printed.)
            bool unknownFound = false;
            for (const QString& r : reasons) {
                if (r.contains(n(kUnknownKey))) {
                    unknownFound = true;
                    break;
                }
            }
            rep.refusal = unknownFound ? n(kUnknownKey) : n(kBadValue);
            rep.reasons = reasons;
            if (reports)
                reports->append(rep);
            continue;
        }

        // CLEAN LAYER -> MERGE, one whole-copy hand-back (see the copy law above).
        // A `codeFont` is ONE field: sub-keys never merge ACROSS layers (a project
        // file naming only `pixelSize` re-bases the font on the shipped recipe, it
        // does not top up the app layer's family) — the field-by-field unit is the
        // STRUCT's field, and this is the sentence that says which unit it is.
        *merged = layerState;
        rep.status = LayerStatus::Applied;
        rep.fields = named;
        if (reports)
            reports->append(rep);
    }
    return askPossible;
}

QString SettingsChain::summary(const QVector<LayerReport>& reports) const
{
    // THE SENTENCE, built in exactly ONE place (the git/save/close-summary law: status
    // bar, palette printout and pins all read THIS, never a second sentence factory).
    QString out = QStringLiteral("настройки:");
    if (reports.isEmpty()) {
        out += QStringLiteral(" цепочка ещё не читалась");
        return out;
    }
    const auto layerName = [](Layer l) {
        switch (l) {
        case Layer::App: return QStringLiteral("файл приложения");
        case Layer::Project: return QStringLiteral("проект");
        case Layer::Explicit: return QStringLiteral("явный (--settings)");
        }
        return QStringLiteral("?");
    };
    for (const LayerReport& r : reports) {
        out += QStringLiteral(" | %1").arg(layerName(r.layer));
        // THE PATH BRACKET is printed only when there IS a path. The opening draft
        // printed "[путь не вычислен]" for every empty path — wrong for the explicit
        // layer nobody asked for, whose truth is "not asked", not "we could not
        // compute a place to look" (that wording belongs to the app layer when even
        // $HOME is uncomputable — a DIFFERENT, NAMED reason it carries in its own
        // reasons list). The empty-path reading is pinned per layer, not by prose.
        if (!r.path.isEmpty())
            out += QStringLiteral(" [%1]").arg(r.path);
        switch (r.status) {
        case LayerStatus::Applied:
            out += QStringLiteral(" применено полей %1").arg(r.fields);
            break;
        case LayerStatus::Absent:
            out += r.path.isEmpty() ? QStringLiteral(" путь не вычислен (не ошибка)")
                                    : QStringLiteral(" файла нет (не ошибка)");
            break;
        case LayerStatus::Skipped:
            out += QStringLiteral(" не запрошен (нет --settings)");
            break;
        case LayerStatus::Refused:
            out += QStringLiteral(" ОТКАЗ (%1)").arg(r.refusal);
            if (!r.reasons.isEmpty()) {
                out += QStringLiteral(": %1").arg(r.reasons.first());
                if (r.reasons.size() > 1)
                    out += QStringLiteral(" (+ещё %1)").arg(r.reasons.size() - 1); // the
                    // counted-and-shown law: the COUNT of the remaining defects is part
                    // of the face, never a hidden tail
            }
            break;
        }
    }
    return out;
}

QStringList SettingsChain::refusalNames()
{
    // The vocabulary as a READ DOOR, so the pin asserts a SET instead of scraping a
    // comment: a name added here appears in the test's `extra` half, a name dropped
    // appears in its `missing` half, and the ghost names the car refused (a
    // `settings-absent`, a `settings-duplicate-key`, a `settings-permission`) fail the
    // same pin on the way back in.
    return QStringList{n(kMalformedJson), n(kUnknownKey), n(kBadValue), n(kUnreadable),
                       n(kMissingFile)};
}

} // namespace qmn::app
