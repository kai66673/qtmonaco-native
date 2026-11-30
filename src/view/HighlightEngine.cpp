#include "view/HighlightEngine.hpp"

#include "view/QueryData.hpp"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QHash>
#include <QLibrary>

#include <algorithm>
#include <cstdint> // UINT32_MAX for the fold-cursor range reset
#include <cstring>

// Generated parsers export their entry points with C linkage; the
// vendored grammars ship no public header declaring these (their
// src/tree_sitter/ is the parser's private half), so declare them here.
extern "C" {
const TSLanguage* tree_sitter_python(void);
const TSLanguage* tree_sitter_json(void);
const TSLanguage* tree_sitter_javascript(void);
const TSLanguage* tree_sitter_c(void);
const TSLanguage* tree_sitter_cpp(void);
}

namespace qmn::view {

namespace {

using TokenKind = CodeEditor::TokenKind;

// M13 (Phase E2) fold sources. Upstream ships no folds.scm for the pinned
// grammars (third_party/tree-sitter/grammars/*/queries holds highlights
// only), and PLAN E2 calls for tree-sitter @fold captures + an indent
// fallback — so the fold query TEXT is composed here, one `(node) @fold`
// pattern per node type, from the per-language fold-node lists below.
// Each name is checked with ts_language_symbol_for_name() before it goes in:
// ts_query_new fails ATOMICALLY on an unknown node type, so without the
// filter one renamed node would kill the whole query (and with it every
// fold for that language). A grammar version that renames or drops a node
// therefore costs exactly one fold pattern here. Ends come from the node's
// own rows: python statement nodes end at their last body line (no closing
// token exists), js/json brace nodes end at the closing brace - both mean
// "hide (start, end]" (see the FoldRange note in the header).
const char* const kFoldPython[] = {
    "function_definition", "decorated_definition", "class_definition",
    "if_statement",        "elif_clause",           "else_clause",
    "for_statement",       "while_statement",       "try_statement",
    "except_clause",       "with_statement",
    // Bracket spans own multiline nesting in a grammar mode (the view's
    // indent scan is switched off there): the literal/collection nodes
    // below make multiline dicts, lists and call/def parens foldable
    // like VS Code (Pylance) folds them. Single-line captures are
    // dropped by the startLine < endLine filter, so the big lists cost
    // nothing when the brackets fit on one line. Unknown names are
    // filtered by composeFoldQuery (grammar renames just drop a name).
    "dictionary",            "set",                     "list",
    "dictionary_comprehension", "set_comprehension",    "list_comprehension",
    "generator_expression",  "tuple",                   "parenthesized_expression",
    "argument_list",         "parameters",              "concatenated_string",
};
const char* const kFoldJavascript[] = {
    "class_declaration",        "class",                "function_declaration",
    "function",                 "generator_function",   "generator_function_declaration",
    "method_definition",        "arrow_function",       "statement_block",
    "if_statement",             "else_clause",          "for_statement",
    "for_in_statement",         "while_statement",      "do_statement",
    "switch_body",              "try_statement",        "catch_clause",
    "finally_clause",           "object",               "array",
    "lexical_declaration",      "variable_declaration",
    // Multiline calls and parameter lists fold by BRACKETS (VS Code's
    // built-in js folding folds them too) — grammar nodes, not the
    // indent scan the grammar mode switches off.
    "call_expression",          "arguments",            "formal_parameters",
};
const char* const kFoldJson[] = {
    "object", "array",
};
// Node names below verified against the pins' node-types.json; unknown
// names would be filtered by composeFoldQuery anyway.
const char* const kFoldC[] = {
    "compound_statement",    "function_definition",  "if_statement",
    "else_clause",           "for_statement",        "while_statement",
    "do_statement",          "switch_statement",     "case_statement",
    "labeled_statement",     "struct_specifier",     "enum_specifier",
    "union_specifier",       "initializer_list",
    // Preprocessor conditionals/macros fold like VS Code's #region-ish
    // blocks (multi-line '\' macros own their rows).
    "preproc_if",            "preproc_ifdef",        "preproc_def",
    "preproc_function_def",
};
const char* const kFoldCpp[] = {
    "compound_statement",    "function_definition",  "class_specifier",
    "struct_specifier",      "union_specifier",      "enum_specifier",
    "if_statement",          "else_clause",          "for_statement",
    "while_statement",       "do_statement",         "case_statement",
    "lambda_expression",     "namespace_definition", "template_declaration",
    "try_statement",         "field_initializer_list", "initializer_list",
    "preproc_if",            "preproc_ifdef",        "preproc_def",
    "preproc_function_def",
};

// Vendored seed (VENDORED.md pins; the .scm embeddings ride QueryData).
struct VendorSeed {
    const char* id;
    const TSLanguage* (*langFn)();
    const char* (*queryFn)();
    const char* const* foldNodes; // M13 fold-node list (see above)
    uint32_t foldNodeCount;
};

// The registry order is surfaced by CodeEditor::availableLanguages():
// vendored first, registered ids following in registration order.
const VendorSeed kVendor[] = {
    {"python", &tree_sitter_python, &queries::pythonHighlights, kFoldPython,
     uint32_t(sizeof kFoldPython / sizeof kFoldPython[0])},
    {"json", &tree_sitter_json, &queries::jsonHighlights, kFoldJson,
     uint32_t(sizeof kFoldJson / sizeof kFoldJson[0])},
    {"javascript", &tree_sitter_javascript, &queries::javascriptHighlights, kFoldJavascript,
     uint32_t(sizeof kFoldJavascript / sizeof kFoldJavascript[0])},
    {"c", &tree_sitter_c, &queries::cHighlights, kFoldC,
     uint32_t(sizeof kFoldC / sizeof kFoldC[0])},
    {"cpp", &tree_sitter_cpp, &queries::cppHighlights, kFoldCpp,
     uint32_t(sizeof kFoldCpp / sizeof kFoldCpp[0])},
};

// Every registry WRITE bumps this; an engine whose regGen_ lags behind
// reconciles inside its next refreshIfNeeded (one integer compare on
// the paint fast path). Starts at 1 so an engine's default 0 forces a
// first-pass sync even before any write happened.
quint64 g_registryGeneration = 1;

QString normalizeLangId(const QString& id)
{
    return id.trimmed().toLower();
}

// Capture name -> TokenKind: the union of the capture names used by the
// five vendored highlights.scm files (VENDORED.md: upstream copies, the
// json ORDER adaptation and the cpp APPEND adaptation; filtering unknown
// names is this table's job). Names outside the table map to -1 and
// their captures are dropped.
int kindForCapture(const char* name, uint32_t len)
{
    struct Entry {
        const char* name;
        int kind;
    };
    static const Entry table[] = {
        {"comment", int(TokenKind::Comment)},
        {"string", int(TokenKind::String)},
        {"string.special", int(TokenKind::StringSpecial)},
        {"string.special.key", int(TokenKind::StringSpecialKey)},
        {"number", int(TokenKind::Number)},
        {"keyword", int(TokenKind::Keyword)},
        {"operator", int(TokenKind::Operator)},
        {"punctuation", int(TokenKind::Punctuation)},
        {"punctuation.bracket", int(TokenKind::PunctuationBracket)},
        {"punctuation.delimiter", int(TokenKind::PunctuationDelimiter)},
        {"punctuation.special", int(TokenKind::PunctuationSpecial)},
        // c scm's short legacy names (tree-sitter master spells these
        // punctuation.delimiter / function.builtin-style): same roles.
        {"delimiter", int(TokenKind::PunctuationDelimiter)},
        {"function.special", int(TokenKind::Function)},
        // goto/switch labels ride the function ink (VS Code maps
        // entity.name.label to the same color).
        {"label", int(TokenKind::Function)},
        {"function", int(TokenKind::Function)},
        {"function.builtin", int(TokenKind::FunctionBuiltin)},
        {"function.method", int(TokenKind::FunctionMethod)},
        {"constructor", int(TokenKind::Constructor)},
        {"type", int(TokenKind::Type)},
        {"constant", int(TokenKind::Constant)},
        {"constant.builtin", int(TokenKind::ConstantBuiltin)},
        {"variable", int(TokenKind::Variable)},
        {"variable.builtin", int(TokenKind::VariableBuiltin)},
        {"property", int(TokenKind::Property)},
        {"escape", int(TokenKind::Escape)},
        {"embedded", int(TokenKind::Embedded)},
    };
    for (const Entry& e : table)
        if (std::strlen(e.name) == len && std::memcmp(e.name, name, len) == 0)
            return e.kind;
    return -1;
}

// Composes the fold query source for the names a language actually has; an
// empty result means "no fold query". Names are single tokens by
// construction (query syntax needs no escaping here).
QByteArray composeFoldQuery(const TSLanguage* lang, const QStringList& names)
{
    // Node names are ASCII identifiers by tree-sitter's grammar naming
    // rules; toLatin1 mangles anything else into '?', which the language
    // lookup then rejects (no real symbol can contain '?').
    QByteArray src;
    for (const QString& name : names) {
        const QByteArray n = name.toLatin1();
        if (n.isEmpty())
            continue;
        if (!ts_language_symbol_for_name(lang, n.constData(), uint32_t(n.size()), true))
            continue;
        src += '(';
        src += n;
        src += ") @fold\n";
    }
    return src;
}

} // namespace

// Grammar registry (post-1.8.0 grammar-extensibility sliver, PLAN): the
// ONE process-wide table - seeded from kVendor above, grown by the
// registerGrammar door (upsert by normalized id). These member
// definitions live OUTSIDE the anonymous namespace: a nested type may
// only be DEFINED in the namespace that encloses HighlightEngine.
// GUI-thread discipline like every other part of the engine: the doors
// and every refresh pass run on it, so the generation counter needs no
// atomics.
struct HighlightEngine::LangEntry {
    QString id; // stored NORMALIZED (trimmed + lowercased)
    const TSLanguage* lang = nullptr; // resolved once at registry WRITE
    QByteArray query; // the highlights.scm source, owned (UTF-8)
    QStringList foldNodes; // M13 fold-node list; grammar-unknown names
                           // are filtered by composeFoldQuery
    QHash<QString, int> roles; // capture name -> TokenKind int; rides
                               // ABOVE the fixed kindForCapture table
    // THE PRODUCT POINTER (U2-1): this entry IS the factory record — every
    // field above is a RECIPE, nothing here is compiled, and the compiled
    // object appears only when an engine asks (languageFor). Null means "never
    // asked" as well as "the recipe changed": a registry WRITE clears it, and
    // the superseded object is NEVER freed (an engine may still hold pointers
    // into it; the interned queries ride the same rule).
    Language* language = nullptr;
};

QVector<HighlightEngine::LangEntry>& HighlightEngine::registry()
{
    static QVector<LangEntry> reg = [] {
        QVector<LangEntry> seeded;
        for (const VendorSeed& s : kVendor) {
            LangEntry e;
            e.id = QString::fromLatin1(s.id);
            e.lang = s.langFn();
            e.query = QByteArray(s.queryFn());
            for (uint32_t i = 0; i < s.foldNodeCount; ++i)
                e.foldNodes << QString::fromLatin1(s.foldNodes[i]);
            seeded << e;
        }
        return seeded;
    }();
    return reg;
}

const HighlightEngine::LangEntry* HighlightEngine::entryFor(const QString& norm)
{
    const QVector<LangEntry>& reg = registry();
    for (const LangEntry& e : reg)
        if (e.id == norm)
            return &e;
    return nullptr;
}

HighlightEngine::LangEntry* HighlightEngine::entryForMut(const QString& norm)
{
    return const_cast<LangEntry*>(entryFor(norm));
}

namespace {

// THE INTERN TABLE (car U2 machine U2-1): compiled ts_query_new results
// keyed by (language, source bytes), NEVER freed. Both halves of that choice
// are MEASURED at this car's opening, not assumed: the two compiles of one
// language are ~90% of the whole per-document language attach (53-61 ms for
// the shipped cpp highlights text + 9-11 ms for its composed fold query,
// against a 2.5-3.1 ms per-engine residual), and the retained memory is
// ~14-16 KB per interned cpp query with the 512-byte json query at 0.0 KB —
// so the cost rides the query's SIZE, and the number of entries is bounded by
// USER-initiated registerGrammar/loadGrammar writes, never by tabs or
// documents. NEVER freed because live engines hold raw pointers into these
// objects: freeing one would need a refcount contract no consumer asked for,
// and the registry already takes the same stance for grammar libraries (the
// handle is kept open FOREVER, even when the symbol lookup fails).
struct InternedQuery {
    QByteArray src;   // the bytes that produced this query (the key's other half)
    TSQuery* query = nullptr; // null = "compiled, and the answer is NO query"
};

QHash<const TSLanguage*, QVector<InternedQuery>>& internTable()
{
    static QHash<const TSLanguage*, QVector<InternedQuery>> table;
    return table;
}

// The counter behind HighlightEngine::internedQueryCount(): ONE bump per
// ts_query_new actually EXECUTED. An interned hit never bumps, which is what
// makes the cost pins non-vacuous (the control IS the counter not moving).
int g_internedQueries = 0;

} // namespace

// Interned by (language, source bytes): the SAME text under a DIFFERENT
// grammar is a different query (the node-type table belongs to the grammar),
// so the language pointer is part of the key. A null answer is INTERNED too —
// an EMPTY source ("parse-only", "no fold query") or a source this grammar
// rejects is a TRUTH about the recipe, and re-compiling a broken
// user-supplied query once per document would be a cost with no face.
TSQuery* HighlightEngine::internQuery(const TSLanguage* lang, const QByteArray& src)
{
    if (!lang)
        return nullptr; // no grammar: there is nothing to compile against
    QVector<InternedQuery>& bucket = internTable()[lang];
    for (const InternedQuery& it : bucket)
        if (it.src == src)
            return it.query; // THE WHOLE POINT: a role change, a new document
                             // or a re-arm pays NOTHING here
    TSQuery* q = nullptr;
    if (!src.isEmpty()) {
        uint32_t errOffset = 0;
        TSQueryError err = TSQueryErrorNone;
        q = ts_query_new(lang, src.constData(), uint32_t(src.size()), &errOffset, &err);
        ++g_internedQueries;
    }
    bucket.append(InternedQuery{src, q});
    return q;
}

// THE FACTORY (the owner's shape, quoted at the header and in PLAN's U2
// opening record): the registry holds language-class FACTORIES, not language
// objects, and the parse happens when the class object is instantiated — in
// its constructor — on demand. So the first engine that NAMES a language
// pays, every later engine of that language pays pointer + copy work only,
// and a language nobody opens compiles NOTHING.
HighlightEngine::Language* HighlightEngine::languageFor(const LangEntry& recipe)
{
    LangEntry* mine = entryForMut(recipe.id);
    if (!mine)
        return nullptr; // unplugged between the resolve and this ask: the
                        // caller keeps its current state and reconciles again
    if (!mine->language)
        mine->language = new Language(*mine); // NEVER deleted, on purpose (see
                                              // the never-delete note above: an
                                              // engine may already hold what the
                                              // OLD object handed it)
    return mine->language;
}

int HighlightEngine::internedQueryCount()
{
    return g_internedQueries;
}

// THE PARSE IS THIS CONSTRUCTOR (the owner's law at U2's opening), and only
// this constructor: member-initializer-list order is declaration order, so
// lang_ first, then the two interned compiles, and the capture/predicate work
// below only ever reads a COMPILED query (measured: 0.000 ms for the
// capture-name loop, 0.04 ms for the shipped cpp query's two #match? regexes).
// M13's fold half rides the same rule (the composition moved HERE with the
// parse): composeFoldQuery filters the entry's fold-node list against the
// grammar first, so a name the grammar does not have (a typo, a user grammar's
// fiction) never reaches ts_query_new - that call fails ATOMICALLY on an unknown
// node type. A composed source that is EMPTY or a REJECTED query both mean
// foldQuery_ = nullptr: folding then runs on the view's indent scan alone, and
// colors are untouched either way (and the intern table remembers the null).
HighlightEngine::Language::Language(const LangEntry& recipe)
    : lang_(recipe.lang),
      query_(HighlightEngine::internQuery(recipe.lang, recipe.query)),
      foldQuery_(HighlightEngine::internQuery(
          recipe.lang, composeFoldQuery(recipe.lang, recipe.foldNodes)))
{
    if (!query_)
        return; // no colors for this recipe (an EMPTY or uncompilable query):
                // parsing and line tracking keep working, exactly the old
                // contract of the registerGrammar door
    const uint32_t n = ts_query_capture_count(query_);
    captureKind_.resize(n);
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t len = 0;
        const char* name = ts_query_capture_name_for_id(query_, i, &len);
        int kind = kindForCapture(name, len);
        const auto ov = recipe.roles.constFind(QString::fromLatin1(name, int(len)));
        if (ov != recipe.roles.constEnd())
            kind = *ov; // override rides ABOVE the table (unknown names gain
                        // a role, known ones change it); TokenKind::Text maps
                        // to "no span", which keeps Text never-emitted as a
                        // span — the same rule the engine applied before this
                        // object existed
        captureKind_[i] = kind == 0 ? -1 : kind;
    }
    buildPredicates();
}

// Zero-copy pull reader (PLAN.md D2 core decision). The lexer calls with
// byte-aligned offsets only under TSInputEncodingUTF16LE (it advances in
// 2-byte units), so byte/2 is a code-unit offset; the returned pointer
// borrows the piece data, valid until the next mutation - parsing never
// interleaves with edits (single-threaded GUI discipline).
const char* HighlightEngine::readPiece(void* payload, uint32_t byteIndex,
                                       TSPoint, uint32_t* bytesRead)
{
    auto* self = static_cast<HighlightEngine*>(payload);
    const auto pv = self->buffer_->pieceAt(int(byteIndex / 2));
    if (!pv.data || pv.len <= 0) {
        *bytesRead = 0;
        return nullptr; // EOF for the lexer
    }
    *bytesRead = uint32_t(pv.len) * 2;
    return reinterpret_cast<const char*>(pv.data);
}

TSInput HighlightEngine::makeInput() const
{
    TSInput in;
    in.payload = const_cast<HighlightEngine*>(this);
    in.read = &HighlightEngine::readPiece;
    in.encoding = TSInputEncodingUTF16LE;
    in.decode = nullptr; // UTF16LE decoding is built into the runtime
    return in;
}

HighlightEngine::HighlightEngine()
{
    parser_ = ts_parser_new();
    cursor_ = ts_query_cursor_new();
    foldCursor_ = ts_query_cursor_new();
}

HighlightEngine::~HighlightEngine()
{
    ts_tree_delete(tree_);
    // query_/foldQuery_ are BORROWED from the interned table (U2-1) and are
    // NEVER deleted here: another engine of the same language may hold the
    // very same pointers, and the table's never-delete rule is what keeps them
    // alive. Only the cursors and the parser are ours.
    ts_query_cursor_delete(cursor_);
    ts_query_cursor_delete(foldCursor_);
    ts_parser_delete(parser_);
}

void HighlightEngine::attach(const qmn::core::TextBuffer* buffer)
{
    buffer_ = buffer;
}

QStringList HighlightEngine::languageIds()
{
    QStringList ids;
    for (const LangEntry& e : registry())
        ids << e.id;
    return ids;
}

void HighlightEngine::clearState()
{
    ts_tree_delete(tree_);
    tree_ = nullptr;
    // BORROWED pointers, never deleted (U2-1) — see the destructor's note.
    query_ = nullptr;
    foldQuery_ = nullptr;
    captureKind_.clear();
    queryPredicates_.clear();
    lineStarts_.clear();
    spans_.clear();
    folds_.clear();
    foldsWhole_ = false;
    lang_ = nullptr;
    dirty_ = true;
    spansDirty_ = true;
    mode_ = Mode::Full;
    spansMode_ = Mode::Full;
    windowDirty_ = false;
    vpStart_ = vpEnd_ = 0; // the union recomputes on the next feed; NOTE
    // windows_ itself SURVIVES (D4): a language flip changes the parse,
    // not the set of viewing surfaces — their windows (from lineStarts
    // generations that may now be empty) refresh on each view's next
    // paint, and a stale union never parses garbage: every feed clamps
    // into the CURRENT buffer.
    covStart_ = covEnd_ = 0;
    spanQStart_ = spanQEnd_ = 0;
    lastParseMs_ = 0.0;
}

void HighlightEngine::setLanguage(const QString& id)
{
    const QString norm = normalizeLangId(id);
    if (norm == languageId_)
        return;
    clearState();
    languageId_.clear();
    regGen_ = g_registryGeneration; // we just read the table: fresh baseline
    const LangEntry* hit = entryFor(norm);
    if (!hit)
        return; // "" or unknown: plain text, and language() stays empty
    if (!ts_parser_set_language(parser_, hit->lang))
        return;
    lang_ = hit->lang;
    languageId_ = norm;
    applyQueries(*hit);
    rebuildLineIndex();
    dirty_ = true; // first parse is a full parse (old tree is null)
    spansDirty_ = true;
}

// (Re)ADOPTS the entry's LANGUAGE OBJECT: two INTERNED pointers plus two
// copies — the capture-kind table and the pattern predicates stay per-engine
// (the engine reads them through its own vectors, and copying them costs what
// the opening measured: 0.000 ms for the kind table, 0.04 ms for the shipped
// cpp query's predicate regexes). NOTHING HERE COMPILES A QUERY: that is the
// whole content of car U2 machine U2-1, and the oracle door
// internedQueryCount() is the pin that proves it (a document of a language
// that is already open moves the counter by ZERO). The tree is NOT touched
// (see the header): the caller decides.
void HighlightEngine::applyQueries(const LangEntry& entry)
{
    Language* lang = languageFor(entry);
    if (!lang) {
        // The entry vanished between the resolve and this ask (a grammar
        // unplugged mid-flight): drop the BORROWED pointers rather than keep
        // painting under a query whose recipe is gone. The engine's next
        // reconcile finds the missing entry and falls to plain text.
        query_ = nullptr;
        foldQuery_ = nullptr;
        captureKind_.clear();
        queryPredicates_.clear();
        return;
    }
    query_ = lang->query();
    foldQuery_ = lang->foldQuery();
    captureKind_ = lang->captureKind();
    queryPredicates_ = lang->predicates();
}

// Re-resolve languageId_ against the current table after a registry
// write made regGen_ stale (refreshIfNeeded runs this before any of its
// own work). The tree SURVIVES whenever the language pointer did not
// change: a color/query/fold upsert never costs a reparse. An unplug
// (entry gone) or a swapped parser does: the tree goes with it.
void HighlightEngine::reconcileRegistry()
{
    regGen_ = g_registryGeneration;
    if (languageId_.isEmpty())
        return; // plain-text state: nothing attached can care
    const LangEntry* e = entryFor(languageId_);
    if (!e) {
        clearState(); // grammar unplugged mid-flight: fall to plain text
        languageId_.clear();
        return;
    }
    if (e->lang != lang_) {
        if (!ts_parser_set_language(parser_, e->lang)) {
            clearState(); // re-set refused (must not happen: the door
                          // validated at registration time) - honest
                          // fallback instead of a half-applied language
            languageId_.clear();
            return;
        }
        ts_tree_delete(tree_);
        tree_ = nullptr;
        lang_ = e->lang;
        dirty_ = true; // next refresh full-parses under the new language
    }
    applyQueries(*e);
    spansDirty_ = true; // folds ride the same rebuild pass
}

// ---- registry doors (header carries the contract comments) ----

bool HighlightEngine::registerGrammar(const QString& id, const TSLanguage* lang,
                                      const QString& highlightsQuery,
                                      const QStringList& foldNodeNames)
{
    const QString norm = normalizeLangId(id);
    if (norm.isEmpty() || !lang)
        return false;
    // Validation AT THE DOOR, not in paint: the scratch parser runs
    // exactly the version/ABI checks setLanguage would run later, so a
    // wrong-ABI parser is refused with false and never reaches a paint
    // path. What NO door can validate is the pointer VALUE - C/C++ has
    // no valid-address test; the contract is that callers supply real
    // parsers (grammarLanguage/loadGrammarLibrary/own compilation).
    TSParser* probe = ts_parser_new();
    const bool fits = ts_parser_set_language(probe, lang);
    ts_parser_delete(probe);
    if (!fits)
        return false;
    LangEntry e;
    e.id = norm;
    e.lang = lang;
    e.query = highlightsQuery.toUtf8(); // ts_query_new wants UTF-8 bytes
    e.foldNodes = foldNodeNames; // grammar-unknown names filter out at compose
    QVector<LangEntry>& reg = registry();
    if (LangEntry* hit = entryForMut(norm))
        *hit = std::move(e); // upsert: the id keeps its availableLanguages()
                             // slot, and the fresh recipe's product pointer is
                             // NULL — the next ask instantiates a NEW Language
                             // (the old object is never freed: an engine may
                             // still hold what it handed out). Rewriting the
                             // query TEXT is the ONE case that legitimately
                             // costs a fresh compile, and it pays exactly once
                             // for the new text, not once per document.
    else
        reg << std::move(e); // new ids append after the vendored ones
    ++g_registryGeneration; // attached editors reconcile on their next pass
    return true;
}

bool HighlightEngine::unregisterGrammar(const QString& id)
{
    const QString norm = normalizeLangId(id);
    QVector<LangEntry>& reg = registry();
    for (int i = 0; i < reg.size(); ++i) {
        if (reg[i].id != norm)
            continue;
        reg.removeAt(i);
        ++g_registryGeneration; // attached editors fall to plain text;
                                // vendored ids go too (the upsert
                                // decision) - restoring one means
                                // registerGrammar with the address kept
                                // from grammarLanguage BEFORE removal
        return true;
    }
    return false;
}

const TSLanguage* HighlightEngine::grammarLanguage(const QString& id)
{
    const LangEntry* e = entryFor(normalizeLangId(id));
    return e ? e->lang : nullptr;
}

bool HighlightEngine::setCaptureRole(const QString& id, const QString& captureName, int kind)
{
    if (captureName.isEmpty())
        return false;
    LangEntry* e = entryForMut(normalizeLangId(id));
    if (!e)
        return false; // door order: registerGrammar first, roles after
    e->roles.insert(captureName, kind);
    // THE RECIPE CHANGED: drop the product so the next ask instantiates a new
    // Language with the new role table — and because the interning keys on the
    // query TEXT, that new object REUSES the compiled queries. A color knob
    // that costs a 50-60 ms compile is exactly the defect machine U2-1 exists
    // to refuse, and the cost pin (internedQueryCount stays put) has teeth.
    e->language = nullptr;
    ++g_registryGeneration;
    return true;
}

bool HighlightEngine::clearCaptureRole(const QString& id, const QString& captureName)
{
    LangEntry* e = entryForMut(normalizeLangId(id));
    if (!e || !e->roles.remove(captureName))
        return false;
    e->language = nullptr; // the recipe changed: the product is dropped (the
                           // interned queries survive the drop — see
                           // setCaptureRole's note)
    ++g_registryGeneration;
    return true;
}

const TSLanguage* HighlightEngine::loadGrammarLibrary(const QString& fileName, const QString& symbolName)
{
    auto* lib = new QLibrary(fileName);
    if (!lib->load()) {
        delete lib;
        return nullptr;
    }
    // The handle is kept OPEN forever, even if the symbol hunt then
    // fails: registered parsers borrow language pointers from it, and
    // unloading mid-process would dangle (the tree-sitter ecosystem
    // bans grammar unloading on its own; dropping a QLibrary may
    // unload, so handles are never dropped).
    static QVector<QLibrary*> g_grammarLibraries; // process-lifetime
    g_grammarLibraries << lib;
    QString sym = symbolName;
    if (sym.isEmpty()) {
        // ecosystem convention: libfoo.so exports tree_sitter_foo (file
        // base name, leading "lib" dropped, non-alphanumerics -> '_')
        QString base = QFileInfo(fileName).completeBaseName();
        if (base.startsWith(QLatin1String("lib")))
            base.remove(0, 3);
        base.replace(QRegularExpression(QStringLiteral("[^A-Za-z0-9]")), QLatin1String("_"));
        sym = QLatin1String("tree_sitter_") + base;
    }
    const QFunctionPointer entry = lib->resolve(sym.toLatin1().constData());
    if (!entry)
        return nullptr; // library stays loaded; it just owns no grammar for us
    // tree-sitter's loader contract: the symbol is a no-arg extern "C"
    // function returning the language. A symbol with another signature
    // is UB to call - the exact contract every ecosystem editor uses.
    auto exportFn = reinterpret_cast<const TSLanguage* (*)()>(entry);
    return exportFn();
}

// Flatten each pattern's predicate steps ONCE PER LANGUAGE OBJECT (U2-1: this
// used to run once per engine, i.e. once per document). Step layout
// (v0.27.2, verified against runtime query.c): a property/predicate is a
// name string, optional value steps, then a Done sentinel; capture steps
// carry the GLOBAL name-table id, identical to what the cursor reports
// in match.captures[].index and to captureKind_'s keys. "?"-suffixed
// names (#eq?, #match?, #is-not?) are treated like their bare forms: the
// pinned queries' role patterns are meaningless unless the suffixed ones
// fire as hard filters, which is the conservative reading. Names outside
// {eq, match} (#is?, #set!, #is-not? and the any-family) become Pass:
// they are environment facts (shadowing, settings) we cannot compute per
// capture, or unused by the pinned queries.
void HighlightEngine::Language::buildPredicates()
{
    const uint32_t patterns = ts_query_pattern_count(query_);
    const uint32_t captureCount = ts_query_capture_count(query_);
    predicates_.resize(patterns);
    for (uint32_t p = 0; p < patterns; ++p) {
        uint32_t stepsCount = 0;
        const TSQueryPredicateStep* steps =
            ts_query_predicates_for_pattern(query_, p, &stepsCount);
        PatternPredicates preds;
        enum class Slot { Empty, HaveName, HaveValue } state = Slot::Empty;
        QString name;
        QString value;
        uint32_t target = 0; // capture id this predicate's @name refers to
        bool hasTarget = false;
        for (uint32_t i = 0; i < stepsCount; ++i) {
            const TSQueryPredicateStep& st = steps[i];
            if (st.type == TSQueryPredicateStepTypeDone) {
                if (!name.isEmpty() && hasTarget && target < captureCount) {
                    Predicate pr;
                    pr.captureId = target;
                    if (name == QLatin1String("eq?") || name == QLatin1String("eq"))
                        pr.op = PredicateOp::Eq;
                    else if (name == QLatin1String("match?") || name == QLatin1String("match"))
                        pr.op = PredicateOp::Match;
                    else
                        pr.op = PredicateOp::Pass;
                    pr.value = value;
                    if (pr.op == PredicateOp::Match) {
                        pr.regex = QRegularExpression(value);
                        // A regex Qt cannot compile (Oniguruma-only syntax)
                        // drops the PREDICATE rather than the capture:
                        // fail-open, so a role can only be lost, never
                        // silently mis-painted via a failed Match. The
                        // pinned queries' patterns are all PCRE-simple.
                        if (!pr.regex.isValid())
                            pr.op = PredicateOp::Pass;
                    }
                    preds.push_back(std::move(pr));
                }
                name.clear();
                value.clear();
                hasTarget = false;
                state = Slot::Empty;
                continue;
            }
            if (st.type == TSQueryPredicateStepTypeCapture) {
                if (!hasTarget) {
                    target = st.value_id; // the predicate's subject @name
                    hasTarget = true;
                }
                continue; // a second capture (cross-compare) is unused
            }
            // String step: first is the property name, later ones values.
            uint32_t len = 0;
            const char* s = ts_query_string_value_for_id(query_, st.value_id, &len);
            const QString text = QString::fromLatin1(s, int(len));
            if (state == Slot::Empty) {
                name = text;
                state = Slot::HaveName;
            } else {
                value = text; // last string value wins (queries have one)
                state = Slot::HaveValue;
            }
        }
        predicates_[p] = std::move(preds);
    }
}

// Capture text for predicate evaluation: walk the buffer's piece view
// across the node's [startByte/2, endByte/2) unit range. Captures fed to
// predicates are identifiers and other short leaves, so the walk is a
// couple of pieces at most; correctness (crossing piece boundaries) is
// worth more than a micro-optimization here.
QString HighlightEngine::nodeText(const TSNode& node) const
{
    QString out;
    int off = int(ts_node_start_byte(node)) / 2;
    const int end = int(ts_node_end_byte(node)) / 2;
    while (off < end) {
        const auto pv = buffer_->pieceAt(off);
        if (!pv.data || pv.len <= 0)
            break; // defensive: never spin on a broken view
        const int take = qMin(pv.len, end - off);
        out.append(reinterpret_cast<const QChar*>(pv.data), take);
        off += take;
    }
    return out;
}

void HighlightEngine::rebuildLineIndex()
{
    lineStarts_.clear();
    lineStarts_.push_back(0); // lineCount() >= 1: offset 0 always exists
    int off = 0;
    const int n = buffer_->charCount();
    while (off < n) {
        const auto pv = buffer_->pieceAt(off);
        if (!pv.data || pv.len <= 0)
            break; // defensive: never spin on a broken view
        for (int i = 0; i < pv.len; ++i)
            if (pv.data[i] == u'\n')
                lineStarts_.push_back(off + i + 1);
        off += pv.len;
    }
}

TSPoint HighlightEngine::pointOfUnit(int offset) const
{
    // lineStarts_ is sorted; line = index of the last entry <= offset.
    auto it = std::upper_bound(lineStarts_.begin(), lineStarts_.end(), offset);
    int line = int(it - lineStarts_.begin()) - 1;
    if (line < 0)
        line = 0;
    const int col = offset - lineStarts_[size_t(line)];
    return TSPoint{uint32_t(line), uint32_t(col) * 2}; // byte = 2x code units
}

void HighlightEngine::updateLineIndex(const qmn::core::TextBuffer::EditEvent& ev)
{
    // Pre-op frame: drop line starts that fell inside the replaced range
    // (start, end] - a deleted '\n' merges its next line, and its start
    // offset is exactly the offset after that '\n', i.e. in (start, end].
    auto b1 = std::upper_bound(lineStarts_.begin(), lineStarts_.end(), ev.start);
    auto b2 = std::upper_bound(lineStarts_.begin(), lineStarts_.end(), ev.end);
    lineStarts_.erase(b1, b2);
    const size_t tail = size_t(b1 - lineStarts_.begin()); // erase() already
                                                          // invalidated b1/b2
    const int delta = int(ev.inserted.size()) - (ev.end - ev.start);
    for (size_t i = tail; i < lineStarts_.size(); ++i)
        lineStarts_[i] += delta;
    // Newlines inside the inserted text create line starts at absolute
    // post-op offsets; they are all below the shifted tail (which starts
    // at >= old end + 1 + delta > inserted end), so they go at `tail`.
    size_t at = tail;
    for (int i = 0; i < int(ev.inserted.size()); ++i)
        if (ev.inserted.at(i) == u'\n')
            lineStarts_.insert(lineStarts_.begin() + long(at++), ev.start + i + 1);
}

void HighlightEngine::onEdit(const qmn::core::TextBuffer::EditEvent& ev)
{
    if (!lang_)
        return; // no tree to maintain, no index in use
    if (tree_) {
        // All three points in the PRE-op frame (update the index only
        // after computing them). new_end_point = start_point advanced by
        // the inserted text's extent (row/col arithmetic on the insert).
        const TSPoint sp = pointOfUnit(ev.start);
        const TSPoint ep = pointOfUnit(ev.end);
        int row = int(sp.row);
        int colUnits = ev.start - lineStarts_[size_t(row)];
        for (const QChar& c : ev.inserted) {
            if (c == u'\n') {
                ++row;
                colUnits = 0;
            } else {
                ++colUnits;
            }
        }
        const TSInputEdit te{
            .start_byte = uint32_t(ev.start) * 2,
            .old_end_byte = uint32_t(ev.end) * 2,
            .new_end_byte = uint32_t(ev.start + int(ev.inserted.size())) * 2,
            .start_point = sp,
            .old_end_point = ep,
            .new_end_point = TSPoint{uint32_t(row), uint32_t(colUnits) * 2},
        };
        ts_tree_edit(tree_, &te);
    }
    updateLineIndex(ev);
    dirty_ = true;
    spansDirty_ = true;
}

void HighlightEngine::reparseFull()
{
    ts_parser_set_included_ranges(parser_, nullptr, 0); // count 0 = whole doc
    QElapsedTimer t;
    t.start();
    TSTree* fresh = ts_parser_parse(parser_, tree_, makeInput());
    lastParseMs_ = double(t.nsecsElapsed()) / 1e6;
    ts_tree_delete(tree_); // caller owns the old tree until replaced
    tree_ = fresh;
    covStart_ = 0;
    covEnd_ = buffer_->charCount();
    dirty_ = false;
    spansDirty_ = true;
}

int HighlightEngine::lineForUnit(int offset) const
{
    auto it = std::upper_bound(lineStarts_.begin(), lineStarts_.end(), offset);
    const int line = int(it - lineStarts_.begin()) - 1;
    return line < 0 ? 0 : line;
}

int HighlightEngine::anchorLineFor(int topLine) const
{
    // Top-level boundaries of python (and of the other pinned grammars'
    // typical code) sit at column 0: def/class/import, statement starts.
    // Indented lines are inside some block whose opener lies at/above the
    // first col-0 line, so starting the range there restores enough
    // context for the column-based external indent scanner to align.
    // Bench-verified (tools/bench_ts_split.cpp): captures inside the
    // window are IDENTICAL to the full tree's. A json-style document with
    // no col-0 line inside the cap ends up anchored at 0 - still cheap,
    // and json never enters this mode anyway (incremental stays ~1ms).
    const int n = buffer_->charCount();
    for (int l = topLine; l >= 0 && topLine - l <= kAnchorScanCap; --l) {
        const int s = lineStarts_[size_t(l)];
        if (s >= n)
            continue; // empty tail line
        if (!buffer_->textRange(s, s + 1).at(0).isSpace())
            return l;
    }
    return 0;
}

bool HighlightEngine::reparseViewport()
{
    if (lineStarts_.empty())
        return false;
    const int n = buffer_->charCount();
    const int topLine = lineForUnit(vpStart_);
    const int botLine = lineForUnit(vpEnd_ > 0 ? vpEnd_ - 1 : 0);
    const int anchor = anchorLineFor(topLine);
    // TSRange point/byte pairs MUST agree (same trap as TSInputEdit:
    // inconsistent coordinates poison the parser; measured crash).
    TSRange r{};
    r.start_byte = uint32_t(lineStarts_[size_t(anchor)]) * 2;
    r.start_point = TSPoint{uint32_t(anchor), 0};
    if (size_t(botLine) + 1 < lineStarts_.size()) {
        r.end_byte = uint32_t(lineStarts_[size_t(botLine) + 1]) * 2; // past the '\n'
        r.end_point = TSPoint{uint32_t(botLine + 1), 0};
    } else {
        r.end_byte = uint32_t(n) * 2;
        r.end_point = pointOfUnit(n); // end of the document
    }
    if (!ts_parser_set_included_ranges(parser_, &r, 1)) {
        ts_parser_set_included_ranges(parser_, nullptr, 0);
        return false;
    }
    QElapsedTimer t;
    t.start();
    TSTree* fresh = ts_parser_parse(parser_, tree_, makeInput());
    lastParseMs_ = double(t.nsecsElapsed()) / 1e6;
    ts_tree_delete(tree_);
    tree_ = fresh;
    if (!tree_) {
        ts_parser_set_included_ranges(parser_, nullptr, 0);
        covStart_ = covEnd_ = 0;
        return false;
    }
    covStart_ = lineStarts_[size_t(anchor)];
    covEnd_ = int(r.end_byte) / 2; // the parser's end is exclusive in bytes too
    dirty_ = false;
    spansDirty_ = true;
    return true;
}

// The viewport SET (D4): entries ride in feed order; the union is
// recomputed on every mutation of the set (the set is a handful of
// entries — one per viewing surface — so a linear scan is the honest
// cost). Key addresses are never dereferenced; the caller releases the
// entry when its surface goes away (dropViewport).
void HighlightEngine::setViewport(const void* viewKey, int startUnit, int endUnit)
{
    if (!lang_) {
        for (const ViewWindow& w : windows_) {
            if (w.key == viewKey) { // keep the set consistent even plain
                dropViewport(viewKey);
                break;
            }
        }
        return;
    }
    const int n = buffer_->charCount();
    startUnit = std::clamp(startUnit, 0, n);
    endUnit = std::clamp(endUnit, startUnit, n);
    for (ViewWindow& w : windows_) {
        if (w.key != viewKey)
            continue;
        if (w.start == startUnit && w.end == endUnit)
            return; // same window: no-op (the per-frame paint cadence)
        w.start = startUnit;
        w.end = endUnit;
        recomputeUnion();
        return;
    }
    windows_.push_back(ViewWindow{viewKey, startUnit, endUnit});
    recomputeUnion();
}

void HighlightEngine::dropViewport(const void* viewKey)
{
    const int i = int(std::find_if(windows_.begin(), windows_.end(),
                                   [viewKey](const ViewWindow& w) { return w.key == viewKey; })
                      - windows_.begin());
    if (i >= int(windows_.size()))
        return;
    windows_.erase(windows_.begin() + i);
    recomputeUnion();
}

void HighlightEngine::recomputeUnion()
{
    if (windows_.empty()) {
        viewportSet_ = false; // back to "never fed": unscoped policy
        vpStart_ = vpEnd_ = 0;
        return;
    }
    int lo = windows_.front().start, hi = windows_.front().end;
    for (const ViewWindow& w : windows_) {
        lo = std::min(lo, w.start);
        hi = std::max(hi, w.end);
    }
    if (!viewportSet_ || lo != vpStart_ || hi != vpEnd_) {
        vpStart_ = lo;
        vpEnd_ = hi;
        windowDirty_ = true;
        viewportSet_ = true;
    }
}

void HighlightEngine::refreshIfNeeded()
{
    if (regGen_ != g_registryGeneration)
        reconcileRegistry(); // a registry write landed since the last pass
    if (!lang_)
        return;

    // A moved union window needs a fresh tree only in Viewport mode (the
    // old window-tree does not cover the new lines); scroll cost measured
    // 0.04-0.4ms. Full-mode trees always cover the whole document.
    const bool needsParse =
        dirty_ || (mode_ == Mode::Viewport && viewportSet_ && windowDirty_);
    if (needsParse) {
        bool vpDone = false;
        if (mode_ == Mode::Viewport)
            vpDone = reparseViewport();
        else
            reparseFull();
        ++parseCount_; // the machine's oracle counts PASSES actually run
        if (mode_ == Mode::Viewport && !vpDone) {
            mode_ = Mode::Full;
            reparseFull();
            ++parseCount_;
        }
        // Adaptive switch: a busted budget means this grammar's
        // incremental reuse is dead weight (python's indent scanner);
        // viewport parsing takes over from the NEXT reparse, while this
        // paint still gets its full-document spans.
        if (mode_ == Mode::Full && lastParseMs_ > kParseBudgetMs && viewportSet_
            && buffer_->charCount() >= kViewportMinUnits)
            mode_ = Mode::Viewport;
    }

    // Query scoping: once the document is big, never walk whole-document
    // captures again (js measured 24.3ms/196k captures per keystroke);
    // the visible window is enough for paint, and spansFor() re-queries
    // synchronously for programmatic requests outside it. D4 NOTE: the
    // window here is the union of the viewport SET (vpStart_/vpEnd_ are
    // the union), and the SET's union only ever GROWS while every
    // surface lives — so the scoped query window is monotone across the
    // attached views' alternating paints: at most ONE re-query per union
    // growth, never a per-frame flip-flop (the pre-D4 single-window
    // re-shrink this car kills).
    const bool scoped = viewportSet_ && buffer_->charCount() >= kViewportMinUnits;
    const int qStart = scoped ? vpStart_ : -1;
    const int qEnd = scoped ? vpEnd_ : -1;
    const bool queryStale =
        (spansMode_ == Mode::Viewport) != scoped
        || (scoped && (spanQStart_ != vpStart_ || spanQEnd_ != vpEnd_));
    if (spansDirty_ || queryStale) {
        rebuildSpans(qStart, qEnd);
        // M13: folds ride the identical window, so a big document never
        // pays a whole-tree fold query on the paint path either (the fold
        // pattern set is tiny, but capture counts are not: a 200KB json doc
        // has thousands of object/array nodes).
        rebuildFolds(qStart, qEnd);
    }
    windowDirty_ = false;
}

const std::vector<HighlightEngine::Span>& HighlightEngine::spansFor(int startUnit, int endUnit)
{
    refreshIfNeeded();
    if (!tree_ || startUnit >= endUnit)
        return spans_;
    if (spansMode_ == Mode::Full)
        return spans_; // spans_ already cover the whole document
    if (startUnit >= spanQStart_ && endUnit <= spanQEnd_)
        return spans_; // current scoped query already covers the window
    if (startUnit >= covStart_ && endUnit <= covEnd_) {
        // Tree reaches the window; just re-query it at the requested
        // range (bench: whole-window query exec is 0.08-0.29ms).
        rebuildSpans(startUnit, endUnit);
        return spans_;
    }
    // Window parse never saw this region: pay one synchronous full pass
    // for exactness. The adaptive rule flips Viewport back on the next
    // paint's reparse, so a stray whole-document dump costs a single hit.
    mode_ = Mode::Full;
    reparseFull();
    rebuildSpans(-1, -1);
    return spans_;
}

void HighlightEngine::rebuildSpans(int qStart, int qEnd)
{
    spans_.clear();
    spansDirty_ = false;
    if (!query_ || !tree_) {
        spansMode_ = Mode::Full;
        spanQStart_ = 0;
        spanQEnd_ = buffer_->charCount();
        return;
    }

    ts_query_cursor_exec(cursor_, query_, ts_tree_root_node(tree_));
    if (qStart >= 0 && qStart < qEnd) {
        // v0.27.2 allows setting the range after exec; captures fully
        // outside [qStart, qEnd) are then never emitted.
        ts_query_cursor_set_byte_range(cursor_, uint32_t(qStart) * 2, uint32_t(qEnd) * 2);
        spansMode_ = Mode::Viewport;
        spanQStart_ = qStart;
        spanQEnd_ = qEnd;
    } else {
        ts_query_cursor_set_byte_range(cursor_, 0, UINT32_MAX); // reset a previous scope
        spansMode_ = Mode::Full;
        spanQStart_ = 0;
        spanQEnd_ = buffer_->charCount();
    }
    std::vector<Capture> caps;
    TSQueryMatch match;
    uint32_t capIdx = 0;
    uint32_t seq = 0;
    while (ts_query_cursor_next_capture(cursor_, &match, &capIdx)) {
        const uint32_t capId = match.captures[capIdx].index;
        const int kind = captureKind_[capId];
        if (kind < 0)
            continue; // capture name outside our table: drop it
        const TSNode n = match.captures[capIdx].node;
        const int s = int(ts_node_start_byte(n)) / 2; // byte = 2x units
        const int e = int(ts_node_end_byte(n)) / 2;
        if (s >= e)
            continue; // zero-width captures carry nothing to paint
        // The runtime does not evaluate predicates (measured: the cursor
        // emits every syntactically matching capture regardless of the
        // pattern's #match?/#eq?). Under later-wins merging the general
        // catch-alls come FIRST in the pinned py/js queries, so an
        // unfiltered refined-role capture would stomp everything; we
        // filter with the EMITTING pattern's predicates against the
        // capture's global name id. Text is materialized lazily: only
        // live eq/match predicates pay for the pieceAt() walk.
        bool keep = true;
        if (match.pattern_index < queryPredicates_.size()) {
            for (const Predicate& pr : queryPredicates_[match.pattern_index]) {
                if (pr.captureId != capId || pr.op == PredicateOp::Pass)
                    continue;
                const QString text = nodeText(n);
                if (pr.op == PredicateOp::Eq) {
                    keep = text == pr.value;
                } else { // Match: unanchored search, tree-sitter semantics.
                    // match() scans from position 0 without anchoring, and
                    // ^-anchored patterns still only need a match starting
                    // AT index 0 - same answer as Oniguruma's onig_search
                    // over the whole (line-free) capture text.
                    QRegularExpression re = pr.regex; // match() is non-const
                    keep = re.match(text).hasMatch();
                }
                if (!keep)
                    break;
            }
        }
        if (!keep)
            continue;
        caps.push_back(Capture{s, e, TokenKind(kind), match.pattern_index, seq++});
    }

    // Deterministic paint-over order, independent of cursor emission
    // order: ascending start (inner/later captures land on top of their
    // enclosing ones), then ascending end (longer beats shorter at equal
    // start), then ASCENDING pattern index so that among identical spans
    // the later query pattern is applied last and wins - tree-sitter
    // master's conflict convention, the one the current upstream py/js
    // queries are written for (catch-all (identifier) @variable first,
    // refined role patterns later). The json pair-key capture sits after
    // the plain (string) capture for the same reason.
    std::stable_sort(caps.begin(), caps.end(), [](const Capture& a, const Capture& b) {
        if (a.start != b.start)
            return a.start < b.start;
        if (a.end != b.end)
            return a.end < b.end;
        if (a.pattern != b.pattern)
            return a.pattern < b.pattern;
        return a.seq < b.seq;
    });

    for (const Capture& c : caps) {
        // Paint [c.start, c.end) over the merged list: split the left
        // neighbor that straddles the range start, then clip/erase every
        // following span that intersects, then insert.
        auto first = std::upper_bound(
            spans_.begin(), spans_.end(), c.start,
            [](int v, const Span& s) { return v < s.end; });
        size_t i = size_t(first - spans_.begin());
        if (i < spans_.size() && spans_[i].start < c.start) {
            if (spans_[i].end > c.end) {
                // The straddling span survives on BOTH sides of the repaint:
                // the earlier pattern keeps everything except exactly c's
                // units (e.g. a string whose middle escape is re-inked by a
                // later pattern keeps its tail). The right remnant starts at
                // c.end, so the loop below skips it and c inserts before it.
                // NOTE: the insert position must be recomputed in its OWN
                // statement: in `it - spans_.begin()` the second begin() may
                // be evaluated BEFORE the insert call (indeterminately
                // sequenced operands), and an insert that reallocates leaves
                // that stale pointer behind - the difference (and every index
                // derived from it) is garbage, corrupting later inserts.
                Span right{c.end, spans_[i].end, spans_[i].kind};
                spans_[i].end = c.start;
                spans_.insert(spans_.begin() + long(i) + 1, right);
                ++i; // i indexes the right remnant now
            } else {
                spans_[i].end = c.start; // keep the left remnant visible
                ++i;
            }
        }
        while (i < spans_.size() && spans_[i].start < c.end) {
            if (spans_[i].end <= c.end)
                spans_.erase(spans_.begin() + long(i));
            else {
                spans_[i].start = c.end; // right remnant survives the repaint
                ++i;
            }
        }
        spans_.insert(spans_.begin() + long(i), Span{c.start, c.end, c.kind});
    }
}

// M13 (Phase E2): fold ranges straight off the tree. Same cursor pattern
// and window semantics as rebuildSpans; fold patterns are bare node types
// so there are no predicates to evaluate here.
void HighlightEngine::rebuildFolds(int qStart, int qEnd)
{
    folds_.clear();
    foldsWhole_ = qStart < 0;
    if (!foldQuery_ || !tree_)
        return;

    ts_query_cursor_exec(foldCursor_, foldQuery_, ts_tree_root_node(tree_));
    if (qStart >= 0 && qStart < qEnd) {
        // Same after-exec range setting rebuildSpans measured: a capture
        // whose NODE starts inside the window is emitted even when the node
        // reaches past it, which is exactly what folding needs (a fold
        // opened on a visible line, body running below the viewport). A
        // fold starting above the window is not emitted — and never needed:
        // its header line is off screen, and a collapsed fold's own state
        // lives in the view (collapsed_), not here. NOTE: "reaches past the
        // window" presumes a FULL tree — when the parse itself is range-
        // clamped (Viewport mode) the node ends at the parse seam instead;
        // the exactness consumers escalate via foldsFull()'s coverage check.
        ts_query_cursor_set_byte_range(foldCursor_, uint32_t(qStart) * 2, uint32_t(qEnd) * 2);
    } else {
        ts_query_cursor_set_byte_range(foldCursor_, 0, UINT32_MAX); // reset a previous scope
    }

    TSQueryMatch match;
    uint32_t capIdx = 0;
    while (ts_query_cursor_next_capture(foldCursor_, &match, &capIdx)) {
        const TSNode n = match.captures[capIdx].node;
        const TSPoint sp = ts_node_start_point(n);
        TSPoint ep = ts_node_end_point(n);
        const int startLine = int(sp.row);
        int endLine = int(ep.row);
        // A node ending at column 0 of a row ends its last CONTENT on the
        // row above (the exclusive end landed on the '\n'), so that row is
        // not part of the fold. ts_node_end_point for a python block-ish
        // node or a node ending right after a newline reports exactly this.
        if (ep.column == 0 && endLine > startLine)
            --endLine;
        if (endLine <= startLine)
            continue; // single-line object/array/lambda: nothing to hide
        folds_.push_back(FoldRange{startLine, endLine});
    }

    // (start asc, end desc) is the fold-tree walk order the view consumes;
    // duplicates are adjacent after the sort, so unique() is enough (the
    // view still has to normalize genuine nestings and overlaps).
    std::sort(folds_.begin(), folds_.end(), [](const FoldRange& a, const FoldRange& b) {
        if (a.startLine != b.startLine)
            return a.startLine < b.startLine;
        return a.endLine > b.endLine;
    });
    folds_.erase(std::unique(folds_.begin(), folds_.end(),
                             [](const FoldRange& a, const FoldRange& b) {
                                 return a.startLine == b.startLine && a.endLine == b.endLine;
                             }),
                 folds_.end());
}

// Whole-document fold list with EXACT ends (the spansFor escalation
// pattern; explicit user actions only: collapseAll, foldEndForLine/
// foldLine, foldableRanges, M22 hover). Unscoping the fold query is NOT
// enough when the adaptive parse itself is range-clamped: on a
// viewport-window tree every fold crossing the bottom seam ENDS AT THE
// SEAM and folds starting above the parse anchor are not in the tree at
// all, so a whole-tree query there still reports truncated/missing folds
// (owner-reported bug: big python docs — foldLine(0) hid only the lines
// that fit in the viewport). Check the tree's coverage and pay one
// synchronous full reparse when it falls short; the adaptive rule flips
// Viewport back on the next reparse, so the escalation costs a single
// hit. Otherwise no tree reparse here — only the query walk — and the
// result stays cached until the next scoped rebuild replaces it
// (foldsWhole_ back to false).
const std::vector<HighlightEngine::FoldRange>& HighlightEngine::foldsFull()
{
    refreshIfNeeded();
    if (!tree_) {
        folds_.clear();
        foldsWhole_ = true;
        return folds_;
    }
    if (covStart_ != 0 || covEnd_ != buffer_->charCount()) {
        // The PARSE never saw the rest of the document (Viewport mode):
        // querying the window-tree whole would just report its clamp.
        mode_ = Mode::Full;
        reparseFull();
        rebuildFolds(-1, -1); // tree replaced: any cached fold list is stale
        return folds_;
    }
    if (!foldsWhole_)
        rebuildFolds(-1, -1);
    return folds_;
}

QColor HighlightEngine::colorFor(CodeEditor::TokenKind kind)
{
    // Fixed colors in the VS Code Dark+ family; they stay legible on
    // light backgrounds too (monospace spike defaults to the platform
    // Base). M24 made this table the FALLBACK under the theme object's
    // token map (unset kinds land here; the Dark preset keeps it value-
    // identical — tripwire test), not the only color source anymore.
    switch (kind) {
    case CodeEditor::TokenKind::Comment: return QColor(0x6A, 0x99, 0x55);
    case CodeEditor::TokenKind::Keyword: return QColor(0x56, 0x9C, 0xD6);
    case CodeEditor::TokenKind::Number: return QColor(0xB5, 0xCE, 0xA8);
    case CodeEditor::TokenKind::String: return QColor(0xCE, 0x91, 0x78);
    case CodeEditor::TokenKind::StringSpecial: return QColor(0xD7, 0xBA, 0x7D);
    case CodeEditor::TokenKind::StringSpecialKey: return QColor(0x9C, 0xDC, 0xFE);
    case CodeEditor::TokenKind::Escape: return QColor(0xD7, 0xBA, 0x7D);
    case CodeEditor::TokenKind::Embedded: return QColor(0x9C, 0xDC, 0xFE);
    case CodeEditor::TokenKind::Constant: return QColor(0x4F, 0xC1, 0xFF);
    case CodeEditor::TokenKind::ConstantBuiltin: return QColor(0x56, 0x9C, 0xD6);
    case CodeEditor::TokenKind::Constructor: return QColor(0x4E, 0xC9, 0xB0);
    case CodeEditor::TokenKind::Function: return QColor(0xDC, 0xDC, 0xAA);
    case CodeEditor::TokenKind::FunctionBuiltin: return QColor(0xDC, 0xDC, 0xAA);
    case CodeEditor::TokenKind::FunctionMethod: return QColor(0xDC, 0xDC, 0xAA);
    case CodeEditor::TokenKind::Type: return QColor(0x4E, 0xC9, 0xB0);
    case CodeEditor::TokenKind::Variable: return QColor(0x9C, 0xDC, 0xFE);
    case CodeEditor::TokenKind::VariableBuiltin: return QColor(0x9C, 0xDC, 0xFE);
    case CodeEditor::TokenKind::Property: return QColor(0x9C, 0xDC, 0xFE);
    case CodeEditor::TokenKind::Operator: return QColor(0xD4, 0xD4, 0xD4);
    case CodeEditor::TokenKind::Punctuation: return QColor(0xD4, 0xD4, 0xD4);
    case CodeEditor::TokenKind::PunctuationBracket: return QColor(0xD4, 0xD4, 0xD4);
    case CodeEditor::TokenKind::PunctuationDelimiter: return QColor(0xD4, 0xD4, 0xD4);
    case CodeEditor::TokenKind::PunctuationSpecial: return QColor(0xD4, 0xD4, 0xD4);
    case CodeEditor::TokenKind::Text: break;
    }
    return QColor(); // invalid: default text pen
}

} // namespace qmn::view
