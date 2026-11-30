#pragma once

// M4 syntax highlighting (PLAN.md Phase D2): private seam of CodeEditor.
// This header owns the vendored tree-sitter parser/query state and is
// included ONLY by view implementation files - CodeEditor.hpp keeps the
// public API tree-sitter-free so it stays Shiboken-wrappable and the
// qmn_ts link stays PRIVATE (layering rule).
//
// Design (facts measured against tree-sitter v0.27.2, see
// third_party/tree-sitter/VENDORED.md):
//  - Input is fed zero-copy via the core's pieceAt(): the v0.27 read
//    callback returns a borrowed pointer + byte count, so piece data goes
//    straight to the lexer with no memcpy and no transcoding. Encoding is
//    TSInputEncodingUTF16LE, hence every tree-sitter byte offset is
//    exactly 2x our UTF-16-code-unit offset.
//  - Edits arrive as core EditEvents (one per primitive piece-table
//    mutation, offsets in the PRE-op frame). Each event becomes one
//    ts_tree_edit immediately - every input change must hit the tree
//    before that tree is reused for parsing; the reparse itself is
//    deferred to refreshIfNeeded(), so a burst of edits within one key
//    press (multi-caret fan-out, paste) reparses once.
//  - TSInputEdit wants line/col points. The core's lineColAt() is
//    O(document), and offsetOfLine() would scan inside one giant piece
//    after setText of a big file, so the engine keeps its own sorted
//    line-start index, updated incrementally per event.
//  - Query captures merge into ONE sorted, non-overlapping span list per
//    tree generation ("paint-over": captures applied in ascending start
//    give correct nesting - an inner escape repainted over the enclosing
//    string wins inside; for identical spans the LATER pattern in the
//    query file wins, matching tree-sitter master's conflict convention
//    (and the written assumption of the current upstream py/js queries),
//    so those are applied LAST with pattern_index ascending).
//  - The v0.27.2 runtime does NOT evaluate query predicates: the cursor
//    emits EVERY syntactically matching capture (measured, #match?/@eq?
//    included). Under later-wins that makes the most general catch-all
//    patterns ((identifier) @variable first in py/js) stomp every
//    refined role, so the engine evaluates #eq?/#match? itself in
//    rebuildSpans and drops the capture when a predicate fails. Policy:
//    #eq? is exact text equality, #match? is an unanchored search (both
//    match tree-sitter's Oniguruma semantics); directives (#is-not?),
//    set-props (#set!) and #is? are environment facts we cannot compute
//    per capture yet, so they pass as satisfied - the pinned queries use
//    #is-not? only as a shadowing refinement with no visible effect on
//    our demo corpus.

#include "core/TextBuffer.hpp"
#include "view/CodeEditor.hpp"

#include <tree_sitter/api.h>

#include <QColor>
#include <QRegularExpression>
#include <QString>
#include <QStringList>
#include <QVector>

#include <vector>

namespace qmn::view {

class HighlightEngine {
public:
    // One merged token span: document offsets in UTF-16 code units,
    // [start, end). Valid only after refreshIfNeeded(); sorted by start.
    struct Span {
        int start = 0;
        int end = 0;
        CodeEditor::TokenKind kind = CodeEditor::TokenKind::Text;
    };

    HighlightEngine();
    ~HighlightEngine();
    HighlightEngine(const HighlightEngine&) = delete;
    HighlightEngine& operator=(const HighlightEngine&) = delete;

    // Borrows the DOCUMENT's buffer (D4: the engine is document-owned and
    // rides the core observer list directly; the attach caller owns the
    // subscription and must not let the engine outlive the buffer).
    // Single-thread discipline: every callback runs while nobody mutates
    // the buffer (parsing happens in paint).
    void attach(const qmn::core::TextBuffer* buffer);

    // "" or an unknown id disables highlighting (tree + query dropped,
    // the widget draws everything in the default text color).
    void setLanguage(const QString& id);
    QString language() const { return languageId_; }
    bool active() const { return lang_ != nullptr; }

    // Language ids with a parser + query (registry order; registered
    // ids follow the vendored ones in registration order).
    static QStringList languageIds();

    // ---- grammar registry (post-1.8.0 grammar-extensibility sliver;
    // PLAN): the ONE process-wide grammar table (GUI-thread discipline
    // like everything here). registerGrammar UPSERTS by id (normalized
    // like setLanguage's): an existing id keeps its availableLanguages()
    // position, a new id appends. Attached editors RECONCILE on their
    // next refresh pass (the paint path calls refreshIfNeeded every
    // frame): same language pointer -> the tree and the line index
    // SURVIVE, only query/predicates/capture-roles/folds get rebuilt —
    // and since car U2 machine U2-1 "rebuilt" means RE-ADOPTED from the
    // language's shared Language OBJECT (interned compiled queries), so an
    // upsert that changes only roles/colors compiles NOTHING; a NEW query
    // TEXT or a NEW grammar is the only case that pays a compile, and it
    // pays ONCE for the recipe, not once per document;
    // a DIFFERENT pointer -> tree dropped, full reparse; entry GONE
    // (unregisterGrammar) -> the editor falls to plain text and
    // language() empties. A previously-unknown id lights up only when
    // setLanguage is called again (setLanguage(unknown) = plain text,
    // as always; the engine keeps no pending-request memory).
    // `lang` must OUTLIVE every use: the registry keeps the raw
    // pointer, and a loaded grammar library is NEVER unloaded (the
    // tree-sitter ecosystem's own rule). The door VALIDATES the
    // language's version/ABI through a scratch parser at registration
    // time - it cannot validate the pointer itself: a bogus address is
    // UB (obtain it from grammarLanguage(), loadGrammarLibrary(), or a
    // parser you compiled yourself). The highlights query may be EMPTY
    // (parse-only: folding/line tracking ride the tree, no colors);
    // foldNodeNames unknown to the grammar are filtered at composition.
    static bool registerGrammar(const QString& id, const TSLanguage* lang,
                                const QString& highlightsQuery,
                                const QStringList& foldNodeNames);
    static bool unregisterGrammar(const QString& id); // false: no such id
    static const TSLanguage* grammarLanguage(const QString& id); // nullptr: no such id
    // Capture-name overrides ride ABOVE the fixed role table (unknown
    // names gain a role, known ones change it; TokenKind::Text maps to
    // "no span", keeping Text never-emitted-as-a-span). Needs a
    // REGISTERED id (registerGrammar first, roles after).
    static bool setCaptureRole(const QString& id, const QString& captureName,
                               int kind); // kind = CodeEditor::TokenKind int
    static bool clearCaptureRole(const QString& id, const QString& captureName);
    // tree-sitter's loader convention: the library exports a no-arg
    // extern "C" function returning its language; symbolName empty ->
    // derived as tree_sitter_<file base name>. The handle is KEPT OPEN
    // forever (even when the symbol lookup fails), so resolved pointers
    // never dangle. nullptr on any failure.
    static const TSLanguage* loadGrammarLibrary(const QString& fileName,
                                                const QString& symbolName);

    // Core edit-observer entry: applies ts_tree_edit and keeps the line
    // index current; defers the reparse until refreshIfNeeded().
    void onEdit(const qmn::core::TextBuffer::EditEvent& ev);

    // The VIEWPORT SET (car D machine D4): one window per viewing surface,
    // keyed by an opaque non-dereferenced key — a paint caller passes the
    // address of its view (or of its diff session) and releases the entry
    // when that surface goes away. paintEvent feeds the editor's own
    // window every frame; the diff chrome feeds the ORIGINAL document's
    // engine the original-row window through the same door. On big
    // documents the adaptive policy scopes reparse+query to the UNION of
    // the set (a split view parses both halves and nothing else): one
    // window can only ever GROW, so no parse flip-flop when two views
    // paint alternating windows on one shared engine. Repeating the same
    // window for a key is a no-op; an empty set means "never fed" (the
    // pre-D4 unset state — unscoped whole-document parse+query).
    //
    // The per-window policy constants are unchanged (measured,
    // tools/bench_ts_split.cpp: full incremental reparse is ~1-3ms/
    // keystroke for json/js but ~23ms for python at 200KB, while
    // viewport-range parse + viewport-scoped query stay under ~0.7ms for
    // every pinned grammar; capture sets verified IDENTICAL vs the full
    // tree inside the window). NOTE the union covers the range BETWEEN
    // two far-apart windows too: the engine parses ONE contiguous range,
    // splitting the parse into per-window ranges is not on this car.
    void setViewport(const void* viewKey, int startUnit, int endUnit);
    void dropViewport(const void* viewKey); // surface died / stopped viewing
    // Test oracle (the parse-count tripwire car D's design record names:
    // "two views typing one keystroke -> EXACTLY ONE reparse"): counts
    // every reparse pass actually executed (full or viewport).
    int parseCount() const { return parseCount_; }
    // Oracle doors for the viewport-SET pins (internal seam: these are
    // NOT public API — HighlightEngine.hpp is not an installed header):
    // the current union window, what the live tree actually covers, and
    // the number of surfaces in the set.
    int unionStart() const { return vpStart_; }
    int unionEnd() const { return vpEnd_; }
    int covStart() const { return covStart_; }
    int covEnd() const { return covEnd_; }
    int viewportSurfaceCount() const { return int(windows_.size()); }
    // Test oracle for the U2-1 language-object cost pins (same internal seam,
    // NOT public API): how many ts_query_new calls the registry has actually
    // made in this process — HIGHLIGHTS and FOLD compiles both counted, an
    // interned hit costs nothing so it does NOT move. Pins read DELTAS around
    // an action (the counter is process-wide and NEVER resets: tst slots share
    // one process, so a baseline-then-delta reading is the only honest one).
    static int internedQueryCount();

    // Brings the engine current (like refreshIfNeeded) and guarantees the
    // returned spans truly cover [startUnit, endUnit): a viewport-scoped
    // refresh leaves spans_ viewport-only, so this may pay one synchronous
    // re-query on the existing tree - or, when the window tree does not
    // reach the request, one full-document parse+query. The paint path
    // never needs it (visible lines are inside the parsed window); it is
    // the exactness contract behind CodeEditor::highlightSpans.
    const std::vector<Span>& spansFor(int startUnit, int endUnit);

    // Bring the tree current if dirty, then rebuild the merged spans if
    // the tree changed. Cheap no-op otherwise. Call before reading
    // spans()/lineStarts()/folds().
    void refreshIfNeeded();

    const std::vector<Span>& spans() const { return spans_; }

    // M13 fold ranges (Phase E2): the @fold captures of a per-language fold
    // query, computed at the SAME refresh cadence and query window as spans
    // (so a big document stays viewport-scoped here too). A range is an
    // inclusive pair of MODEL lines with startLine < endLine: the fold hides
    // (startLine, endLine] — the header line always stays visible, and the
    // end row is the node's own last row (a node whose end_point sits at
    // column 0 of the next row loses that row: the exclusive end landed on
    // the newline, not on content). Sorted by (start asc, end desc),
    // duplicates merged; single-line captures dropped (nothing to hide).
    // Raw captures, so nested/overlapping ranges stay — the view normalizes
    // them into a proper fold tree. An EMPTY list either means "no fold
    // query for this language" (the view falls back to its indent scan) or
    // "not computed yet"; empty is never a wrong answer, only a missing one.
    struct FoldRange {
        int startLine;
        int endLine;
    };

    // The list the last refresh produced (window-scoped on big documents —
    // same caveat as spans()). The paint path reads this; it never pays a
    // whole-document fold query.
    const std::vector<FoldRange>& folds() const { return folds_; }
    // True when this language has a usable composed fold query: the view
    // then treats the grammar as the ONLY fold source (its indent scan
    // goes silent — js/json/python nesting follows syntax, not leading
    // whitespace). False for plain text or a fold query that failed to
    // compose, where the view's indent scan is the only fold source.
    bool hasFoldQuery() const { return foldQuery_ != nullptr; }
    // Exactness-forcing whole-document list (the spansFor escalation
    // pattern): CodeEditor::foldLine()/collapseAll()/foldableRanges()/M22
    // hover may address a fold outside the painted window, and
    // collapseAll() needs every fold. Guarantees EXACT ends: a
    // viewport-range-PARSED tree truncates folds at the parse seam, so a
    // coverage shortfall pays one synchronous full reparse (single-hit
    // cost, the spansFor rule); otherwise one whole-tree fold query on
    // the CURRENT tree, cached until the next scoped rebuild. Never
    // called from paint.
    const std::vector<FoldRange>& foldsFull();
    // Consistent with spans() after refreshIfNeeded(): lineStarts_[L] is
    // the document offset of line L. Only populated while active().
    const std::vector<int>& lineStarts() const { return lineStarts_; }

    // Fixed token colors in the VS Code Dark+ family. Since M24 this is
    // the FALLBACK under the theme's token map (CodeEditorTheme::
    // setTokenColor overrides per kind; the Dark preset is value-identical
    // to this table — a test tripwires that). An invalid return means
    // "use the default text pen"; that rule is unchanged.
    static QColor colorFor(CodeEditor::TokenKind kind);

private:
    // Grammar registry entry (post-1.8.0 sliver): DEFINED in the .cpp,
    // where the process-wide table lives. The engine never caches a
    // LangEntry pointer across calls - it copies what it applies.
    struct LangEntry;
    // Process-wide grammar table access (the table itself is a .cpp
    // static): TRANSIENT entry pointers - a registerGrammar write may
    // reallocate the vector - so callers copy what they keep.
    static QVector<LangEntry>& registry();
    static const LangEntry* entryFor(const QString& norm); // id normalized
    static LangEntry* entryForMut(const QString& norm);
    // THE LANGUAGE OBJECT (GATE 5 car U2 machine U2-1, the owner's shape,
    // quoted at the site: "в реестре не объекты языков, а фабрики классов
    // языков; парсинг query происходит при инстанцировании объекта класса
    // (в конструкторе), по необходимости, лениво"). The registry's LangEntry
    // is a FACTORY RECORD, not a compiled language: it keeps the recipe
    // (grammar pointer + query TEXT + fold node names + role overrides) plus a
    // product pointer that is null until an engine asks. So NOTHING compiled
    // sits in the registry for a language nobody opens; a document that names
    // a language pays at most once per (language, query-text) pair instead of
    // once per document; and a recipe write drops the product WITHOUT ever
    // freeing it (never-delete — an engine may still hold pointers into it).
    class Language;
    // The factory: the entry's product, created by the FIRST ask and shared
    // read-only from then on (TSQuery is immutable in tree-sitter and every
    // cursor is separate, so sharing is legal; the MUTABLE half of the engine —
    // parser, tree, viewport windows, folds, spans, dirty bits — stays per
    // engine, exactly as before). Null only if the entry vanished between the
    // resolve and the ask.
    static Language* languageFor(const LangEntry& entry);
    // ts_query_new INTERNED by (language, source bytes) and NEVER deleted. A
    // role override changes no text, so it costs NO recompile — that is the
    // whole point of the interning, and the cost pin names it. A null answer
    // (an EMPTY source, or a source the grammar rejects) is interned too: a
    // broken user-supplied query is compiled ONCE, not once per document.
    static TSQuery* internQuery(const TSLanguage* lang, const QByteArray& src);
    // (Re)ADOPTS query_, captureKind_ and the pattern predicates from the
    // entry's LANGUAGE OBJECT — pointer + copy work, NEVER a compile. Never
    // touches the tree: the caller decides (a language SWAP must drop the tree
    // and set dirty_; a query/role/fold upsert reuses it).
    void applyQueries(const LangEntry& entry);
    // Re-resolve languageId_ against the registry after a registry
    // write (runs inside refreshIfNeeded; see the class-level comment
    // on the static registry doors).
    void reconcileRegistry();

    // Raw capture before merging (query emission order kept in seq).
    struct Capture {
        int start;
        int end;
        CodeEditor::TokenKind kind;
        uint16_t pattern; // query pattern index, for the conflict rule
        uint32_t seq;     // emission order, final tie-break
    };

    // One evaluated predicate step of a pattern, flattened from
    // ts_query_predicates_for_pattern() in the LANGUAGE OBJECT's constructor
    // (the runtime never applies them itself). captureId is the GLOBAL capture
    // id the @name refers to - v0.27.2 keys captures by NAME (symbol table): a
    // name used by several patterns has one id, and the cursor emits exactly
    // that id in match.captures[].index (runtime query.c pushes
    // step->capture_ids verbatim; its own analysis cross-checks predicate
    // ids against step ids in the same namespace). So predicate targets
    // match captureKind_ / cursor indices directly, no remapping.
    // value holds the raw regex text for match (re compiled once per
    // language); value is unused for pass-through kinds.
    enum class PredicateOp { Eq, Match, Pass };
    struct Predicate {
        uint32_t captureId; // global capture id the @name refers to
        PredicateOp op;
        QString value;            // #eq? literal or #match? regex text
        QRegularExpression regex; // compiled for Match, null on compile failure
    };
    // Per-pattern predicate lists, indexed by pattern id; patterns
    // without predicates hold an empty vector.
    using PatternPredicates = std::vector<Predicate>;

    // THE LANGUAGE OBJECT — the compiled, IMMUTABLE half of one (grammar,
    // recipe) pair, DEFINED in the .cpp beside the registry. Its constructor
    // IS the query parse (the owner's law at U2's opening: "парсинг query
    // происходит при инстанцировании объекта класса (в конструкторе), по
    // необходимости, лениво"), and the two ts_query_new calls it pays are ~90%
    // of the old per-document language attach (measured: 53-61 ms for the
    // shipped cpp highlights text + 9-11 ms for its composed fold query,
    // against a 2.5-3.1 ms per-engine residual). Nothing here mutates after
    // construction, which is what makes ONE object legal for every engine of
    // the language: ts_query_cursor_exec borrows the query and keeps its own
    // cursor state. The queries are INTERNED (internQuery), so a recipe write
    // that changes only the role table re-builds the cheap parts and reuses
    // the compiled queries — a color knob never costs a 50-60 ms compile.
    class Language {
    public:
        explicit Language(const LangEntry& recipe); // THE PARSE LIVES HERE
        TSQuery* query() const { return query_; }         // interned, BORROWED
        TSQuery* foldQuery() const { return foldQuery_; } // null: no fold query
        const std::vector<int>& captureKind() const { return captureKind_; }
        const std::vector<PatternPredicates>& predicates() const { return predicates_; }

    private:
        void buildPredicates(); // flattens the compiled query's predicate steps
        const TSLanguage* lang_ = nullptr; // the object names its own grammar;
                                           // the intern KEY lives in the table
        TSQuery* query_ = nullptr;
        TSQuery* foldQuery_ = nullptr;
        std::vector<int> captureKind_; // capture id -> TokenKind int, -1 = skip
        std::vector<PatternPredicates> predicates_; // indexed by pattern id
    };

    void clearState();
    void rebuildLineIndex(); // full scan through pieceAt() chunks
    void updateLineIndex(const qmn::core::TextBuffer::EditEvent& ev);
    TSPoint pointOfUnit(int offset) const; // pre-op frame, via lineStarts_
    void reparseFull();
    bool reparseViewport(); // false => caller falls back to reparseFull()
    int lineForUnit(int offset) const; // index of the line containing offset
    int anchorLineFor(int topLine) const; // nearest col-0 non-blank line at/above
    // Merged-span rebuild. qStart < 0 queries the WHOLE tree; otherwise
    // only captures intersecting [qStart, qEnd) (ts_query_cursor_set_-
    // byte_range, settable after exec - v0.27.2 measured). Each emitted
    // capture must also pass its pattern's predicates (see Predicate).
    void rebuildSpans(int qStart, int qEnd);
    // M13 fold-capture rebuild: same window semantics as rebuildSpans
    // (qStart < 0 = whole tree), no predicates (fold patterns are bare node
    // types). Runs exactly when rebuildSpans runs, so fold cost rides the
    // same at-most-once-per-keypress cadence and the same viewport scoping.
    void rebuildFolds(int qStart, int qEnd);
    // Recompute the union window [vpStart_, vpEnd_) from windows_ (D4):
    // flag-equivalent to the pre-D4 setViewport body over the union.
    void recomputeUnion();
    // Node text as UTF-16 units via the buffer's piece view (the tree and
    // buffer are always current inside rebuildSpans).
    QString nodeText(const TSNode& node) const;

    // Adaptive parse mode (D2 threading sub-decision, bench-decided):
    // no threads for editor v1; instead measure the full incremental
    // parse and, once it busts the latency budget on a big document,
    // switch to viewport-range parsing anchored at the nearest col-0
    // line (restores top-level context for column-based grammars like
    // python). Threading stays deferred: M13 folding turned out NOT to
    // need whole trees on the paint path (fold captures ride the same
    // viewport window as highlight captures; only the explicit
    // collapseAll()/foldLine/M22-hover path pays one whole-tree fold
    // pass — the fold query, plus one full reparse when the PARSE itself
    // was window-clamped, see foldsFull()).
    enum class Mode { Full, Viewport };
    Mode mode_ = Mode::Full; // parse strategy of the NEXT reparse
    Mode spansMode_ = Mode::Full; // query scope that produced spans_
    // The viewport SET (D4): per-surface windows, feed order kept. The
    // UNION [vpStart_, vpEnd_) is recomputed on every set/drop and is
    // what the adaptive policy scopes to (single source: it is always
    // current w.r.t. the set, and buffer text changes move no window).
    struct ViewWindow {
        const void* key;
        int start;
        int end;
    };
    std::vector<ViewWindow> windows_;
    bool viewportSet_ = false; // the set is non-empty (was: one window fed)
    bool windowDirty_ = false; // the UNION moved since the last refresh
    int vpStart_ = 0, vpEnd_ = 0; // current union window (units)
    int covStart_ = 0, covEnd_ = 0; // tree_ covers [covStart_, covEnd_)
    int spanQStart_ = 0, spanQEnd_ = 0; // query window behind spans_
    double lastParseMs_ = 0.0;
    int parseCount_ = 0; // test oracle: reparse passes actually run

    static constexpr double kParseBudgetMs = 8.0; // json 1.1 / js 3.3 vs py 23 @200KB
    static constexpr int kViewportMinUnits = 16 * 1024; // policy only pays off big
    static constexpr int kAnchorScanCap = 2000; // lines searched upward, then anchor=0

    // Zero-copy pull reader (PLAN.md D2 core decision). Kept a static
    // member so it matches the TSInput::read function-pointer signature
    // while still reaching the private buffer_ through the payload
    // (payload is always the HighlightEngine*).
    //
    // The lexer calls with byte-aligned offsets only under
    // TSInputEncodingUTF16LE (it advances in 2-byte units), so byte/2 is
    // a code-unit offset; the returned pointer borrows the piece data,
    // valid until the next mutation - parsing never interleaves with
    // edits (single-threaded GUI discipline).
    static const char* readPiece(void* payload, uint32_t byteIndex,
                                 TSPoint anchor, uint32_t* bytesRead);
    TSInput makeInput() const;

    const qmn::core::TextBuffer* buffer_ = nullptr;
    QString languageId_;
    const TSLanguage* lang_ = nullptr;
    // Registry generation observed at the last setLanguage/reconcile;
    // refreshIfNeeded compares it against the counter in the .cpp
    // (one integer compare on the paint fast path).
    quint64 regGen_ = 0;
    TSParser* parser_ = nullptr;
    TSQueryCursor* cursor_ = nullptr;
    TSTree* tree_ = nullptr;
    // BORROWED from the interned table (U2-1): the engine NEVER deletes these
    // two and NEVER mutates them — ts_query_cursor_exec keeps its state in the
    // cursor, not in the query. Many engines of one language hold the SAME
    // pointers, which is exactly the point of the change.
    TSQuery* query_ = nullptr;
    std::vector<int> captureKind_; // capture id -> TokenKind int, -1 = skip
                                   // (COPIED out of the Language object: the
                                   // copy is per-engine, the compile is not)
    std::vector<PatternPredicates> queryPredicates_; // indexed by pattern id
    // M13 fold query (Phase E2): composed `(node) @fold` patterns, one per
    // node type of the language's fold-node list (see kFold* in the .cpp).
    // Null = no fold query for this language -> the view's indent fallback
    // is the only fold source. foldsWhole_ records whether the last fold
    // pass covered the whole tree (foldsFull) or the spans window.
    TSQuery* foldQuery_ = nullptr;
    TSQueryCursor* foldCursor_ = nullptr;
    std::vector<FoldRange> folds_;
    bool foldsWhole_ = false;
    std::vector<int> lineStarts_;  // ascending; [0] == 0; empty = inactive
    bool dirty_ = true;            // tree_ lags behind buffer_
    bool spansDirty_ = true;
    std::vector<Span> spans_;
};

} // namespace qmn::view
