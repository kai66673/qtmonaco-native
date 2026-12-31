// GATE 5 car U2 machine U2-4: the session file's READER and WRITER — see
// SessionFile.hpp for the laws this TU exists to hold (the owner's answers of
// 2026-12-03 — six plus four follow-ups — are quoted there and in PLAN's U2-4 opening
// record). Every refusal is a NAME, every skip is a COUNT, and every sentence is built
// in exactly ONE place. QtCore only: this TU never touches a widget, a view object or
// the window; it turns a project root plus plain records into bytes and back.

#include "SessionFile.hpp" // the app layer's own include style (a bare name inside
                           // src/app, like RenameMap.cpp does — `src/` is also on the
                           // path, so "app/SessionFile.hpp" works too; one style)

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QSaveFile>

#include <cmath>

namespace qmn {
namespace app {

namespace {

// THE NAME POCKET — one constant per name, so a name cannot be spelled two ways in
// this file (the git/rename/save precedent). The window's OWN switch name
// (`switch-dirty`) is deliberately NOT here: it is about the SWITCH, not about the
// FILE, and its sentence is built where the switch happens — car I6's split between
// the `rename-` vocabulary and car I5's base vocabulary is the precedent for two
// prefixes on purpose.
//
// WHY THEY ARE SPELLED `kName…` AND NOT `k…`: one of these names would otherwise COLLIDE
// with a class constant of a different kind, and the compiler found it in this machine's
// first build, not a reviewer — `kStateVersion` as a file-scope `const char[]` next to
// `SessionFile::kStateVersion` (an `int`) means that inside every member function of this
// class the unqualified name resolves to the CLASS member, so `QLatin1String(kStateVersion)`
// is a compile error over an `int`, and (worse, in a different shape) a comparison or an
// assignment would silently mix a NAME with a NUMBER. The `kName` prefix makes the two
// vocabularies unambiguous at every site. The trap is recorded because the next file that
// pairs a name pocket with a numeric constant in the same class hits it too.
constexpr const char kNameMalformed[] = "session-malformed-json";
constexpr const char kNameUnknownKey[] = "session-unknown-key";
constexpr const char kNameBadValue[] = "session-bad-value";
constexpr const char kNameUnreadable[] = "session-unreadable";
constexpr const char kNameTabSkipped[] = "session-tab-skipped";
constexpr const char kNameStateVersion[] = "session-state-version";
constexpr const char kNameWriteFailed[] = "session-write-failed";

// THE FILE'S OWN KEY SETS, as data. `active` and `tabs` may be MISSING (a missing key
// is a complete reading — no tabs, no active tab — the U2-3 field-by-field law, which
// binds EXTRA keys, not absent ones); an EXTRA key refuses the whole file.
const QStringList kTopKeys = {QStringLiteral("version"), QStringLiteral("stateVersion"),
                              QStringLiteral("window"), QStringLiteral("active"),
                              QStringLiteral("tabs")};
const QStringList kTabKeys = {QStringLiteral("path"), QStringLiteral("line"),
                              QStringLiteral("col"), QStringLiteral("firstVisible")};

// THE RELATIVE-TOKEN PREFIX — the owner's own discriminator: «Различать по префиксу
// "./"» (answer 4 of 2026-12-03).
const QString kRelPrefix = QStringLiteral("./");

// A refusal's reasons list is BOUNDED (the I4/I5/I6 counted-face law): the first few
// defects name themselves and the rest are COUNTED, because a face that hides a count
// hides the size of the problem.
constexpr int kReasonShowMax = 4;

// THE KIND TEST, car U2-3's law re-spent on a machine-written document: `QJsonValue`
// has ONE numeric kind and `toInt()` COERCES SILENTLY, so "is this a whole number the
// format can mean" is arithmetic the reader does. `line`, `col` and `firstVisible` are
// 0-based, so a NEGATIVE is a format defect here — a different thing from the view's
// own clamp of an in-range-format-but-out-of-file caret (measured at this opening: a
// 401-line file asked for 900:70 answers 400:0), which the app never re-implements.
// Returns the digits on success, empty on refusal.
QString wholeNumber(const QJsonValue& v)
{
    if (!v.isDouble())
        return {};
    const double d = v.toDouble();
    if (d < 0.0 || d > double(1 << 30) || d != std::floor(d))
        return {};
    return QString::number(int(d));
}

void boundReasons(QStringList* reasons)
{
    if (reasons->size() <= kReasonShowMax)
        return;
    const int hidden = reasons->size() - kReasonShowMax;
    reasons->resize(kReasonShowMax);
    reasons->append(QStringLiteral("(ещё %1)").arg(hidden));
}

} // namespace

QString SessionFile::pathFor(const QString& projectRoot)
{
    if (projectRoot.isEmpty())
        return {}; // "we do not know where to look" is a different truth from "we
                   // looked and it was not there" — and it gets NO refusal name: the
                   // window never asks without a root, and the pin for that is this
                   // door's empty-string answer
    return QDir::cleanPath(QDir(projectRoot).filePath(QStringLiteral(".qmn/session.json")));
}

QString SessionFile::tokenFor(const QString& projectRoot, const QString& absPath)
{
    if (absPath.isEmpty())
        return {};
    const QString abs = QDir::cleanPath(absPath);
    if (!projectRoot.isEmpty()) {
        const QString root = QDir::cleanPath(projectRoot);
        if (abs.startsWith(root + QLatin1Char('/')))
            return kRelPrefix + abs.mid(root.size() + 1); // inside the project folder:
                                                          // `./rel`, the owner's rule,
                                                          // built in ONE place
    }
    return abs; // outside it: absolute, verbatim. The PRODUCER of this half is a file
                // that lists an outside path (a hand-fix, or a tab whose path left the
                // tree) — pinned by the round-trip pin, not assumed.
}

bool SessionFile::read(const QString& projectRoot, int maxTabs, Data* out, Report* report)
{
    out->tabs.clear();
    out->activeToken.clear();
    out->activePath.clear();
    out->stateVersion = kStateVersion;
    out->dockState.clear();
    *report = Report{};

    report->path = pathFor(projectRoot);
    if (report->path.isEmpty()) {
        report->notes << QStringLiteral("корня проекта нет");
        return true; // nothing to restore, nothing refused
    }

    if (!QFileInfo(report->path).exists()) {
        // ABSENCE IS NOT AN ERROR (the settings table's face column, re-spent): a
        // project never opened has no file. The reader answers a STATUS and NO name —
        // there is deliberately no `session-absent`, and the ghost-name pin keeps it
        // out of the vocabulary.
        report->status = Status::Absent;
        // NO NOTE here, deliberately: the STATUS already says it and the window's ONE
        // sentence builder prints the status phrase — a note repeating the same claim
        // would put the same face in the line twice (the probe over this machine caught
        // exactly that: «файла нет» printed twice in one summary).
        return true;
    }

    auto refuse = [&](const char* name, const QStringList& why) {
        report->status = Status::Refused;
        report->refusal = QLatin1String(name);
        report->reasons = why;
        return false;
    };

    QFile file(report->path);
    if (!file.open(QIODevice::ReadOnly)) {
        // A file that EXISTS but cannot be read is a different claim from absence
        // (U2-3's `settings-unreadable` reading, same shape). A DIRECTORY standing at
        // the path lands here too — the fixture that never relents (U2-2's lesson).
        return refuse(kNameUnreadable, {file.errorString()});
    }
    const QByteArray bytes = file.readAll();
    file.close();

    QJsonParseError parse{};
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parse);
    if (parse.error != QJsonParseError::NoError || doc.isNull() || !doc.isObject()) {
        // ONE name for both halves of the malformed face (U2-3's law, re-spent): a
        // parse error, an empty file and a non-object root are the same claim about the
        // document. No `session-empty` name exists for the same reason.
        return refuse(kNameMalformed,
                      {parse.error == QJsonParseError::NoError
                           ? QStringLiteral("не объект верхнего уровня")
                           : parse.errorString()});
    }
    const QJsonObject root = doc.object();

    // THE UNKNOWN-KEY SCAN — the posture the owner took for settings (2026-12-02),
    // re-stated for a MACHINE-written file: the machine writes a CLOSED key set, so a
    // key outside it came from a hand-fix that invented a dialect, and the whole file
    // refuses rather than half-believing it.
    QStringList unknown;
    for (const QString& key : root.keys()) {
        if (!kTopKeys.contains(key))
            unknown << key;
    }
    if (!unknown.isEmpty()) {
        boundReasons(&unknown);
        return refuse(kNameUnknownKey, unknown);
    }

    // THE FILE'S OWN SCHEMA VERSION. A version this build does not know refuses the
    // WHOLE read: half-reading a future schema is how a session file starts lying.
    if (!root.contains(QLatin1String("version")))
        return refuse(kNameBadValue, {QStringLiteral("version: ключа нет")});
    const QString versionText = wholeNumber(root.value(QLatin1String("version")));
    if (versionText.isEmpty())
        return refuse(kNameBadValue, {QStringLiteral("version: не целое число")});
    if (versionText.toInt() != kFormatVersion) {
        return refuse(kNameBadValue,
                      {QStringLiteral("version: %1, этот сборка читает %2")
                           .arg(versionText)
                           .arg(kFormatVersion)});
    }

    // THE DOCK-STREAM VERSION IS NOT A WHOLE-FILE REFUSAL — it is the PAIRING that
    // makes the dock block's own face honest. The window hands this stored number to
    // `restoreState(bytes, stored)`, and the FALSE it answers IS `session-state-version`
    // (measured at this machine's opening: `saveState()` stamps its own version and
    // restoring under a different one answers FALSE and restores NOTHING — so the name
    // has a real producer instead of a guessed comparison, and no future-Qt lore is
    // baked in).
    int storedStateVersion = kStateVersion;
    if (root.contains(QLatin1String("stateVersion"))) {
        const QString text = wholeNumber(root.value(QLatin1String("stateVersion")));
        if (text.isEmpty())
            return refuse(kNameBadValue, {QStringLiteral("stateVersion: не целое число")});
        storedStateVersion = text.toInt();
    }
    out->stateVersion = storedStateVersion;

    if (root.contains(QLatin1String("window"))) {
        const QJsonValue v = root.value(QLatin1String("window"));
        if (!v.isString())
            return refuse(kNameBadValue, {QStringLiteral("window: не строка")});
        const QString b64 = v.toString();
        if (!b64.isEmpty()) {
            const QByteArray raw =
                QByteArray::fromBase64(b64.toLatin1(), QByteArray::AbortOnBase64DecodingErrors);
            // TWO readings the reader CAN tell apart, and tells: a base64 block that
            // decodes to nothing is a FORMAT defect (`session-bad-value`); bytes that
            // decode but are not a Qt dock stream are the window's face through
            // `restoreState` answering FALSE (`session-state-version`). Conflating them
            // would blame the wrong layer.
            if (raw.isEmpty())
                return refuse(kNameBadValue, {QStringLiteral("window: не разбирается как base64")});
            out->dockState = raw;
            report->stateCarried = true;
        }
    }

    // THE TABS. A missing `tabs` key is a complete reading (no tabs), and so is an
    // empty array — both are the machine's own answer for an empty strip.
    QVector<Tab> tabs;
    if (root.contains(QLatin1String("tabs"))) {
        const QJsonValue tv = root.value(QLatin1String("tabs"));
        if (!tv.isArray())
            return refuse(kNameBadValue, {QStringLiteral("tabs: не массив")});
        const QJsonArray arr = tv.toArray();
        for (int i = 0; i < arr.size(); ++i) {
            const QString where = QStringLiteral("tabs[%1]").arg(i);
            if (!arr[i].isObject())
                return refuse(kNameBadValue, {where + QStringLiteral(": не объект")});
            const QJsonObject o = arr[i].toObject();
            QStringList rowUnknown;
            for (const QString& key : o.keys()) {
                if (!kTabKeys.contains(key))
                    rowUnknown << where + QLatin1Char('.') + key;
            }
            if (!rowUnknown.isEmpty()) {
                boundReasons(&rowUnknown);
                return refuse(kNameUnknownKey, rowUnknown);
            }
            const QJsonValue pv = o.value(QLatin1String("path"));
            if (!pv.isString() || pv.toString().isEmpty())
                return refuse(kNameBadValue, {where + QStringLiteral(".path: не строка или пуст")});
            const QString token = pv.toString();
            Tab t;
            t.token = token;
            // THE TOKEN RESOLVES OR THE FILE REFUSES — the owner's `./` rule enforced,
            // not trusted. A `./` token that escapes the root after cleaning (`../`
            // tricks) is a FORMAT defect, because the machine's own writer produces
            // `./rel` only for paths under the root.
            if (token.startsWith(kRelPrefix)) {
                if (projectRoot.isEmpty()) {
                    return refuse(kNameBadValue,
                                  {where + QStringLiteral(".path: относительный без корня")});
                }
                const QString abs = QDir::cleanPath(
                    QDir(projectRoot).filePath(token.mid(kRelPrefix.size())));
                if (!abs.startsWith(QDir::cleanPath(projectRoot) + QLatin1Char('/'))) {
                    return refuse(kNameBadValue,
                                  {where + QStringLiteral(".path: уходит за корень проекта")});
                }
                t.path = abs;
            } else if (token.startsWith(QLatin1Char('/'))) {
                t.path = QDir::cleanPath(token); // absolute, exactly as the owner's rule
            } else {
                return refuse(kNameBadValue,
                              {where + QStringLiteral(".path: ни \"./\", ни абсолютный")});
            }
            struct Field { const char* key; int* slot; };
            const Field fields[] = {{"line", &t.line},
                                    {"col", &t.col},
                                    {"firstVisible", &t.firstVisible}};
            for (const Field& f : fields) {
                const QString key = QLatin1String(f.key);
                if (!o.contains(key))
                    continue; // a missing number means 0 — the machine always writes
                              // all three, and a hand-fix that omits one gets the
                              // honest default rather than a refusal of the file
                const QString text = wholeNumber(o.value(key));
                if (text.isEmpty()) {
                    return refuse(kNameBadValue,
                                  {where + QLatin1Char('.') + key
                                       + QStringLiteral(": не целое 0..N")});
                }
                *f.slot = text.toInt();
            }
            tabs.append(t);
        }
    }

    if (root.contains(QLatin1String("active"))) {
        const QJsonValue v = root.value(QLatin1String("active"));
        if (!v.isString())
            return refuse(kNameBadValue, {QStringLiteral("active: не строка")});
        const QString token = v.toString();
        if (!token.isEmpty()) {
            for (const Tab& t : tabs) {
                if (t.token == token) {
                    out->activeToken = token;
                    out->activePath = t.path;
                    break;
                }
            }
            if (out->activeToken.isEmpty()) {
                // The machine writes a CONSISTENT pair, so a pointer to a row that is
                // not in the list came from a hand-fix. It refuses the whole file on
                // the same grounds as an invented key: half-believing a pointer into a
                // list that does not contain it is an invention.
                return refuse(kNameBadValue, {QStringLiteral("active: нет такой строки в tabs")});
            }
        }
    }

    // THE CAP, on the READ side (answer 5: BOTH sides bite, each counted). The drop is
    // the file's OWN order — the strip's order — so what goes is the tail, and the face
    // COUNTS it. `session-cap` is deliberately NOT a name (a cap is a counted number,
    // car I4's skip-face posture) and the ghost-name pin keeps it out.
    if (maxTabs >= 0 && tabs.size() > maxTabs) {
        report->capSkipped = tabs.size() - maxTabs;
        tabs.resize(maxTabs);
        bool activeSurvived = out->activeToken.isEmpty();
        for (const Tab& t : tabs) {
            if (t.token == out->activeToken)
                activeSurvived = true;
        }
        if (!activeSurvived) {
            out->activeToken.clear();
            out->activePath.clear();
            report->notes << QStringLiteral("active попал под крышку");
        }
    }

    out->tabs = tabs;
    report->status = Status::Applied;
    report->tabs = tabs.size();
    if (tabs.isEmpty())
        report->notes << QStringLiteral("вкладок 0 (это истина, не отказ)");
    return true;
}

bool SessionFile::write(const QString& projectRoot, int maxTabs, const Data& data,
                        Report* report)
{
    *report = Report{};
    report->path = pathFor(projectRoot);
    if (report->path.isEmpty()) {
        // NO NAME for a non-event (the close door's law: a request that cannot be made
        // at all invents no face). The window guards this at the call site.
        report->notes << QStringLiteral("корня проекта нет — нечего писать");
        return false;
    }

    // THE CAP, on the WRITE side (answer 5 again): the file stays bounded and the
    // excess is COUNTED AND SHOWN. Those tabs are gone for good — they are in no file
    // after this, so the switch's own closing rule closes them, and the face says so
    // instead of pretending they are still remembered.
    QVector<Tab> keep = data.tabs;
    if (maxTabs >= 0 && keep.size() > maxTabs) {
        report->capSkipped = keep.size() - maxTabs;
        keep.resize(maxTabs);
    }

    QString activeToken;
    QJsonArray arr;
    for (const Tab& t : keep) {
        const QString token = tokenFor(projectRoot, t.path);
        if (token.isEmpty())
            continue; // a tab with NO path is not a row (the output pane is a DOCK,
                      // never a tab) — this is also why the reader never sees an empty
                      // path and can refuse one loudly when a hand-fix writes it
        QJsonObject o;
        o.insert(QStringLiteral("path"), token);
        o.insert(QStringLiteral("line"), t.line);
        o.insert(QStringLiteral("col"), t.col);
        o.insert(QStringLiteral("firstVisible"), t.firstVisible);
        arr.append(o);
        if (!data.activePath.isEmpty() && t.path == data.activePath)
            activeToken = token;
    }
    if (!data.activePath.isEmpty() && activeToken.isEmpty())
        report->notes << QStringLiteral("active попал под крышку (не записан)");

    QJsonObject root;
    root.insert(QStringLiteral("version"), kFormatVersion);
    root.insert(QStringLiteral("stateVersion"), data.stateVersion);
    root.insert(QStringLiteral("tabs"), arr);
    if (!activeToken.isEmpty())
        root.insert(QStringLiteral("active"), activeToken);
    if (!data.dockState.isEmpty()) {
        root.insert(QStringLiteral("window"), QString::fromLatin1(data.dockState.toBase64()));
        report->stateCarried = true;
    }

    // THE DIRECTORY FIRST: the app's own file lives in `.qmn/`, which a project that
    // has no config files at all does not have yet. Creating it is the app writing
    // EXACTLY ONE file, and the never-write law of U2-3 keeps the other three `.qmn/`
    // names human-owned.
    const QString dir = QFileInfo(report->path).absolutePath();
    if (!QFileInfo(dir).isDir() && !QDir().mkpath(dir)) {
        report->status = Status::WriteRefused;
        report->refusal = QLatin1String(kNameWriteFailed);
        report->reasons << QStringLiteral("каталог %1 не создан").arg(dir);
        return false;
    }

    QSaveFile out(report->path); // ATOMIC: a temp in the target's own directory plus
                                 // ONE rename (car U2-2's shape) — half a session file
                                 // is a broken session file, and this TU's own reader
                                 // would wear `session-malformed-json` for it
    if (!out.open(QIODevice::WriteOnly)) {
        // ONE name for the whole write side, on purpose (a RECORDED DIVERGENCE from the
        // save face): the save door is a HUMAN act, so U2-2 keyed its refusals by STAGE
        // plus Qt's own error kind across five measured names. A session write is an
        // APP side effect that never blocks the switch it belongs to, so `session-
        // write-failed` plus Qt's own sentence in the reasons list is the whole
        // reading — and `session-permission` and the four stage names stay ABSENT,
        // because no path here produces them and a name with no producer is exactly the
        // class this gate refuses (U2-2's `save-permission` fare).
        report->status = Status::WriteRefused;
        report->refusal = QLatin1String(kNameWriteFailed);
        report->reasons << out.errorString();
        return false;
    }
    out.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
    out.write("\n");
    if (!out.commit()) {
        report->status = Status::WriteRefused;
        report->refusal = QLatin1String(kNameWriteFailed);
        report->reasons << out.errorString();
        return false;
    }
    report->status = Status::Written;
    report->tabs = arr.size();
    if (arr.isEmpty())
        report->notes << QStringLiteral("вкладок 0 (это истина, не отказ)");
    return true;
}

QString SessionFile::nameStateVersionFace()
{
    return QLatin1String(kNameStateVersion);
}

QString SessionFile::nameTabSkippedFace()
{
    return QLatin1String(kNameTabSkipped);
}

// WHAT THIS TU DOES NOT SHIP, and the record of why (the choice IS the decision, so
// it is written where the next reader looks): `GitFace` has NO summary door either —
// the face SENTENCE lives in the window (`gitFaceSentence`, `gitSummary`). The
// session's face has THREE facts only the window knows (the restore's live count,
// the switch's refusal, and the bool `restoreState` answered), so a sentence builder
// on the reader side would need the window's state handed back into its signature — a
// second copy of the window, in the wrong TU. `SettingsChain` DOES own its sentence,
// because its facts are all its own. Sibling precedents exist in this fleet; the law
// is that only ONE of them may hold a phrase, and here the window holds it.

QStringList SessionFile::refusalNames()
{
    // SEVEN names, one prefix. `session-tab-skipped`'s PRODUCER is the WINDOW (it is
    // the row that would not open), so the vocabulary-as-data pin scans BOTH
    // translation units — U2-3's scan over "both owning TUs", re-spent.
    return {QLatin1String(kNameMalformed), QLatin1String(kNameUnknownKey), QLatin1String(kNameBadValue),
            QLatin1String(kNameUnreadable), QLatin1String(kNameTabSkipped),
            QLatin1String(kNameStateVersion), QLatin1String(kNameWriteFailed)};
}

} // namespace app
} // namespace qmn
