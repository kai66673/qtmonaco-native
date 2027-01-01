#include "glue/LspHub.hpp"

// M8 machine 4: the app-layer glue in one object. Everything that connects
// the view's reality (CodeDocument::editApplied, CodeEditor::setDiagnostics)
// to the lsp layers (LspClient + DocumentSyncer) lives here — never the
// other way around.

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <functional> // D5: paintAll's member-door fan-out (std::mem_fn)
#include <utility>    // std::forward, same site

#include "lsp/DocumentSyncer.hpp"
#include "lsp/PositionConverter.hpp"
#include "lsp/WorkspaceEdit.hpp"
#include "protocol/ProcessTransport.hpp"
#include "view/CodeDocument.hpp"
#include "view/CodeEditor.hpp"
#include "view/CodeEditorOptions.hpp" // the readOnly door (M19): options-only

namespace qmn::glue {

namespace {
constexpr int kLspSeverityError = 1; // LSP DiagnosticSeverity (wire)

// PLAN's config merge rule: OBJECTS RECURSE, arrays (and scalars) REPLACE
// whole. Used both for the `.qmn/lsp.json` initializeTemplate patch and for
// the spec template riding on top of the built initialize params.
QJsonObject deepMerge(const QJsonObject& base, const QJsonObject& patch)
{
    QJsonObject out = base;
    for (auto it = patch.constBegin(); it != patch.constEnd(); ++it) {
        const QJsonValue incoming = it.value();
        if (incoming.isObject()
            && out.value(it.key()).isObject()) { // recurse only object+object
            out.insert(it.key(),
                       deepMerge(out.value(it.key()).toObject(),
                                 incoming.toObject()));
        } else {
            out.insert(it.key(), incoming);
        }
    }
    return out;
}
} // namespace

// The popup-trigger state (the M8 close-train sliver): defined early because
// releaseRegistration already tears it down long before the trigger member
// functions further down.
struct LspHub::TriggerState {
    QTimer completionTimer; // single-shot -> fireCompletionTrigger
    QTimer hoverTimer;      // single-shot -> fireHoverTrigger
    QTimer signatureTimer;  // single-shot -> fireSignatureTrigger (car C)
    bool on = false;
    QChar typedChar;                // the one unit to classify at fire time
    bool pendingTypingMove = false; // an editApplied just fired: the next
                                    // cursorMoved is THAT edit's own move
                                    // (unmatched: one skipped hover cycle —
                                    // an edit that never moves the caret,
                                    // harmless and documented)
    qint64 pendingCompletion = 0;   // 0 = nothing in flight (local refusals
                                    // return 0 from the door, -1 from the
                                    // client — neither is a cancelable id)
    qint64 pendingSignature = 0;    // the signatureHelp twin (car C, C2)
    bool signatureVisible = false;  // the SHARED hover popup is currently
                                    // OWNED by the signature route: hover
                                    // asks skip over it (the completion-owns-
                                    // the-moment rule, mirrored)
    qmn::view::TextPosition lastMouseHoverPos{-1, -1}; // post-1.8.0 sliver:
                                    // the last mouse-dwell point that got a
                                    // hover ask (a re-settle INSIDE the same
                                    // visible hover = no second wire ask);
                                    // the caret path and (re)arming clear it
    qmn::view::CodeEditor* lastView = nullptr; // car D (D5): the view that
                                    // last touched an interaction route
                                    // (caret move, accept, mouse dwell) —
                                    // popups SHOW there (last-writer-wins,
                                    // the D4 language rule read into the
                                    // popup anchor). NEVER trusted raw:
                                    // interactionView() resolves it against
                                    // the registration's live view list, so
                                    // a dead joiner can never dangle here.
};

struct LspHub::HintFeed {
    QTimer refreshTimer;      // single-shot -> requestHintsNow
    qint64 pendingRequest = 0; // 0 = nothing in flight (the same re-arm
                              // discipline: a newer fire cancels the older ask)
    bool fed = false;         // did THIS feed ever write the hint door? The
                              // teardown clear's precondition — a whole-set
                              // door shared with the app and (since D3) with
                              // DAP, so "last FULL-SET writer wins" is the
                              // coexistence rule, and a hub that never wrote
                              // clears NOTHING
};

// The fold-feed state (GATE 3 car C, C3): one debounced foldingRange ask per
// OPEN document whose server offered folds. Defined up next to TriggerState
// for the same reason — releaseRegistration tears it down long before the
// member functions below. NOT gated by the trigger's `on` bit: the feed is
// hub-internal, and a hub that never called setPopupTriggers still feeds.
struct LspHub::FoldFeed {
    QTimer refreshTimer;      // single-shot -> requestFoldsNow
    qint64 pendingRequest = 0; // 0 = nothing in flight (the re-arm rule: a
                              // newer fire cancels the older ask, the
                              // completion discipline verbatim)
    bool refused = false;     // an ERROR answer fell the claim through: the
                              // fold source went back to the grammar and this
                              // document stops asking until an open/re-READY
                              // edge clears the bit (no hammering)
    bool fed = false;         // did THIS feed ever hand the view a set? THE
                              // teardown clear's precondition (the single-
                              // writer convention: never wipe an override
                              // some OTHER writer — an app using C1's public
                              // door — installed)
};

// The pull-diagnostic-feed state (GATE 3 car C, C5): one debounced
// textDocument/diagnostic ask per OPEN document whose server took the pull.
// Same per-document life as the other feeds. The MODE itself is not stored:
// pullDiagnosticsLive() re-reads offered-or-registered at every edge, and
// the `refused` bit is this document's FALLBACK to push — a server that
// advertised diagnosticProvider and then refused the pull stops being
// asked (no hammering, folds' bit shape) while the push decoder resumes.
struct LspHub::PullDiagFeed {
    QTimer refreshTimer;       // single-shot -> requestPullDiagsNow
    qint64 pendingRequest = 0; // 0 = nothing in flight (the re-arm rule)
    bool refused = false;      // the pull was REFUSED mid-session: this
                               // document runs push now; cleared ONLY on an
                               // open/re-READY authority edge (folds' shape)
    bool fed = false;          // did the LAST full-set write of the
                               // diagnostic door come from this hub's PULL
                               // generation? (Push publishes are the
                               // server's own trail and never turn this
                               // bit — the pre-C5 stance that a close does
                               // not wipe published marks stands.) The
                               // fallback/teardown clear's precondition
    QString lastResultId;      // stored, never sent (the no-previousResultId
                               // rule: every ask is a FULL pull — recorded)
};

namespace {

// Car D (D5) paint fan-out: every fold/hint/diagnostic whole-set write the
// hub performs goes to EVERY view of the registration (the state table is
// per-uri, the PAINT is per-view — the design record's sentence read into
// the doors). The views list never holds a dead pointer (the destroyed()
// relay removes entries at destruction), so the loop is dereference-safe.
template <typename... Args>
void paintAll(const QList<qmn::view::CodeEditor*>& views,
              void (qmn::view::CodeEditor::*door)(Args...))
{
    for (qmn::view::CodeEditor* v : views)
        std::mem_fn(door)(v);
}

template <typename... Args, typename... CallArgs>
void paintAll(const QList<qmn::view::CodeEditor*>& views,
              void (qmn::view::CodeEditor::*door)(Args...),
              CallArgs&&... args)
{
    for (qmn::view::CodeEditor* v : views)
        std::mem_fn(door)(v, std::forward<CallArgs>(args)...);
}

// GATE 7 car P: the hub replaces ONLY its own producers' buckets. A report
// is grouped by source label (the decoder already stamped them), each label
// becomes a full-set replacement for that bucket, a label this registration
// fed BEFORE but absent from the new report retires to EMPTY, and
// `ioLabels` carries the bookkeeping to the next replace. Another
// producer's bucket — the IDE's task feed, the debugger's — is nobody
// else's to evict: the I4 coexistence limit ends here, as a pinned face.
void applyServerDiagnostics(
    const QList<qmn::view::CodeEditor*>& views,
    const QVector<qmn::view::CodeEditor::Diagnostic>& list,
    QStringList& ioLabels)
{
    QMap<QString, QVector<qmn::view::CodeEditor::Diagnostic>> byLabel;
    for (const qmn::view::CodeEditor::Diagnostic& d : list)
        byLabel[d.source].append(d);
    for (const QString& old : std::as_const(ioLabels))
        if (!byLabel.contains(old))
            paintAll(views, &qmn::view::CodeEditor::setDiagnosticsForSource,
                     old, QVector<qmn::view::CodeEditor::Diagnostic>{});
    for (auto it = byLabel.constBegin(); it != byLabel.constEnd(); ++it)
        for (qmn::view::CodeEditor* v : views)
            v->setDiagnosticsForSource(it.key(), it.value());
    ioLabels = byLabel.keys(); // QMap keys are sorted — a deterministic
}                              // label record, not an arrival order

// The ONE identifier predicate the trigger shares: the completion
// classifier (an identifier unit completes Invoked) and the fallback hover
// word bounds walk with it.
bool isTriggerUnit(QChar c)
{
    return c.isLetterOrNumber() || c == QLatin1Char('_');
}

// The view's M18 auto-close PAIRS (kPairRules in CodeEditor.cpp): pressing an
// opener inserts BOTH sides and parks the caret between them, so the edit
// lands as a TWO-unit pure insertion. The trigger taps must read that press
// as typing — the "(" press IS the signatureHelp gesture — which means the
// glue has to recognize the pair shape here. The set mirrors kPairRules by
// hand (the view exports no pair table across the API and none is added for
// this); if a pair rule is ever added to the view, this list is the mirror
// to update.
bool isAutoClosePair(const QString& inserted)
{
    static const QString kPairs
        = QStringLiteral("()[]{}\"\"''``"); // six pairs, adjacent open/close
    for (int i = 0; i + 1 < kPairs.size(); i += 2) {
        if (inserted.size() == 2 && inserted.at(0) == kPairs.at(i)
            && inserted.at(1) == kPairs.at(i + 1))
            return true;
    }
    return false;
}

// The signature route's trigger set (car C, C2): the server's advertised
// signatureHelpProvider.triggerCharacters; the classic pair is the default
// when the provider object names none (the spec leaves the list optional).
QStringList advertisedSigTriggers(const qmn::lsp::LspClient* client)
{
    if (client) {
        const QJsonArray chars
            = client->serverCapabilities()
                  .value(QStringLiteral("signatureHelpProvider"))
                  .toObject()
                  .value(QStringLiteral("triggerCharacters"))
                  .toArray();
        QStringList out;
        for (const QJsonValue& value : chars)
            out << value.toString();
        if (!out.isEmpty())
            return out;
    }
    return QStringList{QStringLiteral("("), QStringLiteral(",")};
}

// LSP's hover contents shapes — string | MarkupContent | MarkedString |
// (string | MarkedString)[] — collapse into the popup's ONE plain string
// (PLAN: no markdown rendering; markup VALUES pass VERBATIM, the view paints
// plain text). Arrays join with newlines, exactly like an editor shows them.
QString hoverPlainText(const QJsonValue& contents)
{
    if (contents.isString())
        return contents.toString();
    if (contents.isArray()) {
        QStringList parts;
        for (const QJsonValue& value : contents.toArray()) {
            if (value.isString())
                parts << value.toString();
            else if (value.isObject())
                parts << value.toObject().value(QStringLiteral("value")).toString();
        }
        return parts.join(QLatin1Char('\n'));
    }
    if (contents.isObject())
        return contents.toObject().value(QStringLiteral("value")).toString();
    return QString();
}

// The ACCEPT payload of one completion row (post-1.8.0 sliver): the wire's
// `textEdit` in either legal shape — the plain {range, newText} or the
// insert/replace alternative range {insert, replace, newText} that clangd
// prefers. The INSERT range wins: accept is a type-and-accept flow, and the
// insert range is the one anchored at the request position. With no usable
// textEdit the server's `insertText` (else the `label`) becomes a ZERO-WIDTH
// insertion at the caret captured at trigger FIRE time — the client
// advertises insertTextFormat PLAIN TEXT in initialize, so no snippet
// markers are expected from a conforming server. All-zero output = "no
// payload" (onTriggerAccept refuses such accepts silently).
qmn::view::CodeEditor::TextEdit completionTextEdit(const QJsonObject& item,
                                                   qmn::view::TextPosition caretAtFire)
{
    qmn::view::CodeEditor::TextEdit ed;
    const QJsonValue teVal = item.value(QStringLiteral("textEdit"));
    if (teVal.isObject()) {
        const QJsonObject te = teVal.toObject();
        QJsonObject range = te.value(QStringLiteral("range")).toObject();
        if (!te.contains(QStringLiteral("range"))) {
            if (te.contains(QStringLiteral("insert")))
                range = te.value(QStringLiteral("insert")).toObject();
            else if (te.contains(QStringLiteral("replace")))
                range = te.value(QStringLiteral("replace")).toObject();
        }
        const QJsonObject s = range.value(QStringLiteral("start")).toObject();
        const QJsonObject e = range.value(QStringLiteral("end")).toObject();
        if (s.value(QStringLiteral("line")).isDouble()
            && e.value(QStringLiteral("line")).isDouble()) {
            ed.startLine = s.value(QStringLiteral("line")).toInt();
            ed.startCol = s.value(QStringLiteral("character")).toInt();
            ed.endLine = e.value(QStringLiteral("line")).toInt();
            ed.endCol = e.value(QStringLiteral("character")).toInt();
            ed.newText = te.value(QStringLiteral("newText")).toString();
            return ed;
        }
    }
    QString text = item.value(QStringLiteral("insertText")).toString();
    if (text.isEmpty())
        text = item.value(QStringLiteral("label")).toString();
    if (!text.isEmpty()) {
        ed.startLine = ed.endLine = caretAtFire.line;
        ed.startCol = ed.endCol = caretAtFire.col;
        ed.newText = text;
    }
    return ed;
}

// The fallback hover frame: the WORD at the caret (no word = a zero-width
// caret range). Clamped into the mirror text — the frame the server answered
// against.
qmn::view::CodeEditor::HoverRange wordRangeAt(const QString& mirrorText,
                                              qmn::view::TextPosition caret)
{
    const QStringList lines = mirrorText.split(QLatin1Char('\n'));
    if (caret.line >= lines.size())
        caret.line = lines.isEmpty() ? 0 : lines.size() - 1;
    const QString line = lines.value(caret.line);
    if (caret.col > line.size())
        caret.col = line.size();
    int from = caret.col;
    while (from > 0 && isTriggerUnit(line.at(from - 1)))
        --from;
    int to = caret.col;
    while (to < line.size() && isTriggerUnit(line.at(to)))
        ++to;
    return {caret.line, from, caret.line, to};
}

} // namespace

LspHub::LspHub(QObject* parent)
    : QObject(parent)
{
    factory_ = [](const ServerSpec& spec, QObject* owner) {
        return static_cast<qmn::protocol::Transport*>(
            new qmn::protocol::ProcessTransport(spec.program, spec.args, owner));
    };
    buildBuiltins();
}

LspHub::~LspHub()
{
    // Teardown order is the honest LSP order: every document says didClose
    // (notifications queued BEFORE the shutdown request, and RpcClient's
    // write queue is ordered), then the two-phase stop of each client.
    closingDown_ = true;
    const QStringList uris = registrations_.keys();
    for (const QString& uri : uris)
        releaseRegistration(uri);
    const QStringList specs = clients_.keys();
    for (const QString& spec : specs)
        if (clients_[spec].client)
            clients_[spec].client->stop();
    waitForStops(); // the stop is a BARRIER, not a request: see below
}

// The stop barrier is asynchronous, and the clients die as this hub's
// children the moment the body returns: ~QProcess would then SIGKILL a
// server that never got to answer its exit request (measured: "QProcess:
// Destroyed while process is still running"). A bounded local pump hands
// the barrier the events it needs — the shutdown/exit replies, the QProcess
// finished() signal — instead of pretending the wait is free.
void LspHub::waitForStops()
{
    QEventLoop pump;
    QTimer wake; // heartbeat: 25 ms slices, no busy spin
    wake.setInterval(25);
    connect(&wake, &QTimer::timeout, &pump, &QEventLoop::quit);
    wake.start();

    const QStringList specs = clients_.keys(); // SNAPSHOT: pump.exec() runs
                                              // arbitrary queued code, which
                                              // may edit clients_
    QElapsedTimer clock;
    clock.start();
    while (clock.elapsed() < kStopBarrierMs) {
        bool pending = false;
        for (const QString& name : specs) {
            const auto it = clients_.constFind(name);
            if (it == clients_.constEnd() || !it->client)
                continue; // the entry is gone: nothing left to wait for
            const qmn::lsp::LspClient::State state = it->client->state();
            if (state != qmn::lsp::LspClient::State::Stopped
                && state != qmn::lsp::LspClient::State::Failed)
                pending = true;
        }
        if (!pending)
            return;
        pump.exec();
    }
    // Out of grace: LspClient's own teardown (endSession) closes the pipes
    // and the transport's terminate/kill ladder finishes the job.
}

void LspHub::setTransportFactory(TransportFactory factory)
{
    factory_ = std::move(factory);
}

// ---------------------------------------------------------------- built-ins
// The matrix deliberately ships ONE built-in: clangd, the plan's reference
// server (the only one with a clean single-binary stdio story, and the one
// the close-car probe drills). Other servers arrive through `.qmn/lsp.json`
// — a built-in we cannot verify is a broken default, not a feature.
void LspHub::buildBuiltins()
{
    ServerSpec clangd;
    clangd.name = QStringLiteral("clangd");
    clangd.program = QStringLiteral("clangd");
    clangd.languages = {QStringLiteral("c"), QStringLiteral("cpp")};
    clangd.initializeTemplate.insert(
        QStringLiteral("initializationOptions"),
        QJsonObject{{QStringLiteral("clangdFileStatus"), true}});
    setServerSpec(clangd);
}

// ------------------------------------------------------------------ config
void LspHub::setWorkspaceRoot(const QString& absolutePath)
{
    workspaceRoot_ = absolutePath;
}

bool LspHub::loadConfig()
{
    if (workspaceRoot_.isEmpty())
        return false;
    QFile file(QDir::cleanPath( // the PLAN path, verbatim
        workspaceRoot_ + QStringLiteral("/.qmn/lsp.json")));
    if (!file.open(QIODevice::ReadOnly))
        return false; // no config: silent, the built-ins stand
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject())
        return false; // a malformed config is LOUD downstream, not a partial
                      // merge: we refuse the whole file
    return loadConfigFromJson(doc.object());
}

bool LspHub::loadConfigFromJson(const QJsonObject& root)
{
    const QJsonObject servers = root.value(QStringLiteral("servers")).toObject();
    if (servers.isEmpty())
        return false;
    for (auto it = servers.begin(); it != servers.end(); ++it)
        mergeSpecObject(it.key(), it.value().toObject());
    return true;
}

void LspHub::mergeSpecObject(const QString& name, const QJsonObject& patch)
{
    const QString key = name.toLower();
    ServerSpec& spec = specs_[key]; // default-constructs a new entry
    if (spec.name.isEmpty())
        spec.name = name;
    for (auto it = patch.begin(); it != patch.end(); ++it) {
        const QString field = it.key();
        const QJsonValue value = it.value();
        if (field == QLatin1String("program") && value.isString()) {
            spec.program = value.toString();
        } else if (field == QLatin1String("args") && value.isArray()) {
            QStringList args; // ARRAYS REPLACE whole (PLAN)
            for (const QJsonValue& a : value.toArray())
                args << a.toString();
            spec.args = args;
        } else if (field == QLatin1String("languages") && value.isArray()) {
            QStringList languages; // ditto: a replaced list, not an append
            for (const QJsonValue& l : value.toArray())
                languages << l.toString().toLower();
            spec.languages = languages;
        } else if (field == QLatin1String("initializeTemplate")
                   && value.isObject()) {
            // OBJECTS RECURSE (PLAN): a config file can add one key to a
            // built-in's initializationOptions without restating the rest.
            spec.initializeTemplate
                = deepMerge(spec.initializeTemplate, value.toObject());
        }
    }
    rebuildLanguageMap();
}

void LspHub::setServerSpec(const ServerSpec& spec)
{
    ServerSpec copy = spec;
    if (copy.name.isEmpty())
        copy.name = copy.program;
    specs_[copy.name.toLower()] = copy;
    rebuildLanguageMap();
}

QJsonObject LspHub::serverSpec(const QString& name) const
{
    auto it = clients_.constFind(name.toLower());
    const ServerSpec& spec
        = it != clients_.constEnd() ? it->spec : specs_.value(name.toLower());
    QJsonObject out;
    out.insert(QStringLiteral("name"), spec.name);
    out.insert(QStringLiteral("program"), spec.program);
    out.insert(QStringLiteral("args"), QJsonArray::fromStringList(spec.args));
    out.insert(QStringLiteral("languages"),
               QJsonArray::fromStringList(spec.languages));
    out.insert(QStringLiteral("initializeTemplate"), spec.initializeTemplate);
    return out;
}

QString LspHub::specNameForLanguage(const QString& languageId) const
{
    return languageToSpec_.value(languageId.toLower());
}

void LspHub::rebuildLanguageMap()
{
    languageToSpec_.clear();
    for (auto it = specs_.constBegin(); it != specs_.constEnd(); ++it)
        for (const QString& language : it->languages)
            languageToSpec_.insert(language.toLower(), it.key());
}

QString LspHub::expand(const QString& text) const
{
    if (workspaceRoot_.isEmpty())
        return text;
    QString out = text; // replace() mutates: work on the copy
    out.replace(QStringLiteral("${WORKSPACE_ROOT}"), workspaceRoot_);
    return out;
}

QJsonObject LspHub::buildInitializeParams(const ServerSpec& spec) const
{
    // The shape every real client must carry (the fakeserver's exit-2 pin
    // says "capabilities" is mandatory; the harness's initParams is the
    // same skeleton the matrix template rides on top of).
    QJsonObject params;
    params.insert(QStringLiteral("processId"),
                  double(QCoreApplication::applicationPid()));
    params.insert(QStringLiteral("clientInfo"),
                  QJsonObject{{QStringLiteral("name"),
                               QStringLiteral("qtmonaco-native")},
                              {QStringLiteral("version"),
                               // Configured by CMake (QMN_PACKAGE_VERSION =
                               // the project() VERSION), NOT typed here: the
                               // 1.8.0 close caught a hand-kept literal riding
                               // 1.7.0 while the project line still said 1.6.1.
                               QStringLiteral(QMN_PACKAGE_VERSION)}});
    params.insert(QStringLiteral("locale"), QStringLiteral("en"));
    const QUrl rootUrl
        = workspaceRoot_.isEmpty() ? QUrl() : QUrl::fromLocalFile(workspaceRoot_);
    params.insert(QStringLiteral("rootUri"),
                  rootUrl.isEmpty() ? QJsonValue(QJsonValue::Null)
                                    : QJsonValue(rootUrl.toString()));
    if (rootUrl.isEmpty()) {
        params.insert(QStringLiteral("workspaceFolders"),
                      QJsonValue(QJsonValue::Null)); // spec: no folders
    } else {
        params.insert(
            QStringLiteral("workspaceFolders"),
            QJsonArray{QJsonObject{
                {QStringLiteral("uri"), rootUrl.toString()},
                {QStringLiteral("name"),
                 QFileInfo(workspaceRoot_).fileName()}}});
    }
    // Static v1 client capabilities (PLAN: statics are machine 5's feature
    // gates; the registry is separate). The SYNC piece is what machine 4
    // actually exercises: incremental changes + didSave, no willSave.
    params.insert(
        QStringLiteral("capabilities"),
        QJsonObject{
            {QStringLiteral("workspace"),
             QJsonObject{{QStringLiteral("applyEdit"), true},
                         {QStringLiteral("workspaceFolders"), true},
                         // GATE 7 car S: the workspace/symbol claim. The
                         // presence shape {} is the honest one: the IDE's
                         // quick-open rows paint name + container + file:line
                         // and NOTHING keyed by symbol kind or by a resolved
                         // item, so no symbolKind valueSet and no
                         // resolveSupport are claimed (the car-C law: claim
                         // what the face can actually show).
                         {QStringLiteral("symbol"), QJsonObject{}}}},
            {QStringLiteral("textDocument"),
             QJsonObject{{QStringLiteral("synchronization"),
                          QJsonObject{{QStringLiteral("dynamicRegistration"),
                                       false},
                                      {QStringLiteral("willSave"), false},
                                      {QStringLiteral("willSaveWaitUntil"),
                                       false},
                                      {QStringLiteral("didSave"), true}}},
                         // PLAIN-TEXT completions only (post-1.8.0 accept
                         // sliver): the popups have no snippet engine, so
                         // the client advertises insertTextFormat 1 and NO
                         // snippet support — a conforming server (clangd
                         // included) then sends textEdit/insertText as plain
                         // text, and the accept path applies them verbatim.
                         {QStringLiteral("completion"),
                          QJsonObject{{QStringLiteral("completionItem"),
                                       QJsonObject{
                                           {QStringLiteral("snippetSupport"),
                                            false},
                                           {QStringLiteral("insertTextFormat"),
                                            QJsonObject{
                                                {QStringLiteral("valueSupport"),
                                                 true},
                                                {QStringLiteral("value"),
                                                 1}}}}}}},
                          // GATE 3 car C (C2): the signatureHelp round trips
                          // carry a SignatureHelpContext, so contextSupport
                          // is TRUE; signatureInformation (documentation
                          // formats, parameter lists, the active-parameter
                          // underline) is deliberately NOT claimed — the
                          // popups are plain text and cannot paint any of
                          // it, and an honest false beats a lie the server
                          // would hold us to (PLAN's plain-label divergence).
                          {QStringLiteral("signatureHelp"),
                           QJsonObject{{QStringLiteral("contextSupport"),
                                        true}}},
                          // GATE 3 car C (C3): the client folds LINES, so the
                          // honest claim is `lineFoldingOnly:true` — the wire's
                          // startCharacter/endCharacter are then decoded
                          // NOWHERE, and a server that can only fold by
                          // character columns answers null. No foldingRange
                          // `context` is ever SENT (the spec only asks for one
                          // when the client folds finer than lines).
                          {QStringLiteral("foldingRange"),
                           QJsonObject{{QStringLiteral("lineFoldingOnly"),
                                        true}}},
                          // GATE 3 car C (C4): the INLAY HINT claim. The
                          // empty object is the honest shape: no labelSupport
                          // (a labelParts answer is decoded by CONCATENATION
                          // — exactly what the spec prescribes for a client
                          // that claims no rich-label support), no
                          // before/afterLines (we paint at the anchor the
                          // server names), no offset encoding claim of our
                          // own beyond the positionEncoding already
                          // negotiated. The answer rides the ALREADY-BOUND
                          // M5 setInlayHints door — no new view API, and NO
                          // semanticTokens request is ever made or declared:
                          // the hub asks for hints, never for colored runs.
                          {QStringLiteral("inlayHint"), QJsonObject{}},
                          // GATE 3 car C (C5): the PULL DIAGNOSTICS claim.
                          // relatedDocumentSupport:false is the honest shape
                          // (v1 pulls per document, never interleaves
                          // related-diagnostic documents; a diagnostic
                          // version is NOT claimed either — the pull answers
                          // ride the document's own sync frame, the
                          // PositionConverter already keeps them honest).
                          // Declaring this is what lets a clangd-class server
                          // FLIP to pull; the push route stays armed for
                          // every server that never took the pull.
                          {QStringLiteral("diagnostic"),
                           QJsonObject{
                               {QStringLiteral("relatedDocumentSupport"),
                                false}}},
                          // GATE 4 car I3: the OUTLINE claim. ONLY
                          // hierarchicalDocumentSymbolSupport is declared —
                          // the tree shape is what the outline dock paints
                          // DIRECTLY (children nest under their container),
                          // and tag support (deprecated/declaration markers)
                          // is NOT claimed: the dock is a plain text tree
                          // and cannot paint strike-through or dimming, so
                          // an honest false beats a lie the server would
                          // hold us to (the car C claim-honesty law). A
                          // server that ignores the claim and answers the
                          // FLAT SymbolInformation[] list is still READ
                          // (the app-side outline decode rebuilds from
                          // containerName — the fakeserver's symflat leg is
                          // its far-side witness), never ignored.
                          {QStringLiteral("documentSymbol"),
                           QJsonObject{
                               {QStringLiteral("hierarchicalDocumentSymbolSupport"),
                                true}}}}},
            {QStringLiteral("window"),
             QJsonObject{{QStringLiteral("workDoneProgress"), false}}}});
    // The template deep-merges ON TOP (its ${WORKSPACE_ROOT} expands first,
    // then objects recurse / arrays replace — the one merge rule, applied
    // twice: config-over-built-in and template-over-built-params).
    const QJsonObject expanded
        = expandTemplateValue(spec.initializeTemplate).toObject();
    return deepMerge(params, expanded);
}

QJsonValue LspHub::expandTemplateValue(const QJsonValue& value) const
{
    if (value.isString())
        return expand(value.toString());
    if (value.isArray()) {
        QJsonArray out;
        for (const QJsonValue& item : value.toArray())
            out.append(expandTemplateValue(item));
        return out;
    }
    if (value.isObject()) {
        QJsonObject out;
        const QJsonObject in = value.toObject();
        for (auto it = in.begin(); it != in.end(); ++it)
            out.insert(it.key(), expandTemplateValue(it.value()));
        return out;
    }
    return value;
}

// -------------------------------------------------------------- lifecycle
void LspHub::registerClient(const QString& specName, SpecClient& entry)
{
    qmn::lsp::LspClient* client = entry.client;
    connect(client, &qmn::lsp::LspClient::serverShowMessage, this,
            [this, specName](int type, const QString& message) {
                emit serverShowMessage(specName, type, message);
            });
    connect(client, &qmn::lsp::LspClient::serverLogMessage, this,
            [this, specName](int type, const QString& message) {
                emit serverLogMessage(specName, type, message);
            });
    connect(client, &qmn::lsp::LspClient::serverStderr, this,
            [this, specName](const QString& line) {
                emit serverStderr(specName, line);
            });
    connect(client, &qmn::lsp::LspClient::failed, this,
            [this, specName](const QString& reason) {
                // Car C (C3): a dead session cannot be the fold authority any
                // more, and folds are LINE numbers — ranges the dying server
                // may have answered against a text the hub no longer agrees
                // with. So the fold source goes back to the grammar here; the
                // one auto-restart's ready() edge re-arms the feed (PLAN's
                // "teardown/client-death -> clearFoldRanges").
                handBackFolds(specName);
                // Car C (C4): the same for the hint door — a dead server's
                // generation must not linger in the paint when its session
                // does. ONLY sets this hub fed (single-writer convention,
                // D3's shape): an app's hints and DAP's stop table stand.
                handBackHints(specName);
                // Car C (C5): a dead session's PULL generation goes with it
                // (the marks speak the dead server's text). Push-published
                // marks are the server's own trail and stood across death
                // and auto-restart since M8 — that route's stance does not
                // change here; only the hub's pull generations clear.
                stopPullFeeds(specName);
                emit serverFailed(specName, reason);
            });
    // Car C (C5): the DYNAMIC registration path made real — a mid-session
    // registerCapability(textDocument/diagnostic) re-modes this spec's
    // documents through the SAME authority edge an open/re-READY is (a
    // registration IS a fresh claim: it clears the refused bit and arms a
    // full pull; an unregister opens the push suppression the next publish
    // rides, no clear owed — the gate re-reads the registry at every edge).
    connect(client, &qmn::lsp::LspClient::registrationsChanged, this,
            [this, specName] {
                for (auto it = registrations_.constBegin();
                     it != registrations_.constEnd(); ++it)
                    if (it->specName == specName)
                        armPullDiagFeed(it.key(), true);
            });
    connect(client,
            &qmn::lsp::LspClient::diagnosticsReceived,
            this, [this, specName](const QJsonObject& params) {
                onDiagnostics(specName, params);
            });
    // The server-primed write path (machine 5): the hub applies what it can
    // (all-or-nothing), answers the server with the truth, and relays the
    // refusal reasons.
    connect(client, &qmn::lsp::LspClient::serverApplyEdit, this,
            [this, specName](const QJsonValue& id, const QJsonValue& edit) {
                onApplyEdit(specName, id, edit);
            });
    // window/showMessageRequest: the hub only RELAYS — it never picks an
    // action. The relay lands before LspClient's Null default, so an app
    // that answers answerShowMessageRequest(spec, id, item) from
    // inside this signal wins the choice (the first answer to an id is the
    // one that travels).
    connect(client, &qmn::lsp::LspClient::serverShowMessageRequest, this,
            [this, specName](const QJsonValue& id, const QJsonValue& params) {
                emit serverShowMessageRequest(specName, id, params);
            });
    // M8 machine 7 (the stored-configuration feed): a document opened before
    // this session was READY kept its buffer on the VIEW — this is the edge
    // that finally delivers it (qtmonaco's "buffered until init", living in
    // the hub, not the widget). ready() re-fires on every (re-)READY, so a
    // restarted server is re-told the settings too.
    connect(client, &qmn::lsp::LspClient::ready, this, [this, specName] {
        for (auto it = registrations_.constBegin();
             it != registrations_.constEnd(); ++it) {
            if (it->specName == specName) {
                pushWorkspaceConfiguration(it.key());
                // Car C (C3): every re-READY re-arms the fold feed — a
                // restarted server may answer foldingRange this time (the
                // `refused` bit is what this edge clears), and a document
                // that opened while the session was still coming up gets
                // its first ask here.
                armFoldFeed(it.key(), true);
                // Car C (C4): hints refresh on the same edges — a restarted
                // server re-answers the whole set, and a document that
                // opened mid-startup gets its first ask here.
                armHintFeed(it.key());
                // Car C (C5): the pull-diagnostic feed re-arms on the same
                // authority edge — a re-READY CLEARS the refused bit (the
                // restarted session may take the pull this time) and a
                // document that opened mid-startup gets its first pull here.
                armPullDiagFeed(it.key(), true);
            }
        }
    });
}

LspHub::SpecClient* LspHub::specEntry(const QString& specName)
{
    if (closingDown_)
        return nullptr; // teardown in flight: no new sessions, no new spawns
                        // (the pump in waitForStops runs queued code that may
                        // still knock on these doors)
    const QString key = specName.toLower();
    auto it = clients_.find(key);
    if (it != clients_.end())
        return &it.value(); // live or failed: FAILED stays FAILED until the
                            // app calls restartServer (PLAN's lifecycle; a
                            // newly opened document does NOT silently retry)
    auto specIt = specs_.constFind(key);
    if (specIt == specs_.constEnd())
        return nullptr; // no such spec: the honest null, no spawn
    SpecClient& entry = clients_[key];
    entry.spec = specIt.value();
    entry.spec.program = expand(entry.spec.program);
    QStringList args;
    for (const QString& arg : entry.spec.args)
        args << expand(arg);
    entry.spec.args = args;
    entry.client = new qmn::lsp::LspClient(
        [this, spec = entry.spec](QObject* owner) {
            return factory_(spec, owner);
        },
        this);
    registerClient(key, entry);
    entry.client->start(buildInitializeParams(entry.spec)); // LAZY: the first
                                                           // openDocument of
                                                           // this language IS
                                                           // the start signal
    return &entry;
}

qmn::lsp::LspClient* LspHub::clientForSpec(const QString& specName) const
{
    auto it = clients_.constFind(specName.toLower());
    return it == clients_.constEnd() ? nullptr : it->client;
}

bool LspHub::answerShowMessageRequest(const QString& specName,
                                      const QJsonValue& id,
                                      const QJsonValue& actionItem)
{
    // The READ side of the lazy-start registry (deliberately not
    // specEntry — see the header: answering must never spawn; and a FAILED
    // entry's client has no live session, so its respond answers false).
    qmn::lsp::LspClient* client = clientForSpec(specName);
    if (!client)
        return false; // no such spec (or never started): the honest false
    return client->respondShowMessageRequest(id, actionItem);
}

void LspHub::restartServer(const QString& specName)
{
    auto it = clients_.find(specName.toLower());
    if (it == clients_.end() || !it->client)
        return;
    it->client->restartServer(); // resets the budget; ready() re-fires and
                                 // every open document re-didOpens whole
}

// --------------------------------------------------------------- documents
QString LspHub::resolveUri(qmn::view::CodeEditor* editor, const QString& uri)
{
    if (!uri.isEmpty())
        return uri;
    // Car D (D5): a document the hub ALREADY registered resolves to its OWN
    // key. The second view of an open document carries no uri of its own (the
    // app knocked once, with the first view), and a minted key would put a
    // SECOND didOpen on one document — the join rule's far-side frame count is
    // exactly what that would break. This is the hub's own copy of the
    // session's "one document, one uri" rule, and it lands before the
    // documentUri/mint legs, so the untitled mint never forks a document that
    // is already open.
    for (auto it = registrations_.constBegin();
         it != registrations_.constEnd(); ++it)
        if (it->editor && it->editor->document() == editor->document())
            return it.key();
    qmn::view::CodeDocument* doc = editor->document();
    if (!doc->documentUri().isEmpty())
        return doc->documentUri();
    const QString minted = QStringLiteral("untitled:qmn-%1")
                               .arg(++nextUntitled_); // a key is needed: the
                                                      // uri is the document's
                                                      // LSP identity
    doc->setDocumentUri(minted);
    return minted;
}

bool LspHub::openDocument(qmn::view::CodeEditor* editor, const QString& uri,
                          const QString& languageId,
                          const QString& serverName)
{
    if (!editor || !editor->document())
        return false;
    const QString specName
        = !serverName.isEmpty() ? serverName : specNameForLanguage(languageId);
    if (specName.isEmpty())
        return false; // no server claims this language: nothing to sync to
    SpecClient* entry = specEntry(specName);
    if (!entry)
        return false;

    const QString key = resolveUri(editor, uri);
    if (auto it = registrations_.find(key); it != registrations_.end()) {
        // Car D (D5) VIEW JOIN: same uri AND the same document (the
        // owner's document is the registered document — every view in the
        // list shares it, so ANY view of it joins the same registration)
        // is a JOIN, not a re-open: no didClose, no didOpen, no second
        // syncer, no version-stream restart — the far-side frame count is
        // the pin. Same uri, DIFFERENT document: the re-open below stands
        // byte-identical (two documents claiming one uri is the app's bug
        // to avoid, the session's squatter refusal mirrors it session-side).
        if (it->editor && it->editor->document() == editor->document()) {
            if (!it->views.contains(editor)) {
                Registration rv = it.value(); // QMap value semantics:
                rv.views.append(editor);      // edit a copy, write back
                registrations_.insert(key, rv);
                connectViewTaps(key, rv.syncer, editor);
                // The join is an open EDGE for the three feeds (the joined
                // view gets folds/hints/pull marks without waiting for the
                // next edit) — edges the feed tables own, NOT the wire's
                // document lifecycle: armFoldFeed's authorityEdge=true
                // clears a standing refusal for the (re-)opened view, the
                // way a fresh open does.
                armFoldFeed(key, true);
                armHintFeed(key);
                armPullDiagFeed(key, true);
                // publishDiagnostics has no ask to re-send, so the join is
                // NOT an edge that catches a new view up on its own: the
                // registration keeps the LAST report and replays it here
                // (D5). The three arms above only (re-)start timers, so the
                // replay neither races them nor gets cleared by them.
                if (rv.hasPublished) {
                    // GATE 7 car P: the replay replaces only the hub's own
                    // buckets on the joined view (the view may already wear
                    // the IDE's task marks — replay evicts none of them).
                    QStringList labels = rv.publishedLabels;
                    applyServerDiagnostics(QList<qmn::view::CodeEditor*>{editor},
                                           rv.published, labels);
                    registrations_[key].publishedLabels = labels;
                }
            }
            return true; // idempotent: a view that already carries the
                         // document needs nothing, not even a re-arm
        }
        releaseRegistration(key); // re-open = didClose then didOpen (the
                                  // server pins that order)
    }

    Registration reg;
    reg.editor = editor;
    reg.views.append(editor); // the owner IS views.first() (the handover
                               // rule's invariant)
    reg.specName = entry->spec.name;
    reg.syncer = new qmn::lsp::DocumentSyncer(entry->client, this);
    reg.syncer->setDebounceMs(debounceMs_);
    reg.syncer->setUri(key);
    registrations_.insert(key, reg);

    // THE live feed (machine 3 tested this wiring with synthetic deltas;
    // this is the same signal from the real document): every primitive
    // mutation, PRE-OP offsets, undo/redo included. The context is the
    // syncer itself: the captured raw pointer can never fire after it dies
    // (a captured Registration would dangle across releaseRegistration).
    // D5 NOTE: this tap is DOCUMENT-scoped (editApplied rides the one
    // CodeDocument, which fires once per mutation whoever typed) — two
    // views typing one document stay ONE didChange stream, in order, with
    // no version-stream restart (the tst_lsp join pin reads the far-side
    // mirror).
    qmn::view::CodeDocument* doc = editor->document();
    connect(doc, &qmn::view::CodeDocument::editApplied, reg.syncer,
            [syncer = reg.syncer](int start, int end, const QString& inserted) {
                syncer->applyDelta(start, end, inserted);
            });
    // The per-view taps (caret / accept / mouse) + the dying-view relay:
    // connected for the OWNER here, for every JOINER in the join branch
    // (D5).
    connectViewTaps(key, reg.syncer, editor);
    // M8 machine 7: the live re-push of the view's stored workspace
    // configuration (qtmonaco's `update_workspace_configuration`). Context is
    // the SYNCER: it dies with this registration, so a re-open (release +
    // re-register the same editor) can never double-send on one change.
    // D5: the configuration BUFFER is per-view (the view is the buffer):
    // the OWNER view speaks, a joined view never re-pushes its own copy
    // (recorded; the session/demo arm the door through the owner).
    connect(editor, &qmn::view::CodeEditor::workspaceConfigurationChanged,
            reg.syncer, [this, key] { pushWorkspaceConfiguration(key); });
    // The popup-trigger EDIT tap (M8 close-train): connected for EVERY
    // registration, cheap, and inert until setPopupTriggers says otherwise —
    // the slots re-look-up the per-key state and honor its `on` bit. The
    // context is again the syncer: a re-open (release + re-register the same
    // editor) can never double-fire on one signal. D5: DOCUMENT-scoped like
    // the feed — the typing VIEW is not a parameter of this signal, and the
    // popups find it through TriggerState::lastView (the typing view's own
    // cursorMoved tap lands right after this editApplied, before the
    // debounce fires).
    connect(doc, &qmn::view::CodeDocument::editApplied, reg.syncer,
            [this, key](int start, int end, const QString& inserted) {
                onTriggerEdit(key, start, end, inserted);
            });
    // The fold-feed tap (car C, C3): connected for EVERY registration like
    // the trigger taps, and inert until the foldingRange gate says this
    // server is a fold authority. The document REPLACE is covered by this tap
    // too — the core emits a whole-document EditEvent for it, and the C1 seam
    // already cleared the stale override at the replace itself (a fold range
    // speaks line numbers, stale by definition across a replace, so the
    // re-ask is the only honest route).
    connect(doc, &qmn::view::CodeDocument::editApplied, reg.syncer,
            [this, key](int /*start*/, int /*end*/, const QString&) {
                armFoldFeed(key);
                // Car C (C4): hints ride the same edit edge (the hint table
                // speaks the edited document's offsets as loudly as folds'
                // line numbers do).
                armHintFeed(key);
                // Car C (C5): so does the pull-diagnostic debounce — the
                // debounced full pull is the pull route's answer to a push
                // server's post-edit publish. (The plan's `kPullDiagnosticMs`
                // 600 is wider than the fold/hint 300 on purpose: a pull
                // report is the heavier ask of the three.)
                armPullDiagFeed(key);
            });

    reg.syncer->open(doc->toPlainText(), languageId); // didOpen now, or on
                                                      // ready() if the server
                                                      // is still coming up
    // Car C (C3): the didOpen edge of the fold feed. When the session is
    // already READY (another document of this language opened first) this is
    // the ask's arming point; when it is still coming up, foldingRangeLive is
    // false, the arm is a no-op, and the ready() relay arms it instead — the
    // two edges together are the "after didOpen" rule. The fold ask FLUSHES
    // the syncer first (requestFoldsNow), so the didOpen bytes LEAD every
    // foldingRange ask; the fakeserver's fold oracle proves it far-side — it
    // answers folds ONLY from the mirror didOpen/didChange maintain, and exits
    // 2 (featureDoc) if an ask names a document it never saw open.
    armFoldFeed(key, true);
    // Car C (C4): the hint feed opens on the SAME edges — armHintFeed gates on
    // inlayHintLive, so a provider-less server never sees one byte, and the
    // hint ask's own flush-before-ask keeps the positions honest (the
    // converter decodes against the MIRROR, which the flush just made
    // current).
    armHintFeed(key);
    // Car C (C5): the pull feed opens on the same pair of edges (open now,
    // or the ready() relay when the session is still coming up), and its
    // ask FLUSHES first — the report's positions decode against the mirror
    // the flush just made current.
    armPullDiagFeed(key, true);
    // A buffer set BEFORE this document was registered: the session may
    // already be READY (another document of this language opened first), so
    // the open is a push edge too. An empty buffer makes it a no-op.
    pushWorkspaceConfiguration(key);
    return true;
}

void LspHub::closeDocument(qmn::view::CodeEditor* editor)
{
    for (auto it = registrations_.begin(); it != registrations_.end(); ++it) {
        // D5: ANY view of a registered document closes the DOCUMENT
        // (one document, one close — didClose + release of the whole
        // registration, every view's paints cleared).
        if (it->views.contains(editor)) {
            releaseRegistration(it.key());
            return;
        }
    }
}

// The per-view taps for ONE view of a registration (D5): the caret /
// completion-accept / mouse-hover routes are VIEW signals — connected for
// the owner at open and for every joiner at join. Each lambda carries its
// origin view (the popup/insert target) and the SYNCER as context object:
// a registration release drops every tap at once, and a joining view that
// dies first disconnects its own taps by sender death — a captured raw
// pointer can never fire after its view is gone. The destroyed() relay is
// bookkeeping-only: the pointer is compared, never dereferenced (the
// CodeEditor part is already gone when destroyed fires; the old shape's
// editorAlive flag lives on through onViewDestroyed into
// releaseRegistration).
void LspHub::connectViewTaps(const QString& uri,
                             qmn::lsp::DocumentSyncer* context,
                             qmn::view::CodeEditor* view)
{
    connect(view, &qmn::view::CodeEditor::cursorMoved, context,
            [this, uri, view](qmn::view::TextPosition pos) {
                onTriggerCaretMoved(uri, pos, view);
            });
    connect(view, &qmn::view::CodeEditor::completionAccepted, context,
            [this, uri, view](int /*index*/,
                              const qmn::view::CodeEditor::CompletionItem& item) {
                onTriggerAccept(uri, item, view); // the ACCEPT route
                                                  // (post-1.8.0 sliver): the
                                                  // hub does the insert
            });
    connect(view, &qmn::view::CodeEditor::mouseHovered, context,
            [this, uri, view](qmn::view::TextPosition pos) {
                onTriggerMouseHover(uri, pos, view); // the MOUSE-hover route
            });
    connect(view, &QObject::destroyed, this, [this, uri, view] {
        onViewDestroyed(uri, view);
    });
}

// The dying-view bookkeeping (D5). The LAST view's death releases the
// registration (didClose, and the editorAlive=false teardown shape the old
// single-view relay used: the dying view's paints died with its widget, so
// the view-side clears are skipped). An OWNER death with survivors HANDS
// OVER: views.first() becomes the new owner — the syncer, the version
// stream and the feeds all STAND (no re-didOpen; the far-side pin proves
// the stream never broke), the trigger anchor moves with the owner. A
// JOINED view's death is a plain removal: its paint died with its widget,
// nothing needs clearing and nothing on the wire changes.
void LspHub::onViewDestroyed(const QString& uri, qmn::view::CodeEditor* view)
{
    auto it = registrations_.find(uri);
    if (it == registrations_.end())
        return; // closeDocument (or a hub close) released it first
    Registration rv = it.value();
    rv.views.removeAll(view); // pointer comparison only — `view` is a
                              // half-dead QObject here
    if (rv.views.isEmpty()) {
        releaseRegistration(uri, /*editorAlive=*/false);
        return;
    }
    if (rv.editor == view) {
        rv.editor = rv.views.first(); // the HANDOVER
        if (TriggerState* t = triggerFor(uri))
            t->lastView = rv.editor; // the popup anchor moves too
    }
    registrations_.insert(uri, rv); // write back (QMap value semantics)
}

void LspHub::releaseRegistration(const QString& uri, bool editorAlive)
{
    auto it = registrations_.find(uri);
    if (it == registrations_.end())
        return;
    qmn::lsp::LspClient* client = clientForUri(uri); // BEFORE the erase
    Registration reg = it.value();
    registrations_.erase(it);
    // The trigger state dies with the registration: timers off, and an
    // in-flight completion gets canceled so its handler (which re-looks-up
    // this registration and finds it gone) can never show into a closed
    // document. MOVE the state out before erasing, and erase BEFORE the
    // cancel: cancel() fires the stale handler synchronously, and that
    // handler must already find no state/registration to touch.
    std::unique_ptr<TriggerState> trig;
    auto tit = triggers_.find(uri);
    if (tit != triggers_.end()) {
        trig = std::move(tit->second);
        triggers_.erase(tit);
    }
    if (trig && trig->pendingCompletion != 0 && client)
        client->cancel(trig->pendingCompletion);
    if (trig && trig->pendingSignature != 0 && client)
        client->cancel(trig->pendingSignature); // car C: same die-with-the-
                                                // registration discipline for
                                                // the signature ask
    // The fold feed (car C, C3) dies the same way: timer off, the in-flight
    // foldingRange ask canceled (its handler re-looks-up folds_ + this
    // registration and finds neither), and the VIEW-side override wiped —
    // but ONLY a set this feed actually installed (the single-writer
    // convention D3 minted for hints: an app that used C1's public door on
    // this editor keeps its own fold authority), and only while the editor is
    // still a live object. On the editor-destroyed path the fold store dies
    // with the widget, so there is nothing to wipe (and knocking a destroyed
    // CodeEditor is UB — this is why the door carries the liveness flag).
    std::unique_ptr<FoldFeed> fold;
    auto fit = folds_.find(uri);
    if (fit != folds_.end()) {
        fold = std::move(fit->second);
        folds_.erase(fit);
    }
    if (fold && fold->pendingRequest != 0 && client)
        client->cancel(fold->pendingRequest);
    if (fold && fold->fed && editorAlive && !reg.views.isEmpty()) {
        fold->fed = false;
        paintAll(reg.views, &qmn::view::CodeEditor::clearFoldRanges);
        // the grammar serves again — in EVERY view of the document (D5)
    }
    // Car C (C4): the hint teardown, same walk (cancel the in-flight ask,
    // and clear ONLY a set this hub wrote — D3's single-writer convention,
    // the door the app or DAP filled last stands untouched).
    std::unique_ptr<HintFeed> hint;
    auto hit = hints_.find(uri);
    if (hit != hints_.end()) {
        hint = std::move(hit->second);
        hints_.erase(hit);
    }
    if (hint && hint->pendingRequest != 0 && client)
        client->cancel(hint->pendingRequest);
    if (hint && hint->fed && editorAlive && !reg.views.isEmpty()) {
        hint->fed = false;
        paintAll(reg.views, &qmn::view::CodeEditor::setInlayHints,
                 QVector<qmn::view::CodeEditor::InlayHint>{});
        // whole-set door: empty clears — in every view (D5)
    }
    // Car C (C5): the pull-feed teardown, same walk. The CLEAR is narrower
    // than folds'/hints' on purpose: a close does NOT wipe push-published
    // marks — that route's stance stood since M8 and C5 does not change it;
    // only a door whose LAST full-set write was this hub's PULL generation
    // clears (stale-pull risk), and only while the editor is alive.
    std::unique_ptr<PullDiagFeed> pull;
    auto pit = pulls_.find(uri);
    if (pit != pulls_.end()) {
        pull = std::move(pit->second);
        pulls_.erase(pit);
    }
    if (pull && pull->pendingRequest != 0 && client)
        client->cancel(pull->pendingRequest);
    if (pull && pull->fed && editorAlive && !reg.views.isEmpty()) {
        pull->fed = false;
        applyServerDiagnostics(reg.views,
                               QVector<qmn::view::CodeEditor::Diagnostic>{},
                               reg.publishedLabels); // GATE 7 car P: the
        // hub clears ONLY its own labels (was: the whole-set door, which could
        // wipe a task feed's marks — the recorded limit that ended here)
    }
    // D5: closing a DOCUMENT dismisses the LSP popups in every LIVE view —
    // a hover/completion popup speaks the closed document's session (the
    // editor-destroyed path needs none: the popups died with their widget).
    // Recorded Car-D widening of the close shape (the single-view release
    // never touched popups; hiding on a popup-free view is a no-op).
    if (editorAlive) {
        for (qmn::view::CodeEditor* v : reg.views) {
            v->hideCompletionList();
            v->hideHover();
        }
    }
    if (reg.syncer) {
        reg.syncer->close(); // didClose (a stopped server drops it silently,
                             // the M2 notify rule)
        reg.syncer->deleteLater();
    }
}

// M8 machine 7: the stored workspace configuration — the VIEW's buffer
// (setStoredWorkspaceConfiguration) pushed to the wire. The rules are the
// honest ones:
//   - no registration / no live client / not READY: NOTHING goes out. The
//     buffer waits on the view and this door is re-knocked by ready() (which
//     re-fires on every (re-)READY) and by the view's own change signal;
//   - an EMPTY buffer means "never configured" = the spec default, so the
//     hub sends NOTHING: an empty settings object would tell the server "no
//     settings", which is not the same claim as "I have no opinion";
//   - a buffer that is not a JSON OBJECT is refused locally: there is no
//     legal params shape for it (the Python shim's json.dumps always
//     produces one; a hand-fed non-object must not reach the server).
void LspHub::pushWorkspaceConfiguration(const QString& uri)
{
    if (closingDown_)
        return; // teardown in flight: no new wire traffic
    const auto it = registrations_.constFind(uri);
    if (it == registrations_.constEnd() || !it->editor)
        return; // released between the signal and the delivery
    qmn::lsp::LspClient* client = clientForUri(uri);
    if (!client || !client->isReady())
        return;
    const QString json = it->editor->storedWorkspaceConfiguration();
    if (json.trimmed().isEmpty())
        return;
    QJsonParseError err{};
    const QJsonDocument parsed = QJsonDocument::fromJson(json.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !parsed.isObject())
        return;
    QJsonObject params;
    params.insert(QStringLiteral("settings"), parsed.object());
    client->notify(QStringLiteral("workspace/didChangeConfiguration"), params);
}

namespace {
// The willSaveWaitUntil half of the textDocumentSync capability (M8 machine
// 6): an integer change form or an absent key never advertises it; only the
// TextDocumentSyncOptions OBJECT with a true `willSaveWaitUntil` does.
bool willSaveWaitUntilOffered(const qmn::lsp::LspClient* client)
{
    const QJsonValue sync = client->serverCapabilities().value(
        QStringLiteral("textDocumentSync"));
    if (!sync.isObject())
        return false;
    return sync.toObject().value(QStringLiteral("willSaveWaitUntil")).toBool();
}
} // namespace

void LspHub::saveDocument(qmn::view::CodeEditor* editor)
{
    qmn::lsp::DocumentSyncer* syncer = syncerFor(editor);
    qmn::lsp::LspClient* client =
        (syncer && !closingDown_) ? clientForUri(syncer->uri()) : nullptr;
    if (!syncer || !client || !client->isReady()
        || !willSaveWaitUntilOffered(client)) {
        if (syncer)
            syncer->save(); // flush-then-didSave (machine 3's door)
        // Car C (C5): the didSave edge of the pull feed — the plan's
        // "after didSave" trigger, armed right where the didSave bytes go
        // out (the ask's own flush keeps it honest either way).
        if (syncer)
            armPullDiagFeed(syncer->uri());
        if (editor && editor->document())
            editor->document()->markSaved(); // the modified flag is the
                                             // document's
        return;
    }
    // The advertised round trip (semantics: the door comment in the header).
    // The flush FIRST is the same act that makes feature frames honest: the
    // request's TextDocumentIdentifier rides a mirror that already holds
    // every keystroke. reason 1 = TextDocumentSaveReason.Manual.
    const QString uri = syncer->uri();
    client->request(
        QStringLiteral("textDocument/willSaveWaitUntil"),
        QJsonObject{{QStringLiteral("textDocument"),
                     QJsonObject{{QStringLiteral("uri"), uri}}},
                    {QStringLiteral("reason"), 1}},
        [this, uri](const qmn::protocol::RpcClient::Reply& reply) {
            // RE-RESOLVE by uri: the editor may have died, the document may
            // have closed, the client may have restarted since the request
            // (the hub dtor releases every registration BEFORE stopping the
            // clients, so a late reply finds an empty table and stops).
            auto it = registrations_.constFind(uri);
            qmn::view::CodeEditor* ed =
                it == registrations_.constEnd() ? nullptr : it->editor;
            qmn::lsp::DocumentSyncer* nowSyncer = syncerFor(ed);
            if (!ed || !nowSyncer)
                return; // the document is gone: nothing left to save
            if (!reply.isError && !reply.result.isNull()) {
                // The reply is a bare TextEdit[] in the machine-3 sync mode
                // (formatting shape) — but a server may also answer a full
                // WorkspaceEdit. The applier stays ALL-OR-NOTHING: a refused
                // batch changes nothing, and the save proceeds regardless
                // (PLAN: the round trip is a courtesy, not a veto).
                const ApplyReport report =
                    reply.result.isArray()
                        ? applyTextEditList(ed, reply.result,
                                            clientForUri(uri))
                        : applyReplyEdit(reply.result, clientForUri(uri));
                Q_UNUSED(report); // v1 does not surface wswu refusals: the
                                  // didSave marker is the observable trail
            }
            nowSyncer->save(); // any applied edit's endServerEdit full sync
                               // is already queued, so the didSave rides the
                               // EDITED model — the ordering PLAN pins
            // Car C (C5): the didSave pull edge, same as the plain branch —
            // armed off the WILLING path too.
            armPullDiagFeed(nowSyncer->uri());
            if (ed->document())
                ed->document()->markSaved();
        });
}

qmn::lsp::DocumentSyncer* LspHub::syncerFor(
    qmn::view::CodeEditor* editor) const
{
    for (auto it = registrations_.constBegin(); it != registrations_.constEnd();
         ++it)
        if (it->views.contains(editor))
            // D5: ANY view of the registered document resolves to the ONE
            // syncer — a hover asked on view B rides view A's mirror (the
            // flush-before-ask rule keeps it honest whoever typed). This
            // one scan is also what makes every feature door, saveDocument
            // and setPopupTriggers resolve both views.
            return it->syncer;
    return nullptr;
}

qmn::lsp::LspClient* LspHub::clientForUri(const QString& uri) const
{
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd())
        return nullptr;
    auto client = clients_.constFind(reg->specName.toLower());
    return client == clients_.constEnd() ? nullptr : client->client;
}

void LspHub::setDebounceMs(int ms)
{
    debounceMs_ = ms;
    for (auto it = registrations_.begin(); it != registrations_.end(); ++it)
        if (it->syncer)
            it->syncer->setDebounceMs(ms); // a live knob, like every M19
                                           // options door
}

// ------------------------------------------------------------- diagnostics
namespace {
// THE ONE diagnostic decoder (C5's refactor): the push route's
// `params.diagnostics[]` and the pull route's `report.items[]` are the SAME
// Diagnostic shape on the wire, so the severity/range-clamp/swap discipline
// exists exactly ONCE. `text` is the clamping frame (the syncer MIRROR —
// the only frame whose offsets the door's paint can trust) and `encoding`
// the negotiated one. Tolerant-read rules: an out-of-range severity reads
// Error, an inverted range SWAPS (the liar's range read the way it was
// meant), positions clamp through the PositionConverter.
QVector<qmn::view::CodeEditor::Diagnostic> decodeDiagnosticItems(
    const QJsonArray& incoming, const QString& text,
    qmn::lsp::PositionConverter::Encoding encoding)
{
    QVector<qmn::view::CodeEditor::Diagnostic> decoded;
    decoded.reserve(incoming.size());
    for (const QJsonValue& value : incoming) {
        const QJsonObject diag = value.toObject();
        const QJsonObject range
            = diag.value(QStringLiteral("range")).toObject();
        const QJsonObject start
            = range.value(QStringLiteral("start")).toObject();
        const QJsonObject end = range.value(QStringLiteral("end")).toObject();
        const qmn::lsp::ModelPosition from
            = qmn::lsp::PositionConverter::toModelPosition(
                text, start.value(QStringLiteral("line")).toInt(),
                start.value(QStringLiteral("character")).toInt(), encoding);
        const qmn::lsp::ModelPosition to
            = qmn::lsp::PositionConverter::toModelPosition(
                text, end.value(QStringLiteral("line")).toInt(),
                end.value(QStringLiteral("character")).toInt(), encoding);
        qmn::view::CodeEditor::Diagnostic out;
        out.startLine = from.line;
        out.startCol = from.col;
        out.endLine = to.line;
        out.endCol = to.col;
        if (out.endLine < out.startLine
            || (out.endLine == out.startLine && out.endCol < out.startCol))
            std::swap(out.startLine, out.endLine); // a liar's inverted range:
                                                   // read it the tolerant way
        if (out.endLine == out.startLine && out.endCol < out.startCol)
            std::swap(out.startCol, out.endCol);
        const int wireSeverity
            = diag.value(QStringLiteral("severity")).toInt(kLspSeverityError);
        switch (wireSeverity) {
        case 2:
            out.severity = qmn::view::CodeEditor::Severity::Warning;
            break;
        case 3:
            out.severity = qmn::view::CodeEditor::Severity::Information;
            break;
        case 4:
            out.severity = qmn::view::CodeEditor::Severity::Hint;
            break;
        default: // 1 and anything out of range: Error (the safe read)
            out.severity = qmn::view::CodeEditor::Severity::Error;
            break;
        }
        out.message = diag.value(QStringLiteral("message")).toString();
        out.source = diag.value(QStringLiteral("source")).toString();
        decoded.append(out);
    }
    return decoded;
}
} // namespace

void LspHub::onDiagnostics(const QString& specName, const QJsonObject& params)
{
    if (closingDown_)
        return; // the teardown pump still drains the socket: a late publish
                // has nothing to paint into (registrations_ are already gone)
    const QString uri = params.value(QStringLiteral("uri")).toString();
    auto reg = registrations_.find(uri);
    if (reg == registrations_.end())
        return; // not our document (a window/showMessageRequest-style
                // broadcast): nothing to paint
    // The cross-wire guard: a publish from a server that is NOT the one this
    // document's spec resolved to is a wire lie — drop it, do not paint it.
    auto entry = clients_.constFind(specName.toLower());
    if (entry == clients_.constEnd() || clientForUri(uri) != entry->client)
        return;
    // THE PULL-MODE SUPPRESSION (C5): a server that TOOK the pull (static
    // provider or dynamic registration — the same gate the feed asks with)
    // and pushes anyway would race two authorities into one door. Its push
    // is DROPPED for as long as the pull is live for THIS document — and
    // when the pull falls through (the refused bit), this guard opens again
    // and the push route RESUMES: the decoder below is untouched on both
    // sides of the fallback, exactly the plan's "the armed decoder resumes".
    if (pullDiagnosticsLive(uri))
        return;
    const qmn::lsp::LspClient* client = clientForUri(uri);
    const qmn::lsp::PositionConverter::Encoding encoding
        = qmn::lsp::PositionConverter::fromWire(
            client ? client->positionEncoding() : QString());
    const QString text = reg->syncer->mirrorText(); // the clamping frame
    const QVector<qmn::view::CodeEditor::Diagnostic> decoded
        = decodeDiagnosticItems(
            params.value(QStringLiteral("diagnostics")).toArray(), text,
            encoding);
    reg->published = decoded; // D5: the registration keeps the LAST report
    reg->hasPublished = true; // (the WHOLE array, empty included: a publish
                              // of [] is "no more problems", and a joined
                              // view deserves that same truth)
    applyServerDiagnostics(reg->views, decoded,
                           reg->publishedLabels); // GATE 7 car P: bucket
                                                  // replacement, per label —
                                                  // and D5: every view of
                                                  // the document
                       // The fed bit is NOT turned here: push-published
                       // marks are the SERVER's own trail — the pre-C5
                       // stance that a close never wipes them stands
                                          // — and only the hub's PULL
                                          // generations are its to clear.
}

// ------------------------------------------------- feature doors (machine 5)
namespace {
// The LOCAL refusals speak the codes a SERVER would have used, so a feature
// handler cannot tell a hub gate from a server answer: -32002 = no live
// server serves this document, -32601 = the provider is not offered (the
// M2 rule for a non-Ready door: a refusal answers EXACTLY ONCE, never
// silence).
constexpr int kRefusalNoServer = qmn::lsp::LspClient::kWireServerNotInitialized;
constexpr int kRefusalNoProvider = -32601;

qmn::protocol::RpcClient::Reply localRefusal(int code, const QString& message)
{
    qmn::protocol::RpcClient::Reply reply;
    reply.isError = true;
    reply.code = code;
    reply.message = message;
    return reply;
}

// The v1 feature gate is the initialize CAPABILITIES (the registration
// registry M2 built is the pull-model half, M8b): the key counts as offered
// when it is PRESENT and not `false` — the object/options form counts (a
// server may answer {"workDoneProgress":true}; renameProvider is an object
// when prepareProvider rides along).
bool capabilityOffered(const qmn::lsp::LspClient* client, const QString& key)
{
    const QJsonValue value = client->serverCapabilities().value(key);
    if (value.isUndefined() || value.isNull())
        return false;
    if (value.isBool())
        return value.toBool();
    return true;
}
} // namespace

bool LspHub::featureGate(qmn::view::CodeEditor* editor,
                         const QString& capabilityKey,
                         const FeatureHandler& onReply, FeatureTarget* target)
{
    *target = FeatureTarget{};
    if (closingDown_ || !editor) {
        if (onReply)
            onReply(localRefusal(kRefusalNoServer,
                                 QStringLiteral("the hub is closing down")));
        return false;
    }
    qmn::lsp::DocumentSyncer* syncer = syncerFor(editor);
    qmn::lsp::LspClient* client =
        syncer ? clientForUri(syncer->uri()) : nullptr;
    if (!syncer || !syncer->isOpen() || !client || !client->isReady()) {
        if (onReply) {
            const QString what =
                syncer ? syncer->uri() : QStringLiteral("document not registered");
            onReply(localRefusal(kRefusalNoServer,
                                 QStringLiteral("no live server serves %1").arg(what)));
        }
        return false;
    }
    if (!capabilityKey.isEmpty() && !capabilityOffered(client, capabilityKey)) {
        if (onReply)
            onReply(localRefusal(kRefusalNoProvider,
                                 QStringLiteral("capability \"%1\" is not offered")
                                     .arg(capabilityKey)));
        return false;
    }
    syncer->flush(); // THE act that makes the frame honest: the wire Position
                     // is built against the mirror, the text the server holds
    target->syncer = syncer;
    target->client = client;
    return true;
}

// The one model-frame -> wire-frame hop the feature doors need (the caret's
// line/col through PositionConverter against the mirror). Roundabout on
// purpose: toPosition honors the NEGOTIATED encoding, and fromModelPosition
// is the model-frame entry into the document's offset frame.
QJsonObject LspHub::wirePosition(const qmn::lsp::DocumentSyncer* syncer,
                                 const qmn::view::TextPosition& pos) const
{
    const QString text = syncer->mirrorText();
    const int offset = qmn::lsp::PositionConverter::fromModelPosition(
        text, qmn::lsp::ModelPosition{pos.line, pos.col});
    const qmn::lsp::LspPosition wire = qmn::lsp::PositionConverter::toPosition(
        text, offset, syncer->encoding());
    return QJsonObject{{QStringLiteral("line"), wire.line},
                       {QStringLiteral("character"), wire.character}};
}

QJsonObject LspHub::wireDocumentPosition(
    const qmn::lsp::DocumentSyncer* syncer,
    const qmn::view::TextPosition& pos) const
{
    return QJsonObject{{QStringLiteral("textDocument"),
                        QJsonObject{{QStringLiteral("uri"), syncer->uri()}}},
                       {QStringLiteral("position"), wirePosition(syncer, pos)}};
}

qint64 LspHub::requestHover(qmn::view::CodeEditor* editor,
                            const qmn::view::TextPosition& position,
                            const FeatureHandler& onReply)
{
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("hoverProvider"), onReply, &t))
        return 0;
    return t.client->request(QStringLiteral("textDocument/hover"),
                             wireDocumentPosition(t.syncer, position), onReply);
}

qint64 LspHub::requestDefinition(qmn::view::CodeEditor* editor,
                                 const qmn::view::TextPosition& position,
                                 const FeatureHandler& onReply)
{
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("definitionProvider"), onReply, &t))
        return 0;
    return t.client->request(QStringLiteral("textDocument/definition"),
                             wireDocumentPosition(t.syncer, position), onReply);
}

qint64 LspHub::requestReferences(qmn::view::CodeEditor* editor,
                                 const qmn::view::TextPosition& position,
                                 bool includeDeclaration,
                                 const FeatureHandler& onReply)
{
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("referencesProvider"), onReply, &t))
        return 0;
    QJsonObject params = wireDocumentPosition(t.syncer, position);
    params.insert(QStringLiteral("context"),
                  QJsonObject{{QStringLiteral("includeDeclaration"),
                               includeDeclaration}});
    return t.client->request(QStringLiteral("textDocument/references"), params,
                             onReply);
}

qint64 LspHub::requestCompletion(qmn::view::CodeEditor* editor,
                                 const qmn::view::TextPosition& position,
                                 const FeatureHandler& onReply,
                                 const QString& triggerCharacter)
{
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("completionProvider"), onReply, &t))
        return 0;
    QJsonObject params = wireDocumentPosition(t.syncer, position);
    QJsonObject context;
    if (triggerCharacter.isEmpty()) {
        context.insert(QStringLiteral("triggerKind"), 1); // Invoked
    } else {
        context.insert(QStringLiteral("triggerKind"), 2); // TriggerForCharacter
        context.insert(QStringLiteral("triggerCharacter"), triggerCharacter);
    }
    params.insert(QStringLiteral("context"), context);
    return t.client->request(QStringLiteral("textDocument/completion"), params,
                             onReply);
}

qint64 LspHub::resolveCompletionItem(qmn::view::CodeEditor* editor,
                                     const QJsonObject& item,
                                     const FeatureHandler& onReply)
{
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("completionProvider"), onReply, &t))
        return 0;
    // resolveProvider is NESTED (completionProvider's object form; the spec
    // defaults it to false), so the flat key gate above is not enough.
    const QJsonValue completion =
        t.client->serverCapabilities().value(QStringLiteral("completionProvider"));
    if (!completion.isObject()
        || !completion.toObject().value(QStringLiteral("resolveProvider")).toBool()) {
        if (onReply)
            onReply(localRefusal(kRefusalNoProvider,
                                 QStringLiteral("capability "
                                                "\"completionProvider.resolveProvider\" "
                                                "is not offered")));
        return 0;
    }
    // Params ARE the item (spec): the app hands back what the list sent.
    return t.client->request(QStringLiteral("completionItem/resolve"),
                             QJsonValue(item), onReply);
}

qint64 LspHub::requestSignatureHelp(qmn::view::CodeEditor* editor,
                                    const qmn::view::TextPosition& position,
                                    const FeatureHandler& onReply,
                                    const QString& triggerCharacter)
{
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("signatureHelpProvider"), onReply,
                     &t))
        return 0;
    QJsonObject params = wireDocumentPosition(t.syncer, position);
    QJsonObject context;
    if (triggerCharacter.isEmpty()) {
        context.insert(QStringLiteral("triggerKind"), 1); // Invoked
    } else {
        context.insert(QStringLiteral("triggerKind"), 2); // TriggerForCharacter
        context.insert(QStringLiteral("triggerCharacter"), triggerCharacter);
    }
    params.insert(QStringLiteral("context"), context);
    return t.client->request(QStringLiteral("textDocument/signatureHelp"),
                             params, onReply);
}

qint64 LspHub::requestCodeActions(qmn::view::CodeEditor* editor,
                                  const qmn::view::TextPosition& position,
                                  const FeatureHandler& onReply)
{
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("codeActionProvider"), onReply, &t))
        return 0;
    QJsonObject params = wireDocumentPosition(t.syncer, position);
    const QJsonObject positionObject =
        params.value(QStringLiteral("position")).toObject();
    params.remove(QStringLiteral("position")); // the range shape wins here
    params.insert(QStringLiteral("range"),
                  QJsonObject{{QStringLiteral("start"), positionObject},
                              {QStringLiteral("end"), positionObject}});
    // context.diagnostics: the document's CURRENT decoded diagnostics,
    // re-encoded through the mirror's wire frame — clangd's quickfixes key
    // off them, and the hub is the only party holding the decoded set.
    const QString text = t.syncer->mirrorText();
    const qmn::lsp::PositionConverter::Encoding enc = t.syncer->encoding();
    QJsonArray diagnostics;
    const QVector<qmn::view::CodeEditor::Diagnostic> current =
        editor->diagnostics();
    for (const qmn::view::CodeEditor::Diagnostic& diag : current) {
        const qmn::lsp::LspPosition from = qmn::lsp::PositionConverter::toPosition(
            text,
            qmn::lsp::PositionConverter::fromModelPosition(
                text, qmn::lsp::ModelPosition{diag.startLine, diag.startCol}),
            enc);
        const qmn::lsp::LspPosition to = qmn::lsp::PositionConverter::toPosition(
            text,
            qmn::lsp::PositionConverter::fromModelPosition(
                text, qmn::lsp::ModelPosition{diag.endLine, diag.endCol}),
            enc);
        QJsonObject record{
            {QStringLiteral("range"),
             QJsonObject{{QStringLiteral("start"),
                          QJsonObject{{QStringLiteral("line"), from.line},
                                      {QStringLiteral("character"), from.character}}},
                         {QStringLiteral("end"),
                          QJsonObject{{QStringLiteral("line"), to.line},
                                      {QStringLiteral("character"), to.character}}}}},
            {QStringLiteral("severity"), static_cast<int>(diag.severity) + 1},
            {QStringLiteral("message"), diag.message}};
        if (!diag.source.isEmpty()) // the post-1.8.0 label rides ONLY when
                                    // the producer sent one: the context
                                    // stays byte-identical for unlabeled
                                    // servers (the fakeserver's machine-5
                                    // scan-compare sees the same symmetry)
            record.insert(QStringLiteral("source"), diag.source);
        diagnostics.append(record);
    }
    params.insert(QStringLiteral("context"),
                  QJsonObject{{QStringLiteral("diagnostics"), diagnostics}});
    return t.client->request(QStringLiteral("textDocument/codeAction"), params,
                             onReply);
}

qint64 LspHub::requestFormatting(qmn::view::CodeEditor* editor,
                                 const FeatureHandler& onReply)
{
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("documentFormattingProvider"),
                     onReply, &t))
        return 0;
    // v1 sends fixed options (the view indents with literal tabs; there is
    // no formatter-settings surface yet — that joins with the popup train).
    return t.client->request(
        QStringLiteral("textDocument/formatting"),
        QJsonObject{{QStringLiteral("textDocument"),
                     QJsonObject{{QStringLiteral("uri"), t.syncer->uri()}}},
                    {QStringLiteral("options"),
                     QJsonObject{{QStringLiteral("tabSize"), 4},
                                 {QStringLiteral("insertSpaces"), true}}}},
        onReply);
}

qint64 LspHub::requestRename(qmn::view::CodeEditor* editor,
                             const qmn::view::TextPosition& position,
                             const QString& newName,
                             const FeatureHandler& onReply)
{
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("renameProvider"), onReply, &t))
        return 0;
    QJsonObject params = wireDocumentPosition(t.syncer, position);
    params.insert(QStringLiteral("newName"), newName);
    return t.client->request(QStringLiteral("textDocument/rename"), params,
                             onReply);
}

qint64 LspHub::requestDocumentSymbol(qmn::view::CodeEditor* editor,
                                     const FeatureHandler& onReply)
{
    // The tenth sibling (I3): no position params — the document IS the
    // subject. Everything else rides the sibling machinery unchanged:
    // featureGate (local refusals fire the handler with the machine reason;
    // 0 = nothing was sent), the syncer FLUSH before the frame (the tree
    // answers the text the server HOLDS — the far-side model witness
    // proves the flush, tst_lsp's liveness leg edits then re-asks), and
    // car-D resolution through any live view.
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("documentSymbolProvider"),
                     onReply, &t))
        return 0;
    return t.client->request(
        QStringLiteral("textDocument/documentSymbol"),
        QJsonObject{{QStringLiteral("textDocument"),
                     QJsonObject{{QStringLiteral("uri"), t.syncer->uri()}}}},
        onReply);
}

qint64 LspHub::requestWorkspaceSymbol(qmn::view::CodeEditor* editor,
                                      const QString& query,
                                      const FeatureHandler& onReply)
{
    // The eleventh sibling (GATE 7 car S): the query is workspace-wide, but
    // the ANSWER OWNER is a server, and the hub's honest resolver for "which
    // server" has always been the live registration — the focused tab's, via
    // the same featureGate. A document no spec claims therefore refuses with
    // the machine's own face (no server serves it), and an un-offering
    // provider refuses LOCAL (-32601-class, the wire stays silent — the
    // reqlog far side proves it). The gate's syncer FLUSH rides untouched:
    // this query does not address one document's text, and a door that
    // skipped the flush would be the one sibling with a stale-text window.
    FeatureTarget t;
    if (!featureGate(editor, QStringLiteral("workspaceSymbolProvider"),
                     onReply, &t))
        return 0;
    return t.client->request(QStringLiteral("workspace/symbol"),
                             QJsonObject{{QStringLiteral("query"), query}},
                             onReply);
}

// ------------------------------------------------- popup triggering (M8 sliver)
// PLAN always assigned this half to the app side ("All triggering is
// glue-side (cursorMoved/editApplied)"); the M8 close-train wired it into
// the hub, where the feature doors, the syncer mirror and the registration
// bookkeeping already live. The view stays display-only: only the DECISION
// of when to ask moved here. Everything is opt-in per editor — a hub that
// never calls setPopupTriggers changes not one wire byte. (The state struct
// and the decode helpers sit up top, where releaseRegistration needs them.)

LspHub::TriggerState* LspHub::triggerEntry(const QString& uri)
{
    auto it = triggers_.find(uri);
    if (it != triggers_.end())
        return it->second.get();
    auto state = std::make_unique<TriggerState>();
    TriggerState* raw = state.get();
    raw->completionTimer.setSingleShot(true);
    raw->hoverTimer.setSingleShot(true);
    raw->signatureTimer.setSingleShot(true);
    connect(&raw->completionTimer, &QTimer::timeout, this,
            [this, uri] { fireCompletionTrigger(uri); });
    connect(&raw->hoverTimer, &QTimer::timeout, this,
            [this, uri] { fireHoverTrigger(uri); });
    connect(&raw->signatureTimer, &QTimer::timeout, this,
            [this, uri] { fireSignatureTrigger(uri); });
    triggers_.emplace(uri, std::move(state));
    return raw;
}

LspHub::TriggerState* LspHub::triggerFor(const QString& uri) const
{
    auto it = triggers_.find(uri);
    return it == triggers_.end() ? nullptr : it->second.get();
}

// D5: the validated interaction anchor for a registration (see the
// triggerView door's comment in the header). With no TriggerState there is
// no anchor, the owner speaks.
qmn::view::CodeEditor* LspHub::interactionView(
    const QMap<QString, Registration>::const_iterator& reg) const
{
    if (const TriggerState* t = triggerFor(reg.key());
        t && t->lastView && reg->views.contains(t->lastView))
        return t->lastView;
    return reg->editor;
}

// D5: the view list of a registration by key (end() when the key is gone
// — a released document's views are nobody's to hide).
QMap<QString, LspHub::Registration>::const_iterator
LspHub::registrationAt(const QString& key) const
{
    return registrations_.constFind(key);
}

// D5: every hide the hub performs closes the popup in EVERY view of the
// document. A feed/trigger CLEAR that lands on one view only would leave
// the other showing an orphan popup the wire can no longer update (the
// popup-owner state is per-document, the popups are per-view — hiding both
// keeps that story one piece).
void LspHub::hidePopupsEverywhere(
    const QMap<QString, Registration>::const_iterator& reg)
{
    if (reg == registrations_.constEnd())
        return;
    for (qmn::view::CodeEditor* v : reg->views) {
        v->hideCompletionList();
        v->hideHover();
    }
}

void LspHub::setPopupTriggers(qmn::view::CodeEditor* editor, bool on)
{
    if (!editor || closingDown_)
        return;
    qmn::lsp::DocumentSyncer* syncer = syncerFor(editor);
    if (!syncer)
        return; // no OPEN hub document: there is no registration to arm
    TriggerState* t = on ? triggerEntry(syncer->uri())
                         : triggerFor(syncer->uri());
    if (!t) { // OFF for a never-armed editor is still a dismissal, nothing
              // more (D5: every view of the document is dismissed)
        hidePopupsEverywhere(registrationAt(syncer->uri()));
        return;
    }
    if (!on) {
        t->on = false;
        t->completionTimer.stop();
        t->hoverTimer.stop();
        t->signatureTimer.stop(); // car C: the signature round ends here too
        t->pendingTypingMove = false;
        t->signatureVisible = false;
        t->lastMouseHoverPos = {-1, -1};
        if (t->pendingCompletion != 0) {
            if (qmn::lsp::LspClient* client = clientForUri(syncer->uri()))
                client->cancel(t->pendingCompletion);
            t->pendingCompletion = 0;
        }
        if (t->pendingSignature != 0) { // car C: the same supersede rule
            if (qmn::lsp::LspClient* client = clientForUri(syncer->uri()))
                client->cancel(t->pendingSignature);
            t->pendingSignature = 0;
        }
        // D5: the dismissal reaches every view's popups (see above).
        hidePopupsEverywhere(registrationAt(syncer->uri()));
        return;
    }
    t->on = true;
    t->lastMouseHoverPos = {-1, -1}; // a fresh arm asks fresh
}

bool LspHub::popupTriggersEnabled(qmn::view::CodeEditor* editor) const
{
    if (!editor)
        return false;
    const qmn::lsp::DocumentSyncer* syncer = syncerFor(editor);
    const TriggerState* t = syncer ? triggerFor(syncer->uri()) : nullptr;
    return t && t->on;
}

void LspHub::onTriggerEdit(const QString& uri, int start, int end,
                           const QString& inserted)
{
    TriggerState* t = triggerFor(uri);
    if (!t || !t->on)
        return;
    // The edit's OWN cursorMoved follows (the buffer mutation emitted this
    // editApplied, and the view re-emits cursorMoved once the caret is
    // remapped): typing never hovers.
    t->pendingTypingMove = true;
    if (end != start)
        return; // only INSERTIONS count: deletions and pastes stay quiet
    const bool pair = inserted.size() == 2 && isAutoClosePair(inserted);
    if (inserted.size() != 1 && !pair)
        return; // one typed unit — or the view's auto-close PAIR (M18),
                // which inserts both sides and leaves the caret BETWEEN them:
                // pressing "(" is exactly the C2 signature gesture, so the
                // pair press must arm the taps like any other keystroke
    t->typedChar = inserted.at(0); // the unit the USER pressed (for a pair,
                                   // the opening side)
    t->completionTimer.start(kCompletionTriggerMs); // every keystroke
                                                    // RE-ARMS the debounce:
                                                    // a burst coalesces into
                                                    // one request
    // The signature route re-arms on the SAME keystroke (car C, C2): what
    // it does at fire time is decided by the unit BEFORE the caret then,
    // not by this typed unit — typing "(" arms an ask, typing "a" arms a
    // supersede-and-hide pass. Hover stays out: typing never hovers.
    t->signatureTimer.start(kSignatureTriggerMs);
}

void LspHub::onTriggerCaretMoved(const QString& uri,
                                 const qmn::view::TextPosition& pos,
                                 qmn::view::CodeEditor* view)
{
    Q_UNUSED(pos); // the caret itself is read at fire time — the LATEST one
    TriggerState* t = triggerFor(uri);
    if (!t || !t->on)
        return;
    // D5: every view's caret arms the SHARED hover timer (one popup-owner
    // story per document), and the view that moved becomes the interaction
    // anchor the fire-time caret is read off and the popup shows on.
    t->lastView = view;
    if (t->pendingTypingMove) {
        t->pendingTypingMove = false; // the edit's own move: no hover
        return;
    }
    t->hoverTimer.start(kHoverTriggerMs); // every non-typing move RE-ARMS:
                                          // the hover fires when the caret
                                          // sits still
}

// The MOUSE-hover route (post-1.8.0 sliver): the view already DWELLED
// (kMouseHoverDwellMs, view-side gates: text only, never popups/gutter/
// ruler/original window) and reports the point under the pointer. The hub
// still decides: the `on` bit + registration liveness + completion owns
// the moment (the caret-path rule, mirrored) + a no-refire pin — if the
// pointer re-settles on the SAME point while that hover is still visible,
// the wire stays silent. Then the shared-hover composition asks AT THE
// POINTER (the caret is never consulted here). D5 reading of the no-refire
// pin: "that hover" is the DWELLING view's own popup — with one popup per
// view, a second view dwelling at the same point owes its own popup, so
// the pin only stops the SAME view re-settling on its own still-visible
// hover (the recorded reading).
void LspHub::onTriggerMouseHover(const QString& uri,
                                 const qmn::view::TextPosition& pos,
                                 qmn::view::CodeEditor* view)
{
    TriggerState* t = triggerFor(uri);
    if (!t || !t->on)
        return; // triggers OFF: the tap rides every registration, the bit
                // is what makes an unarmed editor a silent no-op
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return;
    // D5: the dwell happened on `view` — it becomes the interaction anchor
    // (the popup shows THERE), and the completion-owns rule reads ITS
    // popups. The tap's context is the registration's syncer and its
    // sender is the view, so a registration release or a joined view's
    // death can never deliver this slot a dangling `view`.
    t->lastView = view;
    qmn::view::CodeEditor* editor = view;
    if (editor->completionListVisible() || t->pendingCompletion != 0
        || t->signatureVisible || t->pendingSignature != 0)
        return; // the mouse route honors BOTH popup owners (car C: the
                // signature round owns the shared hover popup too)
    if (pos == t->lastMouseHoverPos && editor->hoverVisible())
        return; // same point, same popup: no second ask
    t->lastMouseHoverPos = pos;
    fireHoverAt(uri, pos, editor);
}

// The ACCEPT route (post-1.8.0 sliver): the user accepted a shown row and
// the VIEW emitted it — the view never inserts (display-only contract), so
// the insertion lives HERE. The guards ride the frozen semantics: the
// trigger `on` bit is the opt-in gate (the tap is connected for EVERY
// registration, so the gate is what makes an OFF editor a silent refusal),
// the registration must still be alive, and a row with NO payload (the
// all-zero default from a server that sent neither textEdit nor insertText)
// is refused silently. ONE applyTextEdits call = ONE undo group (one Ctrl+Z
// reverses the accept), and the syncer rides the view's textChanged like
// for any local edit, so the server sees the didChange right away. No auto
// re-completion after accept (VS Code's rule): the next qualifying typing
// burst re-triggers on its own.
void LspHub::onTriggerAccept(const QString& uri,
                             const qmn::view::CodeEditor::CompletionItem& item,
                             qmn::view::CodeEditor* view)
{
    const TriggerState* t = triggerFor(uri);
    if (!t || !t->on)
        return;
    const auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return; // released between the emit and the delivery
    const qmn::view::CodeEditor::TextEdit& ed = item.textEdit;
    if (ed.newText.isEmpty() && ed.startLine == 0 && ed.startCol == 0
        && ed.endLine == 0 && ed.endCol == 0)
        return; // no payload at all: nothing to insert
    // D5: the insert rides the ACCEPTING view's door (the tap's context is
    // the registration's syncer and its sender is the view, so neither can
    // deliver this slot a dead `view`) — but the insert lands on the SHARED
    // document: every view sees it, and the one document-scoped editApplied
    // tap feeds it to the server exactly once.
    view->applyTextEdits({ed});
}

void LspHub::fireCompletionTrigger(const QString& uri)
{
    TriggerState* t = triggerFor(uri);
    if (!t || !t->on)
        return;
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return; // the document is gone: nothing to ask, nothing to show
    qmn::lsp::LspClient* client = clientForUri(uri);
    // SUPERSEDE: the cancel fulfills the stale request LOCALLY with -32802
    // right here (its handler below shows nothing) and tells the server not
    // to bother — one popup, never a late reply clobbering a newer one.
    if (t->pendingCompletion != 0) {
        if (client)
            client->cancel(t->pendingCompletion);
        t->pendingCompletion = 0;
    }
    // Is the typed unit a REASON to complete? An identifier unit is always
    // Invoked (kind 1); anything else only when it is one of the
    // completionProvider's triggerCharacters (kind 2, the char rides);
    // anything else fires NOTHING (typing a space hides and stays hidden).
    const QChar unit = t->typedChar;
    QString triggerCharacter;
    if (!isTriggerUnit(unit)) {
        QStringList advertised;
        if (client) {
            const QJsonArray chars
                = client->serverCapabilities()
                      .value(QStringLiteral("completionProvider"))
                      .toObject()
                      .value(QStringLiteral("triggerCharacters"))
                      .toArray();
            for (const QJsonValue& value : chars)
                advertised << value.toString();
        }
        if (!advertised.contains(QString(unit)))
            return;
        triggerCharacter = QString(unit);
    }
    // D5: the ask is composed against the INTERACTION view (the typing
    // view's cursorMoved tap set the anchor right after the editApplied
    // tap armed the debounce) — its caret anchors the accept payload and
    // its popups carry the row list.
    qmn::view::CodeEditor* anchor = interactionView(reg);
    const qmn::view::TextPosition caretAtFire
        = anchor->position(); // captured for the reply: the accept
                              // payload's fallback anchor (the caret may
                              // have moved on when the reply lands)
    const qint64 id = requestCompletion(
        anchor, caretAtFire,
        [this, uri, caretAtFire](const qmn::protocol::RpcClient::Reply& reply) {
            if (TriggerState* s = triggerFor(uri))
                s->pendingCompletion = 0; // THIS request is over, by whatever
                                          // route (reply, -32802, timeout, refusal)
            auto reg2 = registrations_.constFind(uri);
            if (reg2 == registrations_.constEnd() || !reg2->editor)
                return; // nowhere to show
            if (reply.isError)
                return; // refusals/cancels/timeouts show NOTHING (the
                        // superseded request never touches the popup)
            // The result is CompletionItem[] OR a CompletionList object —
            // both legal per spec; label+detail plus the decoded/synthesized
            // ACCEPT payload (completionTextEdit above) cross into the view,
            // capped at kMaxCompletionRows (no resolve path, PLAN).
            QJsonArray items;
            if (reply.result.isArray())
                items = reply.result.toArray();
            else if (reply.result.isObject())
                items = reply.result.toObject()
                            .value(QStringLiteral("items"))
                            .toArray();
            QVector<qmn::view::CodeEditor::CompletionItem> rows;
            for (const QJsonValue& value : items) {
                if (!value.isObject())
                    continue;
                const QJsonObject item = value.toObject();
                const QString label
                    = item.value(QStringLiteral("label")).toString();
                if (label.isEmpty())
                    continue; // a row without a label is no row
                rows.append({label,
                             item.value(QStringLiteral("detail")).toString(),
                             completionTextEdit(item, caretAtFire)});
                if (rows.size() >= kMaxCompletionRows)
                    break;
            }
            interactionView(reg2)->showCompletionList(rows); // EMPTY rows
                                                             // = hide (D5:
                                                             // the rows
                                                             // paint on the
                                                             // interaction
                                                             // view)
        },
        triggerCharacter);
    t->pendingCompletion = id > 0 ? id : 0; // 0 = locally refused: nothing
                                            // in flight to supersede
}

// The signatureHelp route (car C, C2): re-armed by EVERY typing keystroke,
// classified at FIRE time by the unit BEFORE the caret — in the server's
// advertised trigger set (default "(" and ",") means ask (2)+the char;
// anything else supersedes an in-flight ask and hides a signature-owned
// popup (the round closed). The popup is the SHARED hover popup, and the
// composition is the design's flat reading of the spec: signatures
// [activeSignature] (clamped to range), label VERBATIM, zero-width frame at
// the fire-time caret; activeParameter is DROPPED — a plain-text popup has
// no underline (PLAN's plain-label divergence, the m6 no-markdown bullet
// extended, never a snippet-engine re-open).
void LspHub::fireSignatureTrigger(const QString& uri)
{
    TriggerState* t = triggerFor(uri);
    if (!t || !t->on)
        return;
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return; // the document is gone
    // D5: the signature round belongs to the TYPING view — the anchor
    // holds its caret, its document line text classifies the gesture, and
    // the shared popup paints there (the hide below closes ITS popup).
    qmn::view::CodeEditor* editor = interactionView(reg);
    const qmn::view::TextPosition caret = editor->position();
    QString before; // the unit the FIRE-TIME caret sits behind (empty when
                    // the caret starts a line or the column is out of range)
    if (caret.col > 0 && caret.line >= 0
        && caret.line < editor->document()->lineCount()) {
        const QString line = editor->document()->lineText(caret.line);
        if (caret.col - 1 < line.size()
            && !line.at(caret.col - 1).isLowSurrogate())
            before = QString(line.at(caret.col - 1));
    }
    qmn::lsp::LspClient* client = clientForUri(uri);
    if (!advertisedSigTriggers(client).contains(before)) {
        // NOT a reason to ask: still SUPERSEDE (a stale answer against a
        // stale frame must never paint over what the user typed since) and
        // close the popup the signature route owned.
        if (t->pendingSignature != 0) {
            if (client)
                client->cancel(t->pendingSignature);
            t->pendingSignature = 0;
        }
        if (t->signatureVisible) {
            editor->hideHover();
            t->signatureVisible = false;
        }
        return;
    }
    if (t->pendingSignature != 0) {
        if (client)
            client->cancel(t->pendingSignature);
        t->pendingSignature = 0;
    }
    const qint64 id = requestSignatureHelp(
        editor, caret,
        [this, uri, caret](const qmn::protocol::RpcClient::Reply& reply) {
            if (TriggerState* s = triggerFor(uri))
                s->pendingSignature = 0; // over by whatever route
            auto reg2 = registrations_.constFind(uri);
            if (reg2 == registrations_.constEnd() || !reg2->editor)
                return; // nowhere to show
            qmn::view::CodeEditor* ed = interactionView(reg2); // D5: the
                                            // signature popup closes/shows
                                            // on the interaction anchor
            TriggerState* s = triggerFor(uri);
            if (reply.isError)
                return; // refusals/cancels/timeouts show NOTHING
            const QJsonArray signatures
                = reply.result.isObject()
                      ? reply.result.toObject()
                            .value(QStringLiteral("signatures"))
                            .toArray()
                      : QJsonArray();
            if (signatures.isEmpty()) { // null or empty report = the server
                                        // says "no signature here": hide
                if (s)
                    s->signatureVisible = false;
                ed->hideHover();
                return;
            }
            int active = reply.result.toObject()
                             .value(QStringLiteral("activeSignature"))
                             .toInt(0);
            if (active < 0)
                active = 0;
            if (active >= signatures.size())
                active = signatures.size() - 1;
            const QString label = signatures.at(active)
                                      .toObject()
                                      .value(QStringLiteral("label"))
                                      .toString();
            if (label.isEmpty()) { // a signature without a label is nothing
                                   // to paint in a plain-text popup
                if (s)
                    s->signatureVisible = false;
                ed->hideHover();
                return;
            }
            // The ZERO-WIDTH anchor at the fire-time caret: the popup marks
            // the call position, not a word (the hover frame rule does not
            // apply to this owner).
            ed->showHover({caret.line, caret.col, caret.line, caret.col},
                          label);
            if (s)
                s->signatureVisible = true;
        },
        QString(before));
    t->pendingSignature = id > 0 ? id : 0; // refused locally (no provider:
                                           // the common quiet case — a hub
                                           // whose server never advertised
                                           // signatureHelp never puts a byte
                                           // on the wire from this route)
}

// --------------------------------------------------------------- fold feed
// GATE 3 car C (C3): the hub-internal foldingRange route. No FeatureHandler
// door (the hub owns the feed end-to-end), so nothing new crosses to the
// wheel. The VIEW side of the seam is C1's setFoldRanges/clearFoldRanges pair
// — the feed below is the only writer the hub ever is, and the only writer it
// ever CLEARS.
bool LspHub::foldingRangeLive(const QString& uri) const
{
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return false;
    qmn::lsp::LspClient* client = clientForUri(uri);
    if (!client || !client->isReady())
        return false; // a session still coming up answers nothing about folds
    // The static initialize provider OR the registry's dynamic registration
    // (LspClient::isRegistered — the same generic half C5's diagnostics make
    // central): either makes this server a fold authority.
    return capabilityOffered(client, QStringLiteral("foldingRangeProvider"))
        || client->isRegistered(QStringLiteral("textDocument/foldingRange"));
}

LspHub::FoldFeed* LspHub::foldFeedEntry(const QString& uri)
{
    auto it = folds_.find(uri);
    if (it != folds_.end())
        return it->second.get();
    auto feed = std::make_unique<FoldFeed>();
    FoldFeed* raw = feed.get();
    raw->refreshTimer.setSingleShot(true);
    connect(&raw->refreshTimer, &QTimer::timeout, this,
            [this, uri] { requestFoldsNow(uri); });
    folds_.emplace(uri, std::move(feed));
    return raw;
}

void LspHub::armFoldFeed(const QString& uri, bool authorityEdge)
{
    if (closingDown_ || !foldingRangeLive(uri))
        return; // NO fold authority: not one wire byte (the byte-identical
                // rule every pre-C3 test rides — the feed NEVER arms for a
                // server that never offered foldingRangeProvider)
    FoldFeed* feed = foldFeedEntry(uri);
    if (feed->refused) {
        if (!authorityEdge)
            return; // the claim fell through: quiet until an open/re-READY
                    // edge (no hammering a server that said no to its own
                    // advertised provider)
        feed->refused = false; // THE re-arm: a new session/new document is a
                               // new claim
    }
    feed->refreshTimer.start(kFoldRefreshMs); // every edge RE-ARMS: a burst
                                              // coalesces into one ask
}

bool LspHub::foldsFedFromServer(qmn::view::CodeEditor* editor) const
{
    const qmn::lsp::DocumentSyncer* syncer = syncerFor(editor);
    if (!syncer)
        return false;
    auto it = folds_.find(syncer->uri());
    return it != folds_.end() && it->second->fed;
}

// The client-death shape of the hand-back: every document this spec serves
// whose folds the hub FED gets the view back (the single-writer rule again —
// a feed that never fed has nothing to wipe, and an app's own C1 override
// stays). The `refused` bit is NOT touched here: a restart is a fresh claim
// through the ready() edge.
void LspHub::handBackFolds(const QString& specName)
{
    for (auto it = registrations_.constBegin();
         it != registrations_.constEnd(); ++it) {
        if (it->specName != specName || !it->editor)
            continue;
        auto fit = folds_.find(it.key());
        if (fit == folds_.end() || !fit->second->fed)
            continue;
        fit->second->fed = false;
        paintAll(it->views, &qmn::view::CodeEditor::clearFoldRanges); // D5:
                                                                      // every
                                                                      // view
    }
}

LspHub::HintFeed* LspHub::hintFeedEntry(const QString& uri)
{
    auto found = hints_.find(uri);
    if (found != hints_.end())
        return found->second.get();
    auto feed = std::make_unique<HintFeed>();
    HintFeed* raw = feed.get();
    feed->refreshTimer.setSingleShot(true);
    QObject::connect(&feed->refreshTimer, &QTimer::timeout, this,
                     [this, uri] { requestHintsNow(uri); });
    hints_.emplace(uri, std::move(feed));
    return raw;
}

bool LspHub::hintsFedFromServer(qmn::view::CodeEditor* editor) const
{
    if (!editor)
        return false;
    const qmn::lsp::DocumentSyncer* syncer = syncerFor(editor);
    if (!syncer)
        return false;
    auto found = hints_.find(syncer->uri()); // THE syncer's uri is the feed
                                             // key — the documentUri property
                                             // is a different thing entirely
    return found != hints_.end() && found->second->fed;
}

bool LspHub::inlayHintLive(const QString& uri) const
{
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return false;
    qmn::lsp::LspClient* client = clientForUri(uri);
    if (!client || !client->isReady())
        return false; // a session still coming up answers nothing about hints
    // folds' gate shape verbatim: the static initialize provider OR the
    // registry's dynamic registration.
    return capabilityOffered(client, QStringLiteral("inlayHintProvider"))
        || client->isRegistered(QStringLiteral("textDocument/inlayHint"));
}

void LspHub::armHintFeed(const QString& uri)
{
    if (closingDown_)
        return;
    auto found = registrations_.constFind(uri);
    if (found == registrations_.constEnd())
        return; // document gone mid-edge
    if (!inlayHintLive(uri))
        return; // provider never offered/registered: not one byte on the wire
    hintFeedEntry(uri)->refreshTimer.start(kHintRefreshMs);
}

void LspHub::handBackHints(const QString& specName)
{
    for (auto it = registrations_.constBegin();
         it != registrations_.constEnd(); ++it) {
        if (it->specName != specName || !it->editor)
            continue;
        auto hit = hints_.find(it.key());
        if (hit == hints_.end() || !hit->second->fed)
            continue;
        hit->second->fed = false;
        paintAll(it->views, &qmn::view::CodeEditor::setInlayHints,
                 QVector<qmn::view::CodeEditor::InlayHint>{}); // D5: every
                                                               // view
    }
}

void LspHub::requestHintsNow(const QString& uri)
{
    if (!hints_.contains(uri))
        return; // the timer that fired guarantees a feed — unless a teardown
                // already erased it mid-fire (closeDocument cancelled the
                // timer too, but a queued timeout can still land: this is
                // that guard)
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return; // the document is gone
    qmn::lsp::DocumentSyncer* syncer = syncerFor(reg->editor);
    if (!syncer || !syncer->isOpen())
        return;
    if (!inlayHintLive(uri))
        return; // the authority died mid-debounce (a session that failed in
                // the kHintRefreshMs window): nothing to ask
    syncer->flush(); // THE FLUSH BEFORE THE ASK (the fold rule verbatim): the
                     // hint POSITIONS speak the server's frame, so the
                     // didChange bytes must lead this request — and the
                     // fakeserver's featureDoc guard answers an ask that
                     // outran didOpen with exit 2, far-side proof.
    // SUPERSEDE (the completion/folds discipline verbatim): one ask in
    // flight, the older one canceled — the door is a whole-set write and two
    // half answers racing in would paint a mix of two generations.
    qmn::lsp::LspClient* client = clientForUri(uri);
    HintFeed* feed = hintFeedEntry(uri);
    if (feed->pendingRequest != 0 && client)
        client->cancel(feed->pendingRequest);
    feed->pendingRequest = 0;

    // THE WHOLE-DOCUMENT ASK (PLAN's v1 reading): a viewport ask would need
    // a scroll signal the hub does not have, so v1 asks the document and the
    // `kInlayHintRangeLines` cap is the guard. The range speaks the DOCUMENT
    // frame (lineCount is always >= 1; the end is the last line's end, minus
    // a trailing newline if lineText carries one) and rides out through
    // wirePosition — the mirror's encoding frame.
    qmn::view::CodeDocument* doc = reg->editor->document();
    const int lineCount = doc ? doc->lineCount() : 1;
    const int lastLine = qMin(lineCount, kInlayHintRangeLines) - 1;
    QString tail = doc ? doc->lineText(lastLine) : QString();
    if (tail.endsWith(QLatin1Char('\n')))
        tail.chop(1); // lineText carries the terminator except on the last
                      // line; the end position must point AFTER the last
                      // character, at the line's edge — never onto the next
                      // line
    // THE INT IS DELIBERATE: `qMax(0, tail.length())` promotes to
    // qsizetype (the mixed-type qMax), and feeding that into the
    // brace-init TextPosition narrows - MSVC makes that a HARD ERROR
    // (C2398, the windows-port67 run of 2027-01-02 caught it) while
    // GCC only WARNS (-Wnarrowing), so every Linux build ever rode the
    // warning silently. A line's length always fits in int (QString
    // bounds), so cast BEFORE qMax and both operands stay int on every
    // Qt series.
    const int tailLen = static_cast<int>(tail.length());
    const qint64 id = client->request(
        QStringLiteral("textDocument/inlayHint"),
        QJsonObject{{QStringLiteral("textDocument"),
                     QJsonObject{{QStringLiteral("uri"), uri}}},
                    {QStringLiteral("range"),
                     QJsonObject{
                         {QStringLiteral("start"),
                          QJsonObject{{QStringLiteral("line"), 0},
                                      {QStringLiteral("character"), 0}}},
                         {QStringLiteral("end"),
                          wirePosition(syncer,
                                       qmn::view::TextPosition{
                                           lastLine, qMax(0, tailLen)})}}}},
        [this, uri](const qmn::protocol::RpcClient::Reply& reply) {
            auto hit = hints_.find(uri);
            auto reg2 = registrations_.constFind(uri);
            if (hit == hints_.end() || reg2 == registrations_.constEnd()
                || !reg2->editor || !reg2->editor->document())
                return; // canceled with the registration: nothing to paint
            // D5: no single `ed` — the paint fans out to reg2->views at the
            // door sites (the hint reply paints every view of the document).
            if (reply.isError) {
                // NO refused-bit for hints (the recorded asymmetry with
                // folds): an error answer leaves the LAST full set STANDING —
                // nothing was installed-then-revoked, the server keeps its
                // provider, and the next edit edge re-arms. The fold door
                // hands back to a GRAMMAR when the claim falls through; the
                // hint door has no grammar underneath it, and silently
                // wiping an authority's old hints on a transient error would
                // let a flaky server erase the paint.
                return;
            }
            // ARRAY or NULL both mean "these are the hints": null is "none",
            // an empty array the same — either way the whole-set write paints
            // nothing, and the fed bit turns true (the authority spoke).
            QVector<qmn::view::CodeEditor::InlayHint> hints;
            if (reply.result.isArray()) {
                const QString text = reg2->syncer->mirrorText();
                const qmn::lsp::PositionConverter::Encoding enc
                    = reg2->syncer->encoding();
                for (const QJsonValue& value : reply.result.toArray()) {
                    if (hints.size() >= kMaxLspInlayHints)
                        break; // the CAP: stop taking — no sort-then-trim
                               // game, the first N in wire order ride out
                    if (!value.isObject())
                        continue; // malformed entry: nothing to paint
                    const QJsonObject hint = value.toObject();
                    const QJsonValue label = hint.value(
                        QStringLiteral("label"));
                    QString label2; // the CONCATENATED label
                    if (label.isString()) {
                        label2 = label.toString(); // the easy shape, verbatim
                    } else if (label.isArray()) {
                        // InlayHintLabelPart[]: the part VALUES in order,
                        // verbatim. A part's location/command/data ride
                        // nowhere yet (clickable parts are a commands story,
                        // and commands are a later wheel) — the same decode
                        // the spec prescribes for a client that claims no
                        // labelSupport, which is exactly what initialize said.
                        for (const QJsonValue& part : label.toArray()) {
                            if (part.isObject())
                                label2 += part.toObject()
                                              .value(QStringLiteral("value"))
                                              .toString();
                        }
                    } else {
                        continue; // no label at all: malformed
                    }
                    if (label2.isEmpty())
                        continue; // an empty label paints nothing; skip
                                  // BEFORE spending a position conversion
                    if (!hint.value(QStringLiteral("position")).isObject())
                        continue; // a hint without an anchor is malformed
                    const QJsonObject at = hint.value(
                        QStringLiteral("position")).toObject();
                    // WIRE frame -> MODEL frame in one hop (toModelPosition
                    // clamps tolerantly — a generous line/character reads the
                    // way a generous server means it). The mirror is THE
                    // frame: the flush above made it current, so a decoded
                    // position cannot land in a stale document.
                    const qmn::lsp::ModelPosition model
                        = qmn::lsp::PositionConverter::toModelPosition(
                              text, at.value(QStringLiteral("line")).toInt(),
                              at.value(QStringLiteral("character")).toInt(),
                              enc);
                    // The paddings become REAL SPACES in the text (the view
                    // anchors a hint at (line,col) and draws its text
                    // verbatim; widening the frozen M5 record with a padding
                    // field is not on the additive menu — the no-new-geometry
                    // rule stands). Recorded divergence.
                    if (hint.value(QStringLiteral("paddingLeft")).toBool())
                        label2.prepend(QLatin1Char(' '));
                    if (hint.value(QStringLiteral("paddingRight")).toBool())
                        label2.append(QLatin1Char(' '));
                    hints.append({model.line, model.col, label2});
                }
            }
            // `kind` rides NOWHERE: Type and Parameter hints share the one
            // M5 paint role (the view has no second hint ink to give them;
            // inventing a Theme role is an ask for a later car, recorded).
            hit->second->fed = true; // THE AUTHORITY SPOKE (array or null):
                                     // the teardown clear's precondition
            paintAll(reg2->views, &qmn::view::CodeEditor::setInlayHints,
                     hints); // whole-set write, the fold door's
                                      // shape — the view sorts by (line,col)
            // (no cap-tell to the view: kMaxLspInlayHints already rode the
            // WIRE window — the cap cut the DECODE, so what the door gets is
            // exactly the first-window set)
        });
    feed->pendingRequest = id > 0 ? id : 0; // locally refused (the gate above
                                            // makes this nearly unreachable)
}

// The wire shape is the BARE `{textDocument}` — the client claimed
// `lineFoldingOnly:true`, so no context (the spec's foldingRangeContext is
// only for a server that folds by line CHARACTER columns too).
void LspHub::requestFoldsNow(const QString& uri)
{
    FoldFeed* feed = foldFeedEntry(uri); // the timer that fired guarantees a
                                         // feed exists; entry() also covers
                                         // the refused check below
    if (feed->refused)
        return;
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return; // the document is gone
    qmn::lsp::DocumentSyncer* syncer = syncerFor(reg->editor);
    if (!syncer || !syncer->isOpen())
        return;
    if (!foldingRangeLive(uri))
        return; // the authority died mid-debounce (a session that failed in
                // the kFoldRefreshMs window): nothing to ask
    syncer->flush(); // the feature-door rule: ask about the text the SERVER
                     // agrees with (the didChange bytes lead this request)
    // SUPERSEDE (the completion discipline verbatim): one ask in flight, the
    // older one canceled so its handler finds nothing and a late answer can
    // never paint over a newer feed.
    qmn::lsp::LspClient* client = clientForUri(uri);
    if (feed->pendingRequest != 0 && client)
        client->cancel(feed->pendingRequest);
    feed->pendingRequest = 0;

    const qint64 id = client->request(
        QStringLiteral("textDocument/foldingRange"),
        QJsonObject{{QStringLiteral("textDocument"),
                     QJsonObject{{QStringLiteral("uri"), uri}}}},
        [this, uri](const qmn::protocol::RpcClient::Reply& reply) {
            auto fit = folds_.find(uri);
            auto reg2 = registrations_.constFind(uri);
            if (fit == folds_.end() || reg2 == registrations_.constEnd()
                || !reg2->editor)
                return; // canceled with the registration: nothing to feed
            // D5: no single `ed` — every paint fans out to reg2->views.
            if (reply.isError) {
                // The claim FELL THROUGH (advertised, then refused/canceled/
                // timed out): the fold source goes back to the grammar, and
                // this document stops asking until an open/re-READY edge
                // re-arms. The clear is the single-writer kind: only a set
                // THIS feed installed is wiped.
                fit->second->refused = true;
                if (fit->second->fed) {
                    fit->second->fed = false;
                    paintAll(reg2->views,
                             &qmn::view::CodeEditor::clearFoldRanges); // D5
                }
                return;
            }
            // ARRAY or NULL both mean "the server is the fold authority":
            // the spec's null is "no folds", and an EMPTY array is the same
            // authority — either way the grammar stays MUTE (C1's empty-feed
            // rule), so the feed is the empty vector.
            QVector<qmn::view::CodeEditor::FoldRange> ranges;
            if (reply.result.isArray()) {
                const int lastLine = reg2->editor->document()
                                         ? reg2->editor->document()->lineCount()
                                               - 1
                                         : 0; // the DOCUMENT frame the range
                                              // numbers speak (lineCount is
                                              // always >= 1; one document,
                                              // any view's lineCount — D5)
                for (const QJsonValue& value : reply.result.toArray()) {
                    if (!value.isObject())
                        continue; // a malformed entry is nothing to fold
                    const QJsonObject entry = value.toObject();
                    if (!entry.contains(QStringLiteral("startLine"))
                        || !entry.contains(QStringLiteral("endLine")))
                        continue; // the two line keys are the ONLY decoded
                                  // fields: startCharacter/endCharacter/kind
                                  // ride nowhere (lineFoldingOnly)
                    int start
                        = entry.value(QStringLiteral("startLine")).toInt();
                    int end = entry.value(QStringLiteral("endLine")).toInt();
                    if (start < 0)
                        start = 0; // the wire may name lines the document
                    if (end > lastLine)
                        end = lastLine; // never had: CLAMP, and a range
                    if (start > lastLine)
                        start = lastLine; // left with nothing to hide falls
                    if (end <= start)
                        continue; // below the fold's own definition
                    ranges.append({start, end});
                }
                // Sort start ASC / end DESC and keep ONE entry per start (the
                // WIDEST): this is the VIEW door's own tie rule verbatim
                // (setFoldRanges sorts and de-duplicates the same way, its
                // documented contract — the outermost-leads rule of the fold
                // engine, VS Code's fold-outermost UX). Decoding it here first
                // is honesty, not a crutch; and it MUST be the same rule,
                // because a decode that kept the FIRST wire entry instead would
                // delete a range the door would have folded widest.
                std::stable_sort(ranges.begin(), ranges.end(),
                                 [](const qmn::view::CodeEditor::FoldRange& a,
                                    const qmn::view::CodeEditor::FoldRange& b) {
                                     if (a.startLine != b.startLine)
                                         return a.startLine < b.startLine;
                                     return a.endLine > b.endLine;
                                 });
                for (int i = ranges.size() - 1; i > 0; --i)
                    if (ranges.at(i).startLine == ranges.at(i - 1).startLine)
                        ranges.removeAt(i);
            }
            fit->second->fed = true;
            paintAll(reg2->views, &qmn::view::CodeEditor::setFoldRanges,
                     ranges); // D5: the fold authority paints EVERY view
        });
    feed->pendingRequest = id > 0 ? id : 0; // locally refused (the gate above
                                            // makes this nearly unreachable)
}
bool LspHub::diagnosticsFedFromServer(qmn::view::CodeEditor* editor) const
{
    if (!editor)
        return false;
    const qmn::lsp::DocumentSyncer* syncer = syncerFor(editor);
    if (!syncer)
        return false; // the feed key is the syncer's uri, folds'/hints' rule
    auto found = pulls_.find(syncer->uri());
    return found != pulls_.end() && found->second->fed;
}

LspHub::PullDiagFeed* LspHub::pullDiagFeedEntry(const QString& uri)
{
    auto found = pulls_.find(uri);
    if (found != pulls_.end())
        return found->second.get();
    auto feed = std::make_unique<PullDiagFeed>();
    PullDiagFeed* raw = feed.get();
    feed->refreshTimer.setSingleShot(true);
    QObject::connect(&feed->refreshTimer, &QTimer::timeout, this,
                     [this, uri] { requestPullDiagsNow(uri); });
    pulls_.emplace(uri, std::move(feed));
    return raw;
}

// The CLIENT half of the pull gate: the initialize-advertised
// `diagnosticProvider` (object or bool — capabilityOffered accepts both) OR
// the dynamic registration. This is also the PUSH-DROP guard: an incoming
// publish is suppressed while this says yes, even before the first pull
// answered — the plan's stance is a mode, not a paint history.
bool LspHub::pullModeClient(const qmn::lsp::LspClient* client) const
{
    if (!client || !client->isReady())
        return false; // a session still coming up is no authority either way
    return capabilityOffered(client, QStringLiteral("diagnosticProvider"))
        || client->isRegistered(QStringLiteral("textDocument/diagnostic"));
}

// The DOCUMENT half: the client gate minus this document's `refused` bit —
// a server that advertised the provider and then refused THIS document's
// pull runs push for it now (the fallback), and no ask fires until an
// open/re-READY authority edge clears the bit.
bool LspHub::pullDiagnosticsLive(const QString& uri) const
{
    auto found = registrations_.constFind(uri);
    if (found == registrations_.constEnd() || !found->editor)
        return false;
    auto feed = pulls_.find(uri);
    if (feed != pulls_.end() && feed->second->refused)
        return false; // this document fell back to push
    return pullModeClient(clientForUri(uri));
}

void LspHub::armPullDiagFeed(const QString& uri, bool authorityEdge)
{
    if (closingDown_)
        return;
    auto found = registrations_.constFind(uri);
    if (found == registrations_.constEnd())
        return; // document gone mid-edge
    if (!pullModeClient(clientForUri(uri)))
        return; // no provider at the client level: not one diagnostic-pull
                // byte on this wire (the refused check lives in the LIVE
                // gate and in the fire-time body, so the bit never arms a
                // hammering timer either — the gate says no before entry())
    PullDiagFeed* feed = pullDiagFeedEntry(uri);
    if (authorityEdge)
        feed->refused = false; // THE re-arm: a new session/new document is a
                               // new claim (folds' no-hammering rule, the
                               // refused bit clears ONLY here)
    feed->refreshTimer.start(kPullDiagnosticMs); // every edge RE-ARMS: a
                                                 // burst coalesces into one
                                                 // full pull
}

void LspHub::requestPullDiagsNow(const QString& uri)
{
    auto feedIt = pulls_.find(uri);
    if (feedIt == pulls_.end())
        return; // a teardown erased the feed mid-fire (the cancelled timer
                // can still land — this is that guard)
    PullDiagFeed* feed = feedIt->second.get();
    if (feed->refused)
        return; // fell back to push mid-debounce; the authority edge re-arms
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return; // the document is gone
    qmn::lsp::DocumentSyncer* syncer = syncerFor(reg->editor);
    if (!syncer || !syncer->isOpen())
        return;
    if (!pullDiagnosticsLive(uri))
        return; // the authority died mid-debounce (a session that failed in
                // the kPullDiagnosticMs window): nothing to ask
    syncer->flush(); // THE FLUSH BEFORE THE ASK (the fold/hint rule
                     // verbatim): the report's positions decode against the
                     // mirror, so the didChange bytes must lead the request
    // SUPERSEDE (the completion/folds/hints discipline): one pull in flight;
    // two racing reports would race two generations into the whole-set door.
    qmn::lsp::LspClient* client = clientForUri(uri);
    if (feed->pendingRequest != 0 && client)
        client->cancel(feed->pendingRequest);
    feed->pendingRequest = 0;

    // THE FULL PULL, always: identifier "qmn" names this client's report
    // series, and NO previousResultId ever rides out — so every answer is a
    // fresh full report (the answer's resultId is stored below and read
    // NOWHERE: recorded, and the fakeserver's own guard answers a
    // previousResultId-carrying ask with exit 2, far-side proof).
    const qint64 id = client->request(
        QStringLiteral("textDocument/diagnostic"),
        QJsonObject{{QStringLiteral("textDocument"),
                     QJsonObject{{QStringLiteral("uri"), uri}}},
                    {QStringLiteral("identifier"), QStringLiteral("qmn")}},
        [this, uri](const qmn::protocol::RpcClient::Reply& reply) {
            auto hit = pulls_.find(uri);
            auto reg2 = registrations_.find(uri); // GATE 7 car P: non-const
            if (hit == pulls_.end() || reg2 == registrations_.end()
                || !reg2->editor || !reg2->editor->document())
                return; // canceled with the registration: nothing to paint
            PullDiagFeed* feedNow = hit->second.get();
            // D5: no single `ed` — the paint fans out to reg2->views; the
            // mirror/frame decode rides the ONE syncer of this key.
            qmn::lsp::DocumentSyncer* nowSyncer = reg2->syncer;
            if (!nowSyncer)
                return;
            if (reply.isError) {
                if (reply.code <= qmn::protocol::RpcClient::kErrTimeout) {
                    // the whole RpcClient-local -331xx band: kErrTimeout is
                    // its most positive member (-33100..-33104)
                    // A LOCAL rejection (kErrNotRunning/kErrTimeout — the
                    // session died or the ask aged out): transient, NOT a
                    // refusal. The last set STANDS, no fallback, no
                    // refused-bit turn (a flaky session must not wipe the
                    // paint — hints' asymmetry shape); the next edge re-arms.
                    return;
                }
                // THE FALLBACK (the plan's shape): the WIRE refused an
                // advertised provider (-32601 style) — this document runs
                // PUSH now. The bit stops the hammering; the push decoder
                // resumes on the next publish (the suppression guard opens
                // with the bit). And the stale risk is PULL-specific: a
                // push-fed set gets repainted by the server's own next
                // publish, a pull generation would sit frozen forever — so
                // the clear fires ONLY when the LAST door write was this
                // hub's PULL generation (the fed bit, single-writer).
                feedNow->refused = true;
                if (feedNow->fed) {
                    feedNow->fed = false;
                    applyServerDiagnostics(
                        reg2->views,
                        QVector<qmn::view::CodeEditor::Diagnostic>{},
                        reg2->publishedLabels); // GATE 7 car P: only the
                                                // hub's own labels clear
                    // whole-set door: empty clears — every view (D5)
                }
                return;
            }
            if (reply.result.isNull()) {
                // null = no provider data: NOTHING to paint and no
                // generation to replace. The pull door's fed bit stays as
                // it was (no paint happened, no clear is owed), and the
                // authority stands — the next edge asks again.
                return;
            }
            if (!reply.result.isObject())
                return; // not a DocumentDiagnosticReport: nothing honest to
                        // do with it
            const QJsonObject report = reply.result.toObject();
            if (auto idIt = report.find(QStringLiteral("resultId"));
                idIt != report.end())
                feedNow->lastResultId = idIt->toString(); // STORED, never
                                                          // sent (the full-
                                                          // pull rule)
            if (report.value(QStringLiteral("kind")).toString()
                == QStringLiteral("unchanged"))
                return; // the server says the LAST report still stands: the
                        // PAINT STAYS untouched — no decode, no door write,
                        // no fed-bit turn. (The stale-paint risk is the
                        // spec's own bargain: the server promised it.)
            // "full" — and the spec-impossible-without-our-id "partial"
            // reads AS FULL (the tolerant read: a partial report without a
            // previous id IS a full one; pinned far-side by the fakeserver
            // answering kind "partial" and the exact-set compare).
            const QVector<qmn::view::CodeEditor::Diagnostic> decoded
                = decodeDiagnosticItems(
                    report.value(QStringLiteral("items")).toArray(),
                    nowSyncer->mirrorText(), nowSyncer->encoding());
            applyServerDiagnostics(reg2->views, decoded,
                                   reg2->publishedLabels); // the SAME
                                                          // grouping the
                                                          // push route
                               // paints — one decoder, one door, and D5:
                               // every view of the document
            feedNow->fed = true; // THE PULL GENERATION IS THE DOOR'S LAST
                                 // WRITE (the fallback/teardown clear's
                                 // precondition)
        });
    feed->pendingRequest = id > 0 ? id : 0; // locally refused (the gate above
                                            // makes this nearly unreachable)
}

// The client-DEATH shape: a dead session's PULL generation must not linger
// in the paint (the marks speak the dead server's text). The fed-bit gate
// is again exact: only a door whose LAST full-set write was this hub's pull
// gets cleared — push-published marks are the server's own trail and stood
// across restarts long before C5; an app's own set was never the hub's to
// wipe. (unregisterCapability mid-session needs no separate walk: the LIVE
// gate re-reads the registry at every edge, so the next publish paints
// again the moment the pull authority dies.)
void LspHub::stopPullFeeds(const QString& specName)
{
    for (auto it = registrations_.begin(); it != registrations_.end(); ++it) {
        // GATE 7 car P: non-const walk — the label bookkeeping is updated
        // with the clear (the const walk predates the per-bucket door).
        if (it->specName != specName || !it->editor)
            continue;
        auto pit = pulls_.find(it.key());
        if (pit == pulls_.end() || !pit->second->fed)
            continue;
        pit->second->fed = false;
        applyServerDiagnostics(it->views,
                               QVector<qmn::view::CodeEditor::Diagnostic>{},
                               it->publishedLabels); // D5: every
                                                                // view
    }
}


// The diagnostics half of the SHARED hover popup (post-1.8.0 sliver, the
// user-decided VS Code shape): the records are the VIEW's decoration state
// (onDiagnostics fed them; the view holds them sorted). Match = the range
// OVERLAPPING the caret's LINE — a column mismatch never hides a current-
// line entry. The severity word + the `[source]` label tell the multi-
// producer story (the LSP `source`, decoded as it came); a multi-line
// message prints ONLY its first line — the popup is a strip, not an
// output panel.
QStringList hoverDiagnosticLines(
    const QVector<qmn::view::CodeEditor::Diagnostic>& all, int caretLine)
{
    QStringList out;
    for (const qmn::view::CodeEditor::Diagnostic& d : all) {
        if (d.startLine > caretLine || d.endLine < caretLine)
            continue;
        QString line;
        switch (d.severity) {
        case qmn::view::CodeEditor::Severity::Warning:
            line = QStringLiteral("warning:");
            break;
        case qmn::view::CodeEditor::Severity::Information:
            line = QStringLiteral("info:");
            break;
        case qmn::view::CodeEditor::Severity::Hint:
            line = QStringLiteral("hint:");
            break;
        default:
            line = QStringLiteral("error:");
            break;
        }
        line += QLatin1Char(' ');
        if (!d.source.isEmpty())
            line += QStringLiteral("[") + d.source + QStringLiteral("] ");
        const int nl = d.message.indexOf(QLatin1Char('\n'));
        out << line + (nl < 0 ? d.message : d.message.left(nl));
    }
    return out;
}

// The frame of a diagnostics-only hover: the record CONTAINING the caret
// first, else the first one overlapping its line (the view's set is
// sorted, so "first" reads top-left). All -1 = none: the caller falls
// back to its usual word/caret frame.
qmn::view::CodeEditor::HoverRange hoverDiagnosticFrame(
    const QVector<qmn::view::CodeEditor::Diagnostic>& all,
    const qmn::view::TextPosition& caret)
{
    qmn::view::CodeEditor::HoverRange onLine{-1, -1, -1, -1};
    for (const qmn::view::CodeEditor::Diagnostic& d : all) {
        if (d.startLine > caret.line || d.endLine < caret.line)
            continue;
        const bool afterStart = d.startLine < caret.line
            || (d.startLine == caret.line && d.startCol <= caret.col);
        const bool beforeEnd = caret.line < d.endLine
            || (caret.line == d.endLine && caret.col <= d.endCol);
        if (afterStart && beforeEnd)
            return {d.startLine, d.startCol, d.endLine, d.endCol};
        if (onLine.startLine < 0)
            onLine = {d.startLine, d.startCol, d.endLine, d.endCol};
    }
    return onLine;
}

// The CARET wrapper (the hoverTimer's target): the LATEST caret is read at
// fire time, and the mouse-point cache is invalidated — a caret popup is a
// different hover region, so the next pointer dwell must ask again.
void LspHub::fireHoverTrigger(const QString& uri)
{
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return;
    if (TriggerState* t = triggerFor(uri))
        t->lastMouseHoverPos = {-1, -1};
    // D5: the caret wrapper reads the LATEST caret off the interaction
    // anchor (the view whose caret moved last — the hover timer this fires
    // from was armed by that view's cursorMoved tap).
    qmn::view::CodeEditor* anchor = interactionView(reg);
    fireHoverAt(uri, anchor->position(), anchor);
}

// The shared-hover composition core: BOTH hover routes (the caret trigger
// and the post-1.8.0 mouse-dwell route) ride it, anchored at `at` — which
// for the mouse route is the pointer point, NOT the caret. D5: `showView`
// is the validated view the popup paints on (the interaction anchor); the
// completion-owns gate reads ITS popups.
void LspHub::fireHoverAt(const QString& uri, const qmn::view::TextPosition& at,
                         qmn::view::CodeEditor* showView)
{
    TriggerState* t = triggerFor(uri);
    if (!t || !t->on)
        return;
    auto reg = registrations_.constFind(uri);
    if (reg == registrations_.constEnd() || !reg->editor)
        return;
    qmn::view::CodeEditor* editor = showView;
    // Completion and hover NEVER share the moment: the hover is skipped
    // while completion owns the popup — in flight or visible. The
    // signatureHelp route (car C) owns the SHARED hover popup itself and
    // rides in flight on the same rule: hover yields to it too.
    if (editor->completionListVisible() || t->pendingCompletion != 0
        || t->signatureVisible || t->pendingSignature != 0)
        return;
    // The SHARED hover popup (post-1.8.0 sliver): the hovered line's
    // decoded diagnostics LEAD the popup and the server's hover contents
    // ride at the end. The diagnostics half needs no provider at all — the
    // pushed set already lives in the view's decoration state.
    const QStringList diagLines
        = hoverDiagnosticLines(editor->diagnostics(), at.line);
    const qmn::view::CodeEditor::HoverRange diagFrame
        = hoverDiagnosticFrame(editor->diagnostics(), at);
    qmn::lsp::LspClient* client = clientForUri(uri);
    if (!client || !client->isReady()
        || !capabilityOffered(client, QStringLiteral("hoverProvider"))) {
        // No provider (or no live server): the hover QUESTION never goes
        // to the wire — the diagnostics half fills the popup right away,
        // and an empty composition keeps m6's hide.
        if (diagLines.isEmpty()) {
            editor->hideHover();
            return;
        }
        const QString text
            = reg->syncer ? reg->syncer->mirrorText() : QString();
        editor->showHover(
            diagFrame.startLine < 0 ? wordRangeAt(text, at) : diagFrame,
            diagLines.join(QLatin1Char('\n')));
        return;
    }
    requestHover(
        editor, at,
        [this, uri, at, diagLines,
         diagFrame](const qmn::protocol::RpcClient::Reply& reply) {
            auto reg2 = registrations_.constFind(uri);
            if (reg2 == registrations_.constEnd() || !reg2->editor)
                return;
            // D5: the popup paints on the interaction anchor re-resolved at
            // REPLY time (the anchor cannot dangle — interactionView
            // validates it against the live view list).
            qmn::view::CodeEditor* ed = interactionView(reg2);
            if (reply.isError)
                return; // refusal/cancel/timeout: an OLD popup stays as-is
            QString plain;
            QJsonObject rangeWire;
            if (!reply.result.isNull() && reply.result.isObject()) {
                const QJsonObject hover = reply.result.toObject();
                plain = hoverPlainText(
                    hover.value(QStringLiteral("contents")));
                rangeWire = hover.value(QStringLiteral("range")).toObject();
            }
            // The SHARED popup: diagnostics rows first, the contents after
            // them. A null/empty hover result NO LONGER HIDES when the
            // diagnostics half carries the popup (the recorded deviation
            // from m6's empty-hides rule); the hide survives for the
            // EMPTY composition.
            QStringList out = diagLines;
            if (!plain.isEmpty())
                out << plain;
            if (out.isEmpty()) {
                ed->hideHover(); // nothing to show: m6's empty hides
                return;
            }
            // The FRAME decodes against the MIRROR — the one text the
            // server answered against (featureGate flushed it before the
            // request). The server's `range` wins; else the diagnostics
            // frame; else the word at the hover point; else the
            // zero-width range there.
            const QString text = reg2->syncer ? reg2->syncer->mirrorText()
                                              : QString();
            const qmn::lsp::PositionConverter::Encoding encoding
                = reg2->syncer ? reg2->syncer->encoding()
                               : qmn::lsp::PositionConverter::Encoding::Utf16;
            qmn::view::CodeEditor::HoverRange range;
            if (!rangeWire.isEmpty()) {
                const QJsonObject from
                    = rangeWire.value(QStringLiteral("start")).toObject();
                const QJsonObject to
                    = rangeWire.value(QStringLiteral("end")).toObject();
                const qmn::lsp::ModelPosition fromPos
                    = qmn::lsp::PositionConverter::toModelPosition(
                        text, from.value(QStringLiteral("line")).toInt(),
                        from.value(QStringLiteral("character")).toInt(),
                        encoding);
                const qmn::lsp::ModelPosition toPos
                    = qmn::lsp::PositionConverter::toModelPosition(
                        text, to.value(QStringLiteral("line")).toInt(),
                        to.value(QStringLiteral("character")).toInt(),
                        encoding);
                range = {fromPos.line, fromPos.col, toPos.line, toPos.col};
            } else if (diagFrame.startLine >= 0) {
                range = diagFrame;
            } else {
                range = wordRangeAt(text, at);
            }
            ed->showHover(range, out.join(QLatin1Char('\n')));
        });
}

// --------------------------------------------------- the write path (M5)
LspHub::ApplyReport LspHub::applyDecoded(
    const qmn::lsp::DecodedWorkspaceEdit& decoded,
    const qmn::lsp::LspClient* servingClient)
{
    ApplyReport report;
    report.refused = decoded.problems;

    // v1 has no workspace/file model: a create/rename/delete documentChange
    // is STRUCTURE the app owns (PLAN's rule for a multi-file rename). The
    // text edits of such an edit are NOT applied half — all-or-nothing.
    for (const QString& kind : decoded.unsupportedKinds())
        report.refused << QStringLiteral(
            "workspace structure change \"%1\" is handed to the app "
            "(v1 applies text edits only)")
                           .arg(kind);

    // Group per document in the model frame, gating EVERY uri first: the
    // reason list comes back whole, never one refusal at a time.
    struct Gate {
        qmn::view::CodeEditor* editor = nullptr;
        qmn::lsp::DocumentSyncer* syncer = nullptr;
    };
    QMap<QString, QVector<qmn::view::CodeEditor::TextEdit>> byDoc;
    QMap<QString, Gate> gates;
    for (const qmn::lsp::WireTextEdit& wire : decoded.textEdits) {
        auto reg = registrations_.constFind(wire.uri);
        if (reg == registrations_.constEnd()) {
            report.refused << QStringLiteral("\"%1\" is not a hub document")
                               .arg(wire.uri);
            continue;
        }
        qmn::lsp::LspClient* client = clientForUri(wire.uri);
        if (!client || !client->isReady()) {
            report.refused << QStringLiteral("no live server serves \"%1\"")
                               .arg(wire.uri);
            continue;
        }
        if (servingClient && client != servingClient) {
            // The write-path cross-wire guard (M4's publish rule, told the
            // other way): an edit naming a document that THIS client does
            // not serve is a wire lie.
            report.refused << QStringLiteral("\"%1\" is served by a "
                                             "different server")
                               .arg(wire.uri);
            continue;
        }
        reg->syncer->flush(); // the server-side frame BEFORE the pin check:
                              // version() tracks what the server holds, and
                              // the mirror (== the editor's text) is the
                              // decode frame only once everything went out
        if (wire.documentVersion >= 0
            && qint64(wire.documentVersion) != reg->syncer->version()) {
            report.refused << QStringLiteral(
                "\"%1\" edit pinned at version %2, the document is at version %3")
                               .arg(wire.uri)
                               .arg(wire.documentVersion)
                               .arg(reg->syncer->version());
            continue;
        }
        if (reg->editor->options()->isReadOnly()) {
            // M19 rule: readOnly lives on the options object, not a flat
            // editor door. A locked document refuses the WHOLE edit.
            report.refused << QStringLiteral("\"%1\" is read-only").arg(wire.uri);
            continue;
        }
        // Wire -> model, against the mirror (the clamping frame M4 taught:
        // PositionConverter clamps total, an inverted pair is swapped).
        const QString text = reg->syncer->mirrorText();
        const qmn::lsp::PositionConverter::Encoding enc = reg->syncer->encoding();
        qmn::lsp::ModelPosition from = qmn::lsp::PositionConverter::toModelPosition(
            text, wire.startLine, wire.startCol, enc);
        qmn::lsp::ModelPosition to = qmn::lsp::PositionConverter::toModelPosition(
            text, wire.endLine, wire.endCol, enc);
        if (to.line < from.line || (to.line == from.line && to.col < from.col))
            std::swap(from, to);
        qmn::view::CodeEditor::TextEdit edit;
        edit.startLine = from.line;
        edit.startCol = from.col;
        edit.endLine = to.line;
        edit.endCol = to.col;
        edit.newText = wire.newText;
        byDoc[wire.uri].append(edit);
        gates.insert(wire.uri, Gate{reg->editor, reg->syncer});
    }

    // Overlap pre-check on the mirror frame — mirror == editor text after
    // the flush, so these offsets are EXACTLY what the view door computes;
    // catching it here is what keeps the refusal ALL-OR-NOTHING across
    // documents (the view would only refuse ONE document's batch).
    for (auto it = byDoc.constBegin(); it != byDoc.constEnd(); ++it) {
        const QString text = gates.value(it.key()).syncer->mirrorText();
        QVector<QPair<int, int>> ranges;
        ranges.reserve(it->size());
        for (const qmn::view::CodeEditor::TextEdit& edit : it.value()) {
            const int a = qmn::lsp::PositionConverter::fromModelPosition(
                text, qmn::lsp::ModelPosition{edit.startLine, edit.startCol});
            const int b = qmn::lsp::PositionConverter::fromModelPosition(
                text, qmn::lsp::ModelPosition{edit.endLine, edit.endCol});
            ranges.append(a <= b ? qMakePair(a, b) : qMakePair(b, a));
        }
        std::sort(ranges.begin(), ranges.end());
        for (int i = 1; i < ranges.size(); ++i) {
            if (ranges[i - 1].second > ranges[i].first) {
                report.refused << QStringLiteral(
                    "\"%1\" carries overlapping TextEdit ranges").arg(it.key());
                break; // one reason per document is enough
            }
        }
    }

    if (!report.refused.isEmpty())
        return report; // nothing was touched: the reasons are the report

    // Apply: uri order (QMap's own) -> deterministic, pinnable. The
    // begin/endServerEdit pair suppresses the echo and closes with ONE full
    // sync; applyTextEdits is ONE undo group per document, walking bottom-up
    // (N documents = N undo steps: each document is its own action).
    for (auto it = byDoc.constBegin(); it != byDoc.constEnd(); ++it) {
        const Gate gate = gates.value(it.key());
        gate.syncer->beginServerEdit();
        const int applied = gate.editor->applyTextEdits(it.value());
        gate.syncer->endServerEdit();
        if (applied > 0) {
            report.documentsChanged += 1;
            report.editsApplied += applied;
        }
    }
    report.applied = true;
    return report;
}

LspHub::ApplyReport LspHub::applyWorkspaceEdit(
    const QJsonValue& workspaceEdit, const qmn::lsp::LspClient* servingClient)
{
    return applyDecoded(qmn::lsp::WorkspaceEditWire::decode(workspaceEdit),
                        servingClient);
}

LspHub::ApplyReport LspHub::applyCodeAction(const QJsonObject& codeAction,
                                            const qmn::lsp::LspClient* servingClient)
{
    return applyDecoded(qmn::lsp::WorkspaceEditWire::decodeCodeAction(codeAction),
                        servingClient);
}

LspHub::ApplyReport LspHub::applyReplyEdit(const QJsonValue& result,
                                           const qmn::lsp::LspClient* servingClient)
{
    return applyDecoded(qmn::lsp::WorkspaceEditWire::decode(result),
                        servingClient);
}

LspHub::ApplyReport LspHub::applyTextEditList(
    qmn::view::CodeEditor* editor, const QJsonValue& textEditsResult,
    const qmn::lsp::LspClient* servingClient)
{
    qmn::lsp::DocumentSyncer* syncer = syncerFor(editor);
    if (!syncer) {
        ApplyReport report;
        report.refused << QStringLiteral(
            "this document is not registered with the hub, so a bare "
            "TextEdit[] reply names no document to apply to");
        return report;
    }
    return applyDecoded(qmn::lsp::WorkspaceEditWire::decodeTextEditList(
                            textEditsResult, syncer->uri()),
                        servingClient);
}

void LspHub::onApplyEdit(const QString& specName, const QJsonValue& id,
                         const QJsonValue& editValue)
{
    qmn::lsp::LspClient* client = clientForSpec(specName);
    if (!client)
        return; // the session died mid-request: RpcClient's id is gone anyway
    // servingClient = the SENDER: every uri this edit names must be served
    // by this very client (the cross-wire guard for the write path).
    const ApplyReport report =
        applyDecoded(qmn::lsp::WorkspaceEditWire::decode(editValue), client);
    client->respondApplyEdit(id, report.applied); // the truth, either way
    if (!report.applied && !report.refused.isEmpty())
        emit applyEditRefused(specName, report.refused);
}

} // namespace qmn::glue
