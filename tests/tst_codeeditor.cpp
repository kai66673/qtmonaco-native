// CodeEditor widget tests: keyboard edits, selection, clipboard, undo,
// multiple carets and syntax highlighting must reach the model. Rendering
// is asserted ONLY through numeric pixel-band scans (the raster engine is
// the only platform here, and no vision is available) - never screenshots.
//
// M4 pixel facts (measured, this environment): offscreen Base palette is
// dark (#323232); green-dominant INK on the fixture line comes ONLY from
// the Comment (#6A9955) and Number (#B5CEA8) colors - Keyword (#569CD6)
// is blue-dominant and the rest neutral.

#include <QtTest>

#include <QAccessible>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QImage>
#include <QInputMethodEvent>
#include <QInputMethodQueryEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPushButton>
#include <QUrl>
#include <QWheelEvent>

#include "view/CodeEditor.hpp"
#include "view/CodeDocument.hpp"
#include "view/CodeEditorOptions.hpp"
#include "view/CodeEditorTheme.hpp"
#include "view/HighlightEngine.hpp"
#include "view/LanguageProperties.hpp"

#include <algorithm> // std::min in the ruler mapping contract
#include <cmath> // std::ceil in the h-scroll exact-offset arithmetic
#include <functional> // std::function for the probe predicates

using qmn::view::CodeEditor;
using qmn::view::CodeEditorOptions;
using qmn::view::HighlightEngine; // M24: the Dark-preset token table tripwire

// Human-readable TextPosition dumps: QCOMPARE failures then show the
// offending {line,col} values instead of <null> (QTest streams elements,
// so QVector<TextPosition> benefits automatically too).
inline QDebug operator<<(QDebug dbg, const qmn::view::TextPosition& p)
{
    return dbg.nospace() << '{' << p.line << ", " << p.col << '}';
}

// GATE 4 car I5 (the git gutter): the same courtesy for the derived mark
// records, so a failed baseChanges() pin prints the whole projected table.
inline QDebug operator<<(QDebug dbg, const qmn::view::CodeEditor::BaseChange& m)
{
    return dbg.nospace() << '{' << m.line << "+" << m.span << " vs base "
                         << m.baseLine << "+" << m.baseSpan << ", kind "
                         << int(m.kind) << '}';
}

// Car I5 probe helpers. The marks paint an EXACT theme-role ink (an opaque
// fillRect, no blending, no pen), so the probes compare EXACT colors instead
// of hue families: the algebra stays exclusive by construction, and the exact
// comparison pins the theme-routing claim from the paint side (the ink the
// pixel shows IS the ink the theme object reports).
struct InkRun {
    int lo = -1;  // first x carrying the ink (-1 = absent)
    int hi = -1;  // last x carrying the ink
    int count = 0;
};

static InkRun inkRunOnRow(const QImage& img, const QColor& c, int y, int x0, int x1)
{
    InkRun r;
    for (int x = qMax(0, x0); x < qMin(img.width(), x1); ++x)
        if (img.pixelColor(x, y) == c) {
            if (r.lo < 0)
                r.lo = x;
            r.hi = x;
            ++r.count;
        }
    return r;
}

static int countExact(const QImage& img, const QColor& c, int x0, int x1, int y0, int y1)
{
    int n = 0;
    for (int y = qMax(0, y0); y < qMin(img.height(), y1); ++y)
        for (int x = qMax(0, x0); x < qMin(img.width(), x1); ++x)
            if (img.pixelColor(x, y) == c)
                ++n;
    return n;
}

// Car I5's geometry pin: a snapshot of every number a base is NOT allowed to
// move, compared field by field so a failure names the field (the frozen-
// surface law: the stripe is painted INSIDE the existing frame).
struct GutterFrame {
    int gutter, contentLeft, foldLeft, foldWidth, x0, x3, hitLine, hitCol;
};

static void pinFramesEqual(const GutterFrame& moved, const GutterFrame& settled)
{
    QCOMPARE(moved.gutter, settled.gutter);
    QCOMPARE(moved.contentLeft, settled.contentLeft);
    QCOMPARE(moved.foldLeft, settled.foldLeft);
    QCOMPARE(moved.foldWidth, settled.foldWidth);
    QCOMPARE(moved.x0, settled.x0);
    QCOMPARE(moved.x3, settled.x3);
    QCOMPARE(moved.hitLine, settled.hitLine);
    QCOMPARE(moved.hitCol, settled.hitCol);
}

class TestCodeEditor : public QObject {
    Q_OBJECT
private slots:
    void init()
    {
        editor = new CodeEditor();
        editor->resize(600, 400);
        if (QClipboard* cb = QApplication::clipboard()) {
            cb->clear(QClipboard::Clipboard);
            cb->clear(QClipboard::Selection); // keep primary state isolated too
        }
    }
    void cleanup()
    {
        delete editor;
    }

    void typeAtStart();
    void typeAtEndViaEnd();
    void enterThenBackspaceMergeLines();
    void deleteForwardMergesLines();
    void arrowNavigationClamps();
    void mousePlacesCaret();
    void cellWidthMatchesGlyphEngineAdvance();
    void caretXFollowsClusterAdvances();
    void caretXPinnedAcrossUnrelatedEdits();
    void mouseClickSnapsToClusterEdges();
    void caretPixelTracksLayoutNotGrid();
    // GATE 6 W1 — cell widths: a CLUSTER owns cells (EAW W/F and wide emoji
    // = 2, combining/format = 0, ambiguous = 1; owner answer 2027-01-01).
    void w1WideClusterOwnsTwoCells();
    void w1CombiningMarkOwnsNoCell();
    void w1WideEmojiAtomPaintsAndCountsAsOne();
    void w1TabStopsAmbiguousAndNarrowRangesRideTheGrid();
    void w1CjkParagraphWrapsPerCluster();
    void emptyLineGeometry();
    void textGlyphsShareCaretBands();

    void shiftSelectsToLineEnd();
    void typingReplacesSelection();
    void enterReplacesSelection();
    void backspaceDeletesSelectionOnly();
    void deleteRemovesSelectionOnly();
    void shiftHomeAndDownSelectAcrossLines();
    void shiftClickExtendsSelection();
    void mouseDragSelects();
    void mouseDragSelectsBackwards();
    void selectAllThenTypeReplacesAll();
    void escapeClearsSelection();
    void programmaticSetSelectionDoorReveals(); // GATE 4 I1 (LEDGER widening)
    void graphemeSafeBackspaceAndDelete();

    void graphemeArrowKeysMoveOneCluster();
    void graphemeBackspaceCombiningMarks();
    void graphemeDeleteMovesWholeFamilyAndFlag();
    void caretInsideClusterSnapsWithoutOrphans();
    void wordNavigationRightSteps();
    void wordNavigationLeftSteps();
    void wordNavigationCrossesLines();
    void ctrlDeleteWordRight();
    void ctrlDeleteNeverSplitsClusters();

    void imeCommitInsertsText();
    void imePreeditStaysOutOfBufferUntilCommit();
    void imeQueriesTrackCaretAndPreedit();

    void copyThenPasteRoundTrip();
    void copyWithoutSelectionGrabsWholeLine();
    void copyLastLineHasNoTrailingNewline();
    void cutSelectionRemovesIt();
    void cutWithoutSelectionRemovesWholeLine();
    void cutLastLineTakesPreviousNewline();
    void cutSoleLineEmptiesDocument();
    void pasteReplacesSelection();
    void pasteNormalizesCRLF();
    void emptyClipboardPasteIsNoOp();
    void pasteKeepsSurrogatePairIntact();
    void clipboardAlternateKeyChains();
    void ctrlAltCopyDoesNotFireClipboard();
    void primarySelectionMirrorsAndClears();
    void middleClickPastesPrimarySelection();
    void middleClickFallsBackToClipboard();

    void undoTypingBurstIsOneStep();
    void undoEnterBreaksTypingChain();
    void undoCaretMoveBreaksChain();
    void undoOverSelectionTypingRestoresTextAndSelection();
    void undoPasteIsOneStep();
    void undoCutRestoresCutLine();
    void undoBackspaceChainIsOneChunk();
    void redoViaCtrlShiftZAndCtrlY();
    void newEditTruncatesRedoBranch();
    void setPlainTextClearsUndoHistory();
    void undoOnEmptyHistoryIsNoOp();

    // Indentation + auto-indent (M14).
    void tabInsertsSpacesToNextStop();
    void tabRespectsCustomStopAndSelectionReplace();
    void blockIndentAndOutdentAcrossSelectionLines();
    void multiCaretTabIndentsEachLineOneUndoStep();
    void shiftTabNoOpAtColZeroRecordsNothing();
    void enterAutoIndentCopiesIndentAndAddsLevel();
    void enterSplitsEmptyPair();
    void autoIndentDisableFlag();
    void enterIsItsOwnUndoStepWithAutoIndent();
    void tabChangesFocusIgnoresKey();

    // Caret/mouse gestures (M15): smart Home, multi-click, word drag, Ctrl+D.
    void smartHomeTogglesIndentThenColZero();
    void doubleClickSelectsWordRun();
    void multiClickLinesSelectWholeLinesAndGrow();
    void wordDragExtendsByWholeWords();
    void ctrlDSelectsWordThenNextOccurrences();
    void ctrlDEdgeCases();

    // Context menu + text DnD (M16).
    void contextMenuPlacementKeepsOrMovesCaret();
    void contextMenuChromeGuardsSkipMenu();
    void contextMenuActionsMirrorChords();
    void pressInsideSelectionHoldsForDrag();
    void dragGestureOffscreenIsPayloadSafe();
    void dropTextInsertsAtDropPoint();
    void dropMoveMarkerMovesSelection();
    void dropIgnoresForeignAndCopyVariants();
    void dragMoveAutoscrolls();
    void dropCaretTracksDragTarget();
    void shiftAtDropCopiesInsteadOfMoves();

    // Code font + zoom (M17).
    void setCodeFontRebuildsMetricsAndGeometry();
    void zoomFactorClampsAndSyncsWidgetFont();
    void zoomChordsZoomAndReset();
    void ctrlWheelZoomsAndPlainWheelScrolls();
    void zoomScalesChromeAndHitTesting();
    void externalSetFontRebasesBaseAndZoom();

    // Auto-close pairs + long-line ruler + current-line mode (M18).
    void autoClosePairInsertsSkipsAndDeletesBoth();
    void autoCloseWrapsSelection();
    void autoCloseQuotesRespectWordBoundary();
    void autoCloseSkipStaysTextualAndClosersPlain();
    void autoCloseFansOutMixedSlotsAsOneUndoStep();
    void longLineRulerMapsToColumnAndRidesHScroll();
    void currentLineModeWashFrameAndDelegates();

    // Indent guides (M21).
    void indentGuidesKnobOnOptions();
    void indentGuidesPaintBandsAndHScroll();

    // Settings object (M19).
    void optionsMirrorsKnobsAndNotifies();
    void fontZoomKnobsOnOptions();           // M20: the M17 knobs join the bus
    void foreignFontRebaseRidesOptionsBus(); // M20: the changeEvent door emits
    void autoCloseToggleOnOptions();
    void readOnlyBlocksUserEdits();

    // Accessibility bridge (M11).
    void accessibleInterfaceMirrorsRoleStateAndText();
    void accessibleTextOffsetsMapDocumentAndDriveCaret();
    void accessibleEditDoorsKeepTheUndoMirrorAligned();
    void accessibleBoundariesFollowTheLineModel();
    void accessibleCharRectAndPointHitRoundTrip();

    // Phase F parity doors (the qtmonaco insert_text/delete_line/set_cursor
    // backing) + the textChanged ping the Python shim mirrors.
    void parityInsertAndDeleteLineDoors();
    void parityDoorsAndEveryMutationPingTextChanged();
    void revealAtScrollsPerModeAndUnfoldsFolds();

    // The M8 machine-5 batch edit door (the door every server-primed edit
    // rides): bottom-up walk, ONE undo group, total clamping, overlap
    // refusal, and the readOnly silence.
    void applyTextEditsDoorWalksBottomUpInOneUndoGroup();
    void applyTextEditsDoorClampsAndRefusesOverlapsAndLocks();

    // Multiple carets (Phase D1).
    void altClickAddsCaretsInDocOrder();
    void altClickInsideSelectionFollowsRules();
    void altDragSelectsExtraAndPrimary();
    void plainClickAndEscapeCollapseCarets();
    void programmaticPathsCollapseCarets();
    void navigationFoldDuplicatesAndKeepSelections();
    void typingFansOutToOneEditPerCaret();
    void typingOverSelectionsFansOut();
    void enterFansOutAsOneUndoStep();
    void backspaceAndDeleteFansOut();
    void backspaceOnExtraAtDocStartIsSkipped();
    void overlappingEditsKeepRightDropLeft();
    void ctrlDeleteWordFansOut();
    void caretKeysAndShiftNavFanOut();
    void copyWithCaretsJoinsLines();
    void cutSelectionsAtCaretsDeletesAll();
    void cutLinesAtCaretsJoinsClipboard();
    void pasteFansOutToAllCarets();
    void undoRestoresAllCaretsOneStepPerPress();

    // Syntax highlighting (M4, Phase D2).
    void setLanguageUnknownFallsBackToPlain();
    void availableLanguagesShipsPinnedGrammars();
    void grammarRegistryRegistersUpsertsRolesAndUnplugs();
    void languageObjectIsLazySharedAndAColorKnobCompilesNothing();
    void pythonSpansMapToModelOffsets();
    void jsonSpansMapToModelOffsets();
    void javascriptSpansMapToModelOffsets();
    void cSpansMapToModelOffsets();
    void cppSpansMapToModelOffsets();
    void cAndCppGrammarFoldsResolve();
    void jsonKeyQueryPatternWinsOverPlainString();
    void queryPredicatesFilterRefinedRoles();
    void spansClipToRequestedWindow();
    void stringSpanCoversSurrogatePairWhole();
    void typedQuotesCloseStringIncrementally();
    void coloredPaintChangesCommentInk();
    void coloredPaintKeepsGlyphGeometry();
    void largeDocViewportPolicyKeepsSpansExact();

    // Decorations + gutter (M5, Phase D3).
    void gutterDefaultAndOffCollapsesGeometry();
    void gutterWidthGrowsAtLineCountCrossover();
    void gutterLineNumbersModeMath();
    void decorationsRoundTripUpdateRemove();
    void diagnosticBucketsReplaceOnlyTheirOwn();
    void diagnosticsAtLineRanksSourceFirstThenSeverity();
    void gutterColumnsLayoutIsVariantY();
    void gutterMarksTooltipAggregatesTheLinesMarks();
    void gutterShiftsTextGeometryAndHitTest();
    void diagnosticUnderlinePaintsSeverityInk();

    // GATE 4 car I5: base-vs-buffer change marks (the git gutter). The marks
    // are DERIVED state (no setter takes a stripe), so the pins are the record
    // arithmetic, the refusal faces, the two named caps, the paint as NUMBERS
    // (exact theme-role pixels — no vision here), and the law that a base moves
    // no geometry. PLAN's I5 opening record is the contract.
    void baseMarksProjectHunksWithTheirKinds();
    void baseMarksFollowTheBuffersOwnLineLaw();
    void baseMarksNeverMoveGutterOrTextGeometry();
    void baseMarksFaceTheTwoCapsAndTheManualDoor();
    void baseMarksFollowTypingAndNeverAskForASave();
    void diffModeSuppressesBaseMarksAndClearingRestoresThem();
    void baseStripePaintsInItsOwnLeftColumn();
    void baseStripeHidesWithFoldsAndGrowsWithWrapRuns();
    void eofDeleteMarkHangsAtTheLastLinesBottomEdge();
    void overviewRulerBaseBandPaintProbe();
    void themeRoleOverrideMovesTheBaseMarkInk();
    void eachViewOfOneDocumentCarriesItsOwnBaseMarks();

    // GATE 5 car U0: the inlay DISPLAY mode (the 15th options knob) + the
    // anchor paint policy + the counted-and-shown doors. The contract is the
    // CodeEditor.hpp blocks (mode enum + the two count doors) + PLAN's U0
    // opening record. Every leg is state/numbers — no vision, and the fed
    // list's byte-equality is the single-writer law's pin.
    void inlayModeKnobRoundTripsAndSignalsQuietly();
    void inlayAnchorPolicyHidesTextOverlapsAndCountsThem();
    void inlayCountsAnswerWholeFeedOnTwoViewsAlike();
    void inlayFoldedAwayHintsCountHiddenAndReturnOnUnfold();
    void inlayModeOffHidesAllAndNeverRewritesTheFeed();
    void inlayWhileCtrlArmsWithOwnCtrlCounterFaces();
    void inlayTabRunAnchorsCountConservativelyNeverOverlay();
    void inlayPolicyPaintInkProbeHidesTheRefusedAnchor();

    // Find & replace (M6, Phase D4). DoD: match ranges as model ranges
    // (numeric assertions incl. surrogate safety); replace-all is ONE
    // undoable D1 action with a confirm step; match highlights ride the
    // decoration-style paint pass (viewport-only scans).
    void findLiteralRangesCaseFlagAndEscapedMeta();
    void findWholeWordFlag();
    void findRegexFlagInvalidPatternAndPerLineEngine();
    void findMatchesSnapOverSurrogatePairs();
    void findNextPreviousCycleWrapAndCurrentMatch();
    void replaceNextOwnUndoStepAndCaretLanding();
    void replaceAllIsOneUndoableAction();
    void findSetRefreshesLiveThroughTyping();
    void findBarOpenClosePersistsAndDrivesEngine();
    void replaceAllConfirmStepIsButtonOnly();
    void findBarStaysTopRightOnResize();
    void paintMatchQuadsNumericProbe();
    void paintZeroWidthMatchPhantomCell();

    // M8 machine 6: hover + completion popups (doors/semantics: the public
    // API comments on CodeEditor.hpp). Numeric-anchor assertions ride the
    // SAME geometry doors the a11y rect test uses (xForCol,
    // visibleIndexOfModelLine, padding, lineHeight): no new primitives.
    void popupDoorsShowHideReplaceEmptyAndFocusSafe();
    void popupsAutoHideOnKeyMouseAndFocus();
    void completionAcceptRoutesKeysClicksAndEscape();
    void completionAcceptAnchorsStableAndChromeDismiss();
    void mouseHoverDwellReportsPointerAndStaysGated();
    void popupAnchorsTrackCaretFreezeScrollResizeAndFlip();

    // Overview ruler (M7, Phase E1). DoD: ruler geometry state tests
    // (numeric mapping contract), the click/drag scroll gesture (state
    // assertions), and O(strip) marker paint proven by pixel probes
    // bounded to the ruler's x window (no off-screen document cost).
    void overviewRulerGeometryAndMapping();
    void overviewRulerScrollGesture();
    void overviewRulerMarkerPaintProbe();

    // Horizontal scroll (M9, Phase E1). DoD: numeric viewport assertions —
    // the ambient extent/clamp contract, caret scroll-into-view on long
    // lines, wheel/click mapping through the offset, the
    // set_scroll_beyond_last_line_enabled parity flag (ruler total rides
    // it), and a pixel-band probe proving painted ink lands at the shifted
    // widget x (windowed paint, no off-screen glyph cost).
    void horizontalScrollExtentAndClamps();
    void caretKeptVisibleHorizontallyOnLongLines();
    void shiftWheelAndClickMapThroughOffset();
    void scrollBeyondLastLineFlagAndRulerTotal();
    void paintClusterWindowXOffsetProbe();

    // Code folding (M13, Phase E2). DoD: visible-line counts after a fold,
    // map lookups across fold boundaries, the caret jumping over a fold,
    // unfolded content unchanged after expandAll, the ruler reflecting the
    // fold, and fold chrome (gutter triangles, keyboard chords, edit
    // bookkeeping) — all through state/numeric assertions plus one
    // triangle-shape pixel probe (no vision).
    void foldMapBasicsIndentMode();
    void caretJumpsOverFold();
    void keyboardFoldUnfoldChords();
    void revealOnProgrammaticMove();
    void mouseClickFoldZoneToggles();
    void foldTriangleInkProbe();
    void rulerReflectsFoldRanges();
    void foldEditBookkeepingAndReset();
    void grammarFoldsFollowBracketsNotIndent();
    void pythonGrammarFoldsAndCollapseAll();
    void foldEndEscapesViewportParseClamp();
    void jsonFoldHidesClosingBrace();
    void foldZoneGutterConstant();
    void foldAutoExpandOnSourceDeath();
    void foldlessEditKeepsPaintSlotCache();
    // M8b car C (C1): the fold PROVIDER seam — server folds replace the
    // grammar/indent source while installed (the one-provider knot).
    void serverFoldRangesDriveTheFoldStore();
    void serverFoldRangesSilenceGrammarFolds();
    void providerSwitchResetsCollapsedFolds();
    void serverFoldRangesStayVerbatimAcrossEdits();
    void documentReplaceClearsFoldOverride();
    // M22 fold-gutter hover region + innermost-fold click.
    void foldHoverRegionPaintsAndClears();
    void foldHoverTrackingGatedByFoldStrip();
    void foldClickResolvesInnermostFold();
    void foldHoverGrammarInnermostClick();

    // M23 language-scoped properties (first = tabStopWidth override).
    void languagePropertiesTriStateAndSharedRegistry();
    void languageTabStopOverrideFansOut();
    void languageTabStopOverrideGuideStopsPaint();
    void languageTabStopFollowsLanguageSwitch();
    void languageTabStopRidesAboveTemplateAndSettings();

    // ---- M24 themes (the last Gate 1.5 car) ----
    void themeObjectTriStateSignalsAndKindTracker();
    void themePresetSwapsGroundAndDarkTableMatchesEngine();
    void themeRoleSwapFlipsBaseAndTextInk();
    void themeTokenOverrideFlipsCommentInkAndRestores();
    void themeSeverityOverrideMovesDiagnosticInk();
    void themeChromeRoleOverridesFlipFoldBreakpointFindProbes();

    // ---- M25 CodeDocument (Gate 2, car 1 first machine): the editor-owned
    // model object — ownership/attach, uri + modified doors, and the
    // editApplied pre-op-frame delta stream the LSP syncer and diff car
    // will ride. An argument-less editor owns its own document; SHARING
    // one document across views is the car D attach ctor (see below).
    void documentOwnedAndMirrorsThroughEditorDoors();
    void documentEditDeltasReplayToExactText();
    void documentSignalsOrderBeforeEditorTextChanged();
    void documentModifiedLifecycleIsMarkSavedBounded();
    void documentUriDoorsAndPerEditorIsolation();

    // ---- car D machine D2: the multi-observer core. The attach ctor (the
    // car's one public widening), the document's mux slot riding the LAST
    // core-observer slot (the v1.11 bus order survives at ANY view count,
    // one trio on the wire per mutation), the replace bracket (setText's
    // whole-doc trio fires exactly once, AFTER every replace hook ran),
    // and view-death detach leaving the mux order intact.
    void attachSecondViewSharesDocumentTextAndPingFanout();
    void attachedViewsBusIsTrioThenTailsInAttachOrder();
    void replaceBracketFiresTrioOnceAfterTheHooks();
    void viewDeathDetachesAndTheMuxKeepsItsPlace();
    void standaloneDocumentAttachesViewsAndOutlivesThem();
    // car D machine D3 (origin tags + foreign reconciliation)
    void foreignEditMapsBystanderCaretAndSelection();
    void foreignLineDeleteLiftsBystanderCaretAbove();
    void foreignLineDeleteClampsBystanderSelection();
    void foreignUndoRestoresMappedCaretInBothViews();
    void bystanderUndoesGroupsItNeverTyped();
    void bystanderRedoAfterForeignUndoRestoresFrame();
    void foreignReplaceClearsBystanderMarksAndCaret();
    void lateAttachAlignsMarksAtAttachTime();
    void foreignEditClosesBystanderPopups();
    void foreignEditSilentToMotionSignalsLoudToA11y();
    // car D machine D4 (one HighlightEngine per document): the shared
    // parse is ONE engine on the DOCUMENT — the parse-count oracle, the
    // language last-writer-wins door, the viewport SET union, and the
    // registry reconcile reaching the one shared engine.
    void sharedParseOneReparseForTwoViews();
    void sharedLanguageLastWriterWinsAndPropsStayPerView();
    void viewportUnionCoversBothViewsAndShrinksOnDetach();
    void registryRemapReachesSharedParseOnce();

    // ---- M25 soft wrap (Gate 2): the pure slot-map layer, BEFORE the paint/
    // hit/caret segment wiring. The DoD's numeric tripwires: the row doors'
    // unit change (lines -> visual slots), the slot-sum identity + round-trip
    // inverse, fold x wrap on the one shared table, unbreakable-token overflow
    // (PLAN's never-char-break rule), caret-row scroll math, and the stale-
    // plan seams (edit anchor, resize width watcher).
    void softWrapKnobIsOptionsOwnedAndDegradesHScroll();
    void softWrapOffRowMapStaysTheV1FoldMap();
    void softWrapRowsFillTheTextWindowExactly();
    void softWrapUnbreakableTokenOverflowsItsRow();
    void softWrapSlotSumIdentityAndRoundTrip();
    void softWrapFoldHidesWholeWrappedLines();
    void softWrapCaretRowDrivesScrollMath();
    void softWrapEditsAndResizeDropStalePlans();
    // M25 machine 2 (the segment-aware paint/hit/caret wiring): the row is
    // the unit of ink AND of interaction — clicks resolve to the clicked
    // row's col window, Up/Down step one visual row with column proximity,
    // a caret on a continuation row scrolls that row (not its model line),
    // and the fold skip steps whole wrapped blocks as one slot run.
    void softWrapHitTestMapsClicksToRowSegments();
    void softWrapUpDownStepsVisualRowsAndColumns();
    void softWrapContinuationRowScrollsIntoView();
    void softWrapFoldedRowsSkipWholeWrappedBlocks();
    // M25 DoD perf gate: the resize storm on a doc far taller than the
    // viewport must stay inside the lazy-coverage contract (PLAN's budget +
    // escalation), never re-measure the document per paint.
    void softWrapResizeStormStaysInsideTheEscalationBudget();
    // M10 diff view (car 2 machine 2): the mode's doors and the ONE
    // alignment-row axis through the public visible* doors — doors speak
    // MODIFIED lines, blank cells resolve to the nearest visible modified
    // line (nearest-below first), folds zero the rows of their hidden
    // modified lines, diff makes soft wrap inert (and the wrap map survives
    // the mode), the 120 ms debounce contract (a burst = one recompute,
    // caret-anchored table swap, BOTH sides' edits feed the seam), the
    // pointer door's rejection rules + non-owning original hookup, and the
    // strict-edge no-wrap-around hunk navigation.
    void diffDoorsEnterStringFeedAndRestoreV1Map();
    void diffRowAxisDoorsSpeakModifiedLines();
    void diffBlankSlotsResolveToNearestModifiedLine();
    void diffUpDownStepsOverBlankRows();
    void diffRejectsAttachedOriginalAndForeignModified();
    void diffPointerDoorOriginalIsNonOwning();
    void diffFoldZeroesRowsOfHiddenModifiedLines();
    void diffModeKeepsSoftWrapInertAndRestoresWrapMap();
    void diffEditBurstRecomputesOnceAndKeepsCaretSlot();
    void diffOriginalEditsAlsoTriggerRecompute();
    void diffNavigationStrictEdgeNoWrap();
    void diffNavChordsWalkHunksInDiffAndNoOpInPlainMode();
    void diffChromeGeometryAndGutterOffStaysV1();
    void diffFoldZoneShiftAndChromeClickRouting();
    void diffOriginalColumnGestures();
    void diffOriginalSelectionReadOnlyAndDropped();
    void diffOriginalCopyCutClipboardRouting();
    void diffChromePaintPixels();
    void diffOriginalChromeSyntaxHighlight();
    void diffInlineWordWashPixels();
    void diffInlineWashSkipsPureInsertDeleteRows();
    void diffInlinePassCapsLeaveLowerRowsBareBand();
    // B3 (car B): the wrap knob is LIVE inside diff mode — the weighted
    // row axis, both sides' fragment clicks, the fragment-cut inline wash
    // and the row-spanning selection frame.
    void diffWrapKnobInsideDiffWeightsTheRowAxis();
    void diffWrapOriginalFragmentClicksSelectTheirFragments();
    void diffWrapModifiedFragmentClicksAndOverTailSlots();
    void diffWrapInlineWashCutAtTheFragmentBreak();
    void diffWrapOrigSelectionFrameSpansTheRowNotTheSlot();
    void standaloneCodeDocumentSignalsFire();

    // M8 machine 7 (the qtmonaco parity wrap on the view).
    void contextMenuCustomActionsAppendAndTriggerById();
    void storedWorkspaceConfigurationStaysOpaqueAndSignalsOnce();

private:
    CodeEditor* editor = nullptr;
};

void TestCodeEditor::typeAtStart()
{
    editor->setPlainText(QStringLiteral("ab"));
    QTest::keyClicks(editor, "cd");
    QCOMPARE(editor->toPlainText(), QStringLiteral("cdab"));
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 2);
}

void TestCodeEditor::typeAtEndViaEnd()
{
    editor->setPlainText(QStringLiteral("ab"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClicks(editor, "cd");
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcd"));
    QCOMPARE(editor->position().col, 4);
}

void TestCodeEditor::enterThenBackspaceMergeLines()
{
    editor->setPlainText(QStringLiteral("ab"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return);
    QTest::keyClicks(editor, "c");
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\nc"));
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->position().col, 1);

    QTest::keyClick(editor, Qt::Key_Backspace); // deletes 'c'
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\n"));
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->position().col, 0);

    QTest::keyClick(editor, Qt::Key_Backspace); // joins lines
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 2);
    QCOMPARE(editor->lineCount(), 1);
}

void TestCodeEditor::deleteForwardMergesLines()
{
    editor->setPlainText(QStringLiteral("ab\ncde"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Delete);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcde"));
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 2);
}

void TestCodeEditor::arrowNavigationClamps()
{
    editor->setPlainText(QStringLiteral("ab\ncde"));
    editor->setPosition({0, 2});

    QTest::keyClick(editor, Qt::Key_Right); // past EOL wraps to next line
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->position().col, 0);

    QTest::keyClick(editor, Qt::Key_Right);
    QCOMPARE(editor->position().col, 1);

    QTest::keyClick(editor, Qt::Key_Up); // col clamped to shorter line
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 1);

    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position().col, 0);
    QTest::keyClick(editor, Qt::Key_End);
    QCOMPARE(editor->position().col, 2);

    QTest::keyClick(editor, Qt::Key_Left); // before line start wraps up
    QTest::keyClick(editor, Qt::Key_Left);
    QTest::keyClick(editor, Qt::Key_Left);
    QTest::keyClick(editor, Qt::Key_Left);
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 0);
    QTest::keyClick(editor, Qt::Key_Left); // stays at 0,0
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 0);
}

void TestCodeEditor::mousePlacesCaret()
{
    editor->setPlainText(QStringLiteral("abcdef\nxyz"));
    const int pad = editor->padding();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();

    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      QPoint(editor->contentLeft() + int(3 * cw + cw / 2), pad + lh / 2));
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 3);

    // far below the last line clamps to the last line
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, QPoint(pad, pad + 100 * lh));
    QCOMPARE(editor->position().line, 1);
    // far right clamps to line length
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      QPoint(editor->contentLeft() + int(90 * cw), pad + lh / 2));
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 6);
}

void TestCodeEditor::cellWidthMatchesGlyphEngineAdvance()
{
    // Regression guard for caret drift: the model-side cell width must match
    // the cumulative advance the glyph engine uses, within half a pixel over
    // a full 120-column line.
    const int cols = 120;
    QFontMetricsF fm(editor->font());
    const double engineAdvance = fm.horizontalAdvance(QString(cols, QLatin1Char('0')));
    const double modelAdvance = cols * editor->cellWidth();
    QVERIFY2(qAbs(engineAdvance - modelAdvance) < 0.5,
             qPrintable(QStringLiteral("engine=%1 model=%2")
                            .arg(engineAdvance)
                            .arg(modelAdvance)));
}

void TestCodeEditor::caretXFollowsClusterAdvances()
{
    // THE GATE 6 W1 FLIP PAIR (this slot + mouseClickSnapsToClusterEdges):
    // the M2-era reading of these pins was "xForCol follows the glyph
    // ENGINE's cluster advances" (family = 14.875px on the shipped font,
    // never the 8 cells the naive grid claimed). W1-A (owner, 2027-01-01)
    // replaces the truth source: a CLUSTER OWNS CELLS (emoji = 2 cells),
    // and the ink may differ from the cell — the honest ~3px gap is the
    // accepted cost, the overlap it removes is the win. The ASCII identity
    // half of the pin rides UNCHANGED.
    const QString family = QString::fromUtf8("\U0001F468\u200D\U0001F469\u200D\U0001F467");
    editor->setPlainText(QStringLiteral("x") + family + QStringLiteral("y")
                         + QStringLiteral("\n0123456789"));
    const double cw = editor->cellWidth();
    const int pad = editor->padding();
    QFontMetricsF fm(editor->font());

    // ASCII line: identical to the grid model down to the last epsilon
    // (contentLeft: M5 puts the gutter left of the text area).
    for (int c = 0; c <= 10; ++c)
        QVERIFY2(qAbs(editor->xForCol(1, c) - (editor->contentLeft() + c * cw)) < 1e-9,
                 qPrintable(QStringLiteral("col %1: %2 vs %3")
                                .arg(c).arg(editor->xForCol(1, c)).arg(editor->contentLeft() + c * cw)));

    // The family spans units 1..9 and owns EXACTLY 2 cells (the owner's
    // emoji answer), not the engine's 1.65-cell advance and not 8.
    const double famStart = editor->xForCol(0, 1);
    const double famEnd = editor->xForCol(0, 9);
    const double engineFamily = fm.horizontalAdvance(family);
    QVERIFY2(qAbs((famEnd - famStart) - 2.0 * cw) < 1e-9,
             qPrintable(QStringLiteral("cluster span=%1 want 2 cells=%2")
                            .arg(famEnd - famStart).arg(2.0 * cw)));
    QVERIFY2(engineFamily < 2.0 * cw && engineFamily > 1.0 * cw,
             qPrintable(QStringLiteral("shipped-font ink=%1 must sit INSIDE "
                                       "the 2-cell band (gap is the truth)")
                            .arg(engineFamily)));

    // Mid-cluster caret columns all report the cluster's LEFT edge (the
    // grid snaps mid-atom cols to the atom's leading cell, the same
    // Leading-edge contract the engine out-param always reported).
    for (int c = 2; c <= 8; ++c)
        QVERIFY2(qAbs(editor->xForCol(0, c) - famStart) < 1e-9,
                 qPrintable(QStringLiteral("mid-cluster col %1 drifted").arg(c)));

    // 'y' after the family: one real cell further, not nine grid cells.
    QVERIFY(qAbs(editor->xForCol(0, 10) - (famEnd + cw)) < 1e-9);
    // xForCol clamps past the line end (phantom cells are paint-only).
    QCOMPARE(editor->xForCol(0, 99), editor->xForCol(0, 10));
}

void TestCodeEditor::caretXPinnedAcrossUnrelatedEdits()
{
    // The layout cache keys on (line, text): an edit elsewhere must not
    // re-shape the geometry of untouched lines, and an edit on the line
    // itself must shift only what precedes it.
    const QString family = QString::fromUtf8("\U0001F468\u200D\U0001F469\u200D\U0001F467");
    editor->setPlainText(QStringLiteral("x") + family + QStringLiteral("y")
                         + QStringLiteral("\nsecond"));
    const double famEnd = editor->xForCol(0, 9);
    const double eol = editor->xForCol(0, 10);

    editor->setPosition({1, 0});
    QTest::keyClick(editor, Qt::Key_Q); // insert on the OTHER line
    QCOMPARE(editor->xForCol(0, 9), famEnd); // bit-identical: same text, no reflow
    QCOMPARE(editor->xForCol(0, 10), eol);

    const double cw = editor->cellWidth();
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_A); // 'A' enters the emoji line's front
    // Everything after the insert slides right by exactly one real cell.
    QVERIFY(qAbs(editor->xForCol(0, 10) - famEnd - cw) < 1e-9);
    QVERIFY(qAbs(editor->xForCol(0, 11) - eol - cw) < 1e-9);
}

void TestCodeEditor::mouseClickSnapsToClusterEdges()
{
    // Hit-testing keeps nearest-edge semantics with ties-to-left. W1 (the
    // flip half of the pair above): a wide cluster now OWNS its 2 cells, so
    // a click in the cluster's SECOND cell lands AFTER the cluster — the
    // "one pixel short of the end floors to the start" face was the engine
    // advance ending mid-cell; on the grid the cluster ends at its cells,
    // and there is no caret inside a cluster.
    const QString family = QString::fromUtf8("\U0001F468\u200D\U0001F469\u200D\U0001F467");
    editor->setPlainText(QStringLiteral("x") + family + QStringLiteral("y"));
    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    const double cw = editor->cellWidth();
    const double famStart = editor->xForCol(0, 1);
    const double famEnd = editor->xForCol(0, 9);
    const int y = pad + lh / 2;

    auto clickAt = [&](double x) {
        QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, QPoint(qRound(x), y));
        return editor->position();
    };

    // First CELL of the family band -> the cluster's LEFT edge (nearest
    // boundary, the v1 floor face kept on the grid). The exact band middle
    // would be a quantized pixel ON the boundary between the cluster's two
    // cells — not a stable click point at fractional cell widths.
    QCOMPARE(clickAt(famStart + cw / 2.0).col, 1);
    // The cluster's second cell is nearer its RIGHT edge: col 9 (W1 flip —
    // the M2 pin read col 1 here, because the engine advance ended mid-cell).
    QCOMPARE(clickAt(famEnd - 1.0).col, 9);
    // ...one pixel past the cluster is the next position, too.
    QCOMPARE(clickAt(famEnd + 1.0).col, 9);
    // 'y' occupies one real cell after the cluster; its middle is col 9.
    QCOMPARE(clickAt(famEnd + cw / 2.0).col, 9);
    // Way past the line end clamps to EOL (col 10), as the grid model did.
    QCOMPARE(clickAt(famEnd + 500.0 * cw).col, 10);
    QCOMPARE(clickAt(-100.0).col, 0);

    // And the caret placed at the cluster start by a click then Right moves
    // ONE WHOLE cluster over (view-level cluster safety, M2 rule, unchanged
    // by W1 — motion rides the finder, not the cells):
    QCOMPARE(clickAt(famStart + cw / 2.0).col, 1);
    QTest::keyClick(editor, Qt::Key_Right); // one whole cluster over the family
    QCOMPARE(editor->position().col, 9);
}

void TestCodeEditor::caretPixelTracksLayoutNotGrid()
{
    // Numeric pixel assertion (no vision): render the widget, scan for the
    // solid caret fill, and require it at the layout position - not the old
    // col*cellWidth grid position, which sat ~50px away on this very line.
    const QString family = QString::fromUtf8("\U0001F468\u200D\U0001F469\u200D\U0001F467");
    editor->setPlainText(QStringLiteral("x") + family + QStringLiteral("y"));
    editor->setPosition({0, 10}); // EOL: no glyph overlaps the caret block
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const double gridX = editor->contentLeft() + 10 * editor->cellWidth(); // the BUGGY position
    const int layoutX = qRound(editor->xForCol(0, 10)); // what we draw with

    QImage img = editor->grab().toImage();
    const QColor textCol = editor->palette().color(QPalette::Text);
    QVector<int> solidCols;
    for (int x = 0; x < img.width(); ++x) {
        // Longest vertical run of exact Text color in the first line's band.
        // The caret is a 2px wide, line-height-tall solid fill; glyph
        // columns antialias and never reach the full line height.
        int run = 0, best = 0;
        for (int y = qMax(0, pad - 2); y <= pad + lh + 2; ++y) {
            if (img.pixelColor(x, y) == textCol) {
                ++run;
                best = qMax(best, run);
            } else {
                run = 0;
            }
        }
        if (best >= lh - 1)
            solidCols.append(x);
    }
    QVERIFY2(!solidCols.isEmpty(), "no solid caret column found in render");
    // The caret is 2px wide, so solid columns come as a single tight group
    // (glyph strokes below the line-height threshold stay excluded).
    for (int x : solidCols)
        QVERIFY2(qAbs(x - layoutX) <= 3,
                 qPrintable(QStringLiteral("solid column %1 far from layout caret x=%2")
                                .arg(x).arg(layoutX)));
    // Anti-drift tripwire: the old grid would have put the caret far right
    // (emoji advance << 8 code-unit cells); the render must NOT be there.
    QVERIFY(qAbs(layoutX - qRound(gridX)) > 20);
}

void TestCodeEditor::w1WideClusterOwnsTwoCells()
{
    // GATE 6 W1 (owner-frozen 2027-01-01): a WIDE cluster (EAW W/F) owns 2
    // CELLS, and the cell axis — not the engine advance — is the geometry
    // truth for caret/clicks/wrap/anchors. '漢' is ONE unit but 2 cells.
    editor->setPlainText(QString::fromUtf8("a漢b"));
    const double cw = editor->cellWidth();
    const int cl = editor->contentLeft();
    // units: a(0) 漢(1) b(2). Cells: a@0, 漢@1..3, b@3.
    QVERIFY(qAbs(editor->xForCol(0, 1) - (cl + 1.0 * cw)) < 1e-9);
    QVERIFY(qAbs(editor->xForCol(0, 2) - (cl + 3.0 * cw)) < 1e-9); // 2 cells later
    QVERIFY(qAbs(editor->xForCol(0, 3) - (cl + 4.0 * cw)) < 1e-9);
    // The engine advance of 漢 on the shipped font is ~1.66 cells — the grid
    // answer is EXACTLY 2 (the ink/ink-gap divergence is the accepted cost).
    QFontMetricsF fm(editor->font());
    QVERIFY(fm.horizontalAdvance(QStringLiteral("漢")) > 1.2 * cw);
    QVERIFY(fm.horizontalAdvance(QStringLiteral("漢")) < 1.9 * cw);

    // Clicks land on the cluster EDGES: first cell -> before, second cell
    // -> after (there is no caret inside a cluster).
    const int y = editor->padding() + editor->lineHeight() / 2;
    auto click = [&](double lineX) {
        QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                          QPoint(qRound(cl + lineX), y));
        return editor->position().col;
    };
    QCOMPARE(click(0.4 * cw), 0); // inside 'a'
    QCOMPARE(click(1.5 * cw), 1); // wide cluster's first cell: before it
    QCOMPARE(click(2.6 * cw), 2); // its second cell: after it
    QCOMPARE(click(3.5 * cw), 2); // 'b' center = a tie -> LEFT (the v1 face:
                                  // the cluster's edge, before 'b')
    // Two Han in a row: 4 cells, never one merged atom (wide CJK is not
    // emoji-sequence material).
    editor->setPlainText(QString::fromUtf8("漢漢"));
    QVERIFY(qAbs(editor->xForCol(0, 1) - (cl + 2.0 * cw)) < 1e-9);
    QVERIFY(qAbs(editor->xForCol(0, 2) - (cl + 4.0 * cw)) < 1e-9);
}

void TestCodeEditor::w1CombiningMarkOwnsNoCell()
{
    // GATE 6 W1: a combining mark owns NO cell of its own — it rides its
    // base's atom (the W0 cluster law read off the cell axis).
    editor->setPlainText(QStringLiteral("e\u0301") + QStringLiteral("x"));
    const double cw = editor->cellWidth();
    const int cl = editor->contentLeft();
    // units: e(0) U+0301(1) x(2). Cells: e+mark = 1, x = 1.
    QVERIFY(qAbs(editor->xForCol(0, 2) - (cl + 1.0 * cw)) < 1e-9); // x before it
    QVERIFY(qAbs(editor->xForCol(0, 3) - (cl + 2.0 * cw)) < 1e-9); // EOL
    // A caret between base and mark (programmatic, mid-cluster) answers the
    // atom's left edge — no partial cell exists.
    QVERIFY(qAbs(editor->xForCol(0, 1) - cl) < 1e-9);
    // Wide base + mark: the mark rides the 2-cell atom, nothing shifts.
    editor->setPlainText(QStringLiteral("漢\u0301x")); // 漢 + U+0301 + x
    QVERIFY(qAbs(editor->xForCol(0, 2) - (cl + 2.0 * cw)) < 1e-9); // x before it
    QVERIFY(qAbs(editor->xForCol(0, 3) - (cl + 3.0 * cw)) < 1e-9); // EOL
}

void TestCodeEditor::w1WideEmojiAtomPaintsAndCountsAsOne()
{
    // GATE 6 W1 (the owner's emoji answer, 2027-01-01): wide emoji own 2
    // cells, and a ZWJ/RI/VS16 run stays ONE atom — 2 cells TOTAL, not a
    // cell per component. Text-presentation EPI (❤ without VS16) stays 1.
    const double cw = editor->cellWidth();
    const int cl = editor->contentLeft();

    // RI flag pair: 4 units (two surrogate pairs) = ONE atom = 2 cells.
    editor->setPlainText(QString::fromUtf8("\U0001F1E6\U0001F1E7")
                         + QStringLiteral("z"));
    QVERIFY(qAbs(editor->xForCol(0, 4) - (cl + 2.0 * cw)) < 1e-9); // flag end
    QVERIFY(qAbs(editor->xForCol(0, 5) - (cl + 3.0 * cw)) < 1e-9); // after z

    // ZWJ family: ONE atom = 2 cells (the flip pair above pins the same
    // fact for caret x; this leg pins the atom arithmetic holding for a
    // SECOND family on the line — and that a plain wide ideograph does
    // NOT join the emoji atom before it).
    editor->setPlainText(QString::fromUtf8(
        "\U0001F468\u200D\U0001F469漢\U0001F469\u200D\U0001F467"));
    // units: family1 = 5 (cols 0..5), 漢 = 1 (col 5), family2 = 5 (6..11).
    QVERIFY(qAbs(editor->xForCol(0, 5) - (cl + 2.0 * cw)) < 1e-9);   // family 1 end
    QVERIFY(qAbs(editor->xForCol(0, 6) - (cl + 4.0 * cw)) < 1e-9);   // 漢 end
    QVERIFY(qAbs(editor->xForCol(0, 11) - (cl + 6.0 * cw)) < 1e-9);  // family 2 end

    // VS16 forces the wide reading; VS15 keeps the narrow one.
    editor->setPlainText(QString::fromUtf8("❤️x漢")); // VS16 forces 2 cells
    QVERIFY(qAbs(editor->xForCol(0, 2) - (cl + 2.0 * cw)) < 1e-9); // x before it
    editor->setPlainText(QString::fromUtf8("❤x漢")); // ❤ alone (ambiguous, text):
    QVERIFY(qAbs(editor->xForCol(0, 1) - (cl + 1.0 * cw)) < 1e-9); // 1 cell (the
                                                                   // 漢 forces
                                                                   // the grid)
}

void TestCodeEditor::w1TabStopsAmbiguousAndNarrowRangesRideTheGrid()
{
    // The non-wide legs of the table on a grid line: the tab keeps its M14
    // stop grid (cell-exact), AMBIGUOUS (owner-frozen) and halfwidth stay
    // 1 cell, and the phantom/EOL clamp face is unchanged.
    const double cw = editor->cellWidth();
    const int cl = editor->contentLeft();
    // 漢 (2 cells) then TAB: the stop at tabStopWidth_ = 4 lands the next
    // cell at 4 — the SAME grid the soft-typed spaces land on (M14, now
    // cell-exact under W1; the engine's stop distance is tabStopWidth_ * cw,
    // so both readings agree).
    const int stop = 4; // the shipped default (tabStopWidthOption_ = 4)
    editor->setPlainText(QString::fromUtf8("漢\tz"));
    QVERIFY(qAbs(editor->xForCol(0, 1) - (cl + 2.0 * cw)) < 1e-9); // tab position
    QVERIFY(qAbs(editor->xForCol(0, 2) - (cl + double(stop) * cw)) < 1e-9); // after the tab
    QVERIFY(qAbs(editor->xForCol(0, 3) - (cl + double(stop + 1) * cw)) < 1e-9); // after z
    QCOMPARE(editor->xForCol(0, 99), editor->xForCol(0, 3)); // EOL clamp rides

    // EAW Ambiguous (① U+2460) and halfwidth katakana (ｱ U+FF71): 1 cell —
    // pinned INSIDE a grid line (a plain narrow line keeps the engine as
    // ground truth, and the engine's advance for ① is not cell-exact —
    // that divergence predates W1 and is outside its axis).
    editor->setPlainText(QString::fromUtf8("漢①ｱx"));
    QVERIFY(qAbs(editor->xForCol(0, 1) - (cl + 2.0 * cw)) < 1e-9);
    QVERIFY(qAbs(editor->xForCol(0, 2) - (cl + 3.0 * cw)) < 1e-9);
    QVERIFY(qAbs(editor->xForCol(0, 3) - (cl + 4.0 * cw)) < 1e-9);
    QVERIFY(qAbs(editor->xForCol(0, 4) - (cl + 5.0 * cw)) < 1e-9);
}

void TestCodeEditor::emptyLineGeometry()
{
    // The cache never hands out a dead QTextLine (measured: touching one
    // SEGFAULTS); empty lines resolve at the line start with phantom-cell
    // extrapolation only for xForCol(== 0-length lines: any col clamps).
    editor->setPlainText(QStringLiteral("abc\n\ndef"));
    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    const double cw = editor->cellWidth();

    QVERIFY(qAbs(editor->xForCol(1, 0) - editor->contentLeft()) < 1e-12);
    QCOMPARE(editor->xForCol(1, 5), editor->xForCol(1, 0)); // clamped to EOL
    QCOMPARE(editor->xForCol(99, 3), editor->xForCol(0, 0)); // bad line -> line start x

    // A click anywhere on an empty line lands at its start.
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      QPoint(editor->contentLeft() + int(30 * cw), pad + lh + lh / 2));
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->position().col, 0);
}

void TestCodeEditor::textGlyphsShareCaretBands()
{
    // Numeric band tripwire (no vision): the glyph ink of every line must
    // land INSIDE that line's band [yTop, yTop+lh). A regression had
    // QTextLine::draw's pos treated as a baseline anchor, but the raster
    // engine adds its own line.y()+ascent() on top - each text line then
    // rendered ~one line-height below its caret/selection band, leaving a
    // fake "empty line" at the top. Lowercase-only glyphs keep the vertical
    // extent unambiguous (no ascender/cap-height font dependency), and the
    // caret parks on the last line at col 1 so its solid block stays out of
    // the scanned x window.
    editor->setPlainText(QStringLiteral("x\ny\nz\nw\nv"));
    editor->setPosition({4, 1});
    // M18: the current-line wash ships ON and is a non-Base band — the
    // probe pins glyph GEOMETRY, so switch the wash off and keep the
    // background uniform.
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off);
    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    const int x0 = editor->contentLeft(); // M5: scan the TEXT area only;
    const int x1 = x0 + int(editor->cellWidth()) - 1; // exclude caret cols
    const QImage img = editor->grab().toImage();
    const QColor base = editor->palette().color(QPalette::Base);

    for (int i = 0; i < 5; ++i) {
        const int yTop = pad + i * lh;
        int inBand = 0, below = 0;
        for (int x = x0; x <= x1 && x < img.width(); ++x) {
            for (int y = yTop; y < yTop + lh && y < img.height(); ++y)
                if (img.pixelColor(x, y) != base) { ++inBand; break; }
            // First two rows of the NEXT band: fixed geometry cannot have
            // ink this early (lowercase tops start ~x-height below the band
            // top); the shifted-draw bug lands its own line's ink here.
            for (int y = yTop + lh; y <= yTop + lh + 2 && y < img.height(); ++y)
                if (img.pixelColor(x, y) != base) { ++below; break; }
        }
        QVERIFY2(inBand >= 4, qPrintable(QStringLiteral("line %1 has ink %2")
                                             .arg(i).arg(inBand)));
        QVERIFY2(below == 0, qPrintable(QStringLiteral("line %1 ink spills %2 cols "
                                                       "into the next band")
                                            .arg(i).arg(below)));
    }
}

void TestCodeEditor::shiftSelectsToLineEnd()
{
    editor->setPlainText(QStringLiteral("abcdef\nxyz"));
    editor->setPosition({0, 2});
    QVERIFY(!editor->hasSelection());

    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier);
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 6);
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("cdef"));
    QCOMPARE(editor->selectedLength(), 4);

    // Shift+Left shrinks from the active end; anchor stays.
    QTest::keyClick(editor, Qt::Key_Left, Qt::ShiftModifier);
    QCOMPARE(editor->selectedText(), QStringLiteral("cde"));
}

void TestCodeEditor::typingReplacesSelection()
{
    editor->setPlainText(QStringLiteral("abcdef"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier);
    QCOMPARE(editor->selectedText(), QStringLiteral("cd"));

    QTest::keyClicks(editor, "X");
    QCOMPARE(editor->toPlainText(), QStringLiteral("abXef"));
    QCOMPARE(editor->position().col, 3);
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::enterReplacesSelection()
{
    editor->setPlainText(QStringLiteral("ab\ncd\nef"));
    editor->setPosition({0, 2}); // at EOL of line 0
    QTest::keyClick(editor, Qt::Key_Down, Qt::ShiftModifier); // select "\ncd"
    QCOMPARE(editor->selectedText(), QStringLiteral("\ncd"));

    QTest::keyClick(editor, Qt::Key_Return);
    // Replacing "\ncd" with a newline leaves "ab" + "\n" + "\n" + "ef".
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\n\nef"));
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->position().col, 0);
}

void TestCodeEditor::backspaceDeletesSelectionOnly()
{
    editor->setPlainText(QStringLiteral("abcdef"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Backspace);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    QCOMPARE(editor->position().col, 2);
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::deleteRemovesSelectionOnly()
{
    editor->setPlainText(QStringLiteral("abcdef"));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Down, Qt::ShiftModifier); // whole document
    QTest::keyClick(editor, Qt::Key_Delete);
    QCOMPARE(editor->toPlainText(), QString());
    QCOMPARE(editor->lineCount(), 1);
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::shiftHomeAndDownSelectAcrossLines()
{
    editor->setPlainText(QStringLiteral("ab\ncde\nfgh"));
    editor->setPosition({1, 3});

    QTest::keyClick(editor, Qt::Key_Home, Qt::ShiftModifier);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    QCOMPARE(editor->selectedText(), QStringLiteral("cde"));

    QTest::keyClick(editor, Qt::Key_Home, Qt::ShiftModifier); // already at start: no-op
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    QCOMPARE(editor->selectedText(), QStringLiteral("cde"));

    QTest::keyClick(editor, Qt::Key_Escape); // clears selection, keeps caret
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));

    QTest::keyClick(editor, Qt::Key_Down, Qt::ShiftModifier);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 0}));
    QCOMPARE(editor->selectedText(), QStringLiteral("cde\n"));

    // Ctrl+Shift+End extends the existing selection to the document end.
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier | Qt::ControlModifier);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 3}));
    QCOMPARE(editor->selectedText(), QStringLiteral("cde\nfgh"));
}

void TestCodeEditor::shiftClickExtendsSelection()
{
    editor->setPlainText(QStringLiteral("abcdef\nxyz"));
    editor->setPosition({0, 2});
    const int pad = editor->padding();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();

    QTest::mousePress(editor, Qt::LeftButton, Qt::ShiftModifier,
                      QPoint(editor->contentLeft() + int(5 * cw + cw / 2), pad + lh / 2));
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 5);
    QCOMPARE(editor->selectedText(), QStringLiteral("cde"));

    // Plain click collapses at the new position.
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      QPoint(editor->contentLeft(), pad + lh));
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->position().line, 1);
}

namespace {

// Synthesize a drag: press, move (with the button held per Qt's event state),
// release. QTest::mouseMove does not carry button state, so the events are
// constructed manually. NOTE: never wrap the send calls in Q_ASSERT — in
// release builds Q_ASSERT strips the whole expression, events included.
void dragSelect(QWidget* w, const QPoint& from, const QPoint& to)
{
    const QPointF f(from), t(to);
    QMouseEvent press(QEvent::MouseButtonPress, f, f, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent move(QEvent::MouseMove, t, t, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease, t, t, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QTEST_ASSERT(QApplication::sendEvent(w, &press));
    QTEST_ASSERT(QApplication::sendEvent(w, &move));
    QTEST_ASSERT(QApplication::sendEvent(w, &release));
}

} // namespace

namespace {

// X11 mirrors selections to the primary selection; Wayland and the
// offscreen platform do not (measured: supportsSelection() is false
// offscreen, so Selection-mode setText is silently dropped). Any test
// asserting Selection-mode behavior must gate on this, exactly like
// CodeEditor::updatePrimarySelection() does.
bool primarySelectionAvailable()
{
    QClipboard* cb = QApplication::clipboard();
    return cb && cb->supportsSelection();
}

} // namespace

void TestCodeEditor::mouseDragSelects()
{
    editor->setPlainText(QStringLiteral("abcdef\nxyz"));
    const int pad = editor->padding();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();

    dragSelect(editor, QPoint(editor->contentLeft() + 1, pad + lh / 2),
               QPoint(editor->contentLeft() + qRound(3 * cw + cw / 2), pad + lh / 2));
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("abc"));
    QCOMPARE(editor->position().col, 3); // caret at the drag end (active)

    // Drag across lines: press at col 4, release at col 1 of line 1.
    dragSelect(editor, QPoint(editor->contentLeft() + qRound(4 * cw) + 1, pad + lh / 2),
               QPoint(editor->contentLeft() + qRound(1.5 * cw), pad + lh + lh / 2));
    QCOMPARE(editor->selectedText(), QStringLiteral("ef\nx"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 1}));
}

void TestCodeEditor::mouseDragSelectsBackwards()
{
    editor->setPlainText(QStringLiteral("abcdef"));
    const int pad = editor->padding();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();

    dragSelect(editor, QPoint(editor->contentLeft() + qRound(4 * cw) + 1, pad + lh / 2),
               QPoint(editor->contentLeft() + qRound(1.5 * cw), pad + lh / 2));
    QCOMPARE(editor->position().col, 1); // caret at the drag end
    QCOMPARE(editor->selectedText(), QStringLiteral("bcd"));
}

void TestCodeEditor::selectAllThenTypeReplacesAll()
{
    editor->setPlainText(QStringLiteral("ab\ncd"));
    QTest::keyClick(editor, Qt::Key_A, Qt::ControlModifier);
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("ab\ncd"));
    QCOMPARE(editor->selectedLength(), 5);

    QTest::keyClicks(editor, "Z");
    QCOMPARE(editor->toPlainText(), QStringLiteral("Z"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::escapeClearsSelection()
{
    editor->setPlainText(QStringLiteral("abcdef"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier);
    QVERIFY(editor->hasSelection());
    QTest::keyClick(editor, Qt::Key_Escape);
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->position().col, 6);
    // Without a selection Escape propagates (ignored) — smoke: nothing breaks.
    QTest::keyClick(editor, Qt::Key_Escape);
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::programmaticSetSelectionDoorReveals()
{
    // GATE 4 car I1 LEDGER widening: setSelection(anchor, caret) is now
    // PUBLIC (the Find-in-Files reveal channel — the frozen surface had
    // selectAll/clearSelection plus the a11y channel only). The pins
    // read the door's documented contract WHOLE: ends are CLAMPED, ends
    // may be REVERSED (read/draw sorts), the CARET is the second
    // argument (position() returns it), cursorMoved + selectionChanged
    // fire on EVERY write through the door — the collapse face included.
    editor->setPlainText(QStringLiteral("hello\nworld"));
    QSignalSpy cursorSpy(editor, &CodeEditor::cursorMoved);
    QSignalSpy selSpy(editor, &CodeEditor::selectionChanged);

    editor->setSelection({0, 0}, {0, 3});
    QCOMPARE(cursorSpy.count(), 1);
    QCOMPARE(selSpy.count(), 1);
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3})); // the
    // ACTIVE end rides the second argument (the next keystroke moves it)
    QCOMPARE(editor->selectedText(), QStringLiteral("hel"));
    QCOMPARE(editor->selectedLength(), 3);

    // Reversed ends are LEGAL and sort for reading — the caret still
    // lands on the second argument:
    editor->setSelection({0, 5}, {0, 2});
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
    QCOMPARE(editor->selectedText(), QStringLiteral("llo"));

    // The clamp is setPosition's clampPos law (the panel hands
    // line-local spans; the door is general and cross-line):
    editor->setSelection({0, 0}, {1, 99});
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("hello\nworld"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 5}));

    // A zero-width pair COLLAPSES (the caret sits, no selection) — and
    // the write still tells the truth on the signals:
    editor->setSelection({0, 2}, {0, 2});
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
    QCOMPARE(cursorSpy.count(), 4);
    QCOMPARE(selSpy.count(), 4);
}

void TestCodeEditor::graphemeSafeBackspaceAndDelete()
{
    // 'a' + U+1F600 (surrogate pair, cols 1..2) + 'b'
    editor->setPlainText(QString::fromUtf8("a\U0001F600" "b"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    editor->setPosition({0, 3}); // right after the pair
    QTest::keyClick(editor, Qt::Key_Backspace); // removes the whole pair
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));

    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_Delete); // removes the pair again
    QCOMPARE(editor->toPlainText(), QStringLiteral("a"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
}

// --- M2 graphemes and word motion --------------------------------------

void TestCodeEditor::graphemeArrowKeysMoveOneCluster()
{
    // x | 👨‍👩‍👧 (ZWJ family, 8 units) | y | 🇺🇸 (RI flag, 4 units)
    // | e+U+0301 (combining, 2 units) = 16 UTF-16 units, 5 clusters.
    const QString text = QString::fromUtf8(
        "x\U0001F468\u200D\U0001F469\u200D\U0001F467"
        "y\U0001F1FA\U0001F1F8" "e\u0301");
    editor->setPlainText(text);
    QCOMPARE(editor->toPlainText().size(), qsizetype(16));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    const int rightStops[] = {1, 9, 10, 14, 16};
    for (int col : rightStops) {
        QTest::keyClick(editor, Qt::Key_Right);
        QCOMPARE(editor->position(), (qmn::view::TextPosition{0, col}));
    }
    QTest::keyClick(editor, Qt::Key_Right); // at end: stays
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 16}));

    const int leftStops[] = {14, 10, 9, 1, 0};
    for (int col : leftStops) {
        QTest::keyClick(editor, Qt::Key_Left);
        QCOMPARE(editor->position(), (qmn::view::TextPosition{0, col}));
    }
}

void TestCodeEditor::graphemeBackspaceCombiningMarks()
{
    // "e + U+0301" then 'x': three clusters worth of backspace, plus the
    // mid-cluster caret case (only reachable via setPlainText/setPosition).
    editor->setPlainText(QString::fromUtf8("e\u0301x"));
    editor->setPosition({0, 3});

    QTest::keyClick(editor, Qt::Key_Backspace); // removes 'x' only
    QCOMPARE(editor->toPlainText(), QString::fromUtf8("e\u0301"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));

    QTest::keyClick(editor, Qt::Key_Backspace); // removes the whole e+mark cluster
    QCOMPARE(editor->toPlainText(), QString()); // nothing left, no dangling mark
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    editor->setPlainText(QString::fromUtf8("e\u0301x"));
    editor->setPosition({0, 1}); // INSIDE the cluster (between base and mark)
    QTest::keyClick(editor, Qt::Key_Backspace); // still removes the whole cluster
    QCOMPARE(editor->toPlainText(), QStringLiteral("x")); // no dangling mark
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
}

void TestCodeEditor::graphemeDeleteMovesWholeFamilyAndFlag()
{
    const QString family = QString::fromUtf8("\U0001F468\u200D\U0001F469\u200D\U0001F467");
    const QString flag = QString::fromUtf8("\U0001F1FA\U0001F1F8");
    editor->setPlainText(family + "a" + flag);
    QCOMPARE(editor->toPlainText().size(), qsizetype(13));

    QTest::keyClick(editor, Qt::Key_Delete); // whole family in one press
    QCOMPARE(editor->toPlainText(), QStringLiteral("a") + flag);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    QTest::keyClick(editor, Qt::Key_Delete); // then the plain 'a'
    QCOMPARE(editor->toPlainText(), flag);

    QTest::keyClick(editor, Qt::Key_Delete); // whole flag in one press
    QCOMPARE(editor->toPlainText(), QString());
    QCOMPARE(editor->lineCount(), 1);
}

void TestCodeEditor::caretInsideClusterSnapsWithoutOrphans()
{
    // 'a' + U+1F600 (cols 1..2) + 'b': a mouse click or setPosition can put
    // the caret at col 2, INSIDE the surrogate pair. Arrows must snap out;
    // edits must take the whole cluster and leave no orphan half behind.
    editor->setPlainText(QString::fromUtf8("a\U0001F600" "b"));

    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Right); // snap right: past the pair
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));

    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Left); // snap left: before the pair
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));

    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Delete); // deletes the whole pair
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab")); // no orphan low
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));

    editor->setPlainText(QString::fromUtf8("a\U0001F600" "b"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Backspace); // same from the other side
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab")); // no orphan high
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
}

void TestCodeEditor::wordNavigationRightSteps()
{
    editor->setPlainText(QStringLiteral("foo_bar baz!! qux"));
    editor->setPosition({0, 0});
    // One press per class run (VS Code cursorWordRight); targets are the
    // ends of word / space / punctuation runs.
    const int stops[] = {7, 8, 11, 13, 14, 17};
    for (int col : stops) {
        QTest::keyClick(editor, Qt::Key_Right, Qt::ControlModifier);
        QCOMPARE(editor->position(), (qmn::view::TextPosition{0, col}));
    }
    QTest::keyClick(editor, Qt::Key_Right, Qt::ControlModifier); // at EOL, single line: stays
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 17}));
}

void TestCodeEditor::wordNavigationLeftSteps()
{
    editor->setPlainText(QStringLiteral("foo_bar baz!! qux"));
    editor->setPosition({0, 17});
    // Word run, then space+run combined, alternating like cursorWordLeft.
    const int stops[] = {14, 11, 8, 0};
    for (int col : stops) {
        QTest::keyClick(editor, Qt::Key_Left, Qt::ControlModifier);
        QCOMPARE(editor->position(), (qmn::view::TextPosition{0, col}));
    }
    QTest::keyClick(editor, Qt::Key_Left, Qt::ControlModifier); // at 0, single line: stays
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    // Ctrl+Shift+Left extends the selection to the word target.
    editor->setPosition({0, 8});
    QTest::keyClick(editor, Qt::Key_Left, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
    QCOMPARE(editor->selectedText(), QStringLiteral("foo_bar "));
}

void TestCodeEditor::wordNavigationCrossesLines()
{
    editor->setPlainText(QStringLiteral("ab\ncde"));
    editor->setPosition({0, 2}); // at EOL of line 0
    QTest::keyClick(editor, Qt::Key_Right, Qt::ControlModifier); // wraps to next line start
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    QTest::keyClick(editor, Qt::Key_Left, Qt::ControlModifier); // wraps back to prev line end
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
}

void TestCodeEditor::ctrlDeleteWordRight()
{
    editor->setPlainText(QStringLiteral("foo bar baz"));
    editor->setPosition({0, 0});

    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier); // "foo"
    QCOMPARE(editor->toPlainText(), QStringLiteral(" bar baz"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier); // the space run
    QCOMPARE(editor->toPlainText(), QStringLiteral("bar baz"));

    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier); // "bar"
    QCOMPARE(editor->toPlainText(), QStringLiteral(" baz"));
    QVERIFY(!editor->hasSelection());

    // At EOL Ctrl+Del joins the lines, like plain Delete.
    editor->setPlainText(QStringLiteral("ab\ncd"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcd"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));

    // With a selection, Ctrl+Del removes the selection (like Delete).
    editor->setPlainText(QStringLiteral("hello world"));
    editor->setPosition({0, 6});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("hello "));
}

void TestCodeEditor::ctrlDeleteNeverSplitsClusters()
{
    // "e + U+0301" then "x y": the word run ends mid-cluster at the mark;
    // Ctrl+Del must take the whole cluster, not orphan the mark.
    editor->setPlainText(QString::fromUtf8("e\u0301x y"));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x y"));
    QVERIFY(!editor->toPlainText().contains(QChar(0x0301)));

    // ZWJ family: all units are punctuation-class, the run ends exactly at
    // the cluster's outer boundary, so the family dies whole in one press.
    const QString family = QString::fromUtf8("\U0001F468\u200D\U0001F469\u200D\U0001F467");
    editor->setPlainText(family + "a b");
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a b"));
}

// --- IME composition (Phase C) ------------------------------------------

void TestCodeEditor::imeCommitInsertsText()
{
    editor->setPlainText(QStringLiteral("x"));
    editor->setPosition({0, 1});
    // "こんにちは" — 5 UTF-16 units, a typical Japanese IME commit.
    const QString japanese = QString::fromUtf8("こんにちは");
    // (Qt 6.12 shape: preedit+attributes in the ctor, commit via setter.)
    QInputMethodEvent commit;
    commit.setCommitString(japanese);
    QVERIFY(QApplication::sendEvent(editor, &commit));
    QCOMPARE(editor->toPlainText(), QStringLiteral("x") + japanese);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 6}));
    // Committed CJK text survives cluster-safe editing as one unit per
    // kana (each is its own cluster here).
    QTest::keyClick(editor, Qt::Key_Backspace);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x") + japanese.left(4));
    // The trailing は (U+306F) went as one cluster; the remaining kana each
    // stayed a cluster of their own.
}

void TestCodeEditor::imePreeditStaysOutOfBufferUntilCommit()
{
    editor->setPlainText(QStringLiteral("a"));
    editor->setPosition({0, 1});

    QInputMethodEvent preedit1(QStringLiteral("nihon"), {});
    QVERIFY(QApplication::sendEvent(editor, &preedit1));
    // Preedit is display-only: nothing reached the model or the caret.
    QCOMPARE(editor->toPlainText(), QStringLiteral("a"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));

    // Typical IME step: replace preedit with a candidate plus a new preedit
    // tail ("日本" committed, "go" still composing). Only the commit hits
    // the buffer.
    QInputMethodEvent step(QStringLiteral("go"), {});
    step.setCommitString(QStringLiteral("日本"));
    QVERIFY(QApplication::sendEvent(editor, &step));
    QCOMPARE(editor->toPlainText(), QStringLiteral("a日本"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));

    // Composition cancelled (empty commit + empty preedit): buffer keeps
    // exactly what was committed, no leftovers.
    QInputMethodEvent cancel; // empty commit + empty preedit
    QVERIFY(QApplication::sendEvent(editor, &cancel));
    QCOMPARE(editor->toPlainText(), QStringLiteral("a日本"));

    // A deliberate caret move also ends any stale preedit display: preedit,
    // then Left arrow, then another preedit must not stack on the old one.
    QInputMethodEvent preedit2(QStringLiteral("old"), {});
    preedit2.setCommitString(QStringLiteral("x"));
    QVERIFY(QApplication::sendEvent(editor, &preedit2));
    QTest::keyClick(editor, Qt::Key_Left); // moveCaret clears preedit_
    // caret is back at col 3 and no stale preedit trails it, so the
    // candidate anchor must sit at the plain caret column again. The
    // expectation reads the widget's own layout truth (CJK glyphs are wider
    // than one monospace cell; the old col*cellWidth formula WAS the drift).
    QInputMethodQueryEvent queries(Qt::ImCursorRectangle);
    QVERIFY(QApplication::sendEvent(editor, &queries));
    QCOMPARE(queries.value(Qt::ImCursorRectangle).toRect().left(),
             qRound(editor->xForCol(0, 3)));
}

void TestCodeEditor::imeQueriesTrackCaretAndPreedit()
{
    editor->setPlainText(QStringLiteral("ab"));
    editor->setPosition({0, 2});

    QInputMethodQueryEvent enabled(Qt::ImEnabled);
    QVERIFY(QApplication::sendEvent(editor, &enabled));
    QVERIFY(enabled.value(Qt::ImEnabled).toBool());

    QInputMethodQueryEvent q1(Qt::ImCursorRectangle);
    QVERIFY(QApplication::sendEvent(editor, &q1));
    const QRect anchor = q1.value(Qt::ImCursorRectangle).toRect();
    QCOMPARE(anchor.left(), editor->contentLeft() + qRound(2 * editor->cellWidth()));
    QCOMPARE(anchor.top(), editor->padding()); // line 0, unscrolled
    QCOMPARE(anchor.height(), editor->lineHeight());

    // The candidate anchor must trail the preedit, not the buffer caret.
    QInputMethodEvent preedit(QStringLiteral("xy"), {});
    QVERIFY(QApplication::sendEvent(editor, &preedit));
    QInputMethodQueryEvent q2(Qt::ImCursorRectangle);
    QVERIFY(QApplication::sendEvent(editor, &q2));
    QCOMPARE(q2.value(Qt::ImCursorRectangle).toRect().left(),
             editor->contentLeft() + qRound(4 * editor->cellWidth()));

    // The IM may want the current selection to operate on.
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier); // select "ab"
    QInputMethodQueryEvent q3(Qt::ImCurrentSelection);
    QVERIFY(QApplication::sendEvent(editor, &q3));
    QCOMPARE(q3.value(Qt::ImCurrentSelection).toString(), QStringLiteral("ab"));
}

void TestCodeEditor::copyThenPasteRoundTrip()
{
    editor->setPlainText(QStringLiteral("hello world"));
    editor->setPosition({0, 0});
    for (int i = 0; i < 5; ++i) // select "hello"
        QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier);
    QCOMPARE(editor->selectedText(), QStringLiteral("hello"));
    QTest::keyClick(editor, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("hello"));
    // Copy keeps the selection and caret where they are.
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 5}));

    editor->setPosition({0, 5}); // collapses; pasting inserts between words
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("hellohello world"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 10}));
    // Ctrl+V must not disturb the clipboard itself.
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("hello"));
}

void TestCodeEditor::copyWithoutSelectionGrabsWholeLine()
{
    editor->setPlainText(QStringLiteral("one\ntwo\nthree"));
    editor->setPosition({1, 1}); // caret mid-line, no selection
    QTest::keyClick(editor, Qt::Key_C, Qt::ControlModifier);
    // Monaco semantics: the non-last line comes with its trailing newline.
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("two\n"));
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 1})); // copy moves nothing

    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("otwo\nne\ntwo\nthree"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0})); // after "two\n"
}

void TestCodeEditor::copyLastLineHasNoTrailingNewline()
{
    editor->setPlainText(QStringLiteral("a\nb"));
    editor->setPosition({1, 0});
    QTest::keyClick(editor, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("b"));
}

void TestCodeEditor::cutSelectionRemovesIt()
{
    editor->setPlainText(QStringLiteral("hello world"));
    editor->setPosition({0, 6});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier); // "world"
    QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier);
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("world"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("hello "));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 6}));
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::cutWithoutSelectionRemovesWholeLine()
{
    editor->setPlainText(QStringLiteral("one\ntwo\nthree"));
    editor->setPosition({1, 2});
    QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("one\nthree"));
    QCOMPARE(editor->lineCount(), 2);
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("two\n"));
    // Caret waits at the start of the slid-up line, ready for another Ctrl+X.
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
}

void TestCodeEditor::cutLastLineTakesPreviousNewline()
{
    editor->setPlainText(QStringLiteral("a\nb"));
    editor->setPosition({1, 0});
    QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier);
    // The trailing line is removed together with the '\n' that preceded it,
    // so no phantom empty line survives (VS Code line-cut semantics); the
    // clipboard holds exactly what was deleted.
    QCOMPARE(editor->toPlainText(), QStringLiteral("a"));
    QCOMPARE(editor->lineCount(), 1);
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("\nb"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
}

void TestCodeEditor::cutSoleLineEmptiesDocument()
{
    editor->setPlainText(QStringLiteral("abc"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QString());
    QCOMPARE(editor->lineCount(), 1); // always at least one line
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("abc"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
}

void TestCodeEditor::pasteReplacesSelection()
{
    editor->setPlainText(QStringLiteral("abcdef"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier); // "cd"
    QApplication::clipboard()->setText(QStringLiteral("XY"), QClipboard::Clipboard);
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abXYef"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::pasteNormalizesCRLF()
{
    QClipboard* cb = QApplication::clipboard();
    cb->setText(QStringLiteral("a\r\nb\rc"), QClipboard::Clipboard);
    editor->setPlainText(QStringLiteral("x"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    // The buffer only knows '\n' separators; both '\r\n' and lone '\r'
    // arriving from foreign clipboards are normalized on the way in. The
    // first pasted line joins the current one (no column-aware pasting yet).
    QCOMPARE(editor->toPlainText(), QStringLiteral("xa\nb\nc"));
    QCOMPARE(editor->lineCount(), 3);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 1}));
}

void TestCodeEditor::emptyClipboardPasteIsNoOp()
{
    editor->setPlainText(QStringLiteral("abc"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier); // select "bc"
    // Clipboard was cleared in init(): an empty paste must not delete the
    // selection either — it simply does nothing.
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc"));
    QVERIFY(editor->hasSelection());
}

void TestCodeEditor::pasteKeepsSurrogatePairIntact()
{
    const QString pairText = QString::fromUtf8("a\U0001F600" "b");
    QApplication::clipboard()->setText(pairText, QClipboard::Clipboard);
    editor->setPlainText(QString());
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), pairText); // no unit splitting anywhere
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4})); // 4 UTF-16 units

    editor->setPosition({0, 3}); // right after the pair, before the 'b'
    QTest::keyClick(editor, Qt::Key_Backspace); // removes the whole pair
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
}

void TestCodeEditor::clipboardAlternateKeyChains()
{
    QClipboard* cb = QApplication::clipboard();
    editor->setPlainText(QStringLiteral("ab\ncd"));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier); // "ab"
    QTest::keyClick(editor, Qt::Key_Insert, Qt::ControlModifier); // Ctrl+Ins = copy
    if (cb->text(QClipboard::Clipboard) != QStringLiteral("ab"))
        QSKIP("platform key bindings do not map Ctrl+Ins to copy");

    editor->setPosition({1, 2}); // end of the second line
    QTest::keyClick(editor, Qt::Key_Insert, Qt::ShiftModifier); // Shift+Ins = paste
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\ncdab"));

    QTest::keyClick(editor, Qt::Key_Delete, Qt::ShiftModifier); // Shift+Del = cut
    // Last-line cut takes the preceding newline, as with Ctrl+X.
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    QCOMPARE(cb->text(QClipboard::Clipboard), QStringLiteral("\ncdab"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
}

void TestCodeEditor::ctrlAltCopyDoesNotFireClipboard()
{
    // matches() checks the modifier set exactly: Ctrl+Alt+C is free for a
    // future app-level shortcut and must not copy, nor type 'c'.
    editor->setPlainText(QStringLiteral("abc"));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Down, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_C, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard), QString());
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc"));
    QVERIFY(editor->hasSelection()); // state untouched
}

void TestCodeEditor::primarySelectionMirrorsAndClears()
{
    if (!primarySelectionAvailable())
        QSKIP("platform has no X11-style primary selection");
    QClipboard* cb = QApplication::clipboard();
    editor->setPlainText(QStringLiteral("abcdef"));
    const int pad = editor->padding();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();

    dragSelect(editor, QPoint(editor->contentLeft() + 1, pad + lh / 2),
               QPoint(editor->contentLeft() + qRound(3 * cw + cw / 2), pad + lh / 2));
    QTRY_COMPARE(cb->text(QClipboard::Selection), QStringLiteral("abc"));

    QTest::keyClick(editor, Qt::Key_Escape); // selection gone: primary released
    QTRY_COMPARE(cb->text(QClipboard::Selection), QString());

    // Keyboard selection mirrors too.
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier);
    QTRY_COMPARE(cb->text(QClipboard::Selection), QStringLiteral("def"));
}

void TestCodeEditor::middleClickPastesPrimarySelection()
{
    if (!primarySelectionAvailable())
        QSKIP("platform has no X11-style primary selection");
    editor->setPlainText(QStringLiteral("abcdef"));
    QClipboard* cb = QApplication::clipboard();
    cb->setText(QStringLiteral("CB"), QClipboard::Clipboard);
    cb->setText(QStringLiteral("PR"), QClipboard::Selection);

    const int pad = editor->padding();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();
    QTest::mousePress(editor, Qt::MiddleButton, Qt::NoModifier,
                      QPoint(editor->contentLeft() + int(2 * cw + cw / 2), pad + lh / 2));
    QCOMPARE(editor->toPlainText(), QStringLiteral("abPRcdef"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
}

void TestCodeEditor::middleClickFallsBackToClipboard()
{
    // Runs on every platform: offscreen has no primary selection at all, and
    // X11 without one also hands back an empty string — in both cases the
    // documented fallback pastes the regular clipboard.
    editor->setPlainText(QStringLiteral("abcdef"));
    QClipboard* cb = QApplication::clipboard();
    cb->clear(QClipboard::Selection);
    cb->setText(QStringLiteral("ZZ"), QClipboard::Clipboard);

    const int pad = editor->padding();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();
    QTest::mousePress(editor, Qt::MiddleButton, Qt::NoModifier,
                      QPoint(editor->contentLeft() + int(2 * cw + cw / 2), pad + lh / 2));
    QCOMPARE(editor->toPlainText(), QStringLiteral("abZZcdef"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
}

// --- undo/redo (M3) ------------------------------------------------------

void TestCodeEditor::undoTypingBurstIsOneStep()
{
    editor->setPlainText(QStringLiteral("ab"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClicks(editor, "cdef"); // one continuous typing burst -> one group
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdef"));

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab")); // the whole burst goes at once
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2})); // caret before the burst
    QVERIFY(!editor->canUndo());
    QVERIFY(editor->canRedo());

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdef"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 6})); // caret as it stood when undone
}

void TestCodeEditor::undoEnterBreaksTypingChain()
{
    editor->setPlainText(QString());
    QTest::keyClicks(editor, "ab");
    QTest::keyClick(editor, Qt::Key_Return);
    QTest::keyClicks(editor, "cd");
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\ncd"));

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\n")); // "cd" alone steps back
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab")); // Enter is its own step
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QString());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
    QVERIFY(!editor->canUndo());
}

void TestCodeEditor::undoCaretMoveBreaksChain()
{
    editor->setPlainText(QStringLiteral("abc"));
    editor->setPosition({0, 0});
    QTest::keyClicks(editor, "X"); // "Xabc"
    editor->setPosition({0, 1});  // deliberate move freezes the chain
    QTest::keyClicks(editor, "Y"); // adjacent to X, but must be its own step
    QCOMPARE(editor->toPlainText(), QStringLiteral("XYabc"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("Xabc")); // only Y reverts
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));

    // The same freeze via a mouse click landing on the adjacent edge:
    const int pad = editor->padding();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      QPoint(editor->contentLeft() + int(cw + cw / 2), pad + lh / 2)); // col 1
    QTest::keyClicks(editor, "W");
    QCOMPARE(editor->toPlainText(), QStringLiteral("XWabc"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("Xabc")); // only W reverts
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc"));
}

void TestCodeEditor::undoOverSelectionTypingRestoresTextAndSelection()
{
    editor->setPlainText(QStringLiteral("abcdef"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier); // anchor {0,1}, caret {0,3}: "bc"
    QSignalSpy selSpy(editor, &CodeEditor::selectionChanged);
    QTest::keyClicks(editor, "X");
    QCOMPARE(editor->toPlainText(), QStringLiteral("aXdef"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
    QVERIFY(!editor->hasSelection());
    const int afterType = selSpy.count(); // the replace dropped the selection
    QVERIFY(afterType >= 1);

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdef"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));
    QVERIFY(editor->hasSelection()); // the pre-action selection comes back
    QCOMPARE(editor->selectedText(), QStringLiteral("bc"));
    QVERIFY(selSpy.count() > afterType); // and the change is announced

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("aXdef"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::undoPasteIsOneStep()
{
    editor->setPlainText(QStringLiteral("ab"));
    editor->setPosition({0, 2});
    QClipboard* cb = QApplication::clipboard();
    cb->setText(QStringLiteral("XY\nZW"), QClipboard::Clipboard);
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abXY\nZW"));
    cb->setText(QStringLiteral("Q"), QClipboard::Clipboard);
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abXY\nZWQ"));

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abXY\nZW")); // pastes never chain
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 2}));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));

    // Paste over a selection is ONE compound step (nested brackets commit at
    // the outer paste bracket), and undo brings the selection back.
    editor->setPlainText(QStringLiteral("abcdef"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier); // "cd"
    cb->setText(QStringLiteral("XY"), QClipboard::Clipboard);
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abXYef"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdef"));
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("cd"));
}

void TestCodeEditor::undoCutRestoresCutLine()
{
    editor->setPlainText(QStringLiteral("abc\ndef"));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier); // whole-line cut
    QCOMPARE(editor->toPlainText(), QStringLiteral("def"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc\ndef"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
}

void TestCodeEditor::undoBackspaceChainIsOneChunk()
{
    editor->setPlainText(QStringLiteral("abcd"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Backspace); // deletes d
    QTest::keyClick(editor, Qt::Key_Backspace); // deletes c
    QTest::keyClick(editor, Qt::Key_Backspace); // deletes b
    QCOMPARE(editor->toPlainText(), QStringLiteral("a"));
    QVERIFY(editor->canUndo());

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcd")); // the chain is one chunk
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4})); // caret before the first Backspace
    QVERIFY(!editor->canUndo());
    QVERIFY(editor->canRedo());
}

void TestCodeEditor::redoViaCtrlShiftZAndCtrlY()
{
    editor->setPlainText(QStringLiteral("ab"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClicks(editor, "c");

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));

    // Qt's generic Redo sequence holds only Ctrl+Shift+Z (measured on Qt
    // 6.12 offscreen); the view binds Ctrl+Y explicitly, editor-style.
    QTest::keyClick(editor, Qt::Key_Y, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));
}

void TestCodeEditor::newEditTruncatesRedoBranch()
{
    editor->setPlainText(QString());
    QTest::keyClicks(editor, "ab");
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QString());
    QVERIFY(editor->canRedo());

    QTest::keyClicks(editor, "Q"); // a fresh edit truncates the redo branch
    QVERIFY(!editor->canRedo());
    editor->redo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("Q"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
}

void TestCodeEditor::setPlainTextClearsUndoHistory()
{
    editor->setPlainText(QString());
    QTest::keyClicks(editor, "abc");
    editor->setPosition({0, 1}); // break the chain: two groups exist
    QTest::keyClicks(editor, "d");
    QVERIFY(editor->canUndo());

    editor->setPlainText(QStringLiteral("fresh"));
    QVERIFY(!editor->canUndo());
    QVERIFY(!editor->canRedo());
    editor->undo(); // refused outright against the emptied history
    editor->redo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("fresh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
}

void TestCodeEditor::undoOnEmptyHistoryIsNoOp()
{
    editor->setPlainText(QStringLiteral("x"));
    QVERIFY(!editor->canUndo());
    QVERIFY(!editor->canRedo());
    editor->undo();
    editor->redo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("x"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
}

// --- multiple carets (Phase D1) -------------------------------------------

namespace {

// Pixel for a (line, col) hit in the monospace test font: the cell-center
// convention of mousePlacesCaret, plus a y nudge so the click never lands
// inside the glyph of an adjacent cell.
QPoint caretPixel(CodeEditor* e, int line, int col, double xNudge = 0.4)
{
    const int pad = e->padding();
    const double cw = e->cellWidth();
    const int lh = e->lineHeight();
    return QPoint(e->contentLeft() + int(col * cw + cw / 2 + xNudge), pad + line * lh + lh / 2);
}

void altClick(CodeEditor* e, int line, int col)
{
    QTest::mousePress(e, Qt::LeftButton, Qt::AltModifier, caretPixel(e, line, col));
}

// Alt+press at `from`, drag to `to`, release. Button state rides the move
// event (QTest::mouseMove would drop it); never Q_ASSERT the sends.
void altDrag(CodeEditor* e, const QPoint& from, const QPoint& to)
{
    const QPointF f(from), t(to);
    QMouseEvent press(QEvent::MouseButtonPress, f, f, Qt::LeftButton, Qt::LeftButton, Qt::AltModifier);
    QMouseEvent move(QEvent::MouseMove, t, t, Qt::NoButton, Qt::LeftButton, Qt::AltModifier);
    QMouseEvent release(QEvent::MouseButtonRelease, t, t, Qt::LeftButton, Qt::NoButton, Qt::AltModifier);
    QTEST_ASSERT(QApplication::sendEvent(e, &press));
    QTEST_ASSERT(QApplication::sendEvent(e, &move));
    QTEST_ASSERT(QApplication::sendEvent(e, &release));
}

// --- M16 context-menu + DnD test plumbing ----------------------------------

// Test-side twin of the private move-marker codec in CodeEditor.cpp.
// CodeEditor has a single inheritance chain, so the widget address equals
// the `this` a real drag would stamp.
QByteArray moveMarkerFor(const CodeEditor* e, int startOff, int endOff)
{
    return QStringLiteral("%1:%2:%3")
        .arg(quint64(reinterpret_cast<quintptr>(e)), 0, 16)
        .arg(startOff)
        .arg(endOff)
        .toUtf8();
}

// Hand-built drag-protocol sends. Measured: offscreen QDrag::exec returns
// synchronously (NoAction) and NEVER delivers a drop, so the drop side is
// only reachable through synthetic events; sendEvent dispatches DragEnter/
// DragMove/Drop straight into the widget overrides. Returns whether the
// dragEnter stage was accepted (QEvent copies are not assignable). The
// modifiers ride BOTH stages' events (Shift-at-drop tests need them on
// the Drop, and the enter/move acceptance answers Shift too).
bool sendDropAt(CodeEditor* e, const QPoint& at, Qt::DropAction action, const QMimeData& md,
                Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    // The QPoint ctors are the ONE spelling every CI/port Qt has: the
    // QPointF overloads exist only on 6.12+ (the 6.7.3 port mirror and
    // Ubuntu 24.04's 6.4.2/25.10's 6.9.2 images carry ONLY the QPoint
    // form; measured at the CI-leg repairs 2027-01-01). On 6.12 this
    // reads as deprecated - the warning is the accepted cost, the
    // alternative is a test tree that does not build elsewhere.
    QDragEnterEvent de(at, action, &md, Qt::LeftButton, modifiers);
    QTEST_ASSERT(QApplication::sendEvent(e, &de));
    const bool entered = de.isAccepted();
    QDropEvent dr(at, action, &md, Qt::LeftButton, modifiers);
    QTEST_ASSERT(QApplication::sendEvent(e, &dr));
    return entered;
}

// Exposes the M16 protected menu seam (contextMenuEvent itself ends in
// QMenu::exec, which would block an offscreen test forever - tests use the
// prepare/factory split instead, and only ever send real ContextMenu events
// at CHROME pixels, whose guards return before the exec).
class MenuProbe : public CodeEditor {
public:
    using CodeEditor::createContextMenu;
    using CodeEditor::prepareContextMenuAt;
};

QAction* menuAction(QMenu* menu, const QString& text)
{
    for (QAction* a : menu->actions()) {
        if (!a->isSeparator() && a->text() == text)
            return a;
    }
    return nullptr;
}

} // namespace

void TestCodeEditor::altClickAddsCaretsInDocOrder()
{
    editor->setPlainText(QStringLiteral("aa bb cc"));
    editor->setPosition({0, 0});

    altClick(editor, 0, 6); // adds at 6; the clicked caret becomes PRIMARY
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 6}));
    QCOMPARE(editor->additionalCaretCount(), 1);
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}})); // old primary demoted

    altClick(editor, 0, 3);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));
    QCOMPARE(editor->additionalCaretCount(), 2);
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}, {0, 6}})); // document order

    // Alt+click exactly on the primary caret adds nothing (it arms a drag).
    altClick(editor, 0, 3);
    QCOMPARE(editor->additionalCaretCount(), 2);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));

    // Same on an extra caret's spot: that slot is dragged, no new caret.
    altClick(editor, 0, 0);
    QCOMPARE(editor->additionalCaretCount(), 2);

    // A plain click collapses the whole set back to one caret.
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, caretPixel(editor, 0, 1));
    QCOMPARE(editor->additionalCaretCount(), 0);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
}

void TestCodeEditor::altClickInsideSelectionFollowsRules()
{
    editor->setPlainText(QStringLiteral("abcdefgh"));
    editor->setPosition({0, 0});

    altDrag(editor, caretPixel(editor, 0, 0), caretPixel(editor, 0, 5));
    QVERIFY(editor->hasSelection()); // primary owns [0,5)
    QCOMPARE(editor->additionalCaretCount(), 0);

    altClick(editor, 0, 7); // adds, demoting the [0,5) selection into an extra
    QCOMPARE(editor->additionalCaretCount(), 1);

    // Alt+click strictly inside the extra's selection: the added caret is
    // PRIMARY, so the extra holding the enclosing selection loses its slot
    // (the primary caret always survives).
    altClick(editor, 0, 3);
    QCOMPARE(editor->additionalCaretCount(), 1);
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 7}}));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::altDragSelectsExtraAndPrimary()
{
    editor->setPlainText(QStringLiteral("abcdefgh"));
    editor->setPosition({0, 0});

    altClick(editor, 0, 6); // primary 6, extra at 0
    altDrag(editor, caretPixel(editor, 0, 0), caretPixel(editor, 0, 3));
    // The dragged EXTRA got [0,3); the click landed on that slot's caret.
    QCOMPARE(editor->additionalCaretCount(), 1);
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 3}})); // caret rode the drag
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 6})); // primary kept

    altDrag(editor, caretPixel(editor, 0, 6), caretPixel(editor, 0, 4));
    // Alt+press on the PRIMARY caret drags it; the anchor stays pinned at 6.
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("ef")); // [4,6)
    QCOMPARE(editor->additionalCaretCount(), 1); // no overlap with [0,3): survives

    // Partial overlap: drag the primary selection [4,6) LEFT across [0,3).
    // R2: the LEFT-starting extra [0,3) keeps its range, the primary
    // collapses to a bare caret at 1. The chained R3 then finds that caret
    // strictly inside the surviving [0,3): the caret is PRIMARY, so the
    // extra slot dies too. v1 outcome: one bare primary caret.
    altDrag(editor, caretPixel(editor, 0, 4), caretPixel(editor, 0, 1));
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
    QCOMPARE(editor->additionalCaretCount(), 0);
}

void TestCodeEditor::plainClickAndEscapeCollapseCarets()
{
    editor->setPlainText(QStringLiteral("aa bb cc"));
    editor->setPosition({0, 0});
    altClick(editor, 0, 3);
    altClick(editor, 0, 6);
    QCOMPARE(editor->additionalCaretCount(), 2);

    // Two-stage Escape: the extras go first...
    QTest::keyClick(editor, Qt::Key_Escape);
    QCOMPARE(editor->additionalCaretCount(), 0);
    QVERIFY(!editor->hasSelection());
    // ...the primary selection is stage two. Alt+Drag adds a caret on press
    // (the old primary demotes), so Escape first drops THAT extra, then the
    // selection on the next press.
    altDrag(editor, caretPixel(editor, 0, 2), caretPixel(editor, 0, 4));
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->additionalCaretCount(), 1);
    QTest::keyClick(editor, Qt::Key_Escape);
    QCOMPARE(editor->additionalCaretCount(), 0);
    QVERIFY(editor->hasSelection()); // selection survives stage one
    QTest::keyClick(editor, Qt::Key_Escape);
    QVERIFY(!editor->hasSelection()); // stage two clears it
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
    // Nothing left: a further Escape is passed through (event->ignore()).
    QTest::keyClick(editor, Qt::Key_Escape);

    // Middle click collapses too (X11 paste gesture targets one caret).
    editor->setPosition({0, 0});
    altClick(editor, 0, 3);
    altClick(editor, 0, 6);
    QCOMPARE(editor->additionalCaretCount(), 2);
    QTest::mousePress(editor, Qt::MiddleButton, Qt::NoModifier, caretPixel(editor, 0, 1));
    QCOMPARE(editor->additionalCaretCount(), 0);
}

void TestCodeEditor::programmaticPathsCollapseCarets()
{
    editor->setPlainText(QStringLiteral("ab\ncd"));
    altClick(editor, 1, 0); // primary is now the clicked caret
    QCOMPARE(editor->additionalCaretCount(), 1);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    editor->clearAdditionalCarets();
    QCOMPARE(editor->additionalCaretCount(), 0);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0})); // primary kept

    altClick(editor, 0, 0); // add: primary moves, (1,0) demotes
    editor->setPosition({1, 1});
    QCOMPARE(editor->additionalCaretCount(), 0);

    altClick(editor, 1, 0);
    editor->selectAll(); // public single-caret selection (routes setSelection)
    QCOMPARE(editor->additionalCaretCount(), 0);
    QVERIFY(editor->hasSelection());

    altClick(editor, 1, 0);
    editor->setPlainText(QStringLiteral("fresh"));
    QCOMPARE(editor->additionalCaretCount(), 0);
}

void TestCodeEditor::navigationFoldDuplicatesAndKeepSelections()
{
    editor->setPlainText(QStringLiteral("aa bb cc"));
    altClick(editor, 0, 3);
    altClick(editor, 0, 6);

    // Ctrl+Home drives every caret to (0,0): the stacked extras fold (R1).
    QTest::keyClick(editor, Qt::Key_Home, Qt::ControlModifier);
    QCOMPARE(editor->additionalCaretCount(), 0);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    // Rebuild carets, then Shift+End extends EVERY slot: three collinear
    // right-to-left selections normalize to the single outermost one, and
    // the survivor belongs to the primary (caret on top).
    altClick(editor, 0, 3);
    altClick(editor, 0, 6);
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier);
    QCOMPARE(editor->additionalCaretCount(), 0);
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("cc")); // caret at EOD
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 8}));
}

void TestCodeEditor::typingFansOutToOneEditPerCaret()
{
    editor->setPlainText(QStringLiteral("hello world"));
    altClick(editor, 0, 6); // primary at the 'w', extra at (0,0)

    QTest::keyClick(editor, Qt::Key_X);
    QCOMPARE(editor->toPlainText(), QStringLiteral("xhello xworld"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 8}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 1}}));

    // One key press = one bracketed undo group (no cross-press coalescing).
    // (keyClick Key_Y delivers lowercase 'y', hence the lower-case joins.)
    QTest::keyClick(editor, Qt::Key_Y);
    QCOMPARE(editor->toPlainText(), QStringLiteral("xyhello xyworld"));
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("xhello xworld"));
    // The caret state is restored for EVERY slot, not just the primary.
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 8}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 1}}));
}

void TestCodeEditor::typingOverSelectionsFansOut()
{
    editor->setPlainText(QStringLiteral("abcdefg"));
    altDrag(editor, caretPixel(editor, 0, 0), caretPixel(editor, 0, 2)); // primary [0,2)
    altClick(editor, 0, 4); // primary moves to 4, the [0,2) slot demotes
    altDrag(editor, caretPixel(editor, 0, 4), caretPixel(editor, 0, 6)); // primary [4,6)

    // [0,2) and [4,6) are disjoint; both slots replace their selections.
    QTest::keyClick(editor, Qt::Key_Q); // keyClick delivers lowercase 'q'
    QCOMPARE(editor->toPlainText(), QStringLiteral("qcdqg"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4})); // after the primary's 'q'
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 1}}));

    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefg")); // ONE step for both edits
    QCOMPARE(editor->additionalCaretCount(), 1); // pre-press selection pair restored
}

void TestCodeEditor::enterFansOutAsOneUndoStep()
{
    editor->setPlainText(QStringLiteral("ab\ncd"));
    altClick(editor, 1, 2); // primary at EOL of line 1, extra at (0,0)

    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("\nab\ncd\n"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{3, 0}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{1, 0}}));

    editor->undo(); // the whole Enter is ONE step across both carets
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\ncd"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 2}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}}));
    QVERIFY(!editor->canUndo());
}

void TestCodeEditor::backspaceAndDeleteFansOut()
{
    editor->setPlainText(QStringLiteral("abc\ndef"));
    altClick(editor, 1, 1); // primary mid line 1, extra at (0,0)
    QTest::keyClick(editor, Qt::Key_Backspace);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc\nef")); // only the primary could act
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}}));

    editor->setPlainText(QStringLiteral("ab\nab\nab"));
    altClick(editor, 1, 2);
    altClick(editor, 2, 2); // primary EOL line 2, extras EOL 0 and 1
    QTest::keyClick(editor, Qt::Key_Delete);
    // Delete is FORWARD: (0,0) eats its line's first char (the caret lands
    // at the now-empty line start), (1,2) joins the next line, the doc-end
    // caret edits nothing but rides both deletes to (1,4).
    QCOMPARE(editor->toPlainText(), QStringLiteral("b\nabab"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 4}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}, {1, 2}}));
}

void TestCodeEditor::backspaceOnExtraAtDocStartIsSkipped()
{
    editor->setPlainText(QStringLiteral("abc\ndef"));
    altClick(editor, 1, 1); // primary (1,1); the extra sits at the doc start

    QTest::keyClick(editor, Qt::Key_Backspace);
    QCOMPARE(editor->additionalCaretCount(), 1); // the no-op extra survives
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc\ndef"));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}})); // restored at its spot
    QVERIFY(!editor->canUndo()); // the whole press was ONE bracketed step
}

void TestCodeEditor::overlappingEditsKeepRightDropLeft()
{
    editor->setPlainText(QStringLiteral("abcdef"));
    altClick(editor, 0, 2); // primary at 2, extra at 0

    // Ctrl+Delete runs word deletes from both carets; "abcdef" is ONE word,
    // so the primary's [2,6) edit lands first and the extra's [0,6) edit
    // clashes with it and is DROPPED (documented v1 divergence vs VS Code's
    // merge). The extra's caret at 0 is left of the cut and rides along.
    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}}));

    editor->undo(); // dropped and applied: still ONE undo step
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdef"));
    QVERIFY(!editor->canUndo());
}

void TestCodeEditor::ctrlDeleteWordFansOut()
{
    editor->setPlainText(QStringLiteral("ab cd ef gh"));
    altClick(editor, 0, 3); // three carets end up at 6 (primary), 3 and 0

    altClick(editor, 0, 6);

    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier);
    // Word runs deleted at every caret: [0,2) "ab", [3,5) "cd", [6,8) "ef".
    QCOMPARE(editor->toPlainText(), QStringLiteral("   gh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}, {0, 1}}));
}

void TestCodeEditor::caretKeysAndShiftNavFanOut()
{
    editor->setPlainText(QStringLiteral("abcd\nefgh\nijkl"));
    altClick(editor, 1, 2);
    altClick(editor, 2, 3); // primary (2,3), extras (0,0) and (1,2)

    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}, {1, 0}}));
    QTest::keyClick(editor, Qt::Key_End);
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 4}, {1, 4}}));
    QTest::keyClick(editor, Qt::Key_Up);
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}, {0, 4}})); // (0,4) pinned at col 0
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 4})); // top clamp

    // Shift+Left extends every slot: the (0,0) caret cannot move and stays
    // bare, the other two pick up one character each.
    QTest::keyClick(editor, Qt::Key_Left, Qt::ShiftModifier);
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("h"));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}, {0, 3}}));

    // Ctrl+Shift+Right word-extends: the bare (0,0) caret sweeps the whole
    // line into a [0,4) selection. The (0,3) slot's REVERSE selection
    // [3,4) extends right past its own anchor and collapses to an empty
    // selection (anchor == caret == 4), so it survives normalization next
    // to the sweeping one — v1 semantics, pinned here on purpose. The
    // primary's [8,9) extension walks right back onto its anchor (1,4)
    // and likewise collapses to zero-length.
    QTest::keyClick(editor, Qt::Key_Right, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(!editor->hasSelection()); // anchor == caret: zero-length extend
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 4}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 4}, {0, 4}}));
}

void TestCodeEditor::copyWithCaretsJoinsLines()
{
    QClipboard* cb = QApplication::clipboard();
    QVERIFY(cb);
    editor->setPlainText(QStringLiteral("aa\nbb\ncc"));
    altClick(editor, 1, 1); // primary mid line 1, extra at (0,0)

    cb->setText(QStringLiteral("sentinel"), QClipboard::Clipboard);
    editor->copy(); // no selections: distinct caret lines joined by \n
    QCOMPARE(cb->text(QClipboard::Clipboard), QStringLiteral("aa\nbb"));

    // With selections the join covers EVERY slot: Shift+Right fanned out,
    // so both carets selected a character and both texts are joined.
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier);
    editor->copy();
    QCOMPARE(cb->text(QClipboard::Clipboard), QStringLiteral("a\nb"));
}

void TestCodeEditor::cutSelectionsAtCaretsDeletesAll()
{
    QClipboard* cb = QApplication::clipboard();
    QVERIFY(cb);
    editor->setPlainText(QStringLiteral("abcdefg"));
    altDrag(editor, caretPixel(editor, 0, 0), caretPixel(editor, 0, 2)); // primary [0,2)
    altClick(editor, 0, 4); // [0,2) demotes to an extra
    altDrag(editor, caretPixel(editor, 0, 4), caretPixel(editor, 0, 6)); // primary [4,6)

    cb->setText(QStringLiteral("sentinel"), QClipboard::Clipboard);
    QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier);
    QCOMPARE(cb->text(QClipboard::Clipboard), QStringLiteral("ab\nef")); // doc-order join
    QCOMPARE(editor->toPlainText(), QStringLiteral("cdg")); // BOTH selections cut
}

void TestCodeEditor::cutLinesAtCaretsJoinsClipboard()
{
    QClipboard* cb = QApplication::clipboard();
    QVERIFY(cb);
    editor->setPlainText(QStringLiteral("aa\nbb\ncc"));
    altClick(editor, 1, 1); // carets on lines 0 and 1, none selected

    cb->setText(QStringLiteral("sentinel"), QClipboard::Clipboard);
    QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier);
    QCOMPARE(cb->text(QClipboard::Clipboard), QStringLiteral("aa\nbb")); // distinct lines
    QCOMPARE(editor->toPlainText(), QStringLiteral("cc")); // whole-line cut per caret
    // Both carets land at the start of the merged deleted block and stack-
    // fold (documented v1: stacked landings collapse in one action).
    QCOMPARE(editor->additionalCaretCount(), 0);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
}

void TestCodeEditor::pasteFansOutToAllCarets()
{
    QClipboard* cb = QApplication::clipboard();
    QVERIFY(cb);
    editor->setPlainText(QStringLiteral("hello world"));
    altClick(editor, 0, 6); // primary at 'w', extra at (0,0)

    // v1 divergence from VS Code: the SAME text lands at every caret; the
    // multi-line clipboard is never distributed one line per caret.
    cb->setText(QStringLiteral("12\n34"), QClipboard::Clipboard);
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("12\n34hello 12\n34world"));
    // The two inserts are 11 code units apart, so the carets land at (1,2)
    // (extra) and (2,2) (primary) — no stack fold this deep.
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 2}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{1, 2}}));
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("hello world")); // ONE step
    QCOMPARE(editor->additionalCaretCount(), 1); // the pre-action pair is back
}

void TestCodeEditor::undoRestoresAllCaretsOneStepPerPress()
{
    editor->setPlainText(QStringLiteral("ab\ncd"));
    altClick(editor, 1, 2); // primary (1,2), extra at (0,0)
    QTest::keyClick(editor, Qt::Key_X); // 'x' lands at 5 and 0
    QTest::keyClick(editor, Qt::Key_Return); // two presses = two undo steps
    QCOMPARE(editor->toPlainText(), QStringLiteral("x\nab\ncdx\n"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{3, 0}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{1, 0}}));

    editor->undo(); // the Enter step only
    QCOMPARE(editor->toPlainText(), QStringLiteral("xab\ncdx"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 3})); // caret before the Enter
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 1}}));

    editor->undo(); // the X step
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\ncd"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 2}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}}));
    QVERIFY(!editor->canUndo()); // exactly ONE step per multi-caret press
}

// --- M14 indentation + auto-indent -----------------------------------------

void TestCodeEditor::tabInsertsSpacesToNextStop()
{
    editor->setPlainText(QStringLiteral("x"));
    QCOMPARE(editor->tabStopWidth(), 4); // default stop (Monaco tabSize)
    QTest::keyClick(editor, Qt::Key_Tab); // col 0 -> stop at 4
    QCOMPARE(editor->toPlainText(), QStringLiteral("    x"));
    QTest::keyClick(editor, Qt::Key_Tab); // already ON a stop: full stop
    QCOMPARE(editor->toPlainText(), QStringLiteral("        x"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 8}));
    QVERIFY(editor->additionalCarets().isEmpty()); // Tab never conjures slots

    // The two unbracketed inserts coalesced into ONE burst step: undo
    // clears both and restores the caret where the burst began (col 0).
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    // Shift+Tab: no-op at col 0; from right of a stop boundary it removes
    // exactly one stop. Both spellings work (QTest sends Key_Backtab on
    // itself, real shift+Tab arrives as Key_Tab + the shift flag).
    QTest::keyClick(editor, Qt::Key_Backtab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x"));
    QTest::keyClick(editor, Qt::Key_Tab);
    QTest::keyClick(editor, Qt::Key_Tab);
    QTest::keyClick(editor, Qt::Key_Backtab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("    x"));
    QTest::keyClick(editor, Qt::Key_Tab, Qt::ShiftModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
}

void TestCodeEditor::tabRespectsCustomStopAndSelectionReplace()
{
    editor->setTabStopWidth(0); // clamped to 1 minimum
    QCOMPARE(editor->tabStopWidth(), 1);
    editor->setTabStopWidth(3);
    editor->setPlainText(QStringLiteral("x"));
    QTest::keyClick(editor, Qt::Key_Tab); // col 0 -> stop 3
    QCOMPARE(editor->toPlainText(), QStringLiteral("   x"));
    // From a NON-boundary column the pad only crosses the next boundary:
    // End parks the caret at visual col 4, stop grid 0/3/6 -> two spaces.
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("   x  "));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 6}));

    // Plain Tab REPLACES a single-line selection (typing semantics): the
    // pad is measured at the caret (active end at col 3 = a stop -> 3sp).
    editor->setPlainText(QStringLiteral("abcd"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier); // anchor 1, caret 3
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a   d"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
    QVERIFY(!editor->hasSelection());
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcd")); // ONE undo step
    QVERIFY(!editor->canUndo());

    // Shift+Tab is VS Code's "unindent": the touched WHOLE line only. With
    // no leading whitespace it is a no-op and the selection SURVIVES.
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier); // [2,3)
    QTest::keyClick(editor, Qt::Key_Backtab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcd"));
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("c"));

    // Mid-band stop math: col 1 with stop 3 pads to col 3 (two spaces).
    editor->clearSelection();
    editor->setPlainText(QStringLiteral("xy"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x  y"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));
}

void TestCodeEditor::blockIndentAndOutdentAcrossSelectionLines()
{
    // Selection (0,0)..(1,0): the caret sits at col 0 of line 1, so the
    // end-at-col-0 rule leaves line 1 untouched — only line 0 indents.
    editor->setPlainText(QStringLiteral("  two\nthree"));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Down, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("      two\nthree"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    QVERIFY(!editor->hasSelection()); // the block action consumes selections
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("  two\nthree")); // ONE step

    // Deeper selection (caret at col > 0) touches BOTH lines; Shift+Tab
    // then drops each line to the next lower stop boundary: 6 -> 4 (the
    // mid-band overshoot only), 4 -> 0 (a full stop from a boundary).
    editor->setPlainText(QStringLiteral("      six\n    four"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Down, Qt::ShiftModifier); // (0,2)..(1,2)
    QTest::keyClick(editor, Qt::Key_Backtab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("    six\nfour"));
    // Caret (1,2) sat INSIDE line 1's removed prefix: collapsed to col 0
    // of the edit, then shifted by line 0's delta (-2).
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));

    // End-at-col-0 convention again via selectAll: caret (2,1) at col > 0
    // DOES touch the last line.
    editor->setPlainText(QStringLiteral("a\nb\nc"));
    editor->selectAll(); // anchor (0,0) .. caret (2,1)
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("    a\n    b\n    c"));

    // A selection ending exactly at col 0 leaves that line alone (built by
    // Shift+Up from (2,0): the END on line 2 sits at col 0, the caret is
    // the (0,0) end — the exclusion looks at the end on the LAST line).
    editor->setPlainText(QStringLiteral("a\nb\nc"));
    editor->setPosition({2, 0});
    QTest::keyClick(editor, Qt::Key_Up, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Up, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("    a\n    b\nc"));

    // The stop follows the live tabStopWidth setting.
    editor->setTabStopWidth(2);
    editor->selectAll(); // caret (2,1): col > 0 touches line 2 again
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("      a\n      b\n  c"));
    editor->setTabStopWidth(4); // back to the default for later slots
}

void TestCodeEditor::multiCaretTabIndentsEachLineOneUndoStep()
{
    editor->setPlainText(QStringLiteral("line one\nline two"));
    editor->setPosition({0, 1}); // primary caret (0,1)
    altClick(editor, 1, 1); // clicked caret becomes primary, (0,1) demotes
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(),
             QStringLiteral("    line one\n    line two"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 5}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 5}}));
    QVERIFY(editor->canUndo());
    editor->undo(); // the whole multi-caret Tab is exactly ONE step
    QCOMPARE(editor->toPlainText(), QStringLiteral("line one\nline two"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 1}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 1}}));
    QVERIFY(!editor->canUndo()); // setPosition/alt+click record no history

    // Extra carets on ONE line still route through the block path: the
    // line is touched once (no double indent) and every caret shifts.
    editor->setPlainText(QStringLiteral("abcdefg"));
    editor->setPosition({0, 1});
    altClick(editor, 0, 4); // primary (0,4), extra (0,1)
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("    abcdefg"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 8}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 5}}));
}

void TestCodeEditor::shiftTabNoOpAtColZeroRecordsNothing()
{
    editor->setPlainText(QStringLiteral("x"));
    QTest::keyClick(editor, Qt::Key_Backtab);
    QVERIFY(!editor->canUndo()); // a no-op must not even create an empty group
    QVERIFY(!editor->canRedo());
}

void TestCodeEditor::enterAutoIndentCopiesIndentAndAddsLevel()
{
    // Enter on a whitespace-ended line copies the whitespace through.
    editor->setPlainText(QStringLiteral("foo "));
    QTest::keyClick(editor, Qt::Key_End); // setPlainText parks the caret at (0,0)
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo \n"));
    QTest::keyClick(editor, Qt::Key_Return); // the copied prefix repeats
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo \n\n"));

    editor->setPlainText(QStringLiteral("def f():"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return); // trailing ':' adds one stop
    QCOMPARE(editor->toPlainText(), QStringLiteral("def f():\n    "));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 4}));
    QTest::keyClicks(editor, "if x:");
    QTest::keyClick(editor, Qt::Key_Return); // nested colon: one more stop
    QCOMPARE(editor->toPlainText(), QStringLiteral("def f():\n    if x:\n        "));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 8}));

    // Copied leading whitespace, no opener: the indent just rides over.
    editor->setPlainText(QStringLiteral("        x = 1"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("        x = 1\n        "));
    // Opener detection skips trailing whitespace before the caret.
    editor->setPlainText(QStringLiteral("foo {   "));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo {   \n    "));
    // `{|` typed at EOL is the pair-split case: the implied closer moves
    // onto its own line below the child line.
    editor->setPlainText(QStringLiteral("foo {"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo {\n    \n}"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 4}));

    // Alt+Enter bypasses the policy entirely (documented escape hatch):
    // plain '\n' where plain Enter would have split the level in two.
    editor->setPlainText(QStringLiteral("def f():"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return, Qt::AltModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("def f():\n"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
}

void TestCodeEditor::enterSplitsEmptyPair()
{
    editor->setPlainText(QStringLiteral("foo {}"));
    editor->setPosition({0, 5}); // exactly inside `{`|`}` (`}` sits at col 5)
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo {\n    \n}"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 4}));
    QTest::keyClick(editor, Qt::Key_Return); // a bare child line copies
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo {\n    \n    \n}"));
    // `[]` splits when the caret hugs the OPENER at EOL (the payload
    // conjures the closer); a caret BEHIND the closer is a plain Enter.
    editor->setPlainText(QStringLiteral("[]"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("[]\n"));
    editor->setPlainText(QStringLiteral("["));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("[\n    \n]"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 4}));
    editor->setPlainText(QStringLiteral("(a)"));
    editor->setPosition({0, 2}); // caret NOT flush against '('
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("(a\n)"));
}

void TestCodeEditor::autoIndentDisableFlag()
{
    QVERIFY(editor->autoIndentEnabled()); // default ON
    editor->setAutoIndentEnabled(false);
    editor->setPlainText(QStringLiteral("def f():"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("def f():\n")); // plain '\n'
    editor->setAutoIndentEnabled(true);
    QTest::keyClick(editor, Qt::Key_End); // caret (1,0): line 1 is EMPTY
    QTest::keyClick(editor, Qt::Key_Return);
    // Enter at col 0 of an empty line stays plain (its own indent belongs
    // to the line it sits on): the level does NOT materialize from above.
    QCOMPARE(editor->toPlainText(), QStringLiteral("def f():\n\n"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 0}));
}

void TestCodeEditor::enterIsItsOwnUndoStepWithAutoIndent()
{
    // M3 regression guard under the new payload: Enter must break the
    // typing chain and stay a standalone undo step.
    editor->setPlainText(QString());
    QTest::keyClicks(editor, "ab");
    QTest::keyClick(editor, Qt::Key_Return);
    QTest::keyClicks(editor, "cd");
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\ncd"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab\n"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
}

void TestCodeEditor::tabChangesFocusIgnoresKey()
{
    QVERIFY(!editor->tabChangesFocus()); // default OFF
    editor->setTabChangesFocus(true);
    editor->setPlainText(QStringLiteral("x"));
    QKeyEvent tab(QEvent::KeyPress, Qt::Key_Tab, Qt::NoModifier,
                  QStringLiteral("\t")); // real Tab text, like X11 sends
    QCoreApplication::sendEvent(editor, &tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x")); // NO spaces...
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0})); // ...no caret move
    QVERIFY(!editor->canUndo());
    QVERIFY(!tab.isAccepted()); // and the key rides Qt's focus chain
    editor->setTabChangesFocus(false);
    QTest::keyClick(editor, Qt::Key_Tab);
    QCOMPARE(editor->toPlainText(), QStringLiteral("    x"));
}

// --- caret/mouse gestures (M15) --------------------------------------------

void TestCodeEditor::smartHomeTogglesIndentThenColZero()
{
    editor->setPlainText(QStringLiteral("    hello world\nplain\n   \n  bb"));

    editor->setPosition({0, 8});
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4})); // first non-blank
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0})); // then col 0
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4})); // position-derived toggle

    // Shift extends the selection across the hop.
    editor->setPosition({0, 15});
    QTest::keyClick(editor, Qt::Key_Home, Qt::ShiftModifier);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
    QCOMPARE(editor->selectedText(), QStringLiteral("hello world"));

    // Unindented line: Home is plain and IDEMPOTENT (first == col == 0).
    editor->setPosition({1, 5});
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));

    // Whitespace-only line: first non-blank is the EOL itself.
    editor->setPosition({2, 1});
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 3}));
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 0}));

    // Multi-caret: the policy applies per slot.
    editor->setPosition({0, 0});
    altClick(editor, 3, 4); // primary {3,4} (clicked), extra {0,0}
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{3, 2}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 4}}));
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{3, 0}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 0}}));
}

void TestCodeEditor::doubleClickSelectsWordRun()
{
    editor->setPlainText(QStringLiteral("let foo_bar = 42"));

    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, caretPixel(editor, 0, 5));
    QCOMPARE(editor->selectedText(), QStringLiteral("foo_bar"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 11}));

    // A far second double-click is a FRESH word (chain x-slop), never a
    // line selection: 11 cells >> max(8, ceil(cellWidth)).
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, caretPixel(editor, 0, 14));
    QCOMPARE(editor->selectedText(), QStringLiteral("42"));
    QCOMPARE(editor->additionalCaretCount(), 0);

    // A hit on the space between words selects the PURE space run (the
    // right-pivoted single-class range, not "word ").
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, caretPixel(editor, 0, 3));
    QCOMPARE(editor->selectedText(), QStringLiteral(" "));

    // Word-less spot (empty document): the double-click just re-places the
    // caret and selects nothing (Monaco parity).
    editor->setPlainText(QString());
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, caretPixel(editor, 0, 0));
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
}

void TestCodeEditor::multiClickLinesSelectWholeLinesAndGrow()
{
    editor->setPlainText(QStringLiteral("alpha\nbeta gamma\ngamma2"));
    const QPoint p = caretPixel(editor, 1, 1);

    // Two chained double-clicks at the SAME pixel = triple-click semantics
    // (Qt folds a fast click run into DblClick events; the detection rides
    // timestamps + the landing spot).
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->selectedText(), QStringLiteral("beta")); // first: the word
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->selectedText(), QStringLiteral("beta gamma\n")); // whole line + newline
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 0}));
    QCOMPARE(editor->additionalCaretCount(), 0);

    // 4th chained click grows the span to the next line; the last line
    // stops at EOL (there is no trailing newline to include).
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->selectedText(), QStringLiteral("beta gamma\ngamma2"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 6}));

    // 5th: at the document bottom the growth FLIPS upward.
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->selectedText(), QStringLiteral("alpha\nbeta gamma\ngamma2"));

    // A plain re-press of a grown line selection ARMS the M16 press-hold
    // (the selection survives the press for a possible text drag)...
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, p);
    QVERIFY(editor->hasSelection());
    // ...and the release without a drag finalizes the collapse: bare caret
    // at the release point, chain broken.
    QTest::mouseRelease(editor, Qt::LeftButton, Qt::NoModifier, p);
    QVERIFY(!editor->hasSelection());
    // So the next double-click starts over on the word (not the line).
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->selectedText(), QStringLiteral("beta"));
}

void TestCodeEditor::wordDragExtendsByWholeWords()
{
    editor->setPlainText(QStringLiteral("one two three four"));
    auto sendMove = [this](const QPoint& to) {
        const QPointF p(to);
        QMouseEvent move(QEvent::MouseMove, p, p, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
        QTEST_ASSERT(QApplication::sendEvent(editor, &move));
    };

    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, caretPixel(editor, 0, 1));
    QCOMPARE(editor->selectedText(), QStringLiteral("one"));

    // Drag right: crossing the space adds the WHOLE word at once.
    sendMove(caretPixel(editor, 0, 9)); // inside "three"
    QCOMPARE(editor->selectedText(), QStringLiteral("one two three"));

    // Back left across "three"'s edge: only whole words remain.
    sendMove(caretPixel(editor, 0, 5)); // inside "two"
    QCOMPARE(editor->selectedText(), QStringLiteral("one two"));
    // Inside the anchor word: the selection collapses back to the pins.
    sendMove(caretPixel(editor, 0, 1));
    QCOMPARE(editor->selectedText(), QStringLiteral("one"));

    const QPoint end = caretPixel(editor, 0, 1);
    const QPointF e(end);
    QMouseEvent release(QEvent::MouseButtonRelease, e, e, Qt::LeftButton, Qt::NoButton,
                        Qt::NoModifier);
    QTEST_ASSERT(QApplication::sendEvent(editor, &release));
    QCOMPARE(editor->selectedText(), QStringLiteral("one"));

    // Release disarms the gesture: the next held move is CHAR-wise (a
    // mid-word stop, no snap to the word edge).
    sendMove(caretPixel(editor, 0, 1));
    QCOMPARE(editor->selectedText(), QStringLiteral("o"));
}

void TestCodeEditor::ctrlDSelectsWordThenNextOccurrences()
{
    editor->setPlainText(QStringLiteral("foo bar foo baz\nfoo"));
    editor->setPosition({0, 0});

    // First press: the caret CONVERTS into its own word's selection
    // (VS Code parity: no duplicate slot parked on top of the caret).
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(editor->selectedText(), QStringLiteral("foo"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));
    QCOMPARE(editor->additionalCaretCount(), 0);

    // Next press: the next occurrence becomes a NEW SELECTED slot, and
    // additionalCarets() reports the slot caret = the match END.
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 11}}));
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier); // next line too: no wrap
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 11}, {1, 3}}));

    // Past the last occurrence: no-op WITH a selection (this was the last
    // match), never a wrap.
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(editor->additionalCaretCount(), 2);
    QCOMPARE(editor->selectedText(), QStringLiteral("foo"));

    // The new slots are REAL carets: typing replaces every selection in
    // one fan-out step...
    QTest::keyClick(editor, Qt::Key_X);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x bar x baz\nx"));
    // ...which undo restores in one step.
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo bar foo baz\nfoo"));
}

void TestCodeEditor::ctrlDEdgeCases()
{
    // Empty document: wordless caret, nothing to add, nothing crashes.
    editor->setPlainText(QString());
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier);
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->additionalCaretCount(), 0);

    // Caret MID-word (not at the word start): the word becomes the search
    // target (one contiguous Word-class run is ONE word in the M2 model,
    // so "xfooz" would be a single word) and the next occurrence lands as
    // an extra slot; the primary caret itself stays unselected.
    editor->setPlainText(QStringLiteral("fooz fooz"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 9}}));
    QVERIFY(!editor->hasSelection());

    // Whitespace under the caret: the PURE space run is the word (right
    // pivot), and the caret at its start converts like any other word.
    editor->setPlainText(QStringLiteral("foo bar foo"));
    editor->setPosition({0, 3});
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(editor->selectedText(), QStringLiteral(" "));
    QCOMPARE(editor->additionalCaretCount(), 0);
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 8}}));

    // Multi-line primary selection: v1 degrades to the caret's word; the
    // hit at the selection's own end line becomes an extra slot, and past
    // it Ctrl+D is a no-op.
    editor->setPlainText(QStringLiteral("aa foo\nfoo bb"));
    dragSelect(editor, caretPixel(editor, 0, 3), caretPixel(editor, 1, 0));
    QCOMPARE(editor->selectedText(), QStringLiteral("foo\n"));
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{1, 3}}));
    QTest::keyClick(editor, Qt::Key_D, Qt::ControlModifier);
    QCOMPARE(editor->additionalCaretCount(), 1);

    // Alt+D is NOT Ctrl+D: the chord stays unclaimed chrome.
    editor->setPlainText(QStringLiteral("foo foo"));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_D, Qt::AltModifier);
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->additionalCaretCount(), 0);
}

// --- context menu + text DnD (M16) ------------------------------------------

void TestCodeEditor::contextMenuPlacementKeepsOrMovesCaret()
{
    MenuProbe probe;
    probe.resize(600, 400);
    probe.setPlainText(QStringLiteral("hello world"));
    dragSelect(&probe, caretPixel(&probe, 0, 0), caretPixel(&probe, 0, 5)); // "hello"
    QCOMPARE(probe.selectedText(), QStringLiteral("hello"));

    // Right-click STRICTLY inside the live selection: the selection stands,
    // the caret stays put (the menu then acts on it).
    probe.prepareContextMenuAt(caretPixel(&probe, 0, 2));
    QVERIFY(probe.hasSelection());
    QCOMPARE(probe.selectedText(), QStringLiteral("hello"));
    QCOMPARE(probe.position(), (qmn::view::TextPosition{0, 5}));

    // Also AT the selection's left edge: the menu gate is INCLUSIVE of both
    // ends (wider than the left-drag arm, which needs interior room).
    probe.prepareContextMenuAt(caretPixel(&probe, 0, 0));
    QVERIFY(probe.hasSelection());
    QCOMPARE(probe.selectedText(), QStringLiteral("hello"));

    // Outside the selection: the caret is re-placed first (Qt convention).
    probe.prepareContextMenuAt(caretPixel(&probe, 0, 9));
    QVERIFY(!probe.hasSelection());
    QCOMPARE(probe.position(), (qmn::view::TextPosition{0, 9}));
}

void TestCodeEditor::contextMenuChromeGuardsSkipMenu()
{
    editor->setPlainText(QStringLiteral("hello world"));
    editor->setPosition({0, 3});

    // These are the ONLY real context events an offscreen test may send: the
    // chrome guards return BEFORE QMenu::exec (which blocks forever here).
    // Overview ruler strip: like the ruler press guard, no caret, no menu.
    QPoint rulerPt(editor->width() - CodeEditor::kOverviewRulerWidth / 2,
                   editor->padding() + editor->lineHeight() / 2);
    QContextMenuEvent e1(QContextMenuEvent::Mouse, rulerPt, rulerPt);
    QVERIFY(QApplication::sendEvent(editor, &e1));
    QVERIFY(e1.isAccepted());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3})); // unmoved
    QVERIFY(editor->findChildren<QMenu*>().isEmpty());

    // Fold zone at the gutter's right edge: same guard.
    const int fz = editor->foldZoneWidth();
    QVERIFY(fz > 0);
    QPoint zonePt(editor->contentLeft() - fz / 2,
                  editor->padding() + editor->lineHeight() / 2);
    QContextMenuEvent e2(QContextMenuEvent::Mouse, zonePt, zonePt);
    QVERIFY(QApplication::sendEvent(editor, &e2));
    QVERIFY(e2.isAccepted());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));
    QVERIFY(editor->findChildren<QMenu*>().isEmpty());
}

void TestCodeEditor::contextMenuActionsMirrorChords()
{
    MenuProbe probe;
    probe.resize(600, 400);
    probe.setPlainText(QStringLiteral("abc\ndef"));
    probe.setPosition({0, 0});

    // init() left the clipboard empty: Paste gates on it, the rest stay
    // ENABLED without a selection (they do the whole-line cut/copy the Ctrl
    // chords already implement — M1b parity).
    QMenu* menu = probe.createContextMenu();
    QAction* cut = menuAction(menu, QStringLiteral("Cut"));
    QAction* copy = menuAction(menu, QStringLiteral("Copy"));
    QAction* paste = menuAction(menu, QStringLiteral("Paste"));
    QAction* all = menuAction(menu, QStringLiteral("Select All"));
    QVERIFY(cut && copy && paste && all);
    QVERIFY(cut->isEnabled() && copy->isEnabled() && all->isEnabled());
    QVERIFY(!paste->isEnabled());

    cut->trigger(); // no selection: line cut of "abc\n" (Monaco semantics)
    QCOMPARE(probe.toPlainText(), QStringLiteral("def"));
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("abc\n"));
    delete menu;

    // Fresh menu: Paste is now offered; triggering it re-inserts the cut line.
    QMenu* menu2 = probe.createContextMenu();
    // Re-fetch ALL actions from menu2: delete menu destroyed menu1's
    // actions with it (QMenu owns them), so any stale QAction* would be a
    // dangling deref (freed-heap reuse only shows up as a crash, as the
    // paired-run segfault at QAction::activate proved).
    paste = menuAction(menu2, QStringLiteral("Paste"));
    QVERIFY(paste && paste->isEnabled());
    paste->trigger();
    QCOMPARE(probe.toPlainText(), QStringLiteral("abc\ndef"));
    QCOMPARE(probe.position(), (qmn::view::TextPosition{1, 0})); // caret after "abc\n"

    all = menuAction(menu2, QStringLiteral("Select All"));
    all->trigger();
    QCOMPARE(probe.selectedText(), probe.toPlainText());
    copy = menuAction(menu2, QStringLiteral("Copy"));
    QVERIFY(copy && copy->isEnabled());
    copy->trigger();
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             probe.toPlainText());
    delete menu2;
}

void TestCodeEditor::pressInsideSelectionHoldsForDrag()
{
    editor->setPlainText(QStringLiteral("abcdefgh"));
    dragSelect(editor, caretPixel(editor, 0, 1), caretPixel(editor, 0, 4)); // [1,4) "bcd"
    QCOMPARE(editor->selectedText(), QStringLiteral("bcd"));

    // A plain press STRICTLY inside the live selection does not collapse it...
    const QPoint in = caretPixel(editor, 0, 2);
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, in);
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("bcd"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4})); // caret untouched

    // ...moves under startDragDistance are swallowed (held, not resized)...
    const QPoint nudge = in + QPoint(2, 0); // 2 px: well under the drag start
    const QPointF np(nudge);
    QMouseEvent move(QEvent::MouseMove, np, np, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &move));
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("bcd"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));

    // ...and a release that never grew into a drag collapses AT the release
    // point (still col 2: the nearest-edge walk-back floors the nudge).
    QTest::mouseRelease(editor, Qt::LeftButton, Qt::NoModifier, nudge);
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
}

void TestCodeEditor::dragGestureOffscreenIsPayloadSafe()
{
    editor->setPlainText(QStringLiteral("abcdefgh"));
    editor->show(); // the QDrag path mirrors the shown-widget measurement
    dragSelect(editor, caretPixel(editor, 0, 1), caretPixel(editor, 0, 4)); // [1,4) "bcd"
    QCOMPARE(editor->selectedText(), QStringLiteral("bcd"));

    const QPoint from = caretPixel(editor, 0, 2);
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, from);
    QVERIFY(editor->hasSelection());

    // Past startDragDistance the real QDrag::exec runs; offscreen it returns
    // NoAction synchronously and delivers nothing (measured), so the editor
    // must come out unscathed: no edit, nothing undoable, and the SOURCE
    // selection survives (Copy is the effective action offscreen).
    const QPoint to = caretPixel(editor, 0, 7);
    const QPointF tp(to);
    QMouseEvent move(QEvent::MouseMove, tp, tp, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &move));
    QTest::mouseRelease(editor, Qt::LeftButton, Qt::NoModifier, to);

    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefgh"));
    QVERIFY(!editor->canUndo());
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("bcd"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
}

void TestCodeEditor::dropTextInsertsAtDropPoint()
{
    editor->setPlainText(QStringLiteral("abcdefgh"));

    QMimeData md;
    md.setText(QStringLiteral("P\r\nQ")); // CRLF must be sanitized (paste parity)
    QVERIFY(sendDropAt(editor, caretPixel(editor, 0, 4), Qt::CopyAction, md));
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdP\nQefgh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 1})); // caret at inserted end

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier); // one undo for the whole drop
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefgh"));

    // A urls payload IS text to Qt (QMimeData::text() mirrors the stored
    // uri-list), so the editor takes it — the classic fallback that lands
    // a file-manager drop's path as plain text.
    QMimeData urls;
    urls.setUrls({QUrl(QStringLiteral("https://qt.io"))});
    QVERIFY(sendDropAt(editor, caretPixel(editor, 0, 2), Qt::CopyAction, urls));
    QCOMPARE(editor->toPlainText(), QStringLiteral("abhttps://qt.iocdefgh"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefgh"));

    // Empty text: the format IS present (hasText), so the drag is accepted,
    // but there is nothing to insert — no edit, not even an empty undo step.
    QMimeData empty;
    empty.setText(QString());
    QVERIFY(sendDropAt(editor, caretPixel(editor, 0, 2), Qt::CopyAction, empty));
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefgh"));
    QVERIFY(!editor->canUndo());

    // A drop over the gutter clamps to the nearest text edge, just like a
    // click does (positionAt), landing the insert at the line start.
    QMimeData hash;
    hash.setText(QStringLiteral("#"));
    sendDropAt(editor, QPoint(editor->contentLeft() - 30,
                              editor->padding() + editor->lineHeight() / 2),
               Qt::CopyAction, hash);
    QCOMPARE(editor->toPlainText(), QStringLiteral("#abcdefgh"));
}

void TestCodeEditor::dropMoveMarkerMovesSelection()
{
    QMimeData md;
    md.setText(QStringLiteral("bcd"));
    md.setData(QStringLiteral("application/x-qmn-selection"), moveMarkerFor(editor, 1, 4));
    const auto rearm = [this] {
        editor->setPlainText(QStringLiteral("abcdefgh"));
        dragSelect(editor, caretPixel(editor, 0, 1), caretPixel(editor, 0, 4)); // [1,4) "bcd"
    };

    // (a) move right (drop after the source): ONE bracketed step remaps
    // "a|bcd|efgh" -> "aef|bcd|gh", caret parked at the moved block's end.
    rearm();
    sendDropAt(editor, caretPixel(editor, 0, 6), Qt::MoveAction, md);
    QCOMPARE(editor->toPlainText(), QStringLiteral("aefbcdgh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 6}));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier); // undo kills BOTH halves
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefgh"));

    // (b) move left (drop before the source): "bcdaefgh".
    rearm();
    sendDropAt(editor, caretPixel(editor, 0, 0), Qt::MoveAction, md);
    QCOMPARE(editor->toPlainText(), QStringLiteral("bcdaefgh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));

    // (c) drop INSIDE the dragged range: the drop point is swallowed by the
    // source, so nothing moves — a text-preserving no-op whose caret lands
    // at the source start (the same landing boundary drops take via the
    // remap table; overlapping del+ins never reaches applyBlockEdits).
    rearm();
    sendDropAt(editor, caretPixel(editor, 0, 2), Qt::MoveAction, md);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefgh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
}

void TestCodeEditor::dropIgnoresForeignAndCopyVariants()
{
    const auto selectBcd = [this] {
        editor->setPlainText(QStringLiteral("abcdefgh"));
        dragSelect(editor, caretPixel(editor, 0, 1), caretPixel(editor, 0, 4)); // [1,4) "bcd"
    };
    editor->setPlainText(QStringLiteral("abcdefgh")); // make the widget address real
    selectBcd();

    // Foreign source id (a sibling editor, or a copy round-tripped through
    // an external app): those offsets belong to ANOTHER buffer, so the drop
    // degrades to a plain copy — nothing gets deleted.
    QMimeData foreign;
    foreign.setText(QStringLiteral("bcd"));
    foreign.setData(QStringLiteral("application/x-qmn-selection"),
                    QByteArrayLiteral("deadbeef:1:4"));
    sendDropAt(editor, caretPixel(editor, 0, 6), Qt::MoveAction, foreign);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefbcdgh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 9})); // caret at copied end

    // Own marker + Copy action (Ctrl modified the drag): the action gate
    // makes it a copy even though the marker would pass.
    selectBcd();
    QMimeData own;
    own.setText(QStringLiteral("bcd"));
    own.setData(QStringLiteral("application/x-qmn-selection"), moveMarkerFor(editor, 1, 4));
    sendDropAt(editor, caretPixel(editor, 0, 6), Qt::CopyAction, own);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefbcdgh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 9}));

    // Own marker + Move, but the live selection no longer matches the marker
    // (caret collapsed after the drag armed): the offsets cannot be trusted,
    // so this too degrades to a copy.
    selectBcd();
    editor->setPosition({0, 4}); // collapse the selection the marker names
    sendDropAt(editor, caretPixel(editor, 0, 6), Qt::MoveAction, own);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefbcdgh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 9}));
}

void TestCodeEditor::dragMoveAutoscrolls()
{
    QStringList lines;
    for (int i = 0; i < 100; ++i)
        lines << QStringLiteral("line %1").arg(i, 3);
    editor->setPlainText(lines.join(QLatin1Char('\n')));

    QMimeData md;
    md.setText(QStringLiteral("x"));
    const int lh = editor->lineHeight();

    // QDragMoveEvent/DropEvent are routed by QApplication::notify to the
    // QDragManager's CURRENT TARGET — which only an accepted DragEnter
    // sets (and a Drop clears). So synthetic drag-moves MUST be preceded
    // by a DragEnter send, or notify discards them before the widget ever
    // sees them (measured with Qt 6.12).
    QDragEnterEvent enter(QPoint(editor->width() - 1, editor->height() + 5),
                          Qt::CopyAction, &md, Qt::LeftButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &enter));
    QVERIFY(enter.isAccepted());

    // Past the bottom edge: one line of scroll per drag-move event, and the
    // payload stays accepted — dragMoveEvent rides the same edge logic the
    // selection drag uses (edgeAutoScroll).
    QDragMoveEvent down(QPoint(editor->width() - 1, editor->height() + 5),
                        Qt::CopyAction, &md, Qt::LeftButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &down));
    QVERIFY(down.isAccepted());
    QCOMPARE(editor->verticalScrollOffset(), lh);

    // Past the top edge: it scrolls back out.
    QDragMoveEvent up(QPoint(10, -5), Qt::CopyAction, &md, Qt::LeftButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &up));
    QVERIFY(up.isAccepted());
    QCOMPARE(editor->verticalScrollOffset(), 0);

    // A non-text payload is refused even at the move stage (dragEnter parity).
    QMimeData bin;
    bin.setData(QStringLiteral("application/x-qmn-binary"), QByteArray("1"));
    QDragMoveEvent noText(QPoint(10, 10), Qt::CopyAction, &bin, Qt::LeftButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &noText));
    QVERIFY(!noText.isAccepted());

    // DragLeave ends the gesture and (via notify) clears the manager's
    // target, so no stale routing state leaks into later tests.
    QDragLeaveEvent leave;
    QApplication::sendEvent(editor, &leave);
}

void TestCodeEditor::dropCaretTracksDragTarget()
{
    // Numeric pixel proof of the drop-target caret (no vision here): park
    // it on an EMPTY line whose band holds zero other ink (the real caret
    // never leaves {0,0}), and scan the band for exact-Text-color pixels:
    // a solid 2px x lh bar, unblinking by construction, so grabs are
    // deterministic. Lines 1+2 of the doc are empty for exactly that.
    editor->setPlainText(QStringLiteral("abcdefgh\n\n"));
    editor->setPosition({0, 0});
    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    const QRgb ink = editor->palette().color(QPalette::Text).rgb();
    const int scanL = editor->contentLeft(); // the bar at col 0 lands here
    const int scanR = scanL + int(6 * editor->cellWidth());
    auto inkInBand = [&](int line) { // {count, leftmostX} over the line band
        const QImage img = editor->grab().toImage();
        int n = 0, left = -1;
        for (int x = scanL; x < scanR; ++x)
            for (int y = pad + line * lh; y < pad + (line + 1) * lh; ++y)
                if (img.pixel(x, y) == ink) {
                    ++n;
                    if (left < 0)
                        left = x;
                }
        return std::make_pair(n, left);
    };
    QCOMPARE(inkInBand(1).first, 0); // baseline: clean bands, no mark
    QCOMPARE(inkInBand(2).first, 0);

    QMimeData md;
    md.setText(QStringLiteral("Z"));

    // DragEnter already shows the mark: full-height bar at the positionAt
    // clamp of the drag point (empty line -> col 0 -> contentLeft).
    const QPoint at1(caretPixel(editor, 1, 0));
    QDragEnterEvent enter(at1, Qt::CopyAction, &md, Qt::LeftButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &enter));
    QVERIFY(enter.isAccepted());
    QCOMPARE(inkInBand(1).first, 2 * lh);
    QCOMPARE(inkInBand(1).second, scanL);

    // A drag-move RELOCATES it (never doubles it): old band clean again.
    const QPoint at2(caretPixel(editor, 2, 0));
    QDragMoveEvent move(at2, Qt::CopyAction, &md, Qt::LeftButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &move));
    QVERIFY(move.isAccepted());
    QCOMPARE(inkInBand(1).first, 0);
    QCOMPARE(inkInBand(2).first, 2 * lh);
    QCOMPARE(inkInBand(2).second, scanL);

    // Drag off: the dragLeaveEvent override clears the mark (QWidget's
    // default impl ignored the event, and the bar would linger forever).
    QDragLeaveEvent leave;
    QVERIFY(QApplication::sendEvent(editor, &leave));
    QVERIFY(leave.isAccepted());
    QCOMPARE(inkInBand(2).first, 0);

    // And the drop itself clears it too — proven with an ACCEPTED-but-
    // EMPTY-text payload (hasText, nothing to insert) so no text ink
    // pollutes the band and the model stays untouched for the undo check.
    QMimeData empty;
    empty.setText(QString());
    QVERIFY(sendDropAt(editor, caretPixel(editor, 2, 0), Qt::CopyAction, empty));
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefgh\n\n"));
    QVERIFY(!editor->canUndo());
    QCOMPARE(inkInBand(2).first, 0);
}

void TestCodeEditor::shiftAtDropCopiesInsteadOfMoves()
{
    // Shift held at drop forces a COPY even when the drop carries THIS
    // editor's own live move marker (the marker+Move shape that
    // dropMoveMarkerMovesSelection moves). Offscreen exec never delivers
    // a drop, so the source-side delete can never arm in tests — the
    // model-level copy IS the observable half of the feature.
    editor->setPlainText(QStringLiteral("abcdefgh")); // make THIS address the marked one
    QMimeData md;
    md.setText(QStringLiteral("bcd"));
    md.setData(QStringLiteral("application/x-qmn-selection"), moveMarkerFor(editor, 1, 4));
    const auto rearm = [this] {
        editor->setPlainText(QStringLiteral("abcdefgh"));
        dragSelect(editor, caretPixel(editor, 0, 1), caretPixel(editor, 0, 4)); // [1,4) "bcd"
    };

    // Own marker + Move + Shift -> copy: source stays put, one undo step.
    rearm();
    QVERIFY(sendDropAt(editor, caretPixel(editor, 0, 6), Qt::MoveAction, md, Qt::ShiftModifier));
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefbcdgh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 9})); // caret at copied end
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefgh"));

    // The very same events WITHOUT Shift: still a MOVE (the new gate must
    // not leak into the normal path).
    rearm();
    sendDropAt(editor, caretPixel(editor, 0, 6), Qt::MoveAction, md);
    QCOMPARE(editor->toPlainText(), QStringLiteral("aefbcdgh"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefgh"));

    // Own marker + Copy-proposed + Shift: the shape Qt's X11/Wayland
    // sources already invert to for Shift drags — stays a plain copy.
    rearm();
    sendDropAt(editor, caretPixel(editor, 0, 6), Qt::CopyAction, md, Qt::ShiftModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefbcdgh"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 9}));

    // Shift cannot arm a move the marker never could (foreign id -> copy
    // with or without it).
    rearm();
    QMimeData foreign;
    foreign.setText(QStringLiteral("bcd"));
    foreign.setData(QStringLiteral("application/x-qmn-selection"),
                    QByteArrayLiteral("deadbeef:1:4"));
    sendDropAt(editor, caretPixel(editor, 0, 6), Qt::MoveAction, foreign, Qt::ShiftModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdefbcdgh"));
}

// --- M17 code font + zoom ----------------------------------------------------

void TestCodeEditor::setCodeFontRebuildsMetricsAndGeometry()
{
    editor->setPlainText(QStringLiteral("hello world"));

    const double cw1 = editor->cellWidth();
    const int lh1 = editor->lineHeight();
    QVERIFY(cw1 > 0.0);
    QVERIFY(lh1 > 0);

    // A font exactly 2x the shipped pixel size: codeFont() reports the BASE,
    // QWidget::font() mirrors the effective font, and the no-hinting design
    // advances make the cell width scale (essentially) linearly.
    QFont dbl = editor->codeFont();
    QVERIFY(dbl.pixelSize() >= 8);
    dbl.setPixelSize(dbl.pixelSize() * 2);
    editor->setCodeFont(dbl);
    QCOMPARE(editor->codeFont().pixelSize(), dbl.pixelSize());
    QCOMPARE(editor->font().pixelSize(), dbl.pixelSize());
    const double cw2 = editor->cellWidth();
    const int lh2 = editor->lineHeight();
    QVERIFY(cw2 > cw1 * 1.5);
    QVERIFY(qAbs(cw2 - 2.0 * cw1) < 0.05); // exact linear scaling of advances
    QVERIFY(lh2 >= lh1 * 2 - 2 && lh2 <= lh1 * 2 + 2);

    // Geometry proof: the caret pixel of a DEEP column round-trips through
    // positionAt with the NEW metrics. A stale geo cache (the font is NOT in
    // the cache key!) or skipped re-measurement lands on the wrong column.
    const int deep = 20;
    editor->resize(800, 400);
    editor->setPlainText(QString(deep + 5, QLatin1Char('a')));
    QCOMPARE(editor->positionAt(caretPixel(editor, 0, deep)).col, deep);
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      caretPixel(editor, 0, deep));
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, deep);

    // Undoing the font change restores the OLD metrics exactly — the same
    // QFont measures deterministically, and the caches get wiped again.
    QFont base = editor->codeFont();
    base.setPixelSize(base.pixelSize() / 2);
    editor->setCodeFont(base);
    QCOMPARE(editor->cellWidth(), cw1);
    QCOMPARE(editor->lineHeight(), lh1);
    QCOMPARE(editor->positionAt(caretPixel(editor, 0, deep)).col, deep);
}

void TestCodeEditor::zoomFactorClampsAndSyncsWidgetFont()
{
    editor->setCodeFont([&] { QFont f = editor->codeFont();
                                f.setPixelSize(20); return f; }());
    QCOMPARE(editor->codeFont().pixelSize(), 20);
    QCOMPARE(editor->zoomFactor(), 1.0);
    QCOMPARE(editor->font().pixelSize(), 20);

    // Steps multiply by 5/4 — exact in binary from 1.0, so these QCOMPAREs
    // of doubles are safe (no 0.8-style round-trips in this chain).
    editor->zoomIn();
    QCOMPARE(editor->zoomFactor(), 1.25);
    QCOMPARE(editor->font().pixelSize(), 25); // qRound(20*1.25)
    editor->zoomIn();
    QCOMPARE(editor->zoomFactor(), 1.5625);
    QCOMPARE(editor->font().pixelSize(), 31); // qRound(31.25)
    editor->zoomOut();
    QCOMPARE(editor->zoomFactor(), 1.25);
    QCOMPARE(editor->zoomFactor(), CodeEditor::kZoomFactorStep);
    editor->resetZoom();
    QCOMPARE(editor->zoomFactor(), 1.0);
    QCOMPARE(editor->font().pixelSize(), 20);

    // Clamping: out-of-range requests clamp to the published bounds and the
    // single-step chords stop at them too.
    editor->setZoomFactor(99.0);
    QCOMPARE(editor->zoomFactor(), CodeEditor::kZoomFactorMax);
    QCOMPARE(editor->font().pixelSize(), 80); // qRound(20*4)
    editor->zoomIn();
    QCOMPARE(editor->zoomFactor(), CodeEditor::kZoomFactorMax);
    editor->setZoomFactor(0.001);
    QCOMPARE(editor->zoomFactor(), CodeEditor::kZoomFactorMin);
    QCOMPARE(editor->font().pixelSize(), 5); // qRound(20*0.25)
    editor->zoomOut();
    QCOMPARE(editor->zoomFactor(), CodeEditor::kZoomFactorMin);
    editor->zoomIn();
    QCOMPARE(editor->zoomFactor(), 0.3125); // 0.25*1.25, exact

    // Zooming NEVER touches the base: codeFont() keeps telling the truth.
    QCOMPARE(editor->codeFont().pixelSize(), 20);

    // A font step that rounds to the SAME effective pixels lands us at the
    // clamp boundary anyway; the early-return is about the FACTOR being
    // unchanged, and applyCodeFont's comment documents why a same-rounded
    // factor change is safe to skip (QWidget fires no FontChange then).
    editor->resetZoom();
    QCOMPARE(editor->font().pixelSize(), 20);
    QCOMPARE(editor->zoomFactor(), 1.0);
    QCOMPARE(editor->codeFont().pixelSize(), 20);
}

void TestCodeEditor::zoomChordsZoomAndReset()
{
    editor->setPlainText(QStringLiteral("plain text"));
    editor->resetZoom();
    const double f1 = editor->zoomFactor();
    QCOMPARE(f1, 1.0);

    // The canonical Ctrl+= ...
    QTest::keyClick(editor, Qt::Key_Equal, Qt::ControlModifier);
    QCOMPARE(editor->zoomFactor(), 1.25);
    // ... the Shifted spelling Ctrl++ that real keyboards deliver ...
    QTest::keyClick(editor, Qt::Key_Plus, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(editor->zoomFactor(), 1.5625);
    // ... Ctrl+- down ...
    QTest::keyClick(editor, Qt::Key_Minus, Qt::ControlModifier);
    QCOMPARE(editor->zoomFactor(), 1.25);
    // ... and the Shifted Ctrl+_ spelling.
    QTest::keyClick(editor, Qt::Key_Underscore, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(editor->zoomFactor(), 1.0);

    // Ctrl+0 resets from wherever the zoom stood (Key_0 and the numpad's
    // Key_Period code — Qt has no Kp* constants, the numpad reuses these).
    QTest::keyClick(editor, Qt::Key_Equal, Qt::ControlModifier);
    QTest::keyClick(editor, Qt::Key_Equal, Qt::ControlModifier);
    QVERIFY(editor->zoomFactor() > 1.0);
    QTest::keyClick(editor, Qt::Key_0, Qt::ControlModifier);
    QCOMPARE(editor->zoomFactor(), 1.0);
    QTest::keyClick(editor, Qt::Key_Equal, Qt::ControlModifier);
    QTest::keyClick(editor, Qt::Key_Period, Qt::ControlModifier);
    QCOMPARE(editor->zoomFactor(), 1.0);

    // Keypad modifier sprinkles (NumLock) must not break the chords.
    QTest::keyClick(editor, Qt::Key_Equal, Qt::ControlModifier | Qt::KeypadModifier);
    QCOMPARE(editor->zoomFactor(), 1.25);
    QTest::keyClick(editor, Qt::Key_Period,
                    Qt::ControlModifier | Qt::KeypadModifier);
    QCOMPARE(editor->zoomFactor(), 1.0);

    // Unclaimed variants fall through untouched: Ctrl+Alt combos stay free
    // chrome, and plain Ctrl+= without Alt claims, but the bare keys keep
    // TYPING (a lone '=' must land in the document, not zoom).
    QTest::keyClick(editor, Qt::Key_Equal, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(editor->zoomFactor(), 1.0);
    QTest::keyClick(editor, Qt::Key_Minus, Qt::ControlModifier | Qt::AltModifier);
    QCOMPARE(editor->zoomFactor(), 1.0);
    editor->setPlainText(QString());
    QTest::keyClick(editor, Qt::Key_Equal); // no Ctrl: types '='
    QCOMPARE(editor->toPlainText(), QStringLiteral("="));
    QCOMPARE(editor->zoomFactor(), 1.0);
}

void TestCodeEditor::ctrlWheelZoomsAndPlainWheelScrolls()
{
    editor->resize(500, 300);
    QString text;
    for (int i = 0; i < 200; ++i)
        text += QStringLiteral("line %1\n").arg(i);
    editor->setPlainText(text);
    editor->resetZoom();

    auto wheel = [&](int dy, Qt::KeyboardModifiers mods) {
        const QPointF p(200, 150);
        // Qt 6.12 has ONE public ctor (the old Orientation overload is gone,
        // measured): pass phase+inverted and let source/device default —
        // an explicit null device SEGFAULTS the QSinglePointEvent ctor on
        // offscreen (measured), the primary pointing device is a dummy there.
        QWheelEvent ev(p, p, QPoint(0, 0), QPoint(0, dy), Qt::NoButton, mods,
                       Qt::ScrollUpdate, false);
        QApplication::sendEvent(editor, &ev);
    };

    // Ctrl+wheel UP zooms the FONT in, one notch = one step, and the
    // viewport must not scroll (this is the whole point of the guard).
    const int scroll0 = editor->verticalScrollOffset();
    wheel(120, Qt::ControlModifier);
    QCOMPARE(editor->zoomFactor(), 1.25);
    QCOMPARE(editor->verticalScrollOffset(), scroll0);
    wheel(120, Qt::ControlModifier);
    QCOMPARE(editor->zoomFactor(), 1.5625);
    QCOMPARE(editor->verticalScrollOffset(), scroll0);
    // Ctrl+wheel DOWN mirrors it.
    wheel(-120, Qt::ControlModifier);
    QCOMPARE(editor->zoomFactor(), 1.25);
    QCOMPARE(editor->verticalScrollOffset(), scroll0);
    editor->resetZoom();
    QCOMPARE(editor->zoomFactor(), 1.0);

    // Sub-notch trackpad deltas ACCUMULATE to whole steps.
    wheel(24, Qt::ControlModifier);
    wheel(24, Qt::ControlModifier);
    wheel(24, Qt::ControlModifier); // 72: no step yet
    QCOMPARE(editor->zoomFactor(), 1.0);
    wheel(24, Qt::ControlModifier); // 96
    wheel(24, Qt::ControlModifier); // 120: ONE step
    QCOMPARE(editor->zoomFactor(), 1.25);

    // A plain wheel RESETS the accumulator (the leftover 0..119 must not
    // leak across into the next ctrl gesture).
    wheel(60, Qt::ControlModifier); // acc 60
    wheel(-120, Qt::NoModifier);    // plain: scrolls, resets acc
    QVERIFY(editor->verticalScrollOffset() > scroll0);
    const double fAcc = editor->zoomFactor();
    wheel(80, Qt::ControlModifier); // would have hit 140 without the reset
    QCOMPARE(editor->zoomFactor(), fAcc);
    wheel(40, Qt::ControlModifier); // 80+40 == 120: exactly one step now
    QCOMPARE(editor->zoomFactor(), fAcc * 1.25);

    // Runaway-gesture cap: one event, however many notches, steps at most 5
    // — and the factor clamp catches it anyway (1.25^6 of this chain > 4).
    wheel(12000, Qt::ControlModifier);
    QCOMPARE(editor->zoomFactor(), CodeEditor::kZoomFactorMax);

    // Plain wheel scrolls the view and zooms NOTHING.
    editor->resetZoom();
    const int before = editor->verticalScrollOffset();
    wheel(-120, Qt::NoModifier);
    QCOMPARE(editor->zoomFactor(), 1.0);
    QVERIFY(editor->verticalScrollOffset() > before);
}

void TestCodeEditor::zoomScalesChromeAndHitTesting()
{
    // Ten lines -> the gutter's digit column is exactly 2 cells wide; all
    // chrome geometry derives LIVE from cellWidth_, no extra invalidation.
    QString text;
    for (int i = 0; i < 12; ++i)
        text += QStringLiteral("0123456789\n");
    editor->setPlainText(text);
    editor->resetZoom();
    editor->resize(600, 400);

    const double cw1 = editor->cellWidth();
    const int gutter1 = editor->gutterWidth();
    const int zone1 = editor->foldZoneWidth();
    QCOMPARE(zone1, std::max(10, qRound(2.2 * cw1))); // the live formula
    const int left1 = editor->contentLeft();
    QCOMPARE(left1, editor->padding() + gutter1);

    editor->zoomIn();
    editor->zoomIn();
    QCOMPARE(editor->zoomFactor(), 1.5625);
    const double cw2 = editor->cellWidth();
    QVERIFY(cw2 > cw1);
    // The fold zone re-derives from the NEW cell width (the old constant
    // would be a stale-geometry tripwire); the gutter and the content edge
    // follow it, and the caret grid follows the gutter: deep-column clicks
    // still round-trip after zoom.
    QCOMPARE(editor->foldZoneWidth(), std::max(10, qRound(2.2 * cw2)));
    QVERIFY(editor->gutterWidth() > gutter1);
    QCOMPARE(editor->contentLeft(), editor->padding() + editor->gutterWidth());
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      caretPixel(editor, 0, 9));
    QCOMPARE(editor->position().col, 9);
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      caretPixel(editor, 5, 3));
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 3);

    editor->resetZoom();
    QCOMPARE(editor->cellWidth(), cw1);
    QCOMPARE(editor->gutterWidth(), gutter1);
    QCOMPARE(editor->foldZoneWidth(), zone1);
}

void TestCodeEditor::externalSetFontRebasesBaseAndZoom()
{
    editor->setPlainText(QStringLiteral("hello"));
    editor->setCodeFont([&] { QFont f = editor->codeFont();
                                f.setPixelSize(14); return f; }());
    const double cw14 = editor->cellWidth();
    editor->zoomIn();
    editor->zoomIn();
    QCOMPARE(editor->zoomFactor(), 1.5625);
    QCOMPARE(editor->font().pixelSize(), qRound(14 * 1.5625)); // 22
    const double cwZoomed = editor->cellWidth();

    // Raw QWidget::setFont (app chrome code, a style nudge): the FOREIGN
    // font wins and REBASES — codeFont() reports it, zoom returns to 1.0,
    // and the metrics track the foreign font, not our old scaled one.
    QFont foreign = editor->codeFont();
    foreign.setPixelSize(20);
    editor->setFont(foreign);
    QCOMPARE(editor->zoomFactor(), 1.0);
    QCOMPARE(editor->codeFont().pixelSize(), 20);
    QCOMPARE(editor->font().pixelSize(), 20);
    const double cw20 = editor->cellWidth();
    QVERIFY(cw20 > cw14);
    QVERIFY(cw20 < cwZoomed); // 20px < the old 22px effective font
    // (the caret grid rebuilt under the foreign font):
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      caretPixel(editor, 0, 4));
    QCOMPARE(editor->position().col, 4);

    // And the zoom ladder now scales from the NEW base:
    editor->zoomIn();
    QCOMPARE(editor->zoomFactor(), 1.25);
    QCOMPARE(editor->font().pixelSize(), 25); // qRound(20*1.25), not 22*1.25

    // setCodeFont re-arms the BASE while the zoom factor keeps applying
    // (the documented one-knob-each model): 14px base under factor 1.25
    // draws qRound(17.5) == 18px, and resetZoom lands back on EXACT cw14.
    editor->setCodeFont([&] { QFont f = editor->codeFont();
                                f.setPixelSize(14); return f; }());
    QCOMPARE(editor->zoomFactor(), 1.25);
    QCOMPARE(editor->codeFont().pixelSize(), 14);
    QCOMPARE(editor->font().pixelSize(), 18);
    editor->resetZoom();
    QCOMPARE(editor->cellWidth(), cw14);
}

// --- M18 auto-close pairs + long-line ruler + current-line mode ------------

void TestCodeEditor::autoClosePairInsertsSkipsAndDeletesBoth()
{
    // VS Code parity pair set: bare caret inserts the pair with the caret
    // parked BETWEEN the two chars, the matching closer merely hops over,
    // and one backspace inside an empty pair kills BOTH sides.
    struct Case { Qt::Key open; Qt::Key close; const char* text; };
    const Case cases[] = {
        { Qt::Key_ParenLeft, Qt::Key_ParenRight, "()" },
        { Qt::Key_BracketLeft, Qt::Key_BracketRight, "[]" },
        { Qt::Key_BraceLeft, Qt::Key_BraceRight, "{}" },
        { Qt::Key_QuoteDbl, Qt::Key_QuoteDbl, "\"\"" },
        { Qt::Key_Apostrophe, Qt::Key_Apostrophe, "''" },
        { Qt::Key_QuoteLeft, Qt::Key_QuoteLeft, "``" },
    };
    for (const Case& c : cases) {
        editor->setPlainText(QString());
        QTest::keyClick(editor, c.open);
        QCOMPARE(editor->toPlainText(), QString::fromLatin1(c.text));
        QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1})); // BETWEEN
        QTest::keyClick(editor, c.close); // the closer already sits at the
        QCOMPARE(editor->toPlainText(), QString::fromLatin1(c.text));   // caret:
        QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));  // hop only
        editor->setPosition({0, 1});
        QTest::keyClick(editor, Qt::Key_Backspace); // caret inside the pair:
        QCOMPARE(editor->toPlainText(), QString());                     // BOTH die
        QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
    }

    // The hop is motion-only: no undo entry, no chain freeze — pair, skip
    // and letter stay ONE coalesced typing chunk.
    editor->setPlainText(QString());
    QTest::keyClick(editor, Qt::Key_ParenLeft);
    QTest::keyClick(editor, Qt::Key_ParenRight); // skip: caret motion only
    QTest::keyClick(editor, Qt::Key_X);
    QCOMPARE(editor->toPlainText(), QStringLiteral("()x"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QString());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
}

void TestCodeEditor::autoCloseWrapsSelection()
{
    // Open the selected text, caret ends up after the close, selection gone.
    editor->setPlainText(QStringLiteral("hello"));
    editor->selectAll();
    QTest::keyClick(editor, Qt::Key_ParenLeft);
    QCOMPARE(editor->toPlainText(), QStringLiteral("(hello)"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 7}));
    QVERIFY(!editor->hasSelection());

    // Quote wrap IGNORES the word-boundary guard (VS Code: the guard only
    // guards bare-caret pairing, never a deliberate wrap). One bracketed
    // undo step brings the selection back whole.
    editor->setPlainText(QStringLiteral("xhello"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier); // select "hello"
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("hello"));
    QTest::keyClick(editor, Qt::Key_QuoteDbl);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x\"hello\""));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 8}));
    QVERIFY(!editor->hasSelection());
    QVERIFY(editor->canUndo());
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("xhello"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 6}));
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("hello"));

    // Multi-line selection wrap: the payload spans lines, the caret parks
    // after the close on the final line.
    editor->setPlainText(QStringLiteral("a\nb"));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Down, Qt::ShiftModifier);
    QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier); // select "a\nb"
    QTest::keyClick(editor, Qt::Key_BraceLeft);
    QCOMPARE(editor->toPlainText(), QStringLiteral("{a\nb}"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 2}));
}

void TestCodeEditor::autoCloseQuotesRespectWordBoundary()
{
    // The apostrophe case: a quote typed right after word ink is prose,
    // not a pair opener — it stays a single plain char.
    editor->setPlainText(QStringLiteral("don"));
    editor->setPosition({0, 3}); // EOL, right after word ink
    QTest::keyClick(editor, Qt::Key_Apostrophe);
    QCOMPARE(editor->toPlainText(), QStringLiteral("don'"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));

    // Word ink on the RIGHT of a bare caret guards too.
    editor->setPlainText(QStringLiteral("t"));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Apostrophe);
    QCOMPARE(editor->toPlainText(), QStringLiteral("'t"));

    // '_' counts as wordish (identifier context).
    editor->setPlainText(QStringLiteral("a_1"));
    editor->setPosition({0, 3});
    QTest::keyClick(editor, Qt::Key_QuoteDbl);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a_1\""));

    // Neutral context pairs normally — the guard is contextual, not global.
    editor->setPlainText(QString());
    QTest::keyClick(editor, Qt::Key_QuoteDbl);
    QCOMPARE(editor->toPlainText(), QStringLiteral("\"\""));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));

    // Brackets never guard: word context is irrelevant for them.
    editor->setPlainText(QStringLiteral("foo"));
    editor->setPosition({0, 3});
    QTest::keyClick(editor, Qt::Key_ParenLeft);
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo()"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
}

void TestCodeEditor::autoCloseSkipStaysTextualAndClosersPlain()
{
    // Skip only hops the caret: the model never sees an edit.
    editor->setPlainText(QStringLiteral("[]"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_BracketRight);
    QCOMPARE(editor->toPlainText(), QStringLiteral("[]"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));

    // A closer typed where its char does NOT sit at the caret is ordinary
    // typing (the full pair never "resonates" against unrelated ink).
    editor->setPlainText(QStringLiteral("ab"));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_ParenRight);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a)b"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));

    // Closer over a selection: plain replace — Skip needs no selection.
    editor->setPlainText(QStringLiteral("ab"));
    editor->selectAll();
    QTest::keyClick(editor, Qt::Key_BracketRight);
    QCOMPARE(editor->toPlainText(), QStringLiteral("]"));

    // At EOL nothing sits at the caret (the '\n'/EOF probe never matches),
    // so right after an empty pair the closer types for real.
    editor->setPlainText(QStringLiteral("()"));
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_ParenRight);
    QCOMPARE(editor->toPlainText(), QStringLiteral("())"));
}

void TestCodeEditor::autoCloseFansOutMixedSlotsAsOneUndoStep()
{
    // Mixed slots ride ONE bracketed fan-out group. altClick promotes the
    // clicked slot to primary (D1), so primary identity follows the click.
    editor->setPlainText(QStringLiteral(")ab"));
    editor->setPosition({0, 0});
    altClick(editor, 0, 3); // primary {0,3} (Plain), extra {0,0} (Skip)
    QTest::keyClick(editor, Qt::Key_ParenRight);
    QCOMPARE(editor->toPlainText(), QStringLiteral(")ab)"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
    QCOMPARE(editor->additionalCarets(),
             (QVector<qmn::view::TextPosition>{{0, 1}})); // the Skip slot
                                                          // parked past its
                                                          // re-inserted closer
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral(")ab")); // ONE step for
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3})); // the whole batch
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 0}}));

    // All slots Pair: still one bracketed group per press (D1 typing rule).
    editor->setPlainText(QStringLiteral("xy"));
    editor->setPosition({0, 0});
    altClick(editor, 0, 2);
    QTest::keyClick(editor, Qt::Key_ParenLeft);
    QCOMPARE(editor->toPlainText(), QStringLiteral("()xy()"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 5})); // inside
                                                                   // the pair
                                                                   // it opened
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 1}}));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("xy"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 0}}));

    // All-Skip is pure motion: no text, no undo entry, no chain freeze —
    // the next Ctrl+Z still pops the earlier Pair group.
    editor->setPlainText(QStringLiteral("()\n()"));
    editor->setPosition({0, 1});
    altClick(editor, 1, 1);
    QTest::keyClick(editor, Qt::Key_ParenLeft); // both slots bare carets:
    QCOMPARE(editor->toPlainText(), QStringLiteral("(())\n(())")); // Pair fan-out
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 2}));
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 2}}));
    QTest::keyClick(editor, Qt::Key_ParenRight); // both now face a ')': all-Skip
    QCOMPARE(editor->toPlainText(), QStringLiteral("(())\n(())"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 3}));
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 3}}));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier); // pops the Pair
    QCOMPARE(editor->toPlainText(), QStringLiteral("()\n()")); // group only
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 1}));
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 1}}));

    // All-Plain bails out to the ordinary typing fan-out (the guard fired
    // on both slots: wordish char before every caret).
    editor->setPlainText(QStringLiteral("a\nb"));
    editor->setPosition({0, 1});
    altClick(editor, 1, 1);
    QTest::keyClick(editor, Qt::Key_Apostrophe);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a'\nb'"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 2}));
    QCOMPARE(editor->additionalCarets(), (QVector<qmn::view::TextPosition>{{0, 2}}));
}

void TestCodeEditor::longLineRulerMapsToColumnAndRidesHScroll()
{
    // Pixel-differential (no vision): the ruler is exactly ONE lit column at
    // contentLeft + qRound(col*cw) - hScroll, full height, and nothing else
    // in the frame changes. Pin the current-line wash off so the backdrop
    // stays uniform Base.
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off);
    QCOMPARE(editor->longLineRulerColumn(), 0); // off by default
    editor->setLongLineRulerColumn(-7);
    QCOMPARE(editor->longLineRulerColumn(), 0); // negatives clamp to off

    const double cw = editor->cellWidth();
    const int x0 = editor->contentLeft();
    const int h = editor->height();
    editor->setPlainText(QStringLiteral("ab"));
    editor->setPosition({0, 0}); // caret col 0, far from the probe column
    const QImage base = editor->grab().toImage();

    auto diffAt = [h](const QImage& a, const QImage& b, int x) {
        int n = 0;
        for (int y = 0; y < h; ++y)
            if (a.pixelColor(x, y) != b.pixelColor(x, y))
                ++n;
        return n;
    };
    auto totalDiff = [w = editor->width(), h](const QImage& a, const QImage& b) {
        int n = 0;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                if (a.pixelColor(x, y) != b.pixelColor(x, y))
                    ++n;
        return n;
    };

    editor->setLongLineRulerColumn(10);
    QCOMPARE(editor->longLineRulerColumn(), 10);
    const QImage lit = editor->grab().toImage();
    const int want = x0 + qRound(10 * cw);
    QVERIFY(diffAt(base, lit, want) > 5); // lit column exists
    for (int d = 1; d <= 3; ++d) {        // no AA bleed into neighbours
        QCOMPARE(diffAt(base, lit, want - d), 0);
        QCOMPARE(diffAt(base, lit, want + d), 0);
    }
    QCOMPARE(totalDiff(base, lit), diffAt(base, lit, want)); // exactly one column

    // Off-screen far right: clipped away, frame stays pixel-identical.
    editor->setLongLineRulerColumn(100000);
    QCOMPARE(editor->longLineRulerColumn(), 100000); // setter does not clamp up
    QCOMPARE(totalDiff(base, editor->grab().toImage()), 0);

    // Rides horizontal scroll: the guide shifts left by exactly the offset.
    editor->setLongLineRulerColumn(0);
    editor->setPlainText(QString(200, QLatin1Char(' '))); // wide, all blank
    editor->setPosition({0, 0});
    editor->setHorizontalScrollOffset(37);
    QCOMPARE(editor->horizontalScrollOffset(), 37);
    const QImage baseH = editor->grab().toImage();
    editor->setLongLineRulerColumn(20);
    const QImage litH = editor->grab().toImage();
    const int wantH = x0 + qRound(20 * cw) - 37;
    QVERIFY(diffAt(baseH, litH, wantH) > 5);
    QCOMPARE(diffAt(baseH, litH, x0 + qRound(20 * cw)), 0); // unscrolled x is dead
    editor->setHorizontalScrollOffset(0);
    editor->setLongLineRulerColumn(0);
}

void TestCodeEditor::currentLineModeWashFrameAndDelegates()
{
    // The M18 enum replaces the old bool; the default is the ON wash.
    // Pixel-differential checks: the wash covers exactly one line band in
    // exact Text-ink@30-over-Base blend; the Frame mode adds exactly the
    // band outline in Text@90-over-wash. Wash on, caret line empty -> the
    // band interior is pure blend (the caret block cancels between grabs).
    QCOMPARE(editor->currentLineMode(), CodeEditor::CurrentLineMode::Background);
    QVERIFY(editor->currentLineHighlight()); // the bool delegate reads ON

    editor->setPlainText(QStringLiteral("abc\n"));
    editor->setPosition({1, 0});
    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    const int bandTop = pad + lh; // caret line 1, no v-scroll, no folds
    const int xL = editor->contentLeft();
    const int xR = editor->width() - editor->overviewRulerWidth() - 3;
    const int h = editor->height();
    const QColor baseC = editor->palette().color(QPalette::Base);
    const QColor ink = editor->palette().color(QPalette::Text);
    auto blendOver = [&](const QColor& under, const QColor& over, int a) {
        const qreal f = a / 255.0;
        return QColor(qRound(under.red() + f * (over.red() - under.red())),
                      qRound(under.green() + f * (over.green() - under.green())),
                      qRound(under.blue() + f * (over.blue() - under.blue())));
    };

    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off);
    const QImage off = editor->grab().toImage();
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Background);
    const QImage bg = editor->grab().toImage();

    const QColor wash = blendOver(baseC, ink, 30);
    auto washLike = [&](const QColor& c) {
        return qAbs(c.red() - wash.red()) <= 4 && qAbs(c.green() - wash.green()) <= 4
            && qAbs(c.blue() - wash.blue()) <= 4;
    };
    int changed = 0, inBand = 0, exact = 0, outside = 0;
    for (int y = 0; y < h; ++y)
        for (int x = xL; x < xR; ++x) {
            if (off.pixelColor(x, y) == bg.pixelColor(x, y))
                continue;
            ++changed;
            if (y >= bandTop && y < bandTop + lh) {
                ++inBand;
                if (washLike(bg.pixelColor(x, y)))
                    ++exact;
            } else {
                ++outside;
            }
        }
    QCOMPARE(outside, 0);   // the wash paints nothing outside its band
    QVERIFY(inBand > 30);   // …and plenty of it (minus caret-column cancels)
    QCOMPARE(exact, inBand); // every wash pixel is the exact Text@30 blend

    // BackgroundFrame = Background + the band outline. Measured rows of
    // Qt's cosmetic 1px outline of band.adjusted(0,0,-1,-1): bandTop and
    // bandTop+lh-1; the vertical edges sit at widget x 0 / width-2, both
    // outside the scanned window.
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::BackgroundFrame);
    const QImage fr = editor->grab().toImage();
    const QColor frameInk = blendOver(wash, ink, 90);
    auto frameLike = [&](const QColor& c) {
        return qAbs(c.red() - frameInk.red()) <= 4 && qAbs(c.green() - frameInk.green()) <= 4
            && qAbs(c.blue() - frameInk.blue()) <= 4;
    };
    int frameChanged = 0, frameExact = 0, frameRows[2] = {0, 0}, strays = 0;
    for (int y = 0; y < h; ++y)
        for (int x = xL + 6; x < xR; ++x) { // xL+6: skip the caret block columns
            if (bg.pixelColor(x, y) == fr.pixelColor(x, y))
                continue;
            ++frameChanged;
            if (y == bandTop)
                ++frameRows[0];
            else if (y == bandTop + lh - 1)
                ++frameRows[1];
            else
                ++strays;
            if (frameLike(fr.pixelColor(x, y)))
                ++frameExact;
        }
    QCOMPARE(strays, 0);       // outline rows only — no interior repaint
    QVERIFY(frameRows[0] > 30 && frameRows[1] > 30);
    QCOMPARE(frameChanged, frameRows[0] + frameRows[1]);
    QCOMPARE(frameExact, frameChanged);

    // Bool delegates round-trip over the enum in both directions.
    editor->setCurrentLineHighlight(false);
    QCOMPARE(editor->currentLineMode(), CodeEditor::CurrentLineMode::Off);
    QVERIFY(!editor->currentLineHighlight());
    editor->setCurrentLineHighlight(true);
    QCOMPARE(editor->currentLineMode(), CodeEditor::CurrentLineMode::Background);
    QVERIFY(editor->currentLineHighlight());
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::BackgroundFrame);
    QVERIFY(editor->currentLineHighlight());
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off);
    QVERIFY(!editor->currentLineHighlight());
}

// --- M21 indent guides -------------------------------------------------------

// The knob is M19-options-only (no flat CodeEditor setter on purpose):
// default ON, one bus signal per real change, silent on same-value sets.
// The pixel half of the contract lives in indentGuidesPaintBandsAndHScroll.
void TestCodeEditor::indentGuidesKnobOnOptions()
{
    CodeEditorOptions* opt = editor->options();
    QVERIFY(opt->indentGuidesEnabled()); // default ON = the shipped look

    QSignalSpy spy(opt, &CodeEditorOptions::indentGuidesEnabledChanged);
    opt->setIndentGuidesEnabled(false);
    QVERIFY(!opt->indentGuidesEnabled());
    QCOMPARE(spy.count(), 1);
    QVERIFY(!spy.at(0).at(0).toBool());
    opt->setIndentGuidesEnabled(false); // same value: silent
    QCOMPARE(spy.count(), 1);
    opt->setIndentGuidesEnabled(true);
    QCOMPARE(spy.count(), 2);
    QVERIFY(opt->indentGuidesEnabled());
}

void TestCodeEditor::indentGuidesPaintBandsAndHScroll()
{
    // Pixel-differential (no vision): guides are 1px vertical segments, one
    // per tab-stop strictly inside the RENDERED leading-whitespace span,
    // drawn in exact Text@alpha40 over Base (the M18 ruler ink) — but only
    // for this line's band (height = one line box). A literal tab also
    // covers the stop it lands on (VS Code's rule): "\tx" lights column 4
    // while "    x" (the same rendered width) lights nothing.
    //
    // Document grid (default stop 4, one line each, caret parked on the
    // EMPTY line 4 so no caret block ever reaches the scanned x window):
    //   0: "        x"  8 spaces -> ink at 4, none at 8 (== span edge)
    //   1: "\t\tx"                -> ink at 4 AND 8 (both tab landings)
    //   2: "    x"                -> none at 4 (spaces only reach the edge)
    //   3: "\tx"                  -> ink at 4 (tab landing), none at 8+
    //   4: ""                caret here; no guides anywhere on the line
    //   5: "  \tx"          2 spaces + tab -> ink at 4 (landing), none at 8
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off); // uniform Base
    QVERIFY(editor->options()->indentGuidesEnabled()); // default ON
    editor->setPlainText(QStringLiteral("        x\n\t\tx\n    x\n\tx\n\n  \tx"));
    QCOMPARE(editor->lineCount(), 6);
    editor->setPosition({4, 0});
    QCoreApplication::processEvents(); // settle any deferred invalidation

    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    const int xL = editor->contentLeft();
    const double cw = editor->cellWidth();
    const QColor baseC = editor->palette().color(QPalette::Base);
    const QColor inkC = editor->palette().color(QPalette::Text);
    const auto blendOver = [](const QColor& under, const QColor& over, int a) {
        const qreal f = a / 255.0;
        return QColor(qRound(under.red() + f * (over.red() - under.red())),
                      qRound(under.green() + f * (over.green() - under.green())),
                      qRound(under.blue() + f * (over.blue() - under.blue())));
    };
    const QColor guide = blendOver(baseC, inkC, 40); // the exact M18 ruler ink
    const auto guideLike = [&](const QColor& c) {
        return qAbs(c.red() - guide.red()) <= 4 && qAbs(c.green() - guide.green()) <= 4
            && qAbs(c.blue() - guide.blue()) <= 4;
    };
    // Rows of exact guide ink in one column of one line band (inner rows,
    // away from band edges where nothing else paints anyway). A guide is
    // a FULL-height run; glyph ink ('x' diagonals, AA tails) can never
    // stack a guide-like run this tall in one column.
    const auto guideRows = [&](const QImage& img, int x, int line) {
        const int yTop = pad + line * lh;
        int n = 0;
        for (int y = yTop + 2; y < yTop + lh - 2; ++y)
            if (guideLike(img.pixelColor(x, y)))
                ++n;
        return n;
    };
    const auto hasGuide = [&](const QImage& img, int line, int stopCol) {
        const int cx = xL + qRound(stopCol * cw);
        for (int dx = -1; dx <= 1; ++dx) // absorb the 1px grid drift
            if (guideRows(img, cx + dx, line) >= lh - 6)
                return true;
        return false;
    };

    const QImage on = editor->grab().toImage();
    QVERIFY(hasGuide(on, 0, 4));  // space lead: every STRICTLY interior stop
    QVERIFY(!hasGuide(on, 0, 8)); // …and none at the span edge / text start
    QVERIFY(!hasGuide(on, 0, 12));
    QVERIFY(hasGuide(on, 1, 4));  // tab lead: interior stop…
    QVERIFY(hasGuide(on, 1, 8));  // …plus the tab landing at the text edge
    QVERIFY(!hasGuide(on, 1, 12));
    QVERIFY(!hasGuide(on, 2, 4)); // space lead reaching only the edge: nothing
    QVERIFY(!hasGuide(on, 2, 8)); // nothing past the first non-ws char
    QVERIFY(hasGuide(on, 3, 4));  // "\tx": the tab covers the stop it crosses
    QVERIFY(!hasGuide(on, 3, 8));
    QVERIFY(!hasGuide(on, 4, 4)); // the empty line paints no guides at all
    QVERIFY(!hasGuide(on, 4, 8));
    QVERIFY(hasGuide(on, 5, 4));  // "  \tx": tab landing inside the span
    QVERIFY(!hasGuide(on, 5, 8));

    // OFF kills all ink (DoD): same frame, every lit column goes dark.
    editor->options()->setIndentGuidesEnabled(false);
    const QImage off = editor->grab().toImage();
    QVERIFY(!hasGuide(off, 0, 4));
    QVERIFY(!hasGuide(off, 1, 4));
    QVERIFY(!hasGuide(off, 1, 8));
    QVERIFY(!hasGuide(off, 3, 4));
    QVERIFY(!hasGuide(off, 5, 4));
    editor->options()->setIndentGuidesEnabled(true);

    // Rides h-scroll like the M18 ruler, and the negative clamp means it:
    // with the window scrolled 60px right, guides that would land LEFT of
    // contentLeft() are culled — NOTHING changes in the gutter strip —
    // while the surviving ones sit at exactly contentLeft + qRound(stop*cw)
    // - 60. Diff frames (guides ON vs OFF at the same scroll) so line
    // numbers and static chrome cancel; the caret is culled at this scroll.
    editor->setPlainText(QString(200, QLatin1Char(' ')) + QLatin1Char('x'));
    editor->setPosition({0, 0});
    editor->grab(); // paint pass seeds the ambient doc-width extent
    editor->setHorizontalScrollOffset(60);
    QCOMPARE(editor->horizontalScrollOffset(), 60);
    const QImage scrolled = editor->grab().toImage();
    editor->options()->setIndentGuidesEnabled(false);
    const QImage control = editor->grab().toImage();
    editor->options()->setIndentGuidesEnabled(true); // leave the default ON

    int gutterStrays = 0;
    for (int y = 0; y < scrolled.height(); ++y)
        for (int x = 0; x < xL; ++x)
            if (scrolled.pixelColor(x, y) != control.pixelColor(x, y))
                ++gutterStrays;
    QCOMPARE(gutterStrays, 0); // the clip never lets a guide bleed into the gutter

    const auto diffGuideRows = [&](int x) { // rows where ONLY the ON frame is guide ink
        const int yTop = pad; // line 0 band, no v-scroll
        int n = 0;
        for (int y = yTop + 2; y < yTop + lh - 2; ++y)
            if (scrolled.pixelColor(x, y) != control.pixelColor(x, y)
                && guideLike(scrolled.pixelColor(x, y)))
                ++n;
        return n;
    };
    const double winRight = editor->width() - editor->overviewRulerWidth();
    int lit = 0, culled = 0;
    for (int stop = 4; stop <= 40; stop += 4) {
        const int gx = xL + qRound(stop * cw) - 60;
        if (gx < xL + 2) {
            ++culled; // it would sit in/near the gutter: must be dark there
            continue;
        }
        if (gx >= winRight - 2)
            break; // further stops march out of the window
        ++lit;
        bool found = false;
        for (int dx = -1; dx <= 1; ++dx)
            if (diffGuideRows(gx + dx) >= lh - 6)
                found = true;
        QVERIFY2(found, qPrintable(QStringLiteral("stop %1 must paint its guide at %2")
                                       .arg(stop).arg(gx)));
    }
    QVERIFY(culled > 0 && lit > 0); // the frame actually exercised both halves

    // Negative offsets clamp to 0 through the public door — the guide grid
    // stays at its unscrolled columns (no left-lean into the gutter).
    editor->setHorizontalScrollOffset(-100);
    QCOMPARE(editor->horizontalScrollOffset(), 0);
    const QImage clamped = editor->grab().toImage();
    QVERIFY(hasGuide(clamped, 0, 4));
    const int deepX = xL + qRound(40 * cw);
    if (deepX < editor->width() - CodeEditor::kOverviewRulerWidth)
        QVERIFY(hasGuide(clamped, 0, 40));
}

// --- M19 settings object ----------------------------------------------------

void TestCodeEditor::optionsMirrorsKnobsAndNotifies()
{
    // ONE stable, parented child; two doors (this object OR the flat
    // CodeEditor setters) into the SAME room. The editor keeps the state,
    // so options getters can never drift stale.
    CodeEditorOptions* opt = editor->options();
    QVERIFY(opt);
    QCOMPARE(editor->options(), opt); // stable instance
    QCOMPARE(opt->parent(), static_cast<QObject*>(editor)); // owned child

    // Getters mirror the live editor state without setting anything.
    QCOMPARE(opt->lineNumbersMode(), editor->lineNumbersMode());
    QCOMPARE(opt->currentLineMode(), editor->currentLineMode());
    QCOMPARE(opt->currentLineHighlight(), editor->currentLineHighlight());
    QCOMPARE(opt->longLineRulerColumn(), editor->longLineRulerColumn());
    QCOMPARE(opt->tabStopWidth(), editor->tabStopWidth());
    QCOMPARE(opt->autoIndentEnabled(), editor->autoIndentEnabled());
    QCOMPARE(opt->tabChangesFocus(), editor->tabChangesFocus());
    QCOMPARE(opt->overviewRulerEnabled(), editor->overviewRulerEnabled());
    QCOMPARE(opt->scrollBeyondLastLineEnabled(),
             editor->scrollBeyondLastLineEnabled());
    QVERIFY(opt->autoCloseEnabled()); // M19-only knobs: default ON…
    QVERIFY(!opt->isReadOnly());      // …and OFF
    QVERIFY(opt->indentGuidesEnabled()); // M21 joins the options-only trio ON

    // Change through options -> editor sees it, ONE signal with the new
    // value; same-value sets are silent; the flat door fires the SAME spy.
    QSignalSpy lnSpy(opt, &CodeEditorOptions::lineNumbersModeChanged);
    const auto lnBase = opt->lineNumbersMode();
    const auto lnOther = lnBase == CodeEditor::LineNumbersMode::On
        ? CodeEditor::LineNumbersMode::Off : CodeEditor::LineNumbersMode::On;
    opt->setLineNumbersMode(lnOther);
    QCOMPARE(editor->lineNumbersMode(), lnOther);
    QCOMPARE(lnSpy.count(), 1);
    QCOMPARE(lnSpy.at(0).at(0).value<CodeEditor::LineNumbersMode>(), lnOther);
    opt->setLineNumbersMode(lnOther); // same value: no re-emit
    QCOMPARE(lnSpy.count(), 1);
    editor->setLineNumbersMode(lnBase); // the flat setter rides this spy too
    QCOMPARE(opt->lineNumbersMode(), lnBase);
    QCOMPARE(lnSpy.count(), 2);

    // Pin the base, then walk the enum through every door.
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Background);
    QSignalSpy clSpy(opt, &CodeEditorOptions::currentLineModeChanged);
    opt->setCurrentLineMode(CodeEditor::CurrentLineMode::BackgroundFrame);
    QCOMPARE(editor->currentLineMode(), CodeEditor::CurrentLineMode::BackgroundFrame);
    QCOMPARE(clSpy.count(), 1);
    opt->setCurrentLineHighlight(false); // the bool delegate rides the enum:
    QCOMPARE(editor->currentLineMode(), CodeEditor::CurrentLineMode::Off); // exactly ONE emit
    QCOMPARE(clSpy.count(), 2);
    QVERIFY(!opt->currentLineHighlight());
    opt->setCurrentLineHighlight(true);
    QCOMPARE(opt->currentLineMode(), CodeEditor::CurrentLineMode::Background);
    QCOMPARE(clSpy.count(), 3);

    QSignalSpy rulerSpy(opt, &CodeEditorOptions::longLineRulerColumnChanged);
    opt->setLongLineRulerColumn(40);
    QCOMPARE(editor->longLineRulerColumn(), 40);
    QCOMPARE(rulerSpy.count(), 1);
    opt->setLongLineRulerColumn(-3); // the editor's clamp lives in the
    QCOMPARE(opt->longLineRulerColumn(), 0); // setter, so options inherit it…
    QCOMPARE(rulerSpy.at(1).at(0).toInt(), 0); // …and notifies with the CLAMPED value
    QCOMPARE(rulerSpy.count(), 2);
    opt->setLongLineRulerColumn(0); // same (clamped) value: silent
    QCOMPARE(rulerSpy.count(), 2);

    QSignalSpy tabSpy(opt, &CodeEditorOptions::tabStopWidthChanged);
    opt->setTabStopWidth(10);
    QCOMPARE(editor->tabStopWidth(), 10);
    QCOMPARE(tabSpy.at(0).at(0).toInt(), 10);
    QCOMPARE(tabSpy.count(), 1);
    opt->setTabStopWidth(0); // >=1 clamp, reported as 1
    QCOMPARE(opt->tabStopWidth(), 1);
    QCOMPARE(tabSpy.count(), 2);
    QCOMPARE(tabSpy.at(1).at(0).toInt(), 1);

    // The four plain-bool mirrors, one door each (invert whatever the
    // current state is — the test must not bake in the shipped defaults).
    QSignalSpy aiSpy(opt, &CodeEditorOptions::autoIndentEnabledChanged);
    editor->setAutoIndentEnabled(!opt->autoIndentEnabled());
    QCOMPARE(opt->autoIndentEnabled(), editor->autoIndentEnabled());
    QCOMPARE(aiSpy.count(), 1);
    QSignalSpy tfSpy(opt, &CodeEditorOptions::tabChangesFocusChanged);
    const bool tfWant = !editor->tabChangesFocus();
    opt->setTabChangesFocus(tfWant);
    QCOMPARE(editor->tabChangesFocus(), tfWant);
    QCOMPARE(tfSpy.count(), 1);
    QSignalSpy orSpy(opt, &CodeEditorOptions::overviewRulerEnabledChanged);
    const bool orWant = !editor->overviewRulerEnabled();
    opt->setOverviewRulerEnabled(orWant);
    QCOMPARE(editor->overviewRulerEnabled(), orWant);
    QCOMPARE(orSpy.count(), 1);
    QSignalSpy sbSpy(opt, &CodeEditorOptions::scrollBeyondLastLineEnabledChanged);
    editor->setScrollBeyondLastLineEnabled(!opt->scrollBeyondLastLineEnabled());
    QCOMPARE(opt->scrollBeyondLastLineEnabled(), editor->scrollBeyondLastLineEnabled());
    QCOMPARE(sbSpy.count(), 1);
    editor->setScrollBeyondLastLineEnabled(!opt->scrollBeyondLastLineEnabled());
    QCOMPARE(sbSpy.count(), 2);
    opt->setScrollBeyondLastLineEnabled(opt->scrollBeyondLastLineEnabled()); // same: silent
    QCOMPARE(sbSpy.count(), 2);

    // The options-only knobs also notify; the behavioral half of the
    // contract is exercised by autoCloseToggleOnOptions/readOnlyBlocksUserEdits
    // and (M21) indentGuidesPaintBandsAndHScroll.
    QSignalSpy acSpy(opt, &CodeEditorOptions::autoCloseEnabledChanged);
    QSignalSpy roSpy(opt, &CodeEditorOptions::readOnlyChanged);
    QSignalSpy igSpy(opt, &CodeEditorOptions::indentGuidesEnabledChanged);
    opt->setAutoCloseEnabled(false);
    opt->setReadOnly(true);
    opt->setIndentGuidesEnabled(false); // M21 (back ON at the end)
    QCOMPARE(acSpy.count(), 1);
    QVERIFY(!acSpy.at(0).at(0).toBool());
    QCOMPARE(roSpy.count(), 1);
    QVERIFY(roSpy.at(0).at(0).toBool());
    QCOMPARE(igSpy.count(), 1);
    QVERIFY(!igSpy.at(0).at(0).toBool());
    opt->setReadOnly(true);         // same: silent
    opt->setIndentGuidesEnabled(false); // same: silent
    QCOMPARE(roSpy.count(), 1);
    QCOMPARE(igSpy.count(), 1);
    opt->setAutoCloseEnabled(true); // leave the room as we found it
    opt->setReadOnly(false);
    opt->setIndentGuidesEnabled(true);
    QCOMPARE(acSpy.count(), 2);
    QCOMPARE(roSpy.count(), 2);
    QCOMPARE(igSpy.count(), 2);
}

void TestCodeEditor::fontZoomKnobsOnOptions()
{
    // M20: the M17 font/zoom pair joins the M19 mirror. Semantics stay
    // ENTIRELY on the editor (base-vs-zoom model, clamps, re-measure);
    // options is the second door into the same room plus the notify bus,
    // which used to be blind to font and zoom.
    CodeEditorOptions* opt = editor->options();
    QVERIFY(opt->codeFont() == editor->codeFont()); // getters mirror live state
    QCOMPARE(opt->zoomFactor(), editor->zoomFactor());
    QCOMPARE(opt->zoomFactor(), 1.0); // the M17 default

    QSignalSpy fontSpy(opt, &CodeEditorOptions::codeFontChanged);
    QSignalSpy zoomSpy(opt, &CodeEditorOptions::zoomFactorChanged);

    // Options door: ONE signal with the new definition; the numeric
    // proof (no vision) that the change is REAL is the grown cell width.
    const double cwBefore = editor->cellWidth();
    QFont big = opt->codeFont();
    big.setPixelSize(big.pixelSize() * 2);
    opt->setCodeFont(big);
    QCOMPARE(fontSpy.count(), 1);
    QVERIFY(fontSpy.at(0).at(0).value<QFont>() == big);
    QVERIFY(opt->codeFont() == big);
    QVERIFY(editor->codeFont() == big); // the flat door sees the same truth
    QVERIFY(editor->cellWidth() > cwBefore);

    opt->setCodeFont(big); // same definition: silent (M19 no-op rule)
    QCOMPARE(fontSpy.count(), 1);

    // The FLAT setter door rides the SAME spy (two doors, one room).
    const QFont halved = [&] { QFont f = editor->codeFont();
                               f.setPixelSize(f.pixelSize() / 2);
                               return f; }();
    editor->setCodeFont(halved);
    QCOMPARE(fontSpy.count(), 2);
    QVERIFY(fontSpy.at(1).at(0).value<QFont>() == halved);

    // Zoom: the bus announces the CLAMPED truth; same-value sets are
    // silent, and at the clamp even a fresh out-of-range value is the
    // same-value no-op.
    opt->setZoomFactor(1.5);
    QCOMPARE(zoomSpy.count(), 1);
    QCOMPARE(zoomSpy.at(0).at(0).toDouble(), 1.5);
    opt->setZoomFactor(1.5); // same: silent
    QCOMPARE(zoomSpy.count(), 1);
    opt->setZoomFactor(99.0); // clamped: the clamp value is the change…
    QCOMPARE(zoomSpy.count(), 2);
    QCOMPARE(zoomSpy.at(1).at(0).toDouble(), CodeEditor::kZoomFactorMax);
    opt->setZoomFactor(99.0); // …now at the clamp: silent
    QCOMPARE(zoomSpy.count(), 2);

    // The chords (zoomIn/Out/resetZoom, also the Ctrl+= / Ctrl+0 keys and
    // Ctrl+wheel) ride setZoomFactor, so they emit too. 1.5 and 1.875
    // (1.5 * 1.25) are exact in binary: the spy argument is comparable.
    editor->setZoomFactor(1.5);
    QCOMPARE(zoomSpy.count(), 3);
    editor->zoomIn();
    QCOMPARE(zoomSpy.count(), 4);
    QCOMPARE(zoomSpy.at(3).at(0).toDouble(), 1.875);
    editor->resetZoom();
    QCOMPARE(zoomSpy.count(), 5);
    QCOMPARE(zoomSpy.at(4).at(0).toDouble(), 1.0);
}

void TestCodeEditor::foreignFontRebaseRidesOptionsBus()
{
    // A raw QWidget::setFont from app code is a REAL change door as well:
    // the M17 REBASE must speak on the bus or the mirror lies. Each
    // changed HALF emits exactly once (the self-doors already emitted
    // around their applyCodeFont; their self-pushed FontChange lands in
    // the non-rebasing path, so nothing ever double-fires here).
    CodeEditorOptions* opt = editor->options();
    QSignalSpy fontSpy(opt, &CodeEditorOptions::codeFontChanged);
    QSignalSpy zoomSpy(opt, &CodeEditorOptions::zoomFactorChanged);

    editor->setZoomFactor(1.5); // our own zoom door
    QCOMPARE(zoomSpy.count(), 1);
    QCOMPARE(fontSpy.count(), 0); // zoom never touches the BASE

    // FOREIGN font (differs from the scaled effective): full rebase —
    // the base AND the zoom reset each announce once.
    QFont foreign = editor->codeFont();
    foreign.setPixelSize(20);
    editor->setFont(foreign);
    QCOMPARE(fontSpy.count(), 1);
    QVERIFY(fontSpy.at(0).at(0).value<QFont>() == editor->codeFont());
    QVERIFY(opt->codeFont() == editor->codeFont()); // mirror never lies
    QCOMPARE(zoomSpy.count(), 2);
    QCOMPARE(zoomSpy.at(1).at(0).toDouble(), 1.0);
    QCOMPARE(opt->zoomFactor(), 1.0);

    // Pushing the CURRENTLY effective font back through the raw door:
    // Qt resolves it to the same definition, the change is a no-op and
    // the bus stays silent (and the self-doors above proved no double
    // emissions exist).
    editor->setFont(editor->font());
    QCOMPARE(fontSpy.count(), 1);
    QCOMPARE(zoomSpy.count(), 2);

    // Foreign font EQUAL to the base (but the zoom is off 1.0, so the
    // effective font differs and the FontChange still arrives): only the
    // zoom HALF changes — the base announcement stays silent.
    opt->setZoomFactor(2.0);
    QCOMPARE(zoomSpy.count(), 3);
    editor->setFont(editor->codeFont()); // base 20px vs the drawn 40px
    QCOMPARE(fontSpy.count(), 1); // base unchanged: silent
    QCOMPARE(zoomSpy.count(), 4); // reset half:
    QCOMPARE(zoomSpy.at(3).at(0).toDouble(), 1.0);
}

// The auto-close toggle is M19-options-only (no flat setter on purpose):
// OFF must degrade EVERY pairing behavior (Pair/Wrap/Skip) to plain
// single-char typing, while the textual "backspace between an empty pair
// removes both" rule stays alive (it never claims pairing, it just reads
// the text — documented contract in CodeEditorOptions.hpp).
void TestCodeEditor::autoCloseToggleOnOptions()
{
    CodeEditorOptions* opt = editor->options();
    QVERIFY(opt->autoCloseEnabled()); // default ON = the M18 behavior
    QSignalSpy spy(opt, &CodeEditorOptions::autoCloseEnabledChanged);

    opt->setAutoCloseEnabled(false);
    QVERIFY(!opt->autoCloseEnabled());
    QCOMPARE(spy.count(), 1);
    opt->setAutoCloseEnabled(false); // same value: silent
    QCOMPARE(spy.count(), 1);

    // OFF: the opener is one plain char — no pair, no wrap, no skip.
    editor->setPlainText(QString());
    QTest::keyClick(editor, Qt::Key_ParenLeft);
    QCOMPARE(editor->toPlainText(), QStringLiteral("("));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
    QTest::keyClick(editor, Qt::Key_QuoteDbl); // quote: same, plain
    QCOMPARE(editor->toPlainText(), QStringLiteral("(\""));
    QTest::keyClick(editor, Qt::Key_ParenRight); // the closer would have
    QCOMPARE(editor->toPlainText(), QStringLiteral("(\")")); // inserted plain anyway

    // Wrap degrades to a plain selection-replace with the single char.
    editor->setPlainText(QStringLiteral("hello"));
    editor->selectAll();
    QTest::keyClick(editor, Qt::Key_ParenLeft);
    QCOMPARE(editor->toPlainText(), QStringLiteral("("));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));

    // The textual backspace rule is NOT gated: two plain inserts spelling
    // "()" still die as a pair between the empty pair.
    editor->setPlainText(QString());
    QTest::keyClick(editor, Qt::Key_ParenLeft);
    QTest::keyClick(editor, Qt::Key_ParenRight);
    QCOMPARE(editor->toPlainText(), QStringLiteral("()")); // two real inserts
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_Backspace);
    QCOMPARE(editor->toPlainText(), QString());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    // Back ON: every M18 behavior resumes.
    opt->setAutoCloseEnabled(true);
    QCOMPARE(spy.count(), 2);
    editor->setPlainText(QString());
    QTest::keyClick(editor, Qt::Key_ParenLeft);
    QCOMPARE(editor->toPlainText(), QStringLiteral("()")); // Pair again
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
    QTest::keyClick(editor, Qt::Key_ParenRight); // Skip again: motion only
    QCOMPARE(editor->toPlainText(), QStringLiteral("()"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 2}));
}

// Read-only mode (options-only knob): EVERY user edit gesture is refused;
// caret motion, selection, copy, find, and programmatic setPlainText stay
// fully alive. Clipboard content is deliberately NOT asserted (offscreen
// clipboard flakiness) — only the model state matters.
void TestCodeEditor::readOnlyBlocksUserEdits()
{
    CodeEditorOptions* opt = editor->options();
    QVERIFY(!opt->isReadOnly()); // default OFF
    QSignalSpy spy(opt, &CodeEditorOptions::readOnlyChanged);

    // Seed an undoable edit BEFORE the lock: if any gate leaked, the
    // frozen-text comparisons below would catch the mutation.
    editor->setPlainText(QStringLiteral("hello world"));
    editor->setPosition({0, 5});
    QTest::keyClick(editor, Qt::Key_X); // allowed while unlocked
    QVERIFY(editor->canUndo());

    opt->setReadOnly(true);
    QVERIFY(opt->isReadOnly());
    QCOMPARE(spy.count(), 1);
    opt->setReadOnly(true); // same value: silent
    QCOMPARE(spy.count(), 1);
    const QString frozen = editor->toPlainText(); // "hellox world"
    QCOMPARE(frozen, QStringLiteral("hellox world"));

    // Refused gestures — typing, IME commit, deletes (incl. the Ctrl word
    // variant), Enter, Tab/Shift+Tab indentation, auto-close, replace
    // actions, undo/redo, cut/paste, DnD drop.
    QTest::keyClick(editor, Qt::Key_Y);
    QTest::keyClick(editor, Qt::Key_Backspace);
    QTest::keyClick(editor, Qt::Key_Delete);
    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier);
    QTest::keyClick(editor, Qt::Key_Return);
    QTest::keyClick(editor, Qt::Key_Tab);
    QTest::keyClick(editor, Qt::Key_Backtab);
    QTest::keyClick(editor, Qt::Key_ParenLeft); // auto-close stays out too…
    QTest::keyClick(editor, Qt::Key_Apostrophe); // …and no skip/pair motion
    QInputMethodEvent ime(QStringLiteral("\u4F60"), // IME commit = typing
                          {});
    QApplication::sendEvent(editor, &ime);
    // The refuses are inert: not one of them even moved the caret.
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 6}));
    QTest::keyClick(editor, Qt::Key_A, Qt::ControlModifier); // selection OK…
    QVERIFY(editor->hasSelection()); // …selection gestures stay alive…
    QTest::keyClick(editor, Qt::Key_Q); // …but type-over-selection is refused
    editor->undo();
    editor->redo();
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier); // chord too
    editor->cut();
    editor->paste();
    QMimeData md;
    md.setText(QStringLiteral("DROPPED"));
    QDragEnterEvent de(editor->rect().center(), Qt::CopyAction, &md,
                       Qt::LeftButton, Qt::NoModifier); // (deprecated QPoint
    QApplication::sendEvent(editor, &de);               // ctor: the in-repo
    QVERIFY(!de.isAccepted()); // helper spells it the same way)
    // readOnly refuses at the drag-enter door — the real protocol never
    // reaches dragMove/drop. (The dropEvent guard is the belt to this
    // braces; sendDropAt's QTEST_ASSERT would fire precisely because the
    // Drop event stays ignored — that refusal is the assertion here.)
    QCOMPARE(editor->toPlainText(), frozen); // NONE of it touched the model
    QVERIFY(editor->canUndo()); // the pre-lock edit is still pending

    // Find stays fully alive; only the replace ACTIONS refuse.
    editor->setFindText(QStringLiteral("o"));
    QCOMPARE(editor->matchCount(), 2);
    // (replaceRange is the private replace-bar internal; the public door
    // is replaceAll — refused, returns 0 matches acted on.)
    QCOMPARE(editor->replaceAll(QStringLiteral("0")), 0);
    QCOMPARE(editor->toPlainText(), frozen);

    // The programmatic door and the read side of the widget are untouched.
    editor->setPlainText(QStringLiteral("replaced")); // allowed by contract
    QCOMPARE(editor->toPlainText(), QStringLiteral("replaced"));
    editor->setPosition({0, 3});
    QTest::keyClick(editor, Qt::Key_Right);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 4}));
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier);
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("aced")); // copy side alive
    editor->setPosition({0, 8});

    // Unlock: edits resume exactly where they stopped.
    opt->setReadOnly(false);
    QCOMPARE(spy.count(), 2);
    QTest::keyClick(editor, Qt::Key_Backspace);
    QCOMPARE(editor->toPlainText(), QStringLiteral("replace"));
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("replaced"));
}

// --- M11 accessibility bridge (QAccessible) -------------------------------

void TestCodeEditor::accessibleInterfaceMirrorsRoleStateAndText()
{
    editor->setPlainText(QStringLiteral("alpha\nbeta"));

    QAccessibleInterface* iface = QAccessible::queryAccessibleInterface(editor);
    QVERIFY(iface); // the CodeEditor ctor installed the factory: no app wiring
    QVERIFY(iface->role() == QAccessible::EditableText);
    QVERIFY(iface->textInterface());
    QVERIFY(iface->editableTextInterface());

    // Factory + cache: ONE interface object per editor (the second query
    // hits QAccessible's cache, it is not a fresh allocation).
    QCOMPARE(QAccessible::queryAccessibleInterface(editor), iface);

    // Name rides the widget property set in the ctor; Value is the whole
    // document (Qt's multiline-editor convention, the QAccessibleTextEdit
    // model).
    QCOMPARE(iface->text(QAccessible::Name), QStringLiteral("code editor"));
    QCOMPARE(iface->text(QAccessible::Value), editor->toPlainText());

    // The state flags that make a screen reader treat the widget as an
    // editable multiline text area.
    QAccessible::State st = iface->state();
    QVERIFY(st.selectableText);
    QVERIFY(st.multiLine);
    QVERIFY(st.editable);
    QVERIFY(!st.readOnly);

    // The M19 lock reaches the state through the options door…
    editor->options()->setReadOnly(true);
    st = iface->state();
    QVERIFY(st.readOnly);
    QVERIFY(!st.editable);

    // …while the Value WRITE door (the programmatic setPlainText contract
    // the M19 suite froze) survives the lock.
    iface->setText(QAccessible::Value, QStringLiteral("gamma"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("gamma"));
    editor->options()->setReadOnly(false);
}

void TestCodeEditor::accessibleTextOffsetsMapDocumentAndDriveCaret()
{
    const QString doc = QStringLiteral("abc\nde\nfghi"); // 11 units, LFs at 3, 6
    editor->setPlainText(doc);
    QAccessibleInterface* iface = QAccessible::queryAccessibleInterface(editor);
    QAccessibleTextInterface* ti = iface->textInterface();
    QAccessibleEditableTextInterface* et = iface->editableTextInterface();
    QVERIFY(ti);
    QVERIFY(et);

    QCOMPARE(ti->characterCount(), 11);
    // The read door IS TextBuffer::textRange verbatim (document frame with
    // the '\n' separators; core clamps both ends).
    QCOMPARE(ti->text(1, 4), QStringLiteral("bc\n"));
    QCOMPARE(ti->text(-5, 100), doc);

    // Caret: offsets resolve through lineColAt — offset 3 sits ON the '\n'
    // after "abc", and the buffer maps that position to {0, 3} (BEFORE the
    // separator, the core convention surfacing unchanged here); offset 4 is
    // then line 1's start.
    ti->setCursorPosition(7);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 0}));
    QCOMPARE(ti->cursorPosition(), 7);
    ti->setCursorPosition(3);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));
    ti->setCursorPosition(4);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    ti->setCursorPosition(999); // clamped to the document end
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 4}));
    ti->setCursorPosition(-7); // and to the beginning (no -1 magic here:
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0})); // that
    // -1/-2 convention belongs to the boundary queries, test 3 proves it.

    int a = -9, b = -9;
    ti->setSelection(0, 1, 4);
    QCOMPARE(ti->selectionCount(), 1); // Gate-1: the ONE primary selection
    ti->selection(0, &a, &b);
    QCOMPARE(a, 1);
    QCOMPARE(b, 4);
    QCOMPARE(editor->selectedText(), QStringLiteral("bc\n"));
    QCOMPARE(ti->cursorPosition(), 4); // endOffset is the ACTIVE end
    ti->selection(1, &a, &b); // index 1 does not exist (extras are AT-invisible)
    QCOMPARE(a, -1);
    QCOMPARE(b, -1);

    ti->setSelection(0, 9, 2); // reversed ends sort; caret rides endOffset
    ti->selection(0, &a, &b);
    QCOMPARE(a, 2);
    QCOMPARE(b, 9);
    QCOMPARE(ti->cursorPosition(), 9);

    ti->addSelection(6, 8); // add == set(0,…) here (no per-slot AT semantics)
    ti->selection(0, &a, &b);
    QCOMPARE(a, 6);
    QCOMPARE(b, 8);
    ti->removeSelection(0);
    QCOMPARE(ti->selectionCount(), 0);
    QVERIFY(!editor->hasSelection());
    ti->setSelection(3, 0, 4); // idx != 0: ignored, never a second selection
    QCOMPARE(ti->selectionCount(), 0);

    // Editable doors route through the editor's caret doors: the caret
    // travels to every edit, undo stays intact, cross-line works.
    ti->setCursorPosition(0);
    et->insertText(0, QStringLiteral("X"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("Xabc\nde\nfghi"));
    QCOMPARE(ti->cursorPosition(), 1);
    et->replaceText(2, 5, QStringLiteral("Y")); // "bc\n" -> "Y" (spans a line)
    QCOMPARE(editor->toPlainText(), QStringLiteral("XaYde\nfghi"));
    et->deleteText(1, 3); // "aY"
    QCOMPARE(editor->toPlainText(), QStringLiteral("Xde\nfghi"));
    QVERIFY(editor->canUndo()); // rode the editor's own undo doors

    // readOnly turns every editable door into a no-op (the M19 user-edit
    // contract)…
    editor->options()->setReadOnly(true);
    et->insertText(0, QStringLiteral("NO"));
    et->deleteText(0, 1);
    et->replaceText(0, 1, QStringLiteral("Z"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("Xde\nfghi"));
    // …while caret/selection stay alive (navigation is not an edit).
    ti->setSelection(0, 0, 2);
    QCOMPARE(ti->selectionCount(), 1);
    ti->setCursorPosition(0);
    QCOMPARE(ti->cursorPosition(), 0);
    editor->options()->setReadOnly(false);

    // Read-side freshness: the interface caches nothing — plain typing is
    // immediately visible in every query.
    ti->setCursorPosition(0);
    const int before = ti->characterCount();
    QTest::keyClick(editor, Qt::Key_Z);
    QCOMPARE(ti->characterCount(), before + 1);
    QCOMPARE(ti->text(ti->cursorPosition() - 1, ti->cursorPosition()),
             QStringLiteral("z")); // (keyClick lands lowercase)
}

void TestCodeEditor::accessibleEditDoorsKeepTheUndoMirrorAligned()
{
    // Car 0 defect 1 tripwire (the bug PLAN records from v1.6.1): the a11y
    // deleteText door used to ride deleteSelection() BARE — a core undo
    // group with no matching view UndoMark — so undoMarks_ lagged the core
    // history by one entry forever after: every later undo restored the
    // PREVIOUS action's caret (stale carets), the last undo was refused
    // while canUndo() stayed true, and any following edit's
    // reconcileUndoMarks tripped its (Debug-only) size-equality Q_ASSERT.
    // The mirror discipline (captureEditMark + reconcileUndoMarks around
    // every action) is frozen Gate-1 undo mechanics; this slot pins it from
    // PUBLIC doors only, Release-observable: three a11y actions must equal
    // three complete undo steps, each restoring text, caret AND selection.
    editor->setPlainText(QStringLiteral("abc\nde\nfghi"));
    QAccessibleInterface* iface = QAccessible::queryAccessibleInterface(editor);
    QAccessibleEditableTextInterface* et = iface->editableTextInterface();
    QVERIFY(et);

    et->insertText(0, QStringLiteral("X"));     // "Xabc\nde\nfghi"
    et->replaceText(2, 5, QStringLiteral("Y")); // "bc\n" -> "Y" (cross-line type-over)
    et->deleteText(1, 3);                       // "aY" goes (the bare door)
    QCOMPARE(editor->toPlainText(), QStringLiteral("Xde\nfghi"));
    QVERIFY(editor->canUndo());

    // Undo #1 restores the deleteText group together with the state the
    // DOOR entered with — the door selects before deleting, so the
    // restored selection is offsets 1..3, caret on the ACTIVE end.
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("XaYde\nfghi"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("aY"));

    // Undo #2 restores the type-over's compound group (one step for the
    // delete+insert pair, selection "bc\n" back as it stood).
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("Xabc\nde\nfghi"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("bc\n"));

    // Undo #3 must reach the ORIGINAL document: pre-fix the marks ran one
    // short and the third undo was silently refused here (text stayed at
    // "Xabc\nde\nfghi" with canUndo() stuck true below).
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc\nde\nfghi"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
    QVERIFY(!editor->canUndo()); // exactly three groups, no stale residue

    // The redo leg rides the same 1:1 pairing (undo's `current` states).
    QVERIFY(editor->canRedo());
    editor->redo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("Xabc\nde\nfghi"));
    editor->redo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("XaYde\nfghi"));
    editor->redo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("Xde\nfghi"));
    QVERIFY(!editor->canRedo());
}

void TestCodeEditor::accessibleBoundariesFollowTheLineModel()
{
    editor->setPlainText(QStringLiteral("hello world\nsecond line")); // 23 units
    QAccessibleTextInterface* ti =
        QAccessible::queryAccessibleInterface(editor)->textInterface();
    QCOMPARE(ti->characterCount(), 23);
    editor->setPosition({1, 3}); // offset 15 is the cursor for the -2 probes

    enum Which { Before, After, At };
    auto call = [ti](Which w, int off, QAccessible::TextBoundaryType bt,
                     int* s, int* e) -> QString {
        switch (w) {
        case Before: return ti->textBeforeOffset(off, bt, s, e);
        case After:  return ti->textAfterOffset(off, bt, s, e);
        case At:     return ti->textAtOffset(off, bt, s, e);
        }
        return QString();
    };
    auto item = [call](Which w, int off, QAccessible::TextBoundaryType bt,
                       const QString& want, int ws, int we) {
        int s = -9, e = -9;
        QCOMPARE(call(w, off, bt, &s, &e), want);
        QCOMPARE(s, ws);
        QCOMPARE(e, we);
    };
    auto fail = [call](Which w, int off, QAccessible::TextBoundaryType bt) {
        int s = 9, e = 9;
        QVERIFY(call(w, off, bt, &s, &e).isEmpty());
        QCOMPARE(s, -1); // Qt's failure frame
        QCOMPARE(e, -1);
    };

    // Char: native, single code units. -1 == the document end convention.
    item(Before, 1, QAccessible::CharBoundary, QStringLiteral("h"), 0, 1);
    fail(Before, 0, QAccessible::CharBoundary);
    item(Before, -1, QAccessible::CharBoundary, QStringLiteral("e"), 22, 23);
    item(After, 22, QAccessible::CharBoundary, QStringLiteral("e"), 22, 23);
    fail(After, 23, QAccessible::CharBoundary);
    item(At, 0, QAccessible::CharBoundary, QStringLiteral("h"), 0, 1);
    item(At, 22, QAccessible::CharBoundary, QStringLiteral("e"), 22, 23);
    fail(At, 23, QAccessible::CharBoundary); // past the last char: none

    // Word: LINE-LOCAL runs (letter/number + '_'): before mid-word is the
    // partial span ending AT the offset, before at a gap jumps to the whole
    // previous word, at = the word straddling the offset.
    item(Before, 4, QAccessible::WordBoundary, QStringLiteral("hell"), 0, 4);
    item(Before, 5, QAccessible::WordBoundary, QStringLiteral("hello"), 0, 5);
    item(Before, 6, QAccessible::WordBoundary, QStringLiteral("hello"), 0, 5);
    item(Before, 22, QAccessible::WordBoundary, QStringLiteral("lin"), 19, 22);
    item(Before, -2, QAccessible::WordBoundary, QStringLiteral("sec"), 12, 15);
    fail(Before, 12, QAccessible::WordBoundary); // no word before line 1 start
    item(After, 0, QAccessible::WordBoundary, QStringLiteral("hello"), 0, 5);
    item(After, 4, QAccessible::WordBoundary, QStringLiteral("o"), 4, 5);
    item(After, 5, QAccessible::WordBoundary, QStringLiteral("world"), 6, 11);
    item(After, 18, QAccessible::WordBoundary, QStringLiteral("line"), 19, 23);
    fail(After, 11, QAccessible::WordBoundary); // a '\n' ends the line-local hunt
    item(At, 3, QAccessible::WordBoundary, QStringLiteral("hello"), 0, 5);
    item(At, 0, QAccessible::WordBoundary, QStringLiteral("hello"), 0, 5);
    item(At, 11, QAccessible::WordBoundary, QStringLiteral("world"), 6, 11); // the '\n' offset resolves to the line's last word
    item(At, 18, QAccessible::WordBoundary, QStringLiteral("second"), 12, 18);
    item(At, 22, QAccessible::WordBoundary, QStringLiteral("line"), 19, 23);

    // Line: EXACTLY the Qt default frame, spans include the trailing '\n':
    // before = the line terminated by the LAST '\n' strictly before the
    // offset (so offset ON the '\n' fails for line 0, and offsets anywhere
    // inside/after line 0's terminator yield line 0 — first-line fail);
    // after skips to the NEXT line; at = the line containing the offset.
    fail(Before, 5, QAccessible::LineBoundary); // nothing before line 0
    fail(Before, 11, QAccessible::LineBoundary); // offset ON the '\n': no LF yet
    item(Before, 12, QAccessible::LineBoundary, QStringLiteral("hello world\n"), 0, 12);
    item(Before, 15, QAccessible::LineBoundary, QStringLiteral("hello world\n"), 0, 12);
    item(Before, -1, QAccessible::LineBoundary, QStringLiteral("hello world\n"), 0, 12);
    item(After, 5, QAccessible::LineBoundary, QStringLiteral("second line"), 12, 23);
    item(After, 11, QAccessible::LineBoundary, QStringLiteral("second line"), 12, 23);
    fail(After, 12, QAccessible::LineBoundary); // nothing after the last line
    fail(After, 22, QAccessible::LineBoundary);
    item(At, 5, QAccessible::LineBoundary, QStringLiteral("hello world\n"), 0, 12);
    item(At, 11, QAccessible::LineBoundary, QStringLiteral("hello world\n"), 0, 12);
    item(At, 12, QAccessible::LineBoundary, QStringLiteral("second line"), 12, 23);
    // Paragraph == Line (one paragraph per line).
    item(At, 5, QAccessible::ParagraphBoundary, QStringLiteral("hello world\n"), 0, 12);
    item(Before, 15, QAccessible::ParagraphBoundary, QStringLiteral("hello world\n"), 0, 12);
    item(After, 5, QAccessible::ParagraphBoundary, QStringLiteral("second line"), 12, 23);

    // NoBoundary: the whole prefix / suffix / document.
    item(Before, 5, QAccessible::NoBoundary, QStringLiteral("hello"), 0, 5);
    item(After, 12, QAccessible::NoBoundary, QStringLiteral("second line"), 12, 23);
    item(At, 7, QAccessible::NoBoundary, QStringLiteral("hello world\nsecond line"), 0, 23);

    // attributes: empty role map (Gate-1), span = the line sans its '\n'.
    int as = -9, ae = -9;
    QVERIFY(ti->attributes(15, &as, &ae).isEmpty());
    QCOMPARE(as, 12);
    QCOMPARE(ae, 23);
}

void TestCodeEditor::accessibleCharRectAndPointHitRoundTrip()
{
    editor->setPlainText(QStringLiteral("0123456789\nabcdefghij"));
    QAccessibleTextInterface* ti =
        QAccessible::queryAccessibleInterface(editor)->textInterface();

    const int lh = editor->lineHeight();
    const double cw = editor->cellWidth();
    // Offset 12 == line 1, col 1 ('b'): the rect must sit EXACTLY where the
    // renderer puts that cell — the M13 slot map for y, xForCol for x —
    // in the GLOBAL frame rect() uses.
    const QPoint wantTopLeft = editor->mapToGlobal(
        QPoint(int(std::floor(editor->xForCol(1, 1))),
               editor->padding() + 1 * lh - editor->verticalScrollOffset()));
    const QRect r = ti->characterRect(12);
    QCOMPARE(r.topLeft(), wantTopLeft);
    QCOMPARE(r.width(), qMax(1, int(std::ceil(cw)))); // EOL/'\n' cells stay 1px
    QCOMPARE(r.height(), lh);

    // offsetAtPoint is the inverse (mapFromGlobal + positionAt): a point
    // just inside the cell maps back to the same offset…
    QCOMPARE(ti->offsetAtPoint(r.topLeft() + QPoint(int(0.3 * cw), lh / 2)), 12);
    // …and a probe left of the text (gutter) clamps to the line start,
    // exactly like a click does.
    QCOMPARE(ti->offsetAtPoint(editor->mapToGlobal(
                 QPoint(2, editor->padding() + lh + lh / 2))), 12 - 1);

    // scrollToSubstring over a far-below substring: the ensureCaretVisible
    // math WITHOUT a caret move — minimal flush, the range's bottom edge
    // flush against the viewport bottom (minus padding).
    QStringList lines;
    for (int i = 0; i < 100; ++i)
        lines << (QStringLiteral("line") + QString::number(i));
    const QString big = lines.join(QLatin1Char('\n'));
    editor->setPlainText(big); // scroll + caret reset with the document
    const qmn::view::TextPosition caretBefore = editor->position();
    const int at = big.indexOf(QStringLiteral("line50"));
    QVERIFY(at > 0);
    QCOMPARE(editor->verticalScrollOffset(), 0);
    ti->scrollToSubstring(at, at + 6);
    const int slot = editor->visibleIndexOfModelLine(50);
    QCOMPARE(slot, 50); // no folds: the M13 map is the identity
    const int vs = editor->verticalScrollOffset();
    QVERIFY(vs > 0);
    QCOMPARE(vs, (slot + 1) * lh + editor->padding() - editor->height());
    const int yTop = editor->padding() + slot * lh - vs;
    QVERIFY(yTop >= 0);
    QVERIFY(yTop + lh <= editor->height()); // fully visible, flush bottom
    QCOMPARE(editor->position(), caretBefore); // the caret NEVER moved
}

// --- Phase F parity doors (qtmonaco insert_text/delete_line) ---------------

void TestCodeEditor::parityInsertAndDeleteLineDoors()
{
    // insertTextAt mid-line: the caret lands just PAST the insert (Monaco's
    // executeEdits behavior, the contract behind qtmonaco's insert_text).
    editor->setPlainText(QStringLiteral("hello world"));
    editor->insertTextAt({0, 5}, QStringLiteral("!!"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("hello!! world"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 7}));

    // On another line: the caret travels there first.
    editor->setPlainText(QStringLiteral("aa\nbb"));
    editor->insertTextAt({1, 0}, QStringLiteral("x"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("aa\nxbb"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 1}));

    // Inserted text itself carries a '\n': the caret normalizes onto the
    // last inserted row (the insertTextAtCaret newline math rides along).
    editor->setPlainText(QStringLiteral("aa\nbb"));
    editor->insertTextAt({0, 2}, QStringLiteral("\n--")); // BEFORE the existing \n
    QCOMPARE(editor->toPlainText(), QStringLiteral("aa\n--\nbb"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 2}));

    // Empty document (lineCount() >= 1 always): an insert at {0,0} works.
    editor->setPlainText(QString());
    QCOMPARE(editor->lineCount(), 1);
    editor->insertTextAt({0, 0}, QStringLiteral("abc"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 3}));

    // Out-of-range clamps FIRST (like setPosition), THEN the door inserts:
    // col 99 on a real line clamps to its EOL; line 9 clamps to the last.
    editor->setPlainText(QStringLiteral("one\ntwo\nthree"));
    editor->insertTextAt({2, 99}, QStringLiteral("!"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("one\ntwo\nthree!"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 6}));
    editor->insertTextAt({9, 9}, QStringLiteral("z"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("one\ntwo\nthree!z"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 7}));

    // Empty text is a no-op — and the caret stays put too (the door returns
    // before its setPosition).
    editor->insertTextAt({0, 0}, QString());
    QCOMPARE(editor->toPlainText(), QStringLiteral("one\ntwo\nthree!z"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 7}));

    // The doors ride undo: a non-adjacent insert is its own group.
    editor->insertTextAt({0, 0}, QStringLiteral("Q"));
    QVERIFY(editor->canUndo());
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("one\ntwo\nthree!z"));

    // deleteLineAt: a middle line goes with its '\n'.
    editor->setPlainText(QStringLiteral("a\nb\nc"));
    editor->deleteLineAt(1);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\nc"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0})); // parked

    // Last line: its separator goes too, leaving a real EMPTY last line.
    editor->setPlainText(QStringLiteral("a\nb"));
    editor->deleteLineAt(1);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\n"));
    QCOMPARE(editor->lineCount(), 2);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));

    // First line:
    editor->setPlainText(QStringLiteral("a\nb"));
    editor->deleteLineAt(0);
    QCOMPARE(editor->toPlainText(), QStringLiteral("b"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    // Solo line: the document ends up empty, lineCount() stays 1.
    editor->setPlainText(QStringLiteral("only"));
    editor->deleteLineAt(0);
    QCOMPARE(editor->toPlainText(), QString());
    QCOMPARE(editor->lineCount(), 1);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    // Out of range: silent no-op, nothing recorded on the undo stack.
    editor->setPlainText(QStringLiteral("x"));
    QVERIFY(!editor->canUndo());
    editor->deleteLineAt(-1);
    editor->deleteLineAt(1);
    QCOMPARE(editor->toPlainText(), QStringLiteral("x"));
    QVERIFY(!editor->canUndo());

    // One delete_line call = one undo step.
    editor->setPlainText(QStringLiteral("a\nb\nc"));
    editor->deleteLineAt(1);
    QVERIFY(editor->canUndo());
    editor->undo();
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\nb\nc"));

    // M19 readOnly locks the doors completely: no text change, no undo
    // entry (the ValueError lives in the Python shim, the C++ door is mute).
    editor->setPlainText(QStringLiteral("a\nb\nc"));
    const auto caretBefore = editor->position(); // {0,0} from setPlainText
    editor->options()->setReadOnly(true);
    editor->insertTextAt({0, 1}, QStringLiteral("X")); // caret must NOT travel
    editor->deleteLineAt(1);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\nb\nc"));
    QCOMPARE(editor->position(), caretBefore);
    QVERIFY(!editor->canUndo());
    editor->options()->setReadOnly(false);
}

void TestCodeEditor::parityDoorsAndEveryMutationPingTextChanged()
{
    QSignalSpy spy(editor, &CodeEditor::textChanged);
    QVERIFY(spy.isValid());

    // setPlainText is ONE primitive mutation -> exactly one ping…
    editor->setPlainText(QStringLiteral("abc"));
    QCOMPARE(spy.count(), 1);
    // …and re-setting the SAME value pings too: the core setText fires
    // whenever the old document was non-empty (oldChars > 0) — there is no
    // value-equality no-op at that level. Frozen frame, shim echo-guard
    // (last-value cache) lives in Python instead, like qtmonaco's.
    editor->setPlainText(QStringLiteral("abc"));
    QCOMPARE(spy.count(), 2);

    // Primitive user gestures: one ping each (caret sits at {0,0}).
    QTest::keyClick(editor, Qt::Key_X); // types lowercase 'x'
    QCOMPARE(spy.count(), 3);
    QTest::keyClick(editor, Qt::Key_Backspace);
    QCOMPARE(spy.count(), 4);

    // undo/redo replay the ops -> one ping per replayed op.
    editor->undo();
    QCOMPARE(spy.count(), 5);
    editor->redo();
    QCOMPARE(spy.count(), 6);

    // Caret motion / selection NEVER pings.
    int before = spy.count();
    editor->setPosition({0, 2});
    editor->selectAll();
    QTest::keyClick(editor, Qt::Key_Left);
    QCOMPARE(spy.count(), before);

    // The parity doors: exactly one ping per successful call.
    editor->setPlainText(QStringLiteral("a\nb\nc"));
    before = spy.count();
    editor->insertTextAt({1, 1}, QStringLiteral("Q"));
    QCOMPARE(spy.count(), before + 1);
    before = spy.count();
    editor->deleteLineAt(0);
    QCOMPARE(spy.count(), before + 1);
    // Refused door calls stay mute (no mutation, no ping).
    before = spy.count();
    editor->insertTextAt({0, 0}, QString());
    editor->deleteLineAt(99);
    QCOMPARE(spy.count(), before);

    // Consecutive typing pings per KEY PRESS (each press is its own
    // primitive mutation) — but tryCoalesce rewrites the chain into ONE
    // merged op, so one undo/redo call replays one op = one ping. Caret
    // sits at {0,0} on "ab": 'a' lands at 0, 'b' at 1 -> "abab".
    editor->setPlainText(QStringLiteral("ab"));
    before = spy.count();
    QTest::keyClick(editor, Qt::Key_A); // "aab"
    QTest::keyClick(editor, Qt::Key_B); // "abab" — coalesced chain
    QCOMPARE(spy.count(), before + 2);
    before = spy.count();
    editor->undo();
    QCOMPARE(spy.count(), before + 1);
    QCOMPARE(editor->toPlainText(), QStringLiteral("ab"));
    before = spy.count();
    editor->redo();
    QCOMPARE(spy.count(), before + 1);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abab"));

    // A genuinely MULTI-OP group: typing over a selection is a compound
    // delete+insert step under one bracket — undo STILL pings per replayed
    // primitive op, pinging per mutation, not per group.
    editor->selectAll(); // selects all of "abab"
    before = spy.count();
    QTest::keyClick(editor, Qt::Key_Q); // type-over-selection: 2 mutations
    QCOMPARE(spy.count(), before + 2);
    before = spy.count();
    editor->undo();
    QCOMPARE(spy.count(), before + 2);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abab"));

    // readOnly: the doors ping zero (M19), and undo is refused too.
    editor->options()->setReadOnly(true);
    before = spy.count();
    editor->insertTextAt({0, 0}, QStringLiteral("no"));
    editor->deleteLineAt(0);
    editor->undo();
    editor->redo();
    QCOMPARE(spy.count(), before);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abab"));
    editor->options()->setReadOnly(false);
}

void TestCodeEditor::applyTextEditsDoorWalksBottomUpInOneUndoGroup()
{
    // The M8 machine-5 door: every server-primed edit (applyEdit, codeAction,
    // formatting, rename) lands here. The batch arrives in ASCENDING array
    // order on purpose — a walk that applied the array as given would shift
    // every range after the first edit it applied, so the expected text below
    // is only reachable bottom-up.
    editor->setPlainText(QStringLiteral("alpha beta gamma\nsecond line\nthird\n"));
    QVERIFY(!editor->canUndo()); // setPlainText cleared the history: the ONE
                                 // group the batch pushes is then countable
    QSignalSpy editPings(editor, &CodeEditor::textChanged);

    const QVector<CodeEditor::TextEdit> edits{
        {0, 0, 0, 5, QStringLiteral("ALPHA")},  // "alpha"
        {0, 6, 0, 10, QStringLiteral("BETA")},  // "beta"
        {1, 0, 1, 6, QString()},                // "second" -> deleted
        {2, 0, 2, 5, QStringLiteral("THIRD")},  // "third"
    };
    QCOMPARE(editor->applyTextEdits(edits), 4);
    QCOMPARE(editor->toPlainText(),
             QStringLiteral("ALPHA BETA gamma\n line\nTHIRD\n"));
    // The caret parks just past the TOPMOST applied edit (the replaceAll
    // rule), and setSelection reveals it minimally on the way.
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 5}));

    // The delta stream the LSP syncer consumes: 7 primitive mutations (three
    // remove+insert pairs + one pure delete), each in its OWN pre-op frame —
    // walking bottom-up is what keeps those frames exact for the mirror.
    QCOMPARE(editPings.count(), 7);

    // ONE Ctrl+Z reverses the whole server action, and the caret mark that
    // undo restores is the one from before the batch.
    editor->undo();
    QCOMPARE(editor->toPlainText(),
             QStringLiteral("alpha beta gamma\nsecond line\nthird\n"));
    QVERIFY(!editor->canUndo()); // exactly ONE group was pushed, not four
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));
    editor->redo();
    QCOMPARE(editor->toPlainText(),
             QStringLiteral("ALPHA BETA gamma\n line\nTHIRD\n"));
    QVERIFY(!editor->canRedo());

    // Ranges that merely TOUCH are not an overlap (end-exclusive ranges).
    editor->setPlainText(QStringLiteral("abcdef"));
    QCOMPARE(editor->applyTextEdits({{0, 0, 0, 3, QStringLiteral("X")},
                                     {0, 3, 0, 6, QStringLiteral("Y")}}),
             2);
    QCOMPARE(editor->toPlainText(), QStringLiteral("XY"));
}

void TestCodeEditor::applyTextEditsDoorClampsAndRefusesOverlapsAndLocks()
{
    // Total clamping: a line past EOF lands on the last line, a column past
    // EOL lands at the line end, an inverted pair is read the tolerant way
    // (M4's diagnostics discipline).
    editor->setPlainText(QStringLiteral("a\nb"));
    QCOMPARE(editor->applyTextEdits({{5, 0, 9, 3, QStringLiteral("X")}}), 1);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\nX"));

    editor->setPlainText(QStringLiteral("abcd"));
    QCOMPARE(editor->applyTextEdits({{0, 3, 0, 1, QStringLiteral("Z")}}), 1);
    QCOMPARE(editor->toPlainText(), QStringLiteral("aZd"));

    editor->setPlainText(QStringLiteral("hello world"));
    QCOMPARE(editor->applyTextEdits({{0, 0, 0, 999, QStringLiteral("HI")}}), 1);
    QCOMPARE(editor->toPlainText(), QStringLiteral("HI"));

    // Overlapping edits: refused WHOLE, nothing applied, no undo step pushed.
    // An overlap means the sender and this document disagree about the ranges,
    // and a half-applied server edit is worse than none.
    editor->setPlainText(QStringLiteral("abcdef"));
    QVERIFY(!editor->canUndo());
    const auto caretBefore = editor->position();
    QCOMPARE(editor->applyTextEdits({{0, 0, 0, 3, QStringLiteral("X")},
                                     {0, 2, 0, 4, QStringLiteral("Y")}}),
             0);
    QCOMPARE(editor->toPlainText(), QStringLiteral("abcdef"));
    QVERIFY(!editor->canUndo());
    QCOMPARE(editor->position(), caretBefore);

    // An empty batch applies nothing and pushes NO undo step (it must not
    // fence the user's typing chain either).
    QTest::keyClick(editor, Qt::Key_Q); // types 'q' at the caret: {0,1}
    const auto caretTyped = editor->position();
    QSignalSpy pingSpy(editor, &CodeEditor::textChanged);
    QCOMPARE(editor->applyTextEdits({}), 0);
    QCOMPARE(editor->toPlainText(), QStringLiteral("qabcdef"));
    QCOMPARE(pingSpy.count(), 0);
    QCOMPARE(editor->position(), caretTyped);

    // M19 readOnly: front-door silence, the batch is refused and the caret,
    // the text and the history all stay put.
    editor->options()->setReadOnly(true);
    QCOMPARE(editor->applyTextEdits({{0, 0, 0, 1, QStringLiteral("N")}}), 0);
    QCOMPARE(editor->toPlainText(), QStringLiteral("qabcdef"));
    QCOMPARE(editor->position(), caretTyped);
    editor->options()->setReadOnly(false);
}

void TestCodeEditor::revealAtScrollsPerModeAndUnfoldsFolds()
{
    QStringList lines;
    for (int i = 0; i < 100; ++i)
        lines << (QStringLiteral("line") + QString::number(i));
    editor->setPlainText(lines.join(QLatin1Char('\n')));

    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int h = editor->height();
    const auto caretHome = editor->position(); // {0,0}: setPlainText reset it
    QCOMPARE(editor->verticalScrollOffset(), 0);

    // Center: the line's cell middle at the viewport middle. No clamp here:
    // the doc has plenty of lines below and scroll-past-end is OFF.
    editor->revealAt({50, 2}, CodeEditor::RevealMode::Center);
    QCOMPARE(editor->verticalScrollOffset(), 50 * lh + lh / 2 + pad - h / 2);
    QCOMPARE(editor->position(), caretHome); // reveal-ONLY: caret never moves

    // NearTop on a line hidden BELOW: flush at the top edge.
    editor->revealAt({70, 2}, CodeEditor::RevealMode::NearTop);
    QCOMPARE(editor->verticalScrollOffset(), 70 * lh - pad);
    // NearTop on an ALREADY-VISIBLE line (72 sits inside the viewport that
    // just opened, lines ~71..94): still re-flushes to the top edge, exactly
    // like Monaco's revealPositionNearTop (unconditional; the conditional
    // variants carry ...IfOutsideViewport in their names). Tripwire.
    editor->revealAt({72, 2}, CodeEditor::RevealMode::NearTop);
    QCOMPARE(editor->verticalScrollOffset(), 72 * lh - pad);

    // Minimal on a line hidden ABOVE: travel to the top edge only.
    editor->revealAt({10, 2}, CodeEditor::RevealMode::Minimal);
    QCOMPARE(editor->verticalScrollOffset(), 10 * lh - pad);

    // Minimal on a line hidden BELOW: flush against the bottom edge.
    editor->revealAt({60, 2}, CodeEditor::RevealMode::Minimal);
    QCOMPARE(editor->verticalScrollOffset(), 61 * lh + pad - h);
    // Minimal on an already-visible line (50 sits inside the viewport that
    // flush just opened, lines ~38..61): unlike NearTop it does NOT re-scroll
    // — the conditional counterpart of the NearTop tripwire above.
    editor->revealAt({50, 2}, CodeEditor::RevealMode::Minimal);
    QCOMPARE(editor->verticalScrollOffset(), 61 * lh + pad - h);
    // Visible: Minimal is a no-op.
    editor->revealAt({60, 2}, CodeEditor::RevealMode::Minimal);
    QCOMPARE(editor->verticalScrollOffset(), 61 * lh + pad - h);

    // Positions clamp through clampPos FIRST: line 999 -> the last line,
    // and Minimal flushes its bottom edge (below maxScroll: no clamp).
    editor->revealAt({999, 99}, CodeEditor::RevealMode::Minimal);
    QCOMPARE(editor->verticalScrollOffset(), 100 * lh + pad - h);

    // setVScroll's edge clamp backstops the formulas: line 0 wants NEGATIVE
    // scroll for NearTop, and lands at 0 instead.
    editor->revealAt({0, 0}, CodeEditor::RevealMode::NearTop);
    QCOMPARE(editor->verticalScrollOffset(), 0);
    QCOMPARE(editor->position(), caretHome); // still untouched throughout

    // M13 reveal contract: the target of a reveal is never meant to be
    // hidden, so a collapsed fold containing it unfolds first. Rebuild the
    // doc with an indented block (grammar-less mode -> indent fallback).
    lines[40] = QStringLiteral("block:");
    for (int i = 41; i <= 45; ++i)
        lines[i] = QStringLiteral("  ") + lines[i]; // deeper than the header
    editor->setPlainText(lines.join(QLatin1Char('\n')));
    // Fold DISCOVERY (the foldables cache) is paint-fed, so probing via
    // isFoldable needs an event-loop pump; foldLine resolves the lazy
    // indent end itself — call the door directly.
    editor->revealAt({40, 0}, CodeEditor::RevealMode::NearTop);
    QCOMPARE(editor->verticalScrollOffset(), 40 * lh - pad);
    QVERIFY(editor->foldLine(40));
    QCOMPARE(editor->visibleIndexOfModelLine(43), -1); // hidden inside the fold
    editor->revealAt({43, 4}, CodeEditor::RevealMode::Center);
    QVERIFY(!editor->isFolded(40));
    QVERIFY(editor->visibleIndexOfModelLine(43) != -1);
    // With the map unfolded again, slot 43 is model 43; Center ALWAYS
    // scrolls, so the exact math also pins the auto-unfold having happened.
    QCOMPARE(editor->verticalScrollOffset(), 43 * lh + lh / 2 + pad - h / 2);
    QCOMPARE(editor->position(), caretHome);
}

// --- M4 syntax highlighting (Phase D2) -------------------------------------

namespace {

using TK = CodeEditor::TokenKind;
using Span = CodeEditor::HighlightSpan;

QVector<Span> allSpans(CodeEditor* ed)
{
    return ed->highlightSpans(0, 1 << 20); // window clamps to the document
}

int countKind(const QVector<Span>& spans, TK kind)
{
    int n = 0;
    for (const Span& s : spans)
        if (s.kind == kind)
            ++n;
    return n;
}

} // namespace

void TestCodeEditor::setLanguageUnknownFallsBackToPlain()
{
    editor->setPlainText(QStringLiteral("def f(x):\n    return 1  # add\n"));
    QVERIFY(editor->language().isEmpty()); // default: no grammar attached
    QVERIFY(allSpans(editor).isEmpty());

    editor->setLanguage(QStringLiteral("python"));
    QCOMPARE(editor->language(), QStringLiteral("python"));
    QVERIFY(!allSpans(editor).isEmpty());

    // Unknown ids (with case/whitespace noise) return the widget to the
    // pre-M4 plain rendering path and clear previous spans.
    editor->setLanguage(QStringLiteral("  COBOL  "));
    QVERIFY(editor->language().isEmpty());
    QVERIFY(allSpans(editor).isEmpty());

    editor->setLanguage(QString());
    QVERIFY(editor->language().isEmpty());
}

void TestCodeEditor::availableLanguagesShipsPinnedGrammars()
{
    // Registry order = HighlightEngine::languageIds() order; new pinned
    // grammars must be appended here (VENDORED.md lists the upstream pins).
    QCOMPARE(CodeEditor::availableLanguages(),
             QStringList({QStringLiteral("python"), QStringLiteral("json"),
                          QStringLiteral("javascript"), QStringLiteral("c"),
                          QStringLiteral("cpp")}));
}

void TestCodeEditor::grammarRegistryRegistersUpsertsRolesAndUnplugs()
{
    // Post-1.8.0 grammar-extensibility sliver (PLAN): the registry doors
    // on CodeEditor - registration BY ADDRESS (qintptr keeps the public
    // header tree-sitter-free), the loader, capture-role overrides, LIVE
    // upsert into attached editors, unplug -> plain text. The table is
    // process-wide: every id this slot mints is unregistered again (the
    // tripwire at the end), and the five vendored ids are never touched -
    // every other slot here leans on them.
    const QStringList baseline = CodeEditor::availableLanguages();

    // --- address door sanity: normalized lookups, 0 for unknowns ---------
    const qintptr vendoredPy = CodeEditor::grammarAddress(QStringLiteral("python"));
    QVERIFY(vendoredPy != 0);
    QCOMPARE(CodeEditor::grammarAddress(QStringLiteral(" PYTHON ")), vendoredPy);
    QCOMPARE(CodeEditor::grammarAddress(QStringLiteral("nope")), qintptr(0));
    // A 0 address and a blank id are refused AT the door:
    QVERIFY(!CodeEditor::registerGrammar(QStringLiteral("bad"), 0, QString(), {}));
    QVERIFY(!CodeEditor::registerGrammar(QStringLiteral("  "), vendoredPy, QString(), {}));

    // --- loadGrammar, against the fixture libraries -----------------------
    QCOMPARE(CodeEditor::loadGrammar(QStringLiteral("/no/such/qmn-grammar.so")), qintptr(0));
    // Naming convention on the happy path: libbogus.so -> tree_sitter_bogus:
    const qintptr bogus = CodeEditor::loadGrammar(QStringLiteral(QMN_TEST_FAKE_GRAMMAR));
    QVERIFY(bogus != 0); // the library loaded, its entry point ran...
    // ...yet the DOOR refuses it: the zeroed language's version 0 misses the
    // runtime's ABI window (13-15), validation runs at registration time.
    QVERIFY(!CodeEditor::registerGrammar(QStringLiteral("bogus"), bogus, QString(), {}));
    // Explicit-symbol path, miss side (library stays loaded, owns no grammar):
    QCOMPARE(CodeEditor::loadGrammar(QStringLiteral(QMN_TEST_FAKE_GRAMMAR),
                                     QStringLiteral("tree_sitter_nope")),
             qintptr(0));
    QCOMPARE(CodeEditor::availableLanguages(), baseline); // nothing leaked

    // --- a REAL second python parser, through the loader ------------------
    const qintptr py2 = CodeEditor::loadGrammar(QStringLiteral(QMN_TEST_PY_GRAMMAR),
                                                QStringLiteral("tree_sitter_python"));
    QVERIFY(py2 != 0);
    QVERIFY(py2 != vendoredPy); // same pinned grammar, a distinct copy
    QVERIFY(CodeEditor::registerGrammar(QStringLiteral("pyext"), py2,
        QStringLiteral("(string) @string (identifier) @var"),
        QStringList({QStringLiteral("function_definition")})));
    QCOMPARE(CodeEditor::availableLanguages(),
             baseline + QStringList({QStringLiteral("pyext")})); // appended

    editor->setPlainText(QStringLiteral("def f(x):\n    return \"hi\"  # cmt\n"));
    editor->setLanguage(QStringLiteral("pyext"));
    QCOMPARE(editor->language(), QStringLiteral("pyext"));
    // The tiny custom query inks strings ONLY: @var lives OUTSIDE the
    // fixed role table (kindForCapture drops it) and there is no
    // @comment capture, so the tail comment stays uninked.
    auto spans = allSpans(editor);
    QCOMPARE(countKind(spans, TK::String), 1);
    QCOMPARE(countKind(spans, TK::Comment), 0);
    editor->grab(); // the foldables cache is paint-fed
    QVERIFY(editor->isFoldable(0)); // function_definition folds lines 0-1

    // --- capture-role override: unknown names GAIN a role -----------------
    QVERIFY(CodeEditor::setCaptureRole(QStringLiteral("pyext"), QStringLiteral("var"),
                                       TK::Comment));
    QVERIFY(!CodeEditor::setCaptureRole(QStringLiteral("no-such-id"),
                                        QStringLiteral("var"), TK::Comment));
    spans = allSpans(editor); // next engine pass reconciles (no setLanguage)
    QCOMPARE(countKind(spans, TK::Comment), 2); // f and x now inked via @var
    QCOMPARE(countKind(spans, TK::String), 1);  // untouched
    QVERIFY(CodeEditor::clearCaptureRole(QStringLiteral("pyext"), QStringLiteral("var")));
    QVERIFY(!CodeEditor::clearCaptureRole(QStringLiteral("pyext"), QStringLiteral("var")));
    spans = allSpans(editor);
    QCOMPARE(countKind(spans, TK::Comment), 0); // @var role-less again: dropped

    // --- live UPSERT, SAME language pointer: query+fold entry swap, the
    // tree and the incremental state SURVIVE (no reparse cost paid) -------
    QVERIFY(CodeEditor::registerGrammar(QStringLiteral("pyext"), py2,
                                        QStringLiteral("(comment) @comment"),
                                        QStringList({QStringLiteral("class_definition")})));
    spans = allSpans(editor);
    QCOMPARE(countKind(spans, TK::Comment), 1); // the tail comment, exactly one
    QCOMPARE(countKind(spans, TK::String), 0);  // old query fully replaced
    QCOMPARE(editor->language(), QStringLiteral("pyext")); // id kept, live rebind
    editor->grab();
    QVERIFY(!editor->isFoldable(0)); // the fold query now hunts class_definition
                                     // ONLY - grammar fold mode, so the indent
                                     // scan stays silent (M13 rule) even
                                     // though line 1 is deeper

    // --- parse-only mode: EMPTY query keeps tree/folds, drops colors ------
    QVERIFY(CodeEditor::registerGrammar(QStringLiteral("pyext"), py2, QString(),
                                        QStringList({QStringLiteral("function_definition")})));
    editor->grab();
    QVERIFY(allSpans(editor).isEmpty()); // no colors, by contract...
    QVERIFY(editor->isFoldable(0)); // ...but the tree+folds ride the entry

    // --- live language SWAP, different pointer: reparse under the hood ----
    QVERIFY(CodeEditor::registerGrammar(QStringLiteral("pyext"), vendoredPy,
        QStringLiteral("(string) @string"),
        QStringList({QStringLiteral("function_definition")})));
    editor->grab();
    spans = allSpans(editor);
    QCOMPARE(countKind(spans, TK::String), 1); // the VENDORED copy drives now
    QVERIFY(editor->isFoldable(0)); // and its folds came back with the entry
    QCOMPARE(editor->language(), QStringLiteral("pyext")); // the id never changed

    // --- unplug: attached editors fall back to plain text on their
    // NEXT engine pass (reconcile rides refreshIfNeeded, like every
    // other registry write - the door itself never reaches editors) ---
    QVERIFY(CodeEditor::unregisterGrammar(QStringLiteral("pyext")));
    QVERIFY(!CodeEditor::unregisterGrammar(QStringLiteral("pyext")));
    QVERIFY(allSpans(editor).isEmpty()); // this pass reconciles...
    QVERIFY(editor->language().isEmpty()); // ...and unplugs the editor
    QCOMPARE(CodeEditor::grammarAddress(QStringLiteral("pyext")), qintptr(0));

    // --- leave the process-wide table EXACTLY as we found it --------------
    QCOMPARE(CodeEditor::availableLanguages(), baseline);
}

// --- GATE 5 car U2 machine U2-1: THE LANGUAGE OBJECT (the owner's shape) ---
// The registry holds language-CLASS FACTORIES, not language objects: "парсинг
// query происходит при инстанцировании объекта класса (в конструкторе), по
// необходимости, лениво" (PLAN's U2 opening record). The compiled ts_query_new
// results are INTERNED by (grammar, source bytes) and NEVER freed, so a second
// document pays nothing and A COLOR KNOB pays nothing. The oracle is the
// process-wide compile counter — NEVER wall-clock (car I4's law: an interval is
// a cost policy, never a number a test chases) — and every leg reads a DELTA:
// the counter never resets and QTEST_MAIN runs every slot in ONE process. Every
// id and every query TEXT here is minted by this slot, because a vendored id's
// compiles may have happened in an earlier slot and a delta around a pair this
// slot does not own would mean nothing.
void TestCodeEditor::languageObjectIsLazySharedAndAColorKnobCompilesNothing()
{
    const QStringList baseline = CodeEditor::availableLanguages();
    const qintptr cpp = CodeEditor::grammarAddress(QStringLiteral("cpp"));
    const qintptr json = CodeEditor::grammarAddress(QStringLiteral("json"));
    QVERIFY(cpp != 0);
    QVERIFY(json != 0);

    // (string_literal) and (number_literal) are CPP node names — the second half
    // of this slot needs a query that is TRUE for cpp and FALSE for json.
    const QString q1 = QStringLiteral("(string_literal) @string");
    const QString q2 = QStringLiteral("(string_literal) @string (number_literal) @number");
    const QStringList foldFn({QStringLiteral("function_definition")});

    // --- LEG 1: LAZY. Registering a factory compiles NOTHING at all. -------
    const int c0 = HighlightEngine::internedQueryCount();
    QVERIFY(CodeEditor::registerGrammar(QStringLiteral("u2a"), cpp, q1, foldFn));
    QCOMPARE(HighlightEngine::internedQueryCount(), c0); // the table holds a RECIPE, nothing compiled
    QCOMPARE(CodeEditor::grammarAddress(QStringLiteral("u2a")), cpp); // the entry is live

    // --- LEG 2: the FIRST view that NAMES the language pays, exactly once --
    // two compiles for the recipe: the highlights text + the composed fold
    // query (the two ts_query_new calls the opening measured at ~90% of the
    // whole per-document attach: 53-61 ms + 9-11 ms of a 67-90 ms total).
    editor->setPlainText(QStringLiteral("int f(int a) { return \"x\" + 42; }\n"));
    editor->setLanguage(QStringLiteral("u2a"));
    const int c1 = HighlightEngine::internedQueryCount();
    QCOMPARE(c1 - c0, 2);
    QCOMPARE(countKind(allSpans(editor), TK::String), 1);
    QVERIFY(!editor->language().isEmpty());

    // --- LEG 3: the SECOND document of the same language pays NOTHING. -----
    // The old shape paid the full attach per document (measured: six fresh
    // documents, ~65-77 ms EACH). Now the second one adopts pointers.
    {
        CodeEditor second;
        second.setPlainText(QStringLiteral("int g() { return \"y\" + 7; }\n"));
        second.setLanguage(QStringLiteral("u2a"));
        QCOMPARE(HighlightEngine::internedQueryCount(), c1); // ZERO new compiles
        QCOMPARE(countKind(allSpans(&second), TK::String), 1); // and it paints
    }

    // --- LEG 4: THE COLOR KNOB COSTS NO COMPILE. setCaptureRole changes the
    // ROLE TABLE, not the query text, so the interned queries ride and only
    // the cheap half rebuilds. Without the interning this knob would pay the
    // 53-61 ms highlights compile for every attached document — the exact
    // defect machine U2-1 exists to refuse. The engine pass is FORCED FIRST: a
    // registry write alone instantiates nothing (LEG 1's laziness), so reading
    // the counter before the reconcile would be VACUOUS — this slot caught that
    // with a real failing leg (the q2 write below read 0 compiles until a view
    // was made to ask).
    QVERIFY(CodeEditor::setCaptureRole(QStringLiteral("u2a"), QStringLiteral("string"),
                                       TK::Comment));
    {
        const auto spans = allSpans(editor); // the reconcile happens HERE
        QCOMPARE(countKind(spans, TK::String), 0);   // the live tab...
        QCOMPARE(countKind(spans, TK::Comment), 1);  // ...recolored, no rebind
    }
    QCOMPARE(HighlightEngine::internedQueryCount(), c1); // ZERO — the whole point
    QVERIFY(CodeEditor::clearCaptureRole(QStringLiteral("u2a"), QStringLiteral("string")));
    {
        const auto spans = allSpans(editor);
        QCOMPARE(countKind(spans, TK::String), 1); // and back, again ZERO compiles
    }
    QCOMPARE(HighlightEngine::internedQueryCount(), c1);

    // --- LEG 5: a NEW QUERY TEXT costs exactly ONE compile, and the intern
    // table is a TABLE, not a last-value cache: A -> B -> A pays 1, not 2.
    QVERIFY(CodeEditor::registerGrammar(QStringLiteral("u2a"), cpp, q2, foldFn));
    {
        const auto spans = allSpans(editor); // pays the ONE new-text compile here
        QCOMPARE(countKind(spans, TK::Number), 1); // the live tab re-lights
        QCOMPARE(countKind(spans, TK::String), 1);
    }
    QCOMPARE(HighlightEngine::internedQueryCount(), c1 + 1); // the new text, once
    QVERIFY(CodeEditor::registerGrammar(QStringLiteral("u2a"), cpp, q1, foldFn));
    {
        const auto spans = allSpans(editor);
        QCOMPARE(countKind(spans, TK::Number), 0); // q1 is back...
    }
    QCOMPARE(HighlightEngine::internedQueryCount(), c1 + 1); // ...q1 is INTERNED: no second compile

    // --- LEG 6: THE KEY IS THE PAIR, NOT THE TEXT. The same bytes under a
    // DIFFERENT grammar are a DIFFERENT query — the node-type table belongs to
    // the grammar. (string_literal) is a cpp node the json grammar does not
    // know, so its compile FAILS; the null answer is interned too, which is
    // what makes a broken recipe cost ONE compile instead of one per document.
    QVERIFY(CodeEditor::registerGrammar(QStringLiteral("u2j"), json, q1, {}));
    {
        CodeEditor j;
        j.setPlainText(QStringLiteral("{\"k\": \"v\"}\n"));
        j.setLanguage(QStringLiteral("u2j"));
        QCOMPARE(HighlightEngine::internedQueryCount(), c1 + 2); // the SAME bytes, recompiled — the grammar is in the key
        QVERIFY(allSpans(&j).isEmpty()); // a null answer is PLAIN TEXT, honestly, never a crash
        CodeEditor j2;
        j2.setPlainText(QStringLiteral("{\"k\": \"v2\"}\n"));
        j2.setLanguage(QStringLiteral("u2j"));
        QCOMPARE(HighlightEngine::internedQueryCount(), c1 + 2); // the NULL ANSWER IS INTERNED: one broken compile per recipe, not per document
        QVERIFY(allSpans(&j2).isEmpty());
        // The leg control C-V5 taught for: the two documents above are covered by
        // the PER-ENTRY PRODUCT CACHE, so "the null answer is not interned" read
        // VACUOUS through them. A RECIPE EDIT drops the product, so the ask below
        // reaches the intern table again — and there the interned NULL is what
        // keeps a broken recipe at ONE compile forever.
        QVERIFY(CodeEditor::setCaptureRole(QStringLiteral("u2j"), QStringLiteral("string"), TK::Comment));
        CodeEditor j3;
        j3.setPlainText(QStringLiteral("{\"k\": \"v3\"}\n"));
        j3.setLanguage(QStringLiteral("u2j"));
        QCOMPARE(HighlightEngine::internedQueryCount(), c1 + 2); // the drop costs NOTHING — the failure is remembered
        QVERIFY(allSpans(&j3).isEmpty());
    }

    // --- LEG 7: unplug + re-register re-ADOPTS, it does not re-PARSE. The
    // superseded Language object is never freed (an engine may still hold what
    // it handed out) and the interned text is found again by its key.
    QVERIFY(CodeEditor::unregisterGrammar(QStringLiteral("u2a")));
    QVERIFY(allSpans(editor).isEmpty()); // the unplug lands on the NEXT engine pass...
    QVERIFY(editor->language().isEmpty()); // ...and unplugs the editor (the same face the slot above pins)
    QVERIFY(CodeEditor::registerGrammar(QStringLiteral("u2a"), cpp, q1, foldFn));
    {
        CodeEditor again;
        again.setPlainText(QStringLiteral("int h() { return \"z\"; }\n"));
        again.setLanguage(QStringLiteral("u2a"));
        QCOMPARE(HighlightEngine::internedQueryCount(), c1 + 2); // ZERO: the recipe was seen before
        QCOMPARE(countKind(allSpans(&again), TK::String), 1);
    }

    // --- leave the process-wide table EXACTLY as we found it --------------
    QVERIFY(CodeEditor::unregisterGrammar(QStringLiteral("u2a")));
    QVERIFY(CodeEditor::unregisterGrammar(QStringLiteral("u2j")));
    QCOMPARE(CodeEditor::availableLanguages(), baseline);
}

void TestCodeEditor::pythonSpansMapToModelOffsets()
{
    const QString text = QStringLiteral("def f(x):\n    return 1  # add\n");
    editor->setPlainText(text);
    editor->setLanguage(QStringLiteral("python"));

    // UTF-16 code-unit offsets, [start, end), the model's coordinate space.
    // `f` is Function: the query's function_definition pattern refines the
    // (identifier) @variable catch-all, and under our later-pattern-wins
    // merge (tree-sitter master's convention) the refined role wins over
    // the identical-span catch-all. `x` stays Variable: the pinned python
    // query has no parameter-role capture, so only the catch-all matches
    // it. The engine is verified against the committed queries, not an
    // idealized theme; customizing .scm files is a later milestone (see
    // VENDORED.md).
    const QVector<Span> expected = {
        {0, 3, TK::Keyword},            // def
        {4, 5, TK::Function},           // f
        {6, 7, TK::Variable},           // x
        {14, 20, TK::Keyword},          // return
        {21, 22, TK::Number},           // 1
        {24, 29, TK::Comment},          // # add
    };
    QVERIFY(allSpans(editor) == expected);

    // Sorted and non-overlapping is the engine's merge invariant; the
    // paint path consumes it as-is.
    const auto spans = allSpans(editor);
    for (int i = 1; i < spans.size(); ++i)
        QVERIFY(spans[i - 1].end <= spans[i].start);
}

void TestCodeEditor::jsonSpansMapToModelOffsets()
{
    const QString text = QStringLiteral("{\"a\": 1, \"b\": null}");
    editor->setPlainText(text);
    editor->setLanguage(QStringLiteral("json"));

    const QVector<Span> expected = {
        {1, 4, TK::StringSpecialKey},   // "a" (pair key)
        {6, 7, TK::Number},             // 1
        {9, 12, TK::StringSpecialKey},  // "b"
        {14, 18, TK::ConstantBuiltin},  // null
    };
    QVERIFY(allSpans(editor) == expected);
}

void TestCodeEditor::javascriptSpansMapToModelOffsets()
{
    const QString text = QStringLiteral("function f(x) { return x + 1; } // c\n");
    editor->setPlainText(text);
    editor->setLanguage(QStringLiteral("javascript"));

    const QVector<Span> expected = {
        {0, 8, TK::Keyword},                  // function
        {9, 10, TK::Function},                // f: the query's function_
        {10, 11, TK::PunctuationBracket},     // declaration pattern refines
        {11, 12, TK::Variable},               // the (identifier) @variable
        {12, 13, TK::PunctuationBracket},     // catch-all (later-wins merge)
        {14, 15, TK::PunctuationBracket},     // {
        {16, 22, TK::Keyword},                // return
        {23, 24, TK::Variable},               // x
        {25, 26, TK::Operator},               // +
        {27, 28, TK::Number},                 // 1
        {28, 29, TK::PunctuationDelimiter},   // ;
        {30, 31, TK::PunctuationBracket},     // }
        {32, 36, TK::Comment},                // // c
    };
    QVERIFY(allSpans(editor) == expected);
}

void TestCodeEditor::cSpansMapToModelOffsets()
{
    const QString text =
        QStringLiteral("#define SQ(x) ((x)*(x))\n"
                       "int f(void) { struct P p; p.x = 1; goto end; end: return 0; }\n");
    editor->setPlainText(text);
    editor->setLanguage(QStringLiteral("c"));

    // Line 0 = 23 units (+\n at 23), line 1 starts at 24. Every role below
    // traces to the byte-upstream c highlights.scm (VENDORED.md):
    const QVector<Span> expected = {
        {0, 7, TK::Keyword},               // #define ("#define" token capture)
        {8, 10, TK::Function},             // SQ: preproc_function_def name wins
                                           // the identical-span @constant ALL_CAPS
                                           // pattern (later-pattern-wins merge)
        {11, 12, TK::Variable},            // x (macro parameter; the parameter
                                           // list IS parsed as ordinary nodes)
                                           // ... but the macro BODY ((x)*(x))
                                           // stays entirely plain: without the
                                           // old external scanner, c v0.24.2
                                           // lexes it as `preproc_arg` named
                                           // tokens, which the query captures
                                           // nothing of. Do not "fix" the
                                           // query around a grammar property.
        {24, 27, TK::Type},                // int
        {28, 29, TK::Function},            // f: function_declarator pattern refines
        {30, 34, TK::Type},                // void
        {38, 44, TK::Keyword},             // struct
        {45, 46, TK::Type},                // P: type_identifier wins the ALL_CAPS
                                           // @constant conflict (single capital letter)
        {47, 48, TK::Variable},            // p
        {48, 49, TK::PunctuationDelimiter},// ; (";" @delimiter)
        {50, 51, TK::Variable},            // p (field_expression argument)
        {51, 52, TK::PunctuationDelimiter},// . ("." @delimiter)
        {52, 53, TK::Property},            // x (field_identifier)
        {54, 55, TK::Operator},            // =
        {56, 57, TK::Number},              // 1
        {57, 58, TK::PunctuationDelimiter},// ;
                                           // "goto" and the label colon stay plain:
                                           // the upstream c query captures neither.
        {64, 67, TK::Function},            // end (statement_identifier @label; the
                                           // table maps label -> function ink)
        {67, 68, TK::PunctuationDelimiter},// ;
        {69, 72, TK::Function},            // end: (labeled_statement's identifier)
        {74, 80, TK::Keyword},             // return
        {81, 82, TK::Number},              // 0
        {82, 83, TK::PunctuationDelimiter},// ;
    };
    QVERIFY(allSpans(editor) == expected);
}

void TestCodeEditor::cppSpansMapToModelOffsets()
{
    // `int main` (not `void main`): the cpp grammar parses `void main` as an
    // ERROR node and a fixture must not lean on error recovery.
    const QString text =
        QStringLiteral("int main() { if (x) return FOO; return 0; }\n"
                       "std::string s = \"a\\nb\"; obj.f(1); true;\n");
    editor->setPlainText(text);
    editor->setLanguage(QStringLiteral("cpp"));

    // Line 0 = 43 units, line 1 starts at 44. The upstream cpp query colors
    // none of the basics (comments/numbers/strings/control keywords); those
    // roles come from the documented append block (VENDORED.md).
    const QVector<Span> expected = {
        {0, 3, TK::Type},                  // int (primitive_type, append block)
        {4, 8, TK::Function},              // main: the added bare-name
                                           // function_declarator pattern (upstream
                                           // only covers qualified/field declarators)
        {13, 15, TK::Keyword},             // if (append keyword list)
        {17, 18, TK::Variable},            // x (identifier catch-all, append block)
        {20, 26, TK::Keyword},             // return (append keyword list)
        {27, 30, TK::Constant},            // FOO (#match? ALL_CAPS; the engine
                                           // evaluates the predicate itself)
        {32, 38, TK::Keyword},             // return
        {39, 40, TK::Number},              // 0
        {49, 55, TK::Type},                // string (type_identifier in std::string)
                                           // "std" stays plain - the upstream
                                           // namespace_identifier #match? "^[A-Z]"
                                           // predicate filters it out; punctuation
                                           // ("::" "=" "." ";" parens) stays plain:
                                           // the cpp query captures no punctuation.
        {56, 57, TK::Variable},            // s
        {60, 62, TK::String},              // "a   (string_literal; the escape splits)
        {62, 64, TK::Escape},              // \n  (escape_sequence is a LATER pattern
                                           // than string_literal and wins exactly its
                                           // 2 units...)
        {64, 66, TK::String},              // b"  (...and the string keeps BOTH side
                                           // remnants - mid-span repaint contract)
        {68, 71, TK::Variable},            // obj
        {72, 73, TK::Function},            // f: call_expression field_expression
                                           // pattern (appended LAST) beats the earlier
                                           // (field_identifier) @property capture
        {74, 75, TK::Number},              // 1
        {78, 82, TK::Constant},            // true ((true) node, append block)
    };
    QVERIFY(allSpans(editor) == expected);
}

void TestCodeEditor::cAndCppGrammarFoldsResolve()
{
    // M13 fold nodes are composed into a query name-by-name, and unknown
    // names are dropped silently (composeFoldQuery). This is the tripwire
    // that kFoldC/kFoldCpp names actually resolve in the pinned grammars:
    // a typo'd or renamed node type would leave the line unfoldable.
    editor->setPlainText(QStringLiteral(
        "int main(void) {\n"
        "    if (x) {\n"
        "        return 0;\n"
        "    }\n"
        "    return 1;\n"
        "}\n"));
    editor->setLanguage(QStringLiteral("c"));
    editor->grab();
    QVERIFY(editor->isFoldable(0)); // function_definition
    QVERIFY(editor->isFoldable(1)); // if_statement
    QVERIFY(editor->foldLine(0));
    QVERIFY(editor->visibleLineTotal() < editor->lineCount());
    editor->expandAll();

    editor->setPlainText(QStringLiteral(
        "class C {\n"
        "    void f() {\n"
        "        g();\n"
        "    }\n"
        "};\n"));
    editor->setLanguage(QStringLiteral("cpp"));
    editor->grab();
    QVERIFY(editor->isFoldable(0)); // class_specifier
    QVERIFY(editor->isFoldable(1)); // in-class function_definition
    QVERIFY(editor->foldLine(0));
    QVERIFY(editor->visibleLineTotal() < editor->lineCount());
    editor->expandAll();
}

void TestCodeEditor::jsonKeyQueryPatternWinsOverPlainString()
{
    // The json query captures the pair-key node TWICE: (string) and, with
    // a LATER pattern, (_) @string.special.key - identical [start, end)
    // nodes, a genuine query conflict. The merge resolves it tree-sitter
    // master's way: the LATER pattern wins, which is why the locally
    // reordered json highlights.scm (VENDORED.md) puts the key capture
    // after (string). Flip the merge's pattern tie-break and the keys
    // degrade to plain String while everything else stays green - this is
    // that tripwire, the expectations are not arbitrary theme picks.
    const QString text = QStringLiteral("{\"k\": \"v\"}");
    editor->setPlainText(text);
    editor->setLanguage(QStringLiteral("json"));
    const QVector<Span> expected = {
        {1, 4, TK::StringSpecialKey},  // key wins the conflict
        {6, 9, TK::String},            // plain value string (offsets: the
    };                                 // colon+space sit at 4..6, NOT 7..9)
    QVERIFY(allSpans(editor) == expected);
}

void TestCodeEditor::queryPredicatesFilterRefinedRoles()
{
    // The tree-sitter runtime does NOT evaluate query predicates - the
    // cursor emits every syntactically matching capture (probe-verified
    // against the v0.27.2 pinned runtime). The engine applies #eq?/#match?
    // itself; this test is that tripwire. Without filtering, the js #eq?
    // "require" pattern would fire on EVERY call-function identifier
    // (log -> FunctionBuiltin) and the #match? role patterns would fire
    // on every capitalized name everywhere, stompable only by even later
    // patterns - i.e. colors would collapse exactly the way the pre-M4.1
    // first-wins merge hid them.
    editor->setPlainText(QStringLiteral("const TokenCounter = 1;\nclass Stock {}\nconsole.log(1);\nrequire(\"x\");\n"));
    editor->setLanguage(QStringLiteral("javascript"));
    const QVector<Span> js = allSpans(editor);
    // Selected roles only; punctuation/strings are asserted elsewhere.
    QVERIFY(js.contains(Span{6, 18, TK::Constructor}));  // #match? "^[A-Z]"
    QVERIFY(js.contains(Span{30, 35, TK::Constructor})); // class name
    QVERIFY(js.contains(Span{39, 46, TK::VariableBuiltin})); // #match? console
    QVERIFY(js.contains(Span{47, 50, TK::FunctionMethod}));  // plain method
    QVERIFY(js.contains(Span{55, 62, TK::FunctionBuiltin})); // #eq? require
    QVERIFY(!js.contains(Span{47, 50, TK::FunctionBuiltin})); // log != require

    editor->setPlainText(QStringLiteral("len(x)\nprint(y)\nZED = 1\n"));
    editor->setLanguage(QStringLiteral("python"));
    const QVector<Span> py = allSpans(editor);
    // py #match? builtin list: len/print pass it; ZED hits the constant
    // "^[A-Z][A-Z_]*$" pattern. Predicates IGNORED, EVERY py/js call name
    // would come out FunctionBuiltin and every capitalized identifier
    // Constructor - so these exact full tables pin the filtering itself.
    const QVector<Span> pyExpected = {
        {0, 3, TK::FunctionBuiltin},    // len (#match? builtin list)
        {4, 5, TK::Variable},           // x
        {7, 12, TK::FunctionBuiltin},   // print
        {13, 14, TK::Variable},         // y
        {16, 19, TK::Constant},         // ZED (#match? "^[A-Z][A-Z_]*$")
        {20, 21, TK::Operator},         // =
        {22, 23, TK::Number},           // 1
    };
    QVERIFY(py == pyExpected);
}

void TestCodeEditor::spansClipToRequestedWindow()
{
    const QString text = QStringLiteral("def f(x):\n    return 1  # add\n");
    editor->setPlainText(text);
    editor->setLanguage(QStringLiteral("python"));

    // Window [18, 22): intersects `return` (14..20) and `1` (21..22) only.
    const QVector<Span> expected = {
        {18, 20, TK::Keyword},
        {21, 22, TK::Number},
    };
    QVERIFY(editor->highlightSpans(18, 22) == expected);

    // Out-of-range windows clamp; degenerate ranges are empty, not the
    // spans shifted into the window.
    QVERIFY(editor->highlightSpans(-5, 1 << 20) == allSpans(editor));
    QVERIFY(editor->highlightSpans(1000, 2000).isEmpty());
    QVERIFY(editor->highlightSpans(5, 5).isEmpty());
    QVERIFY(editor->highlightSpans(7, 3).isEmpty());
}

void TestCodeEditor::stringSpanCoversSurrogatePairWhole()
{
    const QString text = QStringLiteral("x = \"\U0001F600\"\n");
    editor->setPlainText(text);
    editor->setLanguage(QStringLiteral("python"));
    QVERIFY(QChar(text[5]).isHighSurrogate()); // the pair really is 2 units
    QVERIFY(QChar(text[6]).isLowSurrogate());

    const auto spans = allSpans(editor);
    bool stringFound = false;
    for (const Span& s : spans) {
        if (s.kind == TK::String) {
            stringFound = true;
            QVERIFY(s.start <= 5 && s.end >= 7); // covers BOTH surrogates
        }
        // No token edge may cut INSIDE the pair at offset 6: tree-sitter
        // scans UTF-16LE and emits the string as one node. (Painting snaps
        // run edges to grapheme boundaries on top of this; the model must
        // not split it in the first place.)
        QVERIFY(s.start != 6);
        QVERIFY(s.end != 6);
    }
    QVERIFY(stringFound);
}

void TestCodeEditor::typedQuotesCloseStringIncrementally()
{
    // The ts_tree_edit-per-event + deferred-reparse pipeline must keep the
    // tree current across edits AND undos: a String span exists exactly
    // while the text contains a closed string.
    editor->setPlainText(QStringLiteral("s = abc"));
    editor->setLanguage(QStringLiteral("python"));
    const QVector<Span> baseline = allSpans(editor);
    QCOMPARE(baseline.size(), 3); // s, =, abc - no string yet
    QCOMPARE(countKind(baseline, TK::String), 0);

    // setPosition() deliberately breaks the undo chain (proven by
    // undoCaretMoveBreaksChain), so each keyClicks segment below is one
    // undo step. Typing an OPEN quote must not produce a String span...
    editor->setPosition({0, 7});
    QTest::keyClicks(editor, "\"");
    // Unterminated string: no String node (the other spans stay as-is).
    QCOMPARE(countKind(allSpans(editor), TK::String), 0);
    editor->setPosition({0, 8});
    QTest::keyClicks(editor, "abc");
    QCOMPARE(countKind(allSpans(editor), TK::String), 0); // still open
    editor->setPosition({0, 11});
    QTest::keyClicks(editor, "\""); // closes it
    QCOMPARE(editor->toPlainText(), QStringLiteral("s = abc\"abc\""));
    const auto closed = allSpans(editor);
    QVERIFY(countKind(closed, TK::String) == 1);
    for (const Span& s : closed)
        if (s.kind == TK::String) {
            QCOMPARE(s.start, 7); // the "abc" run incl. both quotes
            QCOMPARE(s.end, 12);
        }

    editor->undo(); // closing-quote chunk
    QCOMPARE(editor->toPlainText(), QStringLiteral("s = abc\"abc"));
    QCOMPARE(countKind(allSpans(editor), TK::String), 0);
    editor->undo(); // "abc" chunk
    QCOMPARE(editor->toPlainText(), QStringLiteral("s = abc\""));
    QCOMPARE(countKind(allSpans(editor), TK::String), 0);
    editor->undo(); // opening-quote chunk
    QCOMPARE(editor->toPlainText(), QStringLiteral("s = abc"));
    QVERIFY(allSpans(editor) == baseline);
}

void TestCodeEditor::coloredPaintChangesCommentInk()
{
    // Numeric pixel tripwire for the colored paint path (the only probe
    // available - no vision): green-dominant ink on the `return 1  # add`
    // line comes ONLY from Comment (#6A9955) and Number (#B5CEA8); the
    // Keyword blue and neutral inks are never green-dominant. Plain path
    // must draw ZERO green-dominant pixels there, colored path some
    // (measured 185 here; threshold stays far below to survive CI fonts).
    editor->setPlainText(QStringLiteral("def f(x):\n    return 1  # add\n"));
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int yTop = pad + lh; // line 1 band
    auto greenInLine1 = [&]() {
        const QImage img = editor->grab().toImage();
        int n = 0;
        for (int x = 0; x < img.width(); ++x)
            for (int y = yTop; y < yTop + lh && y < img.height(); ++y) {
                const QRgb px = img.pixel(x, y);
                if (qGreen(px) > qRed(px) + 10 && qGreen(px) > qBlue(px) + 10)
                    ++n;
            }
        return n;
    };
    QCOMPARE(greenInLine1(), 0);
    editor->setLanguage(QStringLiteral("python"));
    QVERIFY(greenInLine1() >= 20);
}

void TestCodeEditor::coloredPaintKeepsGlyphGeometry()
{
    // The colored path paints the SAME cached layout through
    // QTextLayout::draw(FormatRanges) instead of gs->line.draw - it must
    // change COLORS only, never glyph placement. Comparing whole bands
    // pixel-for-pixel cannot work (every non-empty python line receives
    // some capture, measured: even a lone `plain` becomes Variable), so
    // compare INK PROFILES instead: the set of columns containing ink
    // and the rows the ink spans must be identical before/after enabling
    // the grammar. Caret is parked past the text end and scanned out of
    // the window (grab() paints it; blink state could differ per grab).
    editor->setPlainText(QStringLiteral("def f(x):\n"));
    editor->setPosition({0, 12}); // caret past the text end (text is 10 wide)
    const QImage before = editor->grab().toImage();
    editor->setLanguage(QStringLiteral("python"));
    const QImage after = editor->grab().toImage();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int caretX = pad + int(editor->cellWidth() * 12);

    const QRgb base = before.pixel(0, 0); // padding corner = Base fill
    QVector<bool> colB(caretX, false), colA(caretX, false);
    QVector<bool> rowB(lh, false), rowA(lh, false);
    int changed = 0;
    for (int y = 0; y < lh; ++y) {
        const int yy = pad + y;
        QVERIFY2(yy < before.height() && yy < after.height(), "band outside grab");
        for (int x = 0; x < caretX; ++x) {
            const QRgb pb = before.pixel(x, yy);
            const QRgb pa = after.pixel(x, yy);
            if (pb != base)
                colB[x] = rowB[y] = true;
            if (pa != base)
                colA[x] = rowA[y] = true;
            if (pb != pa)
                ++changed;
        }
    }
    QVERIFY(colB == colA); // same ink columns
    QVERIFY(rowB == rowA); // same vertical ink extent
    QVERIFY(changed > 0);  // colors really changed (not a vacuous pass)
}

void TestCodeEditor::largeDocViewportPolicyKeepsSpansExact()
{
    // The D2 adaptive policy (engine constants in HighlightEngine, bench
    // in tools/bench_ts_split.cpp) scopes parse+query to the visible
    // window once a document is big (>= 16k units) and a viewport has
    // been painted. This test pins the CONTRACT: the policy must be
    // invisible to the public highlightSpans() API. Every request window
    // - inside the viewport, inside the parsed tree, or beyond both -
    // returns exactly the spans the never-painted (full-tree) reference
    // editor produces.
    auto buildDoc = [] {
        QString text;
        for (int b = 0; b < 400; ++b)
            text += QStringLiteral("def func%1(arg_a, arg_b):\n"
                                   "    total = arg_a + arg_b  # accumulate func%1\n"
                                   "    if total > 100:\n"
                                   "        return \"value-%1\" % total\n"
                                   "    return [x for x in range(arg_a, arg_b)]\n\n")
                        .arg(b);
        return text;
    };
    const QString text = buildDoc();
    QVERIFY2(text.size() >= 16 * 1024, "fixture below the policy size floor (kViewportMinUnits)");

    // Reference through the SAME public API but the full-tree path: a
    // never-painted editor never feeds a viewport, so the engine stays
    // unscoped for it.
    CodeEditor ref;
    ref.setPlainText(text);
    ref.setLanguage(QStringLiteral("python"));
    const QVector<Span> reference = allSpans(&ref);
    QVERIFY(reference.size() > 1000); // sanity: the doc really produces lots of ink

    editor->setPlainText(text);
    editor->setLanguage(QStringLiteral("python"));

    // Block b occupies lines 6b..6b+4 plus a blank line at 6b+5; its
    // comment marker sits on line 6b+1.
    auto commentAt = [&](int b) {
        const QString marker = QStringLiteral("# accumulate func%1\n").arg(b);
        const int p = text.indexOf(marker);
        Q_ASSERT(p >= 0);
        return Span{p, p + int(marker.size()) - 1, TK::Comment}; // span ends before '\n'
    };
    auto hasSpan = [](const QVector<Span>& spans, const Span& want) {
        return spans.contains(want);
    };

    // 1) Cold first paint: one full parse (tree covers the whole doc),
    // but the capture walk is already window-scoped (the policy's query
    // half needs only a viewport, not the parse-mode flip).
    editor->grab(); // synchronous paint feeds the viewport [line0 .. line ~23]

    const Span top = commentAt(0); // first block: inside the first window
    QVERIFY(hasSpan(editor->highlightSpans(top.start, top.end + 5), top));

    const Span tail = commentAt(399); // far outside: served by a re-query
    // on the still-current full tree (coverage, not escalation).
    QVERIFY(hasSpan(editor->highlightSpans(tail.start, tail.end + 5), tail));

    // 2) One wheel throw + repaint: the engine (in Viewport parse mode by
    // now - python's incremental full reparse busts the budget at this
    // size) re-parses ONLY the new window anchored at the nearest col-0
    // line above. Block 200 (comment line 1201) must come out of that
    // window-parsed tree byte-exact vs the reference.
    QWheelEvent wheel(QPointF(300, 200), QPointF(300, 200), QPoint(0, 0),
                      QPoint(0, -120 * 400), Qt::NoButton, Qt::NoModifier,
                      Qt::NoScrollPhase, false); // one throw down 1200 lines
    QVERIFY(QApplication::sendEvent(editor, &wheel));
    QVERIFY(editor->firstVisibleLine() > 1000); // the throw landed deep in the doc
    editor->grab();

    const Span mid = commentAt(200);
    QVERIFY(editor->firstVisibleLine() <= 6 * 200 + 1);
    QVERIFY(editor->firstVisibleLine() + editor->visibleLineCount() >= 6 * 200 + 1);
    QVERIFY(hasSpan(editor->highlightSpans(mid.start, mid.end + 5), mid));

    // Strongest window check: EVERY span of block 200 equals the
    // reference's spans over the same byte-exact block bounds.
    const int blockStart = text.indexOf(QStringLiteral("def func200("));
    const int blockEnd = text.indexOf(QStringLiteral("def func201("));
    QVector<Span> refBlock;
    for (const Span& s : reference)
        if (s.start >= blockStart && s.end <= blockEnd)
            refBlock.push_back(s);
    QVERIFY(editor->highlightSpans(blockStart, blockEnd) == refBlock);

    // 3) Typing inside the window: the ts_tree_edit pipeline plus the
    // viewport reparse must keep the comment's geometry exact. setPosition
    // breaks the undo chain (undoCaretMoveBreaksChain), so one Ctrl+Z
    // reverts the whole "# hi" burst.
    const int markerLine = 6 * 200 + 1;
    const int markerCol = mid.start - (text.lastIndexOf('\n', mid.start - 1) + 1);
    editor->setPosition({markerLine, markerCol + 1}); // just after the '#'
    QTest::keyClicks(editor, "# hi");
    editor->grab(); // paints the dirty window: incremental viewport reparse
    const Span grown{mid.start, mid.end + 4, TK::Comment};
    QVERIFY(hasSpan(editor->highlightSpans(grown.start, grown.end + 5), grown));

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), text); // burst is ONE undo step
    editor->grab();
    QVERIFY(hasSpan(editor->highlightSpans(mid.start, mid.end + 5), mid));

    // 4) Escalation exactness: a whole-document dump can't be served by
    // any window tree, so spansFor pays one synchronous full pass; the
    // result must equal the full-tree reference element-for-element.
    QVERIFY(allSpans(editor) == reference);
}

// --- decorations + gutter (M5, Phase D3) ---------------------------------

void TestCodeEditor::gutterDefaultAndOffCollapsesGeometry()
{
    // Monaco parity: gutter is On by default, and contentLeft() is the x
    // anchor all text geometry converges on.
    QCOMPARE(editor->lineNumbersMode(), CodeEditor::LineNumbersMode::On);
    editor->setPlainText(QStringLiteral("abc"));
    QVERIFY(editor->gutterWidth() > 0);
    QVERIFY(editor->contentLeft() > editor->padding());

    // Off mode collapses the pre-M5 geometry bit-for-bit: the gutter
    // leaves no width and xForCol lands exactly on the old padding edge.
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::Off);
    QCOMPARE(editor->gutterWidth(), 0);
    QCOMPARE(editor->contentLeft(), editor->padding());
    QCOMPARE(editor->xForCol(0, 0), double(editor->padding()));
    QCOMPARE(editor->lineNumberText(0), QString());
}

void TestCodeEditor::gutterWidthGrowsAtLineCountCrossover()
{
    const double cw = editor->cellWidth();
    editor->setPlainText(QStringLiteral("1\n2\n3\n4\n5\n6\n7\n8\n9")); // 9 lines: 1 digit
    const int w9 = editor->gutterWidth();
    QVERIFY(w9 > 0); // default On
    editor->setPlainText(QStringLiteral("1\n2\n3\n4\n5\n6\n7\n8\n9\n10")); // 10: 2 digits
    const int w10 = editor->gutterWidth();
    // DoD: the digit column is qRound(digits * cw), so the 9->10 line
    // crossover (1 digit -> 2 digits) grows the gutter by one digit step.
    QCOMPARE(w10 - w9, qRound(2 * cw) - qRound(cw));

    // Same digit width in every numbering mode (relative distances and
    // interval absolutes never exceed lineCount digits).
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::Relative);
    QCOMPARE(editor->gutterWidth(), w10);
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::Interval);
    QCOMPARE(editor->gutterWidth(), w10);
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::On);

    // A reserved breakpoint slot appears while ANY breakpoint exists and
    // then stays constant: adding/moving a dot must not shift the digits.
    editor->setBreakpointLines({3});
    const int wBp = editor->gutterWidth();
    QVERIFY(wBp > w10);
    editor->setBreakpointLines({5});
    QCOMPARE(editor->gutterWidth(), wBp);
    editor->setBreakpointLines({});
    QCOMPARE(editor->gutterWidth(), w10);
}

void TestCodeEditor::gutterLineNumbersModeMath()
{
    QStringList rows;
    for (int i = 1; i <= 30; ++i)
        rows << QString::number(i);
    editor->setPlainText(rows.join(QLatin1Char('\n'))); // exactly 30 lines

    // On: 1-based display of the absolute number (the widget stays 0-based).
    editor->grab(); // smoke: On-mode number painting
    QCOMPARE(editor->lineNumberText(0), QStringLiteral("1"));
    QCOMPARE(editor->lineNumberText(29), QStringLiteral("30"));
    QCOMPARE(editor->lineNumberText(30), QString()); // out of range: nothing drawn

    // Relative: distance to the caret line; the caret line itself shows
    // its absolute number (Monaco's relative-mode behavior).
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::Relative);
    editor->setPosition({15, 0});
    QCOMPARE(editor->lineNumberText(15), QStringLiteral("16")); // the caret line
    QCOMPARE(editor->lineNumberText(13), QStringLiteral("2"));
    QCOMPARE(editor->lineNumberText(20), QStringLiteral("5"));
    // The math follows the caret (the gutter repaints with it).
    editor->setPosition({29, 0});
    QCOMPARE(editor->lineNumberText(28), QStringLiteral("1"));
    QCOMPARE(editor->lineNumberText(29), QStringLiteral("30"));

    // Interval: the absolute number only on 1-based multiples of 10
    // (Monaco's interval behavior); elsewhere nothing is drawn.
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::Interval);
    editor->grab(); // smoke: sparse interval numbers + blank rows paint
    QCOMPARE(editor->lineNumberText(9), QStringLiteral("10"));
    QCOMPARE(editor->lineNumberText(19), QStringLiteral("20"));
    QCOMPARE(editor->lineNumberText(0), QString());
    QCOMPARE(editor->lineNumberText(5), QString());
}

void TestCodeEditor::decorationsRoundTripUpdateRemove()
{
    editor->setPlainText(QStringLiteral("aaa\nbbb\nccc\nddd"));
    using Diag = CodeEditor::Diagnostic;
    // add = set: the getter returns the items sorted by start position.
    const Diag d1{2, 1, 2, 4, CodeEditor::Severity::Warning, QStringLiteral("w")};
    const Diag d0{0, 0, 0, 3, CodeEditor::Severity::Error, QStringLiteral("e")};
    editor->setDiagnostics({d1, d0});
    QVERIFY2(editor->diagnostics() == (QVector<Diag>{d0, d1}), "diagnostics not sorted round-trip");
    // update = set again with changed values (message survives round-trip).
    Diag d1b = d1;
    d1b.severity = CodeEditor::Severity::Hint;
    d1b.message = QStringLiteral("later");
    editor->setDiagnostics({d1b});
    QVERIFY(editor->diagnostics() == (QVector<Diag>{d1b}));
    // remove = set without the item.
    editor->setDiagnostics({});
    QVERIFY(editor->diagnostics().isEmpty());
    // Out-of-document items are stored verbatim (lineCount moves under
    // edits without losing consumer state); they just never paint.
    const Diag far{99, 0, 99, 2, CodeEditor::Severity::Information, {}};
    editor->setDiagnostics({far});
    QVERIFY(editor->diagnostics() == (QVector<Diag>{far}));
    // The post-1.8.0 additive `source` label: the view carries it OPAQUELY
    // (the painter ignores it) and round-trips it verbatim; records that
    // never set it stay equal (the sliver never broke old constructions).
    Diag d1s = d1;
    d1s.source = QStringLiteral("some-lsp");
    editor->setDiagnostics({d0, d1s});
    QVERIFY2(editor->diagnostics() == (QVector<Diag>{d0, d1s}),
             "the source label did not round-trip");
    editor->setDiagnostics({});

    // Breakpoints: stored sorted + deduplicated, cleared by empty set.
    editor->setBreakpointLines({5, 1, 3, 1});
    QCOMPARE(editor->breakpointLines(), (QVector<int>{1, 3, 5}));
    editor->setBreakpointLines({});
    QVERIFY(editor->breakpointLines().isEmpty());

    // Inlay hints sort by (line, col) and round-trip with their text.
    using Hint = CodeEditor::InlayHint;
    const Hint h1{1, 3, QStringLiteral(": int")};
    const Hint h0{0, 8, QStringLiteral(" // x")};
    editor->setInlayHints({h1, h0});
    QVERIFY(editor->inlayHints() == (QVector<Hint>{h0, h1}));
    editor->setInlayHints({});
    QVERIFY(editor->inlayHints().isEmpty());

    // Whole-line bands: swapped args are tolerated; clear reports -1.
    editor->setHighlightedLines(3, 1);
    QCOMPARE(editor->highlightedLinesStart(), 1);
    QCOMPARE(editor->highlightedLinesEnd(), 3);
    editor->clearHighlightedLines();
    QCOMPARE(editor->highlightedLinesStart(), -1);
    QCOMPARE(editor->highlightedLinesEnd(), -1);

    // Current-line band defaults ON since M18 (Background wash; the mode
    // enum replaced the old bool, whose setter/getter are delegates).
    QVERIFY(editor->currentLineHighlight());
    QCOMPARE(editor->currentLineMode() == CodeEditor::CurrentLineMode::Background, true);
    editor->setCurrentLineHighlight(false);
    QVERIFY(!editor->currentLineHighlight());
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::BackgroundFrame);
    QVERIFY(editor->currentLineHighlight());
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off);
    QVERIFY(!editor->currentLineHighlight());

    // Paint smoke: every layer live in one frame (the state checks above
    // stay pixel-free; this only proves the composite paint path runs -
    // bands, gutter glyphs, wavy underlines and hints together).
    editor->setBreakpointLines({0, 2});
    editor->setInlayHints({h1});
    editor->setHighlightedLines(1, 2);
    editor->setDiagnostics({d0, d1});
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::Relative);
    QVERIFY(!editor->grab().toImage().isNull());
}

// --- GATE 7 car P: per-producer diagnostic buckets ------------------------
// The view stores ONE BUCKET per producer label; a replacement touches only
// its own bucket. `setDiagnostics` owns the ANONYMOUS bucket and keeps the
// old whole-list behavior for a lone caller. `diagnosticsAtLine` is the
// FULL face list of one line, ordered by (source-rank, severity) — the
// owner's RULE A; with no priority set the order is severity-only, the
// pre-car face.

void TestCodeEditor::diagnosticBucketsReplaceOnlyTheirOwn()
{
    CodeEditor editor;
    editor.setPlainText(QStringLiteral("line one\nline two\nline three"));
    using Diag = CodeEditor::Diagnostic;
    const Diag a0{0, 0, 0, 4, CodeEditor::Severity::Error,
                  QStringLiteral("a0"), QStringLiteral("alpha")};
    const Diag a2{2, 0, 2, 4, CodeEditor::Severity::Warning,
                  QStringLiteral("a2"), QStringLiteral("alpha")};
    const Diag b0{0, 5, 0, 9, CodeEditor::Severity::Hint,
                  QStringLiteral("b0"), QStringLiteral("beta")};
    editor.setDiagnosticsForSource(QStringLiteral("alpha"), {a0, a2});
    editor.setDiagnosticsForSource(QStringLiteral("beta"), {b0});
    QCOMPARE(editor.diagnostics().size(), 3);

    // Replace ONE producer: the other's rows stand untouched.
    editor.setDiagnosticsForSource(QStringLiteral("alpha"), {a2});
    QCOMPARE(editor.diagnostics().size(), 2);
    for (const Diag& d : editor.diagnostics())
        QVERIFY(d.source != QStringLiteral("alpha")
                || d.message == QStringLiteral("a2"));
    // An empty feed RETIRES the bucket entirely.
    editor.setDiagnosticsForSource(QStringLiteral("beta"), {});
    QCOMPARE(editor.diagnostics().size(), 1);
    QCOMPARE(editor.diagnostics().first().source, QStringLiteral("alpha"));

    // The legacy door is the ANONYMOUS bucket: a lone old-style caller
    // keeps its whole-list semantics, and it never touches a named bucket.
    const Diag x{1, 0, 1, 4, CodeEditor::Severity::Information,
                 QStringLiteral("x"), QString()};
    editor.setDiagnostics({x});
    QCOMPARE(editor.diagnostics().size(), 2); // anon + alpha
    editor.setDiagnostics({});
    QCOMPARE(editor.diagnostics().size(), 1);
    QCOMPARE(editor.diagnostics().first().source, QStringLiteral("alpha"));
}

void TestCodeEditor::diagnosticsAtLineRanksSourceFirstThenSeverity()
{
    CodeEditor editor;
    editor.setPlainText(QStringLiteral("one\ntwo\nthree"));
    using Diag = CodeEditor::Diagnostic;
    const Diag bWarn{1, 0, 1, 3, CodeEditor::Severity::Warning,
                     QStringLiteral("build says"),
                     QStringLiteral("qmn-tasks")};
    const Diag aErr{1, 4, 1, 7, CodeEditor::Severity::Error,
                    QStringLiteral("server says"), QStringLiteral("clangd")};
    const Diag bNote{1, 8, 1, 9, CodeEditor::Severity::Information,
                     QStringLiteral("build note"),
                     QStringLiteral("qmn-tasks")};
    editor.setDiagnosticsForSource(QStringLiteral("qmn-tasks"),
                                   {bWarn, bNote});
    editor.setDiagnosticsForSource(QStringLiteral("clangd"), {aErr});

    // RULE A (the owner's choice): the SOURCE rank outranks severity — a
    // build WARNING is the face above a server ERROR; inside the bucket the
    // severity orders.
    editor.setDiagnosticSourcePriority(
        {QStringLiteral("qmn-tasks"), QStringLiteral("dap")});
    const auto ranked = editor.diagnosticsAtLine(1);
    QCOMPARE(ranked.size(), 3);
    QCOMPARE(ranked.at(0).message, QStringLiteral("build says"));
    QCOMPARE(ranked.at(1).message, QStringLiteral("build note"));
    QCOMPARE(ranked.at(2).message, QStringLiteral("server says"));
    QVERIFY(editor.diagnosticSourcePriority()
            == (QStringList{QStringLiteral("qmn-tasks"),
                             QStringLiteral("dap")}));

    // NO priority set: every source shares one rank, so the order is
    // severity-first — the pre-car face, byte-identical.
    editor.setDiagnosticSourcePriority({});
    const auto severityFirst = editor.diagnosticsAtLine(1);
    QCOMPARE(severityFirst.at(0).message, QStringLiteral("server says")); // Error first
    QCOMPARE(severityFirst.size(), 3);

    // Unlisted labels share the one LAST rank (an unknown producer never
    // outranks a listed one; the honest default).
    editor.setDiagnosticSourcePriority({QStringLiteral("clangd")});
    const auto unknownLast = editor.diagnosticsAtLine(1);
    QCOMPARE(unknownLast.at(0).message, QStringLiteral("server says"));
    QCOMPARE(unknownLast.at(1).message, QStringLiteral("build says")); // ties keep the
    QCOMPARE(unknownLast.at(2).message, QStringLiteral("build note")); // merged position order
}

// --- GATE 7 car P (P-2): the five-column gutter (layout Y) + tooltip ----
// The columns, left to right: the thin BASE-MARKS column, the number
// column (breakpoint dot at its left edge), the DIAGNOSTICS column (the
// shared problems face), the fold zone. The pins are doors + paint-as-
// numbers; the live QToolTip widget is never pinned (the no-live-IM class).

void TestCodeEditor::gutterColumnsLayoutIsVariantY()
{
    CodeEditor editor;
    editor.setPlainText(QStringLiteral("alpha\nbeta\ngamma"));
    using Diag = CodeEditor::Diagnostic;
    const Diag b1{1, 0, 1, 4, CodeEditor::Severity::Warning,
                  QStringLiteral("b1"), QStringLiteral("qmn-tasks")};
    editor.setDiagnosticsForSource(QStringLiteral("qmn-tasks"), {b1});
    editor.setBreakpointLines({1});
    editor.setBaseText(QStringLiteral("ALPHA\nbeta\ngamma")); // a modify hunk on 0

    // The arithmetic the paint obeys (public doors; the widths are
    // PERMANENT: a fed diagnostic, an armed base or a toggled priority
    // move no column — the I5 geometry law, restated for the new frame).
    const int gw = editor.gutterWidth();
    const int cl = editor.contentLeft();
    const int fz = editor.foldZoneWidth();
    const int gc = editor.baseMarksGutterWidth();
    const int dc = editor.diagnosticsGutterWidth();
    QVERIFY(gc > 0 && dc > 0 && fz > 0);
    QCOMPARE(editor.foldZoneLeft(), cl - fz); // the v1 right-edge law holds
    const QImage img = editor.grab().toImage();
    const int lh = editor.lineHeight();
    const int pad = editor.padding();
    const auto rowMid = [&](int line) { return pad + line * lh + lh / 2; };

    // The stripe sits flush at padding() inside its own column (line 0).
    const QColor mod = editor.theme()->ink(
        qmn::view::CodeEditorTheme::Role::BaseChangeModified);
    const InkRun stripe = inkRunOnRow(img, mod, rowMid(0), 0, cl);
    QVERIFY(stripe.count > 0);
    QCOMPARE(stripe.lo, pad);
    QVERIFY(stripe.hi < pad + gc);

    // The breakpoint dot decorates the number column's LEFT edge: its
    // center sits at padding() + baseMarksGutterWidth() + the re-derived
    // inner pad (the m3Pad reconstruction the M3 diff tests use).
    const QColor bp = editor.theme()->ink(
        qmn::view::CodeEditorTheme::Role::Breakpoint);
    const InkRun dot = inkRunOnRow(img, bp, rowMid(1), 0, cl);
    QVERIFY(dot.count > 0);
    const int innerPad = std::max(3, qRound(editor.cellWidth()));
    const int expectCx = pad + gc + innerPad;
    QVERIFY2(qAbs((dot.lo + dot.hi) / 2 - expectCx) <= 1,
             qPrintable(QStringLiteral("bp dot [%1..%2] vs cx %3")
                            .arg(dot.lo).arg(dot.hi).arg(expectCx)));

    // The severity dot owns the diagnostics column: fully inside
    // [foldZoneLeft()-dc, foldZoneLeft()) — RIGHT of the digits, LEFT of
    // the fold zone (the pre-car right-digit-padding face is retired).
    const QColor warn = QColor::fromRgb(
        editor.theme()->severityInk(CodeEditor::Severity::Warning));
    const InkRun sev = inkRunOnRow(img, warn, rowMid(1), 0, cl);
    QVERIFY(sev.count > 0);
    QVERIFY2(sev.lo >= editor.foldZoneLeft() - dc
                 && sev.hi < editor.foldZoneLeft(),
             qPrintable(QStringLiteral("sev dot [%1..%2] vs zone %3 dc %4")
                            .arg(sev.lo).arg(sev.hi)
                            .arg(editor.foldZoneLeft()).arg(dc)));

    // Columns are permanent: the face list, a second producer and the
    // priority knob move NOTHING (the stripe/bucket pins own the ink;
    // this owns the frame).
    editor.setDiagnosticsForSource(QStringLiteral("clangd"), {
        {1, 6, 1, 9, CodeEditor::Severity::Error,
         QStringLiteral("e1"), QStringLiteral("clangd")}});
    editor.setDiagnosticSourcePriority({QStringLiteral("qmn-tasks")});
    QCOMPARE(editor.gutterWidth(), gw);
    QCOMPARE(editor.contentLeft(), cl);
    QCOMPARE(editor.foldZoneLeft(), cl - fz);
}

void TestCodeEditor::gutterMarksTooltipAggregatesTheLinesMarks()
{
    CodeEditor editor;
    editor.setPlainText(QStringLiteral("one\ntwo\nthree"));
    using Diag = CodeEditor::Diagnostic;
    const Diag bWarn{1, 0, 1, 3, CodeEditor::Severity::Warning,
                     QStringLiteral("build says"),
                     QStringLiteral("qmn-tasks")};
    const Diag aErr{1, 4, 1, 7, CodeEditor::Severity::Error,
                    QStringLiteral("server says"), QStringLiteral("clangd")};
    editor.setDiagnosticsForSource(QStringLiteral("qmn-tasks"), {bWarn});
    editor.setDiagnosticsForSource(QStringLiteral("clangd"), {aErr});
    editor.setDiagnosticSourcePriority(
        {QStringLiteral("qmn-tasks"), QStringLiteral("dap")});
    editor.setBreakpointLines({1});

    const int lh = editor.lineHeight();
    const int pad = editor.padding();
    const int yRow1 = pad + lh + lh / 2;
    const int dc = editor.diagnosticsGutterWidth();
    const QPoint overDot(editor.foldZoneLeft() - dc / 2, yRow1);

    // THE AGGREGATE (the owner's face): one line per mark, FACE order
    // (source-rank, then severity — RULE A puts the build first), the
    // breakpoint row leads, messages verbatim, sources in brackets.
    QCOMPARE(editor.gutterMarksTooltipAt(overDot),
             QStringLiteral("breakpoint\n"
                            "warning: build says [qmn-tasks]\n"
                            "error: server says [clangd]"));

    // The breakpoint slot answers too (same list — the truth is the
    // LINE's list, not the column's).
    const int gc = editor.baseMarksGutterWidth();
    const int innerPad = std::max(3, qRound(editor.cellWidth()));
    const QPoint overBp(pad + gc + innerPad, yRow1);
    QCOMPARE(editor.gutterMarksTooltipAt(overBp),
             QStringLiteral("breakpoint\n"
                            "warning: build says [qmn-tasks]\n"
                            "error: server says [clangd]"));

    // The base-marks column NEVER triggers this text (the owner excluded
    // the base marks: the stripe IS their story).
    QCOMPARE(editor.gutterMarksTooltipAt(QPoint(pad + gc / 2, yRow1)),
             QString());
    // A row without marks, a column without marks, and the digit zone all
    // answer the silence.
    QCOMPARE(editor.gutterMarksTooltipAt(QPoint(overDot.x(), pad + lh / 2)),
             QString());
    QCOMPARE(editor.gutterMarksTooltipAt(QPoint(pad + gc + 2 * innerPad + 2,
                                                yRow1)),
             QString());
    // Gutter Off: no chrome, no tooltip.
    editor.setLineNumbersMode(CodeEditor::LineNumbersMode::Off);
    QCOMPARE(editor.gutterMarksTooltipAt(overDot), QString());
}

// --- GATE 4 car I5: base-vs-buffer change marks (the git gutter) ----------
// The contract is the hpp block + PLAN's I5 opening record. The marks are
// DERIVED state: there is no setter that hands the view a stripe, so every pin
// here is either the projected table, a refusal face, or paint as NUMBERS.

void TestCodeEditor::baseMarksProjectHunksWithTheirKinds()
{
    // The numbers below are the layer's OWN output (probed at
    // /tmp/opencode/probe_i5.cpp before the pins were written — never guessed).
    // Every mutation drives the compute through the MANUAL door: that is the
    // synchronous face of the same machine, it keeps the table pins exact and
    // instant, and the automatic debounce path gets its own slot below
    // (baseMarksFollowTypingAndNeverAskForASave) rather than a sleep here.
    const auto recompute = [&] { QVERIFY(editor->refreshBaseChanges()); };

    editor->setPlainText(QStringLiteral("a\nb\nc\nd"));
    QCOMPARE(editor->hasBaseText(), false);
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::NoBase);
    QVERIFY(editor->baseChanges().isEmpty()); // the silence face: no base, no marks

    editor->setBaseText(QStringLiteral("a\nb\nc\nd"));
    QCOMPARE(editor->hasBaseText(), true);
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
    QVERIFY(editor->baseChanges().isEmpty()); // identical pair: zero hunks
    QCOMPARE(editor->baseChangesCoarse(), false);

    // Modify: one hunk, one record, both sides named.
    editor->setPlainText(QStringLiteral("a\nB\nc\nd"));
    recompute();
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {1, 1, 1, 1, CodeEditor::BaseChangeKind::Modify}}));

    // Pure insert: the base side of the hunk is EMPTY (span/baseSpan is the
    // layer's count projected, not an invention of the view).
    editor->setBaseText(QStringLiteral("a\nb"));
    editor->setPlainText(QStringLiteral("a\nx\ny\nb"));
    recompute();
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {1, 2, 1, 0, CodeEditor::BaseChangeKind::Insert}}));

    // Pure delete: NO buffer line to stripe — span 0, and the record still
    // carries the base side so a consumer can REVERT the block.
    editor->setBaseText(QStringLiteral("a\nx\ny\nb"));
    editor->setPlainText(QStringLiteral("a\nb"));
    recompute();
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {1, 0, 1, 2, CodeEditor::BaseChangeKind::Delete}}));

    // Two hunks far apart: the list is ASCENDING (the layer's invariant, and
    // the paint's forward cursors read it — an unsorted list would be a bug).
    editor->setBaseText(QStringLiteral("a\nb\nc\nd\ne"));
    editor->setPlainText(QStringLiteral("A\nb\nc\nd\nE"));
    recompute();
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {0, 1, 0, 1, CodeEditor::BaseChangeKind::Modify},
        {4, 1, 4, 1, CodeEditor::BaseChangeKind::Modify}}));

    // TOUCHING edits are ONE hunk (the layer's maximal-block law): the marks
    // list's size IS the hunk count, which is what every cap face counts.
    editor->setBaseText(QStringLiteral("a\nb\nc\nd"));
    editor->setPlainText(QStringLiteral("A\nB\nc\nd"));
    recompute();
    QCOMPARE(editor->baseChanges().size(), 1);
    QCOMPARE(editor->baseChanges()[0].span, 2);

    // A multi-line replace stays one record (no per-line inflation).
    editor->setBaseText(QStringLiteral("a\nb\nc\nd\ne"));
    editor->setPlainText(QStringLiteral("a\nX\nY\nZ\ne"));
    recompute();
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {1, 3, 1, 3, CodeEditor::BaseChangeKind::Modify}}));

    // The clear door: the base AND the marks go, in silence (removing a base
    // the caller armed is not a refusal).
    editor->clearBaseText();
    QCOMPARE(editor->hasBaseText(), false);
    QVERIFY(editor->baseChanges().isEmpty());
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::NoBase);
    QCOMPARE(editor->refreshBaseChanges(), false); // nothing to recompute
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\nX\nY\nZ\ne"));
    // The view NEVER mutates on its own behalf (the revert decision is the
    // caller's, and it rides the already-public applyTextEdits).
}

void TestCodeEditor::baseMarksFollowTheBuffersOwnLineLaw()
{
    // The split law was MEASURED first (the probe: TextBuffer counts a trailing
    // '\n' as a final EMPTY line and keeps '\r' as line CONTENT), and
    // QString::split('\n') is that law field-for-field. The pair below is the
    // difference between a mark and no mark — an invented drop or an invented
    // '\r' strip would stripe a file that never changed. (Same manual-door
    // shape as the slot above; the set door itself computes synchronously, so
    // only the mutations after it need the explicit recompute.)
    const auto recompute = [&] { QVERIFY(editor->refreshBaseChanges()); };

    editor->setPlainText(QStringLiteral("a\nb\n")); // THREE buffer lines
    editor->setBaseText(QStringLiteral("a\nb\n"));
    QVERIFY2(editor->baseChanges().isEmpty(), "the trailing-newline pair must match");

    // The base keeps its final empty line, the buffer dropped it: ONE delete,
    // anchored out of range (line == lineCount) — the EOF hairline face.
    editor->setBaseText(QStringLiteral("a\nb\n"));
    editor->setPlainText(QStringLiteral("a\nb"));
    recompute();
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {2, 0, 2, 1, CodeEditor::BaseChangeKind::Delete}}));

    // ...and the mirror (the file GAINED a trailing newline): one insert hunk.
    editor->setBaseText(QStringLiteral("a\nb"));
    editor->setPlainText(QStringLiteral("a\nb\n"));
    recompute();
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {2, 1, 2, 0, CodeEditor::BaseChangeKind::Insert}}));

    // CRLF vs CRLF matches content-vs-content on its own — NO normalization,
    // because the buffer holds the '\r' too. Stripping the base's '\r' would
    // make every line of a Windows checkout read as modified.
    editor->setPlainText(QStringLiteral("a\r\nb\r\n"));
    editor->setBaseText(QStringLiteral("a\r\nb\r\n"));
    QVERIFY2(editor->baseChanges().isEmpty(), "CRLF pair must match without stripping");

    // CRLF base vs LF buffer is a REAL difference the gutter shows: the core's
    // code-unit law refuses to be clever about line endings, and the base door
    // follows the same rule (recorded, not smoothed over).
    editor->setPlainText(QStringLiteral("a\nb"));
    editor->setBaseText(QStringLiteral("a\r\nb"));
    recompute();
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {0, 1, 0, 1, CodeEditor::BaseChangeKind::Modify}}));

    // An EMPTY base is still a base (its own line count is 1), so a non-empty
    // buffer reads as one Modify hunk, NOT a pure insert. A consumer's "this
    // file is new" face is NO BASE (the app's untracked rule), not "" — and an
    // empty pair matches itself.
    editor->setPlainText(QString());
    editor->setBaseText(QString());
    QVERIFY(editor->baseChanges().isEmpty());
    editor->setPlainText(QStringLiteral("a\nb"));
    recompute();
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {0, 2, 0, 1, CodeEditor::BaseChangeKind::Modify}}));
}

void TestCodeEditor::baseMarksNeverMoveGutterOrTextGeometry()
{
    // THE geometry pin of the car (the frozen-surface law): a base NEVER moves
    // anything, in any of its faces — armed, cleared, with or without the
    // breakpoint slot armed, in every gutter mode. The stripe is painted inside
    // the frame that already exists, which is the whole point of the placement.
    editor->setPlainText(QStringLiteral("alpha\nbeta\ngamma\ndelta"));
    const int lh = editor->lineHeight();

    const auto frameOf = [&](CodeEditor::LineNumbersMode mode) {
        editor->setLineNumbersMode(mode);
        const int pad = editor->padding();
        return GutterFrame{editor->gutterWidth(), editor->contentLeft(),
                           editor->foldZoneLeft(), editor->foldZoneWidth(),
                           qRound(editor->xForCol(0, 0)), qRound(editor->xForCol(2, 3)),
                           editor->positionAt(QPoint(pad + 2, pad + 2 * lh + lh / 2)).line,
                           editor->positionAt(QPoint(editor->contentLeft()
                                                         + qRound(2.5 * editor->cellWidth()),
                                                     pad + 2 * lh + lh / 2)).col};
    };
    using Mode = CodeEditor::LineNumbersMode;
    for (auto mode : {Mode::On, Mode::Relative, Mode::Interval, Mode::Off}) {
        const GutterFrame before = frameOf(mode);
        editor->setBaseText(QStringLiteral("ALPHA\nbeta\nGAMMA\ndelta\nextra"));
        pinFramesEqual(frameOf(mode), before); // armed: nothing moved
        editor->clearBaseText();
        pinFramesEqual(frameOf(mode), before); // cleared: nothing moved back either
    }

    // The breakpoint slot is the counter-example: a caller asking for a glyph
    // slot DOES move the frame (the M5 reserved-slot law), and the base armed
    // on top of it then moves nothing again.
    const GutterFrame bare = frameOf(Mode::On);
    editor->setBreakpointLines({1});
    const GutterFrame bps = frameOf(Mode::On);
    QVERIFY(bps.gutter > bare.gutter);
    editor->setBaseText(QStringLiteral("ALPHA\nbeta\nGAMMA\ndelta\nextra"));
    pinFramesEqual(frameOf(Mode::On), bps);
    editor->clearBaseText();
    editor->setBreakpointLines({});
    pinFramesEqual(frameOf(Mode::On), bare);
}

void TestCodeEditor::baseMarksFaceTheTwoCapsAndTheManualDoor()
{
    // The caps are CLASS CONSTANTS a test can NAME (I4's law), and their values
    // come from the measurement run at the OPENING (PLAN's I5 record): the live
    // path stops where a re-diff stops being single-digit ms; the one-shot door
    // stops where ~90 ms is still an acceptable price for an explicit ask.
    QCOMPARE(CodeEditor::kBaseLiveMaxLines, 20000);
    QCOMPARE(CodeEditor::kBaseMaxLines, 200000);

    const auto doc = [](int lines) {
        QStringList list;
        list.reserve(lines);
        for (int i = 0; i < lines; ++i)
            list << QStringLiteral("line%1").arg(i);
        return list.join(QLatin1Char('\n')); // exactly `lines` buffer lines
    };

    // ONE line over the LIVE cap: the SET door computes (an explicit ask rides
    // the absolute cap), the marks are Live, and the FIRST mutation refuses.
    const int over = CodeEditor::kBaseLiveMaxLines + 1;
    editor->setPlainText(doc(over));
    editor->setBaseText(doc(over).replace(QStringLiteral("line0"), QStringLiteral("CHANGED")));
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
    QCOMPARE(editor->baseChanges().size(), 1);
    QCOMPARE(editor->lineCount(), over);

    // The live path refuses (the pair is over the live cap): the marks SURVIVE
    // — they are the evidence the face talks about — and Stale says they no
    // longer describe the text. The file is never silently re-diffed per burst.
    editor->applyTextEdits({{500, 0, 500, 5, QStringLiteral("EDITED")}});
    QTRY_VERIFY_WITH_TIMEOUT(!editor->baseMarksPending(), 4000);
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Stale);
    QCOMPARE(editor->baseChanges().size(), 1); // the last computed marks stay

    // The manual door recomputes anyway and says so (true == Live again).
    QVERIFY(editor->refreshBaseChanges());
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
    QCOMPARE(editor->baseChanges().size(), 2); // both edits now accounted for

    // OVER the absolute cap: nothing is computed, nothing reads, and the door
    // refuses out loud (false) instead of pretending.
    const int huge = CodeEditor::kBaseMaxLines + 1;
    editor->setPlainText(doc(huge));
    editor->setBaseText(doc(huge));
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::TooLarge);
    QVERIFY(editor->baseChanges().isEmpty());
    QCOMPARE(editor->refreshBaseChanges(), false);
    QCOMPARE(editor->baseChangesCoarse(), false); // a refusal is not a coarse mark

    // The refusal is NOT sticky, and the face tracks the PAIR, not one side:
    // shrink the buffer and the pair is STILL over the absolute cap (the armed
    // base is the huge half), so TooLarge keeps its precedence over Stale — a
    // face naming the smaller number would lie about what the compute costs.
    editor->setPlainText(doc(over));
    QTRY_VERIFY_WITH_TIMEOUT(!editor->baseMarksPending(), 4000);
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::TooLarge);
    QVERIFY(editor->baseChanges().isEmpty());

    // Re-set the base at the smaller size: the set door is an explicit ask, it
    // computes again, and the refusal left no residue behind.
    editor->setBaseText(doc(over).replace(QStringLiteral("line7"), QStringLiteral("CHANGED")));
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
    QCOMPARE(editor->baseChanges().size(), 1);
    QCOMPARE(editor->baseChanges()[0].line, 7);
}

void TestCodeEditor::baseMarksFollowTypingAndNeverAskForASave()
{
    // THE posture of the car: the gutter speaks about the BUFFER. Typing moves
    // the marks; no save, no subprocess, no document mutation of any kind
    // (the deliberate opposite of I4's problem-matcher posture, PLAN's pair).
    editor->setPlainText(QStringLiteral("alpha\nbeta\ngamma"));
    editor->setBaseText(QStringLiteral("alpha\nbeta\ngamma"));
    QVERIFY(editor->baseChanges().isEmpty());
    editor->setFocus();
    QTest::qWait(20);

    // One keystroke on line 1 changes the BUFFER (the document stays dirty and
    // unsaved — there is no save door in the view at all). setPlainText parked
    // the caret at (0,0); Down moves it to the line the base will call changed.
    QTest::keyClick(editor, Qt::Key_Down);
    QTest::keyClick(editor, Qt::Key_B); // an unmodified click types a lowercase
    // 'b' on this platform (a Shift-modified one does too, offscreen: the
    // platform maps the text, not the modifier) — the pin follows the KEY, not
    // the intent, which is the same discipline the frozen keymap pins use.
    QVERIFY2(editor->toPlainText().startsWith(QStringLiteral("alpha\nbbeta")),
             qPrintable(editor->toPlainText()));

    // The seam is ARMED (the burst coalesces — the M10 shape, and now an
    // observable face of it), and inside the window nothing has moved yet.
    QVERIFY(editor->baseMarksPending());
    QTest::qWait(60);
    QVERIFY(editor->baseChanges().isEmpty());
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);

    // After the debounce the mark is there, and the text is still what the user
    // typed (the compute NEVER writes to the document).
    const QString typed = editor->toPlainText();
    QTRY_VERIFY_WITH_TIMEOUT(!editor->baseMarksPending(), 4000);
    QCOMPARE(editor->baseChanges().size(), 1);
    QCOMPARE(editor->baseChanges()[0].line, 1); // the line the keystroke hit
    QCOMPARE(editor->baseChanges()[0].kind, CodeEditor::BaseChangeKind::Modify);
    QCOMPARE(editor->toPlainText(), typed);

    // Undo moves the marks too (the observer is the whole mutation seam:
    // typing, paste, undo replay and setPlainText alike).
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QTRY_VERIFY_WITH_TIMEOUT(!editor->baseMarksPending(), 4000);
    QVERIFY(editor->baseChanges().isEmpty());
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
}

void TestCodeEditor::diffModeSuppressesBaseMarksAndClearingRestoresThem()
{
    // Two change stories in one gutter is a lie, so the M10 chrome wins while
    // it lives — but the BASE stays armed and the marks come back synchronously
    // when it leaves (no re-arm, no debounce race in the read door).
    editor->setPlainText(QStringLiteral("a\nB\nc"));
    editor->setBaseText(QStringLiteral("a\nb\nc"));
    QCOMPARE(editor->baseChanges().size(), 1);
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);

    editor->setDiffDocuments(QStringLiteral("orig"), QStringLiteral("a\nB\nc"), QString());
    QVERIFY(editor->isDiffMode());
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::DiffMode);
    QVERIFY2(editor->baseChanges().isEmpty(), "diff mode owns the change story");
    QCOMPARE(editor->hasBaseText(), true); // SUPPRESSED, not dropped

    // The set door refuses while diff mode lives, and touches NOTHING: the
    // armed base survives the refusal, the new text is simply not armed.
    editor->setBaseText(QStringLiteral("totally\ndifferent"));
    QCOMPARE(editor->hasBaseText(), true);
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::DiffMode);

    editor->clearDiffDocuments();
    QVERIFY(!editor->isDiffMode());
    QCOMPARE(editor->baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
    QCOMPARE(editor->baseChanges().size(), 1); // the same mark, no re-arm asked
    QCOMPARE(editor->baseChanges()[0], (CodeEditor::BaseChange{1, 1, 1, 1,
                                                               CodeEditor::BaseChangeKind::Modify}));
}

void TestCodeEditor::baseStripePaintsInItsOwnLeftColumn()
{
    // GATE 7 car P LAYOUT FLIP (named pair with the pre-car
    // baseStripePaintsInsideTheFoldZoneLeftStrip, which pinned the stripe
    // in the fold zone's left strip): the stripe now lives in its OWN
    // thin column, the gutter's leftmost strip — flush against the
    // widget's left padding, NEVER over the numbers, and the fold zone
    // carries NOTHING of the stripe ink any more (the other half of the
    // flip). Frame laws that did NOT flip: contiguous bar, per-row
    // height, negative controls, digits untouched.
    editor->setPlainText(QStringLiteral("a\nB\nc\nD\ne")); // two separate hunks
    editor->setBaseText(QStringLiteral("a\nb\nc\nd\ne"));
    QCOMPARE(editor->baseChanges().size(), 2);

    using Role = qmn::view::CodeEditorTheme::Role;
    auto* th = editor->theme(); // (the I5 car: no Theme alias needed)
    const QColor mod = th->ink(Role::BaseChangeModified);
    QVERIFY(mod.isValid());
    const QImage img = editor->grab().toImage();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int gl = editor->foldZoneLeft();
    const int fz = editor->foldZoneWidth();
    QVERIFY(fz > 0); // the zone is reserved whenever the gutter is on
    const auto rowMid = [&](int line) { return pad + line * lh + lh / 2; };

    // Changed line 1: one contiguous run, starting exactly at the widget's
    // left padding (the column's flush edge), ending inside the column.
    const InkRun run1 = inkRunOnRow(img, mod, rowMid(1), 0, editor->contentLeft());
    QVERIFY2(run1.count > 0, "no stripe painted on a changed line");
    QCOMPARE(run1.lo, pad);
    QVERIFY2(run1.hi < pad + editor->baseMarksGutterWidth(),
             "the stripe left its column");
    QCOMPARE(countExact(img, mod, gl, gl + fz, rowMid(1) - lh / 2,
                        rowMid(1) + lh / 2),
             0); // THE FLIP HALF: the fold zone is stripe-free chrome now
    QCOMPARE(run1.count, run1.hi - run1.lo + 1); // contiguous: one bar, not debris
    const int sw = run1.count;

    // The stripe covers the line's FULL row height — and only that row.
    QCOMPARE(countExact(img, mod, 0, editor->contentLeft(), pad + 1 * lh, pad + 2 * lh), sw * lh);
    // The unchanged neighbours carry NOTHING of this ink (negative controls).
    QCOMPARE(countExact(img, mod, 0, editor->contentLeft(), pad + 0 * lh, pad + 1 * lh), 0);
    QCOMPARE(countExact(img, mod, 0, editor->contentLeft(), pad + 2 * lh, pad + 3 * lh), 0);
    // The second hunk paints its own bar, same width, one row lower down.
    QCOMPARE(countExact(img, mod, 0, editor->contentLeft(), pad + 3 * lh, pad + 4 * lh), sw * lh);
    // And the numbers are NOT painted over: the digit ink of line 1 is still
    // there, right of the stripe and left of the fold zone.
    const int digitInk = countExact(img, th->ink(Role::GutterDigits),
                                    run1.hi + 1, gl, pad + 1 * lh, pad + 2 * lh);
    QVERIFY2(digitInk > 0, "the stripe painted over the line numbers");

    editor->clearBaseText();
    const QImage cleared = editor->grab().toImage();
    QCOMPARE(countExact(cleared, mod, 0, editor->contentLeft(), 0, editor->height()), 0);
}

void TestCodeEditor::baseStripeHidesWithFoldsAndGrowsWithWrapRuns()
{
    // The stripe rides the ONE view-line map, so the standing frame laws come
    // along for free: a fold hides its stripes (M13), a wrapped line's stripe
    // covers its whole SLOT RUN (M25). Both pinned as pixel COUNTS.
    editor->setPlainText(QStringLiteral("root\n  a\n  B\n  c\ntail"));
    editor->setBaseText(QStringLiteral("root\n  a\n  b\n  c\ntail"));
    QCOMPARE(editor->baseChanges().size(), 1);
    QCOMPARE(editor->baseChanges()[0].line, 2);

    using Role = qmn::view::CodeEditorTheme::Role;
    const QColor mod = editor->theme()->ink(Role::BaseChangeModified);
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    // GATE 7 car P (layout Y): the stripe counts scan the WHOLE gutter now —
    // the stripe lives in its own left column and the fold zone is
    // stripe-free, so [0, contentLeft()) is the honest window (the color is
    // exclusive to this layer, the counts stay exact).
    const int sw = inkRunOnRow(editor->grab().toImage(), mod,
                               pad + 2 * lh + lh / 2, 0,
                               editor->contentLeft()).count;
    QVERIFY(sw > 0);
    const auto stripeArea = [&] { return countExact(editor->grab().toImage(), mod,
                                                   0, editor->contentLeft(),
                                                   0, editor->height()); };
    const int unfolded = stripeArea();
    QCOMPARE(unfolded, sw * lh);

    // Fold the block away: line 2 has no slot, so its stripe is GONE (not
    // drawn at the fold's header, not squeezed somewhere else).
    QVERIFY(editor->foldLine(0));
    QVERIFY(editor->isFolded(0));
    QCOMPARE(stripeArea(), 0);
    editor->unfoldLine(0);
    QCOMPARE(stripeArea(), unfolded);

    // Soft wrap: the changed line now owns a SLOT RUN and the bar spans all of
    // it (the M25 law — one stripe per model line, painted one slot at a time).
    // A 200-char line wraps to several slots at this widget's width (no resize:
    // a 60px-wide editor would collapse the frame and say nothing about wrap).
    editor->options()->setSoftWrapEnabled(true);
    // The line must have BREAK OPPORTUNITIES: M25's discipline lets an
    // oversized token with no break site OVERFLOW its row rather than split it
    // (the frozen wrap law), so a 200-char unbroken word would wrap to exactly
    // one slot and teach nothing. Twenty words of ~10 chars each is the shape a
    // real source line has.
    QStringList words;
    for (int i = 0; i < 20; ++i)
        words << QStringLiteral("word%1pad").arg(i, 3, 10, QLatin1Char('0'));
    const QString longLine = words.join(QLatin1Char(' '));
    editor->setPlainText(QStringLiteral("root\n") + longLine + QStringLiteral("\ntail"));
    editor->setBaseText(QStringLiteral("root\n")
                        + QStringLiteral("CHANGED ") + longLine.mid(7)
                        + QStringLiteral("\ntail"));
    QCOMPARE(editor->baseChanges().size(), 1);
    QCOMPARE(editor->baseChanges()[0].line, 1);
    // (no visibleLineTotal() check here: with wrap ON the total is
    // PROVISIONAL until the rows are measured — M25's honest-total discipline —
    // so the paint is the measurement, and the bar's own height is the proof)
    const int per = sw * lh; // one slot row of stripe
    const int wrapped = countExact(editor->grab().toImage(), mod, 0,
                                   editor->contentLeft(), 0, editor->height());
    QVERIFY2(wrapped >= 2 * per, qPrintable(QStringLiteral(
        "wrapped=%1 per=%2 vt=%3 lines=%4 sw=%5")
            .arg(wrapped).arg(per).arg(editor->visibleLineTotal())
            .arg(editor->lineCount()).arg(sw)));
    QCOMPARE(wrapped % per, 0); // whole slot rows only (no half-row debris)
    QVERIFY(wrapped / per >= 2);
    editor->options()->setSoftWrapEnabled(false);
}

void TestCodeEditor::eofDeleteMarkHangsAtTheLastLinesBottomEdge()
{
    // The out-of-range anchor made visible: a removal at the very END of the
    // file anchors at lineCount(), a line with NO slot, so the mark hangs at
    // the BOTTOM edge of the last line. The record stays truthful either way
    // (marks are never clamped — the standing M5 decoration law).
    editor->setPlainText(QStringLiteral("a"));
    editor->setBaseText(QStringLiteral("a\nx\ny"));
    QCOMPARE(editor->baseChanges(), (QVector<CodeEditor::BaseChange>{
        {1, 0, 1, 2, CodeEditor::BaseChangeKind::Delete}}));
    QCOMPARE(editor->baseChanges()[0].line, editor->lineCount()); // out of range

    using Role = qmn::view::CodeEditorTheme::Role;
    const QColor del = editor->theme()->ink(Role::BaseChangeDeleted);
    const QImage img = editor->grab().toImage();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const InkRun run = inkRunOnRow(img, del, pad + lh - 1, 0, editor->contentLeft());
    QVERIFY2(run.count > 0, "the EOF delete mark did not paint");
    // GATE 7 car P (layout Y): the hairline sits in the git column's flush
    // edge — the widget's own left padding (was: the fold zone's left edge).
    QCOMPARE(run.lo, pad);
    // A HAIRLINE, not a fake stripe: 2px tall at the last row's bottom edge,
    // and nothing above it.
    QCOMPARE(countExact(img, del, run.lo, run.hi + 1, pad, pad + lh - 2), 0);
    QCOMPARE(countExact(img, del, run.lo, run.hi + 1, pad + lh - 2, pad + lh),
             run.count * 2);
}

void TestCodeEditor::overviewRulerBaseBandPaintProbe()
{
    // The ruler gets the same three inks as the gutter (one marker layer, one
    // ink — the M5/M24 convention), and it paints them FIRST among the marker
    // layers so the small state marks stay readable over a wide hunk band.
    //
    // MEASURED, and recorded because it is a trap: the ruler's OWN viewport
    // fill (OverviewViewportFill, alpha 26) is drawn LAST and covers the whole
    // strip whenever the document fits the window — it blends every marker ink
    // on the strip, which is why the pre-existing ruler probe uses hue
    // predicates. This probe compares EXACT colors (the theme-routing claim),
    // so it runs on a document that scrolls, where the frame does not blanket
    // the band.
    QStringList bufferDoc, baseDoc;
    for (int i = 0; i < 300; ++i) {
        bufferDoc << (i == 150 ? QStringLiteral("CHANGED")
                               : QStringLiteral("line%1").arg(i));
        baseDoc << QStringLiteral("line%1").arg(i);
    }
    editor->setPlainText(bufferDoc.join(QLatin1Char('\n')));
    editor->setBaseText(baseDoc.join(QLatin1Char('\n')));
    QCOMPARE(editor->baseChanges().size(), 1);
    QCOMPARE(editor->baseChanges()[0].line, 150);

    using Role = qmn::view::CodeEditorTheme::Role;
    auto* th = editor->theme(); // the theme object is the ink authority
    const QColor mod = th->ink(Role::BaseChangeModified);
    const int w = editor->width();
    const int h = editor->height();
    const int xs = w - CodeEditor::kOverviewRulerWidth;

    // Negative control: with no base armed the strip carries none of this ink
    // (and the same window is what the armed leg counts — same chrome, one
    // variable).
    editor->clearBaseText();
    QCOMPARE(countExact(editor->grab().toImage(), mod, xs, w, 0, h), 0);

    editor->setBaseText(baseDoc.join(QLatin1Char('\n')));
    const QImage img = editor->grab().toImage();
    // The band sits at the hunk's MAPPED place (the ruler's M7 ratio over slot
    // space), not anywhere in the strip.
    const int total = 2 * editor->padding() + editor->visibleLineTotal() * editor->lineHeight();
    const auto rulerY = [&](int docPx) { return int(qint64(docPx) * h / total); };
    const int y0 = rulerY(editor->padding() + 150 * editor->lineHeight());
    const int y1 = rulerY(editor->padding() + 151 * editor->lineHeight());
    const int litStrip = countExact(img, mod, xs, w, 0, h);
    QVERIFY2(litStrip >= 2, "no base band in the overview ruler");
    QCOMPARE(litStrip, countExact(img, mod, xs, w, y0 - 1, y1 + 1));

    // A band the size of the mapped row, in the strip's own inset (g.left()+3,
    // width-6): the marks do not smear the strip edge to edge.
    const int bandWidth = CodeEditor::kOverviewRulerWidth - 6;
    QCOMPARE(litStrip, bandWidth * qMax(2, y1 - y0));

    // Diff mode suppresses the bands exactly like the stripes (one gate, one
    // story: the two-column chrome owns the changes while it lives).
    editor->setDiffDocuments(QStringLiteral("x"), editor->toPlainText(), QString());
    QCOMPARE(countExact(editor->grab().toImage(), mod, xs, w, 0, h), 0);
    editor->clearDiffDocuments();
    QVERIFY(countExact(editor->grab().toImage(), mod, xs, w, 0, h) >= 2);
}

void TestCodeEditor::themeRoleOverrideMovesTheBaseMarkInk()
{
    // The M24 anti-hardcoding pin, per kind: the painted ink IS the role's ink,
    // so a consumer (or a preset) can retheme the git gutter without touching
    // the paint path. The Breakpoint role's old "fixed red" is the
    // counter-example this car does not repeat. The pin runs in the GUTTER,
    // where nothing composites over the stripe (the ruler's viewport fill would
    // blend the exact-color comparison — the ruler slot records that fact).
    editor->setPlainText(QStringLiteral("a\nB\nc\nd\ne"));
    editor->setBaseText(QStringLiteral("a\nb\nc\nd\ne"));
    QCOMPARE(editor->baseChanges().size(), 1);

    using Role = qmn::view::CodeEditorTheme::Role;
    auto* th = editor->theme();
    const QColor before = th->ink(Role::BaseChangeModified);
    const QColor swapped(17, 231, 133);
    th->setColor(Role::BaseChangeModified, swapped);
    QCOMPARE(th->kind(), qmn::view::CodeEditorTheme::Preset::Custom);

    // GATE 7 car P (layout Y): the stripe band scans the git column
    // (gutter's leftmost strip): [padding(), padding()+16) always covers
    // the stripe's full width (the column budget is ≤ gutterInnerPad()+…
    // and the stripe never leaves its column — pinned next).
    const int band0 = editor->padding() + 1 * editor->lineHeight();
    const int band1 = band0 + editor->lineHeight();
    const QImage img = editor->grab().toImage();
    const int litNew = countExact(img, swapped, editor->padding(),
                                  editor->padding() + 16, band0, band1);
    QVERIFY2(litNew >= 16, "the override did not move the stripe's ink");
    QCOMPARE(countExact(img, before, editor->padding(),
                        editor->padding() + 16, band0, band1), 0);

    // Unsetting hands the role back to its fallback (and the stripe follows).
    th->setColor(Role::BaseChangeModified, QColor());
    QCOMPARE(th->ink(Role::BaseChangeModified), before);
    QVERIFY(countExact(editor->grab().toImage(), before, editor->padding(),
                       editor->padding() + 16, band0, band1) >= 16);
}

void TestCodeEditor::eachViewOfOneDocumentCarriesItsOwnBaseMarks()
{
    // Car D's rule applies to this family too: the base is PER-VIEW state
    // (like the diff state), while the marks are BUFFER truth — so a mutation
    // authored by the view that has no base STILL moves the marks of the view
    // that does. No view gets a stripe it never asked for.
    qmn::view::CodeDocument doc; // consumer-owned: it must OUTLIVE both views
    CodeEditor owner(&doc);
    CodeEditor joined(&doc); // attach order: owner first, then this
    owner.setPlainText(QStringLiteral("a\nb\nc"));
    owner.setBaseText(QStringLiteral("a\nb\nc"));
    QVERIFY(owner.baseChanges().isEmpty());
    QCOMPARE(joined.hasBaseText(), false);
    QCOMPARE(joined.baseMarksStatus(), CodeEditor::BaseMarksStatus::NoBase);
    QVERIFY(joined.baseChanges().isEmpty());

    // The JOINED view authors the edit; the OWNER's marks follow the buffer.
    joined.applyTextEdits({{1, 1, 1, 1, QStringLiteral("Z")}});
    QTRY_VERIFY_WITH_TIMEOUT(!owner.baseMarksPending() && !joined.baseMarksPending(), 4000);
    QCOMPARE(owner.baseChanges().size(), 1);
    QCOMPARE(owner.baseChanges()[0].kind, CodeEditor::BaseChangeKind::Modify);
    QCOMPARE(joined.baseChanges().size(), 0); // it never armed a base
    QCOMPARE(owner.toPlainText(), joined.toPlainText()); // one document

    // Arming the second view is its own ask, and its marks are its own.
    joined.setBaseText(joined.toPlainText()); // ITS OWN pair: base == buffer
    QCOMPARE(joined.baseMarksStatus(), CodeEditor::BaseMarksStatus::Live);
    QVERIFY(joined.baseChanges().isEmpty());   // its pair matches itself
    QCOMPARE(owner.baseChanges().size(), 1);   // the OWNER's pair still differs
    // (one document, two marks stories: the base is per-view state, exactly
    // like the diff state, while the marks each view computes are buffer truth)
    // The base is a STRING per view: arming one view never re-arms the other.
    joined.clearBaseText();
    QCOMPARE(joined.hasBaseText(), false);
    QCOMPARE(owner.hasBaseText(), true);
}

void TestCodeEditor::gutterShiftsTextGeometryAndHitTest()
{
    editor->setPlainText(QStringLiteral("abcdef\nxyz"));
    const int lh = editor->lineHeight();
    const double cw = editor->cellWidth();
    const int x0 = editor->contentLeft();
    QVERIFY(x0 > editor->padding()); // default On: text sits right of the gutter

    // xForCol anchors on contentLeft and keeps the ASCII grid cell-per-col.
    QCOMPARE(editor->xForCol(0, 0), double(x0));
    QVERIFY(qAbs(editor->xForCol(0, 3) - (x0 + 3 * cw)) < 1e-9);

    // A click inside the gutter clamps to col 0 of that line.
    const auto gp = editor->positionAt(QPoint(editor->padding() + 1, editor->padding() + lh + lh / 2));
    QCOMPARE(gp.line, 1);
    QCOMPARE(gp.col, 0);

    // A cell-center click (the editor's hit convention) round-trips
    // through the shifted coordinate frame.
    const auto cp = editor->positionAt(
        QPoint(qRound(editor->xForCol(0, 3) + cw / 2), editor->padding() + lh / 2));
    QCOMPARE(cp.line, 0);
    QCOMPARE(cp.col, 3);
}

void TestCodeEditor::diagnosticUnderlinePaintsSeverityInk()
{
    // Numeric pixel probe (no vision): red-dominant ink must appear in
    // the bottom band of line 1 only after an Error diagnostic arrives,
    // and the severity switch must move the ink off the red band.
    // Warning ink (255,204,0) stays below the red-dominant threshold
    // even when antialiased toward the dark Base (#323232).
    editor->setPlainText(QStringLiteral("plain\nmarked up\n"));
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int yTop = pad + lh; // line 1 band
    const int x0 = editor->contentLeft();
    const int x1 = x0 + int(9 * editor->cellWidth());
    const auto reddish = [](const QColor& c) {
        return c.red() > c.green() + 60 && c.red() > c.blue() + 60;
    };
    auto redInk = [&] {
        const QImage img = editor->grab().toImage();
        int n = 0;
        for (int x = x0; x < x1 && x < img.width(); ++x)
            for (int y = yTop; y < yTop + lh && y < img.height(); ++y)
                if (reddish(img.pixelColor(x, y)))
                    ++n;
        return n;
    };

    QCOMPARE(redInk(), 0); // plain text rows: zero red-dominant ink

    using Diag = CodeEditor::Diagnostic;
    editor->setDiagnostics({Diag{1, 0, 1, 9, CodeEditor::Severity::Error, QStringLiteral("boom")}});
    const int n = redInk();
    QVERIFY2(n >= 10, qPrintable(QStringLiteral("wavy underline drew only %1 red pixels").arg(n)));

    editor->setDiagnostics({Diag{1, 0, 1, 9, CodeEditor::Severity::Warning, QStringLiteral("hmm")}});
    QCOMPARE(redInk(), 0); // Warning is yellow-dominant: out of the red band
}

// ---- M6 find & replace (Phase D4) ---------------------------------------
//
// M6 pixel facts (measured, this environment): the match-family ink is a
// fixed VS Code-dark constant (the renderer's findMatchInk): all matches
// (196,136,30) at alpha 80, the current one (246,169,0) at alpha 130.
// Premultiplied over the dark Base #323232 they land near (96,77,44) and
// (150,111,25): red-dominant AND warm (G clearly above B). Diagnostic
// error ink (241,76,76) over Base is (110,58,58) - G == B, cool. So the
// warm probe below never counts the M5 diagnostic band, and the M5 probe
// (red > green+60) never counts quads (their red-minus-green stays <= 40).
// Neutral gray text/gutter ink and blue selection fail the warm test
// outright - both probes stay exclusive on the same rows by construction.

namespace qmn::view {
// Streamed for QCOMPARE failure output: ADL must see it, so it lives in
// the type's namespace (a global operator would be invisible to QtTest's
// toString). The defaulted operator== is what the DoD assertions compare.
QDebug operator<<(QDebug d, const CodeEditor::MatchRange& m)
{
    return d << "MatchRange(" << m.startLine << ", " << m.startCol << ", "
             << m.endLine << ", " << m.endCol << ')';
}
} // namespace qmn::view

namespace {

using MR = CodeEditor::MatchRange;

QLineEdit* barField(CodeEditor* e, const QString& placeholder)
{
    for (QLineEdit* le : e->findChildren<QLineEdit*>())
        if (le->placeholderText() == placeholder)
            return le;
    return nullptr;
}

QPushButton* barButton(CodeEditor* e, const QString& text, bool prefix = false)
{
    for (QPushButton* b : e->findChildren<QPushButton*>())
        if (prefix ? b->text().startsWith(text) : b->text() == text)
            return b;
    return nullptr;
}

QWidget* findBarOf(CodeEditor* e)
{
    return e->findChild<QWidget*>(QStringLiteral("qmn-find-bar"));
}

// Count warm match-quad ink in a row window, right of the gutter. The
// negative control (no matches -> exactly 0) makes every other pixel on
// those rows provably non-warm, so no per-case exclusion is needed.
int warmQuadPixels(const QImage& img, int xFrom, int yFrom, int yTo)
{
    int n = 0;
    for (int y = yFrom; y < yTo && y < img.height(); ++y)
        for (int x = xFrom; x < img.width(); ++x) {
            const QRgb px = img.pixel(x, y);
            if (qRed(px) >= qGreen(px) + 10 && qGreen(px) >= qBlue(px) + 10
                && qRed(px) <= 200 && qGreen(px) >= 55)
                ++n;
        }
    return n;
}

} // namespace

void TestCodeEditor::findLiteralRangesCaseFlagAndEscapedMeta()
{
    editor->setPlainText(QStringLiteral("foo Foo FOO xfoox"));
    QVERIFY(editor->findText().isEmpty());
    QCOMPARE(editor->matchCount(), 0); // an empty query never searches
    QVERIFY(editor->findPatternValid());
    QVERIFY(editor->findFlags() == CodeEditor::FindFlag::MatchCase); // default

    editor->setFindText(QStringLiteral("foo"));
    QCOMPARE(editor->matchCount(), 2); // substring hits, but case-sensitive
    QCOMPARE(editor->matches(),
             (QVector<MR>{MR{0, 0, 0, 3}, MR{0, 13, 0, 16}}));

    editor->setFindFlags(CodeEditor::FindFlags()); // MatchCase off
    QCOMPARE(editor->matchCount(), 4);
    editor->setFindFlags(CodeEditor::FindFlag::MatchCase);
    QCOMPARE(editor->matchCount(), 2);

    // Literal mode escapes regex metacharacters into the same engine.
    editor->setFindText(QStringLiteral("o.o")); // would hit "ooo" as regex
    QCOMPARE(editor->matchCount(), 0);
    editor->setFindText(QStringLiteral("FOO xfoo")); // a space is literal too
    QCOMPARE(editor->matchCount(), 1);

    editor->setFindText(QString()); // empty clears the set
    QCOMPARE(editor->matchCount(), 0);
    QVERIFY(editor->findPatternValid());
}

void TestCodeEditor::findWholeWordFlag()
{
    editor->setPlainText(QStringLiteral("foobar foo barfoo foo_bar foo-bar"));
    editor->setFindText(QStringLiteral("foo"));
    // The word boundary is regex-CLASS based (\w: underscore included):
    // the documented v1 approximation of VS Code's Unicode-aware \b.
    editor->setFindFlags(CodeEditor::FindFlag::MatchCase | CodeEditor::FindFlag::WholeWord);
    QCOMPARE(editor->matchCount(), 2);
    QCOMPARE(editor->matches(),
             (QVector<MR>{MR{0, 7, 0, 10}, MR{0, 26, 0, 29}}));

    editor->setFindFlags(CodeEditor::FindFlag::MatchCase);
    QCOMPARE(editor->matchCount(), 5); // foobar/barfoo/foo_bar hits come back
}

void TestCodeEditor::findRegexFlagInvalidPatternAndPerLineEngine()
{
    editor->setPlainText(QStringLiteral("a12 bb x9"));
    editor->setFindFlags(CodeEditor::FindFlag::MatchCase | CodeEditor::FindFlag::UseRegex);
    editor->setFindText(QStringLiteral("\\d+|x+|b+"));
    QCOMPARE(editor->matchCount(), 4);
    QCOMPARE(editor->matches(),
             (QVector<MR>{MR{0, 1, 0, 3}, MR{0, 4, 0, 6},
                          MR{0, 7, 0, 8}, MR{0, 8, 0, 9}}));

    // Capture groups: the reported range is the FULL match (group 0),
    // not the groups (which only refine what counts as a match).
    editor->setFindText(QStringLiteral("(\\d)(\\d)"));
    QCOMPARE(editor->matchCount(), 1);
    QCOMPARE(editor->matches().at(0), (MR{0, 1, 0, 3}));

    // An invalid pattern must be tellable from "no matches".
    editor->setFindText(QStringLiteral("(unclosed"));
    QCOMPARE(editor->matchCount(), 0);
    QVERIFY(!editor->findPatternValid());
    editor->setFindText(QStringLiteral("x"));
    QCOMPARE(editor->matchCount(), 1);
    QVERIFY(editor->findPatternValid());

    // The engine is PER-LINE (UseRegex stays on here): alternation
    // enumerates across lines, but a match (and a pattern mentioning a
    // literal newline) never crosses a line break.
    editor->setPlainText(QStringLiteral("a\nb"));
    editor->setFindText(QStringLiteral("a.b"));
    QCOMPARE(editor->matchCount(), 0);
    editor->setFindText(QStringLiteral("a\nb")); // literal, escaped, still 0
    QCOMPARE(editor->matchCount(), 0);
    editor->setFindText(QStringLiteral("a|b"));
    QCOMPARE(editor->matchCount(), 2);
    QCOMPARE(editor->matches(), (QVector<MR>{MR{0, 0, 0, 1}, MR{1, 0, 1, 1}}));
}

void TestCodeEditor::findMatchesSnapOverSurrogatePairs()
{
    editor->setPlainText(QStringLiteral("a\U0001F600" "b")); // a H L b (4 units)
    QVERIFY(QChar(editor->toPlainText()[1]).isHighSurrogate()); // pair guard
    QVERIFY(QChar(editor->toPlainText()[2]).isLowSurrogate());

    editor->setFindFlags(CodeEditor::FindFlag::MatchCase | CodeEditor::FindFlag::UseRegex);
    editor->setFindText(QStringLiteral("."));
    // PCRE2 in code-unit mode would report FOUR half-cell dots on this
    // 4-unit line; the engine snaps every boundary outward and dedups the
    // snapped pair matches: exactly the three code points, whole.
    QCOMPARE(editor->matchCount(), 3);
    QCOMPARE(editor->matches(),
             (QVector<MR>{MR{0, 0, 0, 1}, MR{0, 1, 0, 3}, MR{0, 3, 0, 4}}));

    editor->replaceAll(QStringLiteral("X"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("XXX"));
    const QString after = editor->toPlainText();
    for (int i = 0; i < after.size(); ++i) { // no orphan halves anywhere
        QVERIFY(!QChar(after[i]).isHighSurrogate());
        QVERIFY(!QChar(after[i]).isLowSurrogate());
    }

    // A literal query holding the pair matches the pair whole (and only
    // the pair): the DoD replacement-safety case.
    editor->setPlainText(QStringLiteral("x\U0001F600\U0001F600y\U0001F600"));
    editor->setFindFlags(CodeEditor::FindFlag::MatchCase);
    editor->setFindText(QStringLiteral("\U0001F600"));
    QCOMPARE(editor->matchCount(), 3);
    QCOMPARE(editor->matches(),
             (QVector<MR>{MR{0, 1, 0, 3}, MR{0, 3, 0, 5}, MR{0, 6, 0, 8}}));
    QCOMPARE(editor->replaceAll(QStringLiteral("p")), 3);
    QCOMPARE(editor->toPlainText(), QStringLiteral("xppyp"));
}

void TestCodeEditor::findNextPreviousCycleWrapAndCurrentMatch()
{
    editor->setPlainText(QStringLiteral("a\naa\naaa"));
    editor->setFindText(QStringLiteral("a"));
    QCOMPARE(editor->matchCount(), 6);
    QCOMPARE(editor->currentMatch(), -1); // a fresh set has no current match

    QVERIFY(editor->findNext()); // no current: first match at/after the caret
    QCOMPARE(editor->currentMatch(), 0);
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(), QStringLiteral("a"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1})); // caret = end

    editor->findNext();
    editor->findNext();
    QCOMPARE(editor->currentMatch(), 2); // (1,1..2)

    // A click elsewhere drops the current match (the selection no longer
    // covers it); the next F3 resumes from the caret, Monaco-style.
    editor->setPosition({1, 0});
    QCOMPARE(editor->currentMatch(), -1);
    QVERIFY(editor->findNext());
    QCOMPARE(editor->currentMatch(), 1); // (1,0..1) at the caret

    QVERIFY(editor->findPrevious());
    QCOMPARE(editor->currentMatch(), 0);
    QVERIFY(editor->findPrevious()); // cycle wraps to the last match
    QCOMPARE(editor->currentMatch(), 5); // (2,2..3)
    QCOMPARE(editor->selectedText(), QStringLiteral("a"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 3}));
    QVERIFY(editor->findNext()); // wraps back to the first
    QCOMPARE(editor->currentMatch(), 0);

    QVERIFY(!editor->gotoMatch(-1));
    QVERIFY(!editor->gotoMatch(6));
    QVERIFY(editor->gotoMatch(5));
    QCOMPARE(editor->currentMatch(), 5);

    editor->setFindText(QStringLiteral("nope"));
    QCOMPARE(editor->currentMatch(), -1);
    QVERIFY(!editor->findNext());
    QVERIFY(!editor->findPrevious());
}

void TestCodeEditor::replaceAllIsOneUndoableAction()
{
    editor->setPlainText(QStringLiteral("foo foo foo\nfoo"));
    editor->setFindText(QStringLiteral("foo"));
    QCOMPARE(editor->matchCount(), 4);
    QVERIFY(!editor->canUndo()); // setPlainText reset the history

    QCOMPARE(editor->replaceAll(QStringLiteral("X")), 4); // D4 DoD core
    QCOMPARE(editor->toPlainText(), QStringLiteral("X X X\nX"));
    QCOMPARE(editor->matchCount(), 0); // recompute after the batch
    QVERIFY(editor->canUndo()); // the batch pushed...
    QVERIFY(!editor->canRedo()); // ...exactly ONE group (no redo branch yet)
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1})); // first end

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier); // one Ctrl+Z
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo foo foo\nfoo"));
    QVERIFY(!editor->canUndo()); // the WHOLE batch was one action
    QVERIFY(editor->canRedo());
    QCOMPARE(editor->matchCount(), 4); // the set followed the undo
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("X X X\nX")); // one redo

    // An empty replacement deletes every match (still one action).
    editor->setFindText(QStringLiteral("X"));
    QCOMPARE(editor->replaceAll(QString()), 4);
    QCOMPARE(editor->toPlainText(), QStringLiteral("  \n")); // the two separators survive
    QVERIFY(editor->canUndo()); // still ONE group for the empty batch too
    QVERIFY(!editor->canRedo());
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("X X X\nX"));
}

void TestCodeEditor::replaceAllConfirmStepIsButtonOnly()
{
    // D4 "confirm step": no key chord fires the whole-document mutation -
    // Enter-family keys only navigate; the All button is the only trigger.
    editor->setPlainText(QStringLiteral("foo foo foo"));
    editor->showFindBar();
    QLineEdit* q = barField(editor, QStringLiteral("Find"));
    QLineEdit* r = barField(editor, QStringLiteral("Replace"));
    QVERIFY(q && r);
    q->setText(QStringLiteral("foo")); // the bar drives the engine directly
    r->setText(QStringLiteral("X"));
    QCOMPARE(editor->matchCount(), 3);
    QVERIFY(!editor->canUndo());

    QTest::keyClick(q, Qt::Key_Return); // Enter = findNext
    QTest::keyClick(q, Qt::Key_Return, Qt::ShiftModifier); // = findPrevious
    QTest::keyClick(q, Qt::Key_Return, Qt::ControlModifier); // still find
    QCOMPARE(editor->currentMatch(), 0);
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo foo foo"));
    QVERIFY(!editor->canUndo()); // no key replaced ANYTHING

    QPushButton* all = barButton(editor, QStringLiteral("All"), true);
    QVERIFY(all);
    QVERIFY(all->isEnabled());
    QVERIFY(all->text().startsWith(QStringLiteral("All"))); // "All (3)"
    QTest::mouseClick(all, Qt::LeftButton, Qt::NoModifier, all->rect().center());
    QCOMPARE(editor->toPlainText(), QStringLiteral("X X X")); // button-only
    QVERIFY(editor->canUndo()); // one D1 action for the whole batch
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo foo foo"));
    QCOMPARE(editor->matchCount(), 3);
}

void TestCodeEditor::findSetRefreshesLiveThroughTyping()
{
    editor->setPlainText(QStringLiteral("foo bar\n"));
    editor->setFindText(QStringLiteral("bar"));
    QCOMPARE(editor->matchCount(), 1);

    // Typing marks the set stale (the single edit observer); the next
    // refresh-on-read recomputes it. Crucially: NO paint runs between
    // the edits (QTest delivers synchronously, no event loop runs), so
    // a stale-set failure here reads 1, not 2.
    editor->setPosition({0, 0});
    QTest::keyClicks(editor, "bar");
    QCOMPARE(editor->toPlainText(), QStringLiteral("barfoo bar\n"));
    QCOMPARE(editor->matchCount(), 2);
    QCOMPARE(editor->matches().last(), (MR{0, 7, 0, 10}));

    // Deleting INSIDE a match shifts its end (nothing "was the match"),
    // so the shifted ranges themselves are the proof of a live recompute.
    QTest::keyClick(editor, Qt::Key_Delete, Qt::ControlModifier); // "foo" tail
    QCOMPARE(editor->toPlainText(), QStringLiteral("bar bar\n"));
    QCOMPARE(editor->matchCount(), 2);
    QCOMPARE(editor->matches(), (QVector<MR>{MR{0, 0, 0, 3}, MR{0, 4, 0, 7}}));
}

void TestCodeEditor::replaceNextOwnUndoStepAndCaretLanding()
{
    editor->setPlainText(QStringLiteral("foo foo bar"));
    editor->setFindText(QStringLiteral("foo"));
    editor->setPosition({0, 0});
    QVERIFY(!editor->canUndo());

    // No current match: the next one at/after the caret is replaced
    // (never a wrap-around — Replace never mutates behind your back).
    QVERIFY(editor->replaceNext(QStringLiteral("X")));
    QCOMPARE(editor->toPlainText(), QStringLiteral("X foo bar"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1})); // repl end
    QVERIFY(editor->canUndo()); // its own bracketed D1 step

    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("foo foo bar"));
    QVERIFY(!editor->canUndo());
    QVERIFY(editor->canRedo()); // exactly one group was on the stack
    QCOMPARE(editor->matchCount(), 2); // the set followed the undo

    QVERIFY(editor->replaceNext(QStringLiteral("Y")));
    QCOMPARE(editor->toPlainText(), QStringLiteral("Y foo bar"));

    // Nothing at/after the caret: false, no mutation.
    editor->setPosition({0, 99}); // clamps to the line end
    QVERIFY(!editor->replaceNext(QStringLiteral("Z")));
    QCOMPARE(editor->toPlainText(), QStringLiteral("Y foo bar"));
}

void TestCodeEditor::findBarOpenClosePersistsAndDrivesEngine()
{
    // findBarVisible() reads QWidget::isVisible(), which is false while any
    // ancestor is hidden - so this test needs the editor shown (the engine
    // tests above deliberately never show it).
    editor->show();
    editor->setPlainText(QStringLiteral("foo bar foo baz foo"));
    editor->setFindText(QStringLiteral("foo"));
    QCOMPARE(editor->matchCount(), 3);
    QVERIFY(!editor->findBarVisible());

    // Ctrl+F opens the bar with the remembered query (drop-in users keep
    // their muscle memory). The find row must be reachable: locate it by
    // its field/button identities instead of painting it.
    QTest::keyClick(editor, Qt::Key_F, Qt::ControlModifier);
    QVERIFY(editor->findBarVisible());
    QLineEdit* q = barField(editor, QStringLiteral("Find"));
    QVERIFY(q);
    QCOMPARE(q->text(), QStringLiteral("foo"));

    // The X button hides the bar; the query and the match set persist.
    // (The glyph texts also lock the \u-escape form of the bar's unicode
    // buttons: UTF-8 byte escapes in QStringLiteral would read as mojibake.)
    QVERIFY(barButton(editor, QStringLiteral("\u25B2"))); // ▲ prev
    QVERIFY(barButton(editor, QStringLiteral("\u25BC"))); // ▼ next
    QPushButton* x = barButton(editor, QStringLiteral("\u00D7"));
    QVERIFY(x);
    QTest::mouseClick(x, Qt::LeftButton, Qt::NoModifier, x->rect().center());
    QVERIFY(!editor->findBarVisible());
    QCOMPARE(editor->findText(), QStringLiteral("foo"));
    QCOMPARE(editor->matchCount(), 3);

    // F3/Shift+F3 work with the bar CLOSED (the query persists, Monaco).
    QTest::keyClick(editor, Qt::Key_F3);
    QCOMPARE(editor->currentMatch(), 0);
    QCOMPARE(editor->selectedText(), QStringLiteral("foo"));
    QTest::keyClick(editor, Qt::Key_F3, Qt::ShiftModifier);
    QCOMPARE(editor->currentMatch(), 2); // wraps to the last match
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 19})); // caret = match end

    // Ctrl+H reopens (single bar, replace row included). Esc in the
    // field closes from inside; again the query persists.
    QTest::keyClick(editor, Qt::Key_H, Qt::ControlModifier);
    QVERIFY(editor->findBarVisible());
    QVERIFY(barField(editor, QStringLiteral("Replace")));
    QTest::keyClick(q, Qt::Key_Escape);
    QVERIFY(!editor->findBarVisible());
    QCOMPARE(editor->findText(), QStringLiteral("foo"));

    // Typing into the field drives the engine through textChanged (works
    // with the bar hidden too, but reopen it to assert clearFind's
    // "does not hide" half of the contract).
    editor->showFindBar();
    QVERIFY(editor->findBarVisible());
    q->setText(QStringLiteral("bar"));
    QCOMPARE(editor->findText(), QStringLiteral("bar"));
    QCOMPARE(editor->matchCount(), 1);

    // clearFind: query + flags + matches + the field, bar untouched.
    editor->setFindFlags(CodeEditor::FindFlag::MatchCase | CodeEditor::FindFlag::UseRegex);
    editor->clearFind();
    QCOMPARE(editor->findText(), QString());
    QVERIFY(editor->findFlags() == CodeEditor::FindFlag::MatchCase); // the default state
    QCOMPARE(editor->matchCount(), 0);
    QVERIFY(editor->findPatternValid());
    QCOMPARE(q->text(), QString());
    QVERIFY(editor->findBarVisible()); // clearFind does not hide
}

void TestCodeEditor::findBarStaysTopRightOnResize()
{
    // The bar anchors to the editor's top-right with a 4px margin and
    // CLAMPS (never clips) at narrow widths: place() runs from open() and
    // from resizeEvent, so the invariant must hold after every resize.
    editor->show(); // a shown editor gives isVisible() its real semantics
    editor->showFindBar();
    QWidget* bar = findBarOf(editor);
    QVERIFY(bar);
    QVERIFY(bar->isVisible());
    QCOMPARE(bar->y(), 4);
    const int wideRight = bar->geometry().right();
    QCOMPARE(wideRight, editor->width() - 5); // flush at the 4px margin
    QVERIFY(bar->width() <= editor->width() - 8);
    QVERIFY(bar->x() >= 4);

    editor->resize(340, 400);
    QCoreApplication::processEvents(); // the resize event places the bar
    QCOMPARE(bar->geometry().right(), 340 - 5); // tracks the right edge
    QVERIFY2(bar->x() >= 0, "bar clipped at the left edge when narrow");

    editor->resize(316, 400); // below the 300px floor: clamp, no overflow
    QCoreApplication::processEvents();
    QCOMPARE(bar->geometry().right(), 316 - 5);
    QVERIFY(bar->width() >= 300); // controls compress, the bar never vanishes
    QVERIFY(bar->x() >= 0);

    editor->resize(600, 400);
    QCoreApplication::processEvents();
    QCOMPARE(bar->y(), 4);
    QCOMPARE(bar->geometry().right(), 600 - 5);
    QVERIFY(bar->width() > 300); // back above the floor at the wide size
}

void TestCodeEditor::paintMatchQuadsNumericProbe()
{
    // Numeric pixel probe (no vision): match quads must paint warm ink on
    // the matching lines ONLY, and the current match (bright family ink +
    // the blue selection over it) must leave the warm band — the quads
    // are distinguishable state, not decoration noise.
    editor->setPlainText(QStringLiteral("foo bar foo baz\nzzz foo qux\nbar"));
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int x0 = editor->contentLeft();
    auto warm = [&](int yFrom, int yTo) {
        return warmQuadPixels(editor->grab().toImage(), x0, yFrom, yTo);
    };

    QCOMPARE(warm(pad, pad + 3 * lh), 0); // negative control: no query set

    editor->setFindText(QStringLiteral("foo"));
    QCOMPARE(editor->matchCount(), 3);
    QCOMPARE(editor->currentMatch(), -1);
    const int allInk = warm(pad, pad + 3 * lh);
    QVERIFY2(allInk >= 300,
             qPrintable(QStringLiteral("match quads drew only %1 warm pixels").arg(allInk)));

    // The per-line window walk must not bleed ink into non-matching rows
    // (line 1 has ONE match at cols 4..7; the whole row is still mostly
    // cold - the exact per-line, viewport-only invariant).
    editor->setFindText(QStringLiteral("qux"));
    QCOMPARE(warm(pad, pad + lh), 0); // line 0: no match, no ink
    const int oneQuad = warm(pad + lh, pad + 2 * lh);
    QVERIFY2(oneQuad >= 100, qPrintable(QStringLiteral("single quad drew only %1").arg(oneQuad)));

    // Selecting the current match overlays the selection (blue) on that
    // quad: warm pixels strictly decrease while the OTHER quads keep the
    // band alive - current vs all is a distinct rendered state.
    editor->setFindText(QStringLiteral("foo"));
    QVERIFY(editor->findNext());
    const int withCurrent = warm(pad, pad + 3 * lh);
    QVERIFY2(allInk - withCurrent >= 60,
             qPrintable(QStringLiteral("current+selection did not part the warm band: %1 -> %2")
                            .arg(allInk).arg(withCurrent)));
    QVERIFY2(withCurrent >= 150, "the non-current quads vanished");
}

void TestCodeEditor::paintZeroWidthMatchPhantomCell()
{
    // A zero-width match (regex "b*" on "ab" hits twice around the b)
    // still owns one phantom cell of ink: empty highlights must not
    // vanish from the viewport paint pass.
    editor->setPlainText(QStringLiteral("ab"));
    editor->setFindFlags(CodeEditor::FindFlag::MatchCase | CodeEditor::FindFlag::UseRegex);
    editor->setFindText(QStringLiteral("b*"));
    QCOMPARE(editor->matchCount(), 3);
    QCOMPARE(editor->matches(),
             (QVector<MR>{MR{0, 0, 0, 0}, MR{0, 1, 0, 2}, MR{0, 2, 0, 2}}));

    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int x0 = editor->contentLeft();
    QVERIFY2(warmQuadPixels(editor->grab().toImage(), x0, pad, pad + lh) >= 60,
             "zero-width quads did not paint phantom cells");

    editor->setFindText(QString()); // control: every quad gone
    QCOMPARE(warmQuadPixels(editor->grab().toImage(), x0, pad, pad + lh), 0);
}

// --- M8 machine 6: hover + completion popups -----------------------------

void TestCodeEditor::popupDoorsShowHideReplaceEmptyAndFocusSafe()
{
    // Door semantics (the public API comments). The editor must be SHOWN:
    // completionListVisible()/hoverVisible() read QWidget::isVisible(), which
    // is false while any ancestor hides (the same findBarVisible trap M6
    // pinned).
    editor->show();
    editor->setPlainText(QStringLiteral("alpha\nbeta"));
    QVERIFY(!editor->completionListVisible());
    QVERIFY(!editor->hoverVisible()); // doors are safe before any widget exists

    using CI = CodeEditor::CompletionItem;
    editor->showCompletionList({
        CI{QStringLiteral("alpha"), QStringLiteral("first of the betas")},
        CI{QStringLiteral("alphabet"), QString()}});
    QVERIFY(editor->completionListVisible());
    QListWidget* list =
        editor->findChild<QListWidget*>(QStringLiteral("qmn-completion-list"));
    QVERIFY(list);
    QCOMPARE(list->count(), 2);
    // Rows are plain "label  detail" strings (detail is decoration only in
    // v1: no accept/navigation path, PLAN's display contract).
    QCOMPARE(list->item(0)->text(), QStringLiteral("alpha  first of the betas"));
    QCOMPARE(list->item(1)->text(), QStringLiteral("alphabet"));

    // Re-show while visible REPLACES the rows in place: same widget, new
    // rows (no hide/show flicker, never a second popup).
    editor->showCompletionList({CI{QStringLiteral("beta"), QString()}});
    QVERIFY(editor->completionListVisible());
    QCOMPARE(list->count(), 1);
    QCOMPARE(editor->findChildren<QWidget*>(
                 QStringLiteral("qmn-completion-popup")).size(), 1);

    // An EMPTY payload hides (a glue re-trigger with nothing to show is the
    // same dismissal).
    editor->showCompletionList({});
    QVERIFY(!editor->completionListVisible());

    // Hover: PLAIN text only (PLAN: no markdown — the app hands the string
    // it already extracted from the hover markup).
    using HR = CodeEditor::HoverRange;
    editor->showHover(HR{1, 0, 1, 4}, QStringLiteral("beta - the second line"));
    QVERIFY(editor->hoverVisible());
    QLabel* lab = editor->findChild<QLabel*>(QStringLiteral("qmn-hover-label"));
    QVERIFY(lab);
    QCOMPARE(lab->text(), QStringLiteral("beta - the second line"));
    editor->showHover(HR{1, 0, 1, 4}, QStringLiteral("replaced in place"));
    QCOMPARE(lab->text(), QStringLiteral("replaced in place"));
    QVERIFY(editor->hoverVisible());
    editor->showHover(HR{0, 0, 0, 1}, QString()); // empty text hides
    QVERIFY(!editor->hoverVisible());

    // FOCUS-SAFE (PLAN): showing either popup NEVER takes focus from the
    // editor (WA_ShowWithoutActivating + NoFocus on the popups AND their
    // content); the editor keeps typing. focusWidget() is only non-null
    // while a window is ACTIVE, and the offscreen platform never activates
    // one on its own — QApplication::setActiveWindow installs the activation
    // state directly (the same bookkeeping the window system would feed).
    editor->show();
    QApplication::setActiveWindow(editor);
    editor->setFocus();
    QApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), editor); // the pin's precondition
    editor->showCompletionList({CI{QStringLiteral("x"), QString()}});
    editor->showHover(HR{0, 0, 0, 1}, QStringLiteral("still here"));
    QVERIFY(editor->completionListVisible());
    QVERIFY(editor->hoverVisible());
    QCOMPARE(QApplication::focusWidget(), editor); // popups never take focus
    QApplication::setActiveWindow(nullptr); // do not leak the activation state
}

void TestCodeEditor::popupsAutoHideOnKeyMouseAndFocus()
{
    // Auto-hide contract (the public API comments): ANY key press, ANY mouse
    // press (a press on EITHER popup dismisses BOTH — auto-hide is an
    // interaction rule, not a widget-local one), and focus leaving the
    // editor. The popups are focus-inert children, so every editor key
    // arrives through keyPressEvent: hiding there is exhaustive.
    editor->show();
    editor->setFocus();
    editor->setPlainText(QStringLiteral("hello world\nsecond line"));
    using CI = CodeEditor::CompletionItem;
    using HR = CodeEditor::HoverRange;
    auto arm = [&] {
        editor->showCompletionList({
            CI{QStringLiteral("one"), QStringLiteral("d1")},
            CI{QStringLiteral("two"), QString()}});
        editor->showHover(HR{0, 0, 1, 0}, QStringLiteral("hover text"));
        QVERIFY(editor->completionListVisible());
        QVERIFY(editor->hoverVisible());
    };

    arm();
    QTest::keyClick(editor, Qt::Key_X); // ANY key dismisses (the glue re-
                                        // triggers a fresh popup if wanted)
    QVERIFY(!editor->completionListVisible());
    QVERIFY(!editor->hoverVisible());

    arm();
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, QPoint(120, 24));
    QVERIFY(!editor->completionListVisible());
    QVERIFY(!editor->hoverVisible());

    // A press ON a popup's CHROME (the editor never sees it — the popups
    // are child widgets, so each popup's own mousePressEvent runs the same
    // rule). QTest::mousePress posts to the WIDGET directly (no child hit-
    // testing), so this pins the chrome handler; a real press landing on a
    // completion ROW instead selects/accepts there (the accept-sliver
    // carve-out — pinned in completionAcceptRoutesKeysClicksAndEscape).
    arm();
    QWidget* cp = editor->findChild<QWidget*>(QStringLiteral("qmn-completion-popup"));
    QVERIFY(cp);
    QTest::mousePress(cp, Qt::LeftButton, Qt::NoModifier, cp->rect().center());
    QVERIFY(!editor->completionListVisible());
    QVERIFY(!editor->hoverVisible());
    arm();
    QWidget* hp = editor->findChild<QWidget*>(QStringLiteral("qmn-hover-popup"));
    QVERIFY(hp);
    QTest::mousePress(hp, Qt::LeftButton, Qt::NoModifier, hp->rect().center());
    QVERIFY(!editor->completionListVisible());
    QVERIFY(!editor->hoverVisible());

    // Focus leaves the editor. A SYNTHETIC FocusOut rides the same
    // deterministic event channel the rest of this file uses for input
    // (offscreen focus moves are flaky; the handler only ever sees the
    // event).
    arm();
    QFocusEvent out(QEvent::FocusOut);
    QVERIFY(QApplication::sendEvent(editor, &out));
    QVERIFY(!editor->completionListVisible());
    QVERIFY(!editor->hoverVisible());
}

// The ACCEPT sliver's KEY routes (the showCompletionList contract): the
// list's own keys steer ROWS and never touch the caret or the document;
// Enter/Tab accept with the row record riding out VERBATIM (the payload is
// the glue's business — the view inserts nothing); Esc retires ONLY the
// list; modified combos fall through to the m6 dismiss-and-type rules.
void TestCodeEditor::completionAcceptRoutesKeysClicksAndEscape()
{
    editor->show();
    editor->setFocus();
    editor->setPlainText(QStringLiteral("hello world\nsecond line"));
    using CI = CodeEditor::CompletionItem;
    using TE = CodeEditor::TextEdit;
    const CI a{QStringLiteral("alpha"), QStringLiteral("d1"),
               TE{0, 0, 0, 5, QStringLiteral("ALPHA")}};
    const CI b{QStringLiteral("beta"), QString(),
               TE{1, 0, 1, 6, QStringLiteral("BETA")}};

    bool fired = false;
    int seenIndex = -1;
    CI seen;
    QObject::connect(editor, &CodeEditor::completionAccepted,
                     [&](int index, const CI& item) {
                         fired = true;
                         seenIndex = index;
                         seen = item;
                     });
    const qmn::view::TextPosition caretBefore = editor->position();

    editor->showCompletionList({a, b});
    QVERIFY(editor->completionListVisible());
    QListWidget* list =
        editor->findChild<QListWidget*>(QStringLiteral("qmn-completion-list"));
    QVERIFY(list);
    QCOMPARE(list->currentRow(), 0); // re-show pre-highlights the FIRST row

    // Nav keys steer rows, never the caret, and never dismiss.
    QTest::keyClick(editor, Qt::Key_Down);
    QTest::keyClick(editor, Qt::Key_Down); // clamped at the LAST row
    QVERIFY(editor->completionListVisible());
    QCOMPARE(list->currentRow(), 1);
    QCOMPARE(editor->position(), caretBefore);
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(list->currentRow(), 0);
    QTest::keyClick(editor, Qt::Key_End);
    QCOMPARE(list->currentRow(), 1);

    // Enter ACCEPTS the current row: hide happens BEFORE the emit, the
    // payload rides opaquely, and the document stays untouched.
    QTest::keyClick(editor, Qt::Key_Home);
    QTest::keyClick(editor, Qt::Key_Return);
    QVERIFY(fired);
    QVERIFY(!editor->completionListVisible());
    QCOMPARE(seenIndex, 0);
    QVERIFY(seen == a); // the textEdit crossed the view untouched
    QCOMPARE(editor->toPlainText(),
             QStringLiteral("hello world\nsecond line"));
    QCOMPARE(editor->position(), caretBefore); // accept moves NO caret

    // Tab accepts too; with the list gone Enter is the PLAIN newline again
    // (the routing lives only while the list is visible).
    fired = false;
    editor->showCompletionList({a, b});
    QTest::keyClick(editor, Qt::Key_Tab);
    QVERIFY(fired);
    QCOMPARE(seenIndex, 0);
    QVERIFY(!editor->completionListVisible());
    fired = false; // arm the NO-emit probe for the plain Enter below
    const int linesBefore = editor->lineCount();
    QTest::keyClick(editor, Qt::Key_Return); // no list: plain editing, NO emit
    QVERIFY(!fired);
    QCOMPARE(editor->lineCount(), linesBefore + 1);

    // Esc hides ONLY the list; the hover popup deliberately survives.
    editor->showHover(qmn::view::CodeEditor::HoverRange{0, 0, 1, 0},
                      QStringLiteral("hover text"));
    editor->showCompletionList({a, b});
    QTest::keyClick(editor, Qt::Key_Escape);
    QVERIFY(!editor->completionListVisible());
    QVERIFY(editor->hoverVisible());
    QTest::keyClick(editor, Qt::Key_Escape); // no list now: the m6 rule
                                             // dismisses the hover too
    QVERIFY(!editor->hoverVisible());

    // MOUSE accept: a PRESS on a row only SELECTS (no dismissal, no emit),
    // and a release on a DIFFERENT row is no accept either (itemClicked
    // needs press+release on the SAME row). The click that does land is the
    // accept. The popup stays shown throughout — the list is no longer
    // click-through.
    editor->setPlainText(QStringLiteral("hello world\nsecond line"));
    editor->showCompletionList({a, b});
    const QPoint row0 = list->visualItemRect(list->item(0)).center();
    const QPoint row1 = list->visualItemRect(list->item(1)).center();
    QVERIFY(!row0.isNull() && !row1.isNull());
    QTest::mousePress(list->viewport(), Qt::LeftButton, Qt::NoModifier, row1);
    QVERIFY(editor->completionListVisible()); // a press alone never dismisses
    QCOMPARE(list->currentRow(), 1);
    QVERIFY(!fired);
    QTest::mouseRelease(list->viewport(), Qt::LeftButton, Qt::NoModifier, row0);
    QVERIFY(editor->completionListVisible()); // pressed AND released rows
                                              // differ: no itemClicked
    QVERIFY(!fired);
    QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, row0);
    QVERIFY(fired); // press+release on ONE row: the accept route
    QCOMPARE(seenIndex, 0);
    QVERIFY(seen == a);
    QVERIFY(!editor->completionListVisible());
    QCOMPARE(editor->toPlainText(),
             QStringLiteral("hello world\nsecond line")); // still untouched

    // Modified combos are the EDITOR's shortcuts, never list keys: Ctrl+End
    // dismisses (m6) and jumps the caret as always.
    fired = false;
    editor->showCompletionList({a, b});
    QTest::keyClick(editor, Qt::Key_End, Qt::ControlModifier);
    QVERIFY(!editor->completionListVisible());
    QVERIFY(!fired);
    QCOMPARE(editor->position().line, 1); // the jump happened
}

// The accept sliver's STABILITY pins: the popup's first row is
// pre-highlighted on every show, re-show resets the selection, a row press
// never leaks a focus change, and the popup chrome keeps the both-popups
// dismissal while rows keep the accept.
void TestCodeEditor::completionAcceptAnchorsStableAndChromeDismiss()
{
    editor->show();
    editor->setFocus();
    editor->setPlainText(QStringLiteral("one\ntwo"));
    using CI = CodeEditor::CompletionItem;
    const CI row1{QStringLiteral("first"), QString()};
    const CI row2{QStringLiteral("second"), QString()};

    editor->showCompletionList({row1, row2, row1}); // row1 TWICE: a row
                                                    // repeat must not merge
    QListWidget* list =
        editor->findChild<QListWidget*>(QStringLiteral("qmn-completion-list"));
    QVERIFY(list);
    QCOMPARE(list->count(), 3);
    QCOMPARE(list->currentRow(), 0);
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(list->currentRow(), 1);
    editor->showCompletionList({row1, row2}); // re-show RESETS to the first
    QCOMPARE(list->currentRow(), 0);
    QCOMPARE(list->count(), 2);

    int accepts = 0;
    QObject::connect(editor, &CodeEditor::completionAccepted,
                     [&](int index, const CI&) {
                         ++accepts;
                         QCOMPARE(index, 2); // the row clicked: 0-based,
                                             // pre-accept index space
                     });
    editor->showCompletionList({row1, row2, row1});
    const QPoint last = list->visualItemRect(list->item(2)).center();
    QVERIFY(!last.isNull());
    QTest::mouseClick(list->viewport(), Qt::LeftButton, Qt::NoModifier, last);
    QCOMPARE(accepts, 1); // ONE emit for one accept, hide-first confirmed by
                          // the visibility door below
    QVERIFY(!editor->completionListVisible());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0})); // caret inert

    // The popup's CHROME keeps the old both-popups dismissal (the list now
    // eats row presses itself, so only chrome reaches the popup handler).
    editor->showCompletionList({row1, row2});
    editor->showHover(qmn::view::CodeEditor::HoverRange{0, 0, 0, 1},
                      QStringLiteral("h"));
    QWidget* cp = editor->findChild<QWidget*>(
        QStringLiteral("qmn-completion-popup"));
    QVERIFY(cp);
    QTest::mousePress(cp, Qt::LeftButton, Qt::NoModifier, QPoint(0, 0));
    QVERIFY(!editor->completionListVisible());
    QVERIFY(!editor->hoverVisible());
    QCOMPARE(accepts, 1); // the chrome press dismissed, it did NOT accept
}

void TestCodeEditor::mouseHoverDwellReportsPointerAndStaysGated()
{
    // Post-1.8.0 mouse-hover dwell: the view is a pure REPORTER (the glue
    // decides). sendEvent reaches mouseMoveEvent regardless of tracking
    // (this file's deterministic channel), so the gate's silence is the
    // view's own doing, not Qt's filter. The caret and selection are never
    // involved; the point is mapped via positionAt at FIRE time.
    editor->setPlainText(QStringLiteral("alpha beta\ngamma delta"));
    editor->show(); // the popup gate reads isVisible() — the widget must be
                    // shown (offscreen is fine, this file's popup tests do)
    const int lh = editor->lineHeight();
    const double cw = editor->cellWidth();
    auto rowY = [this, lh](int row) {
        return editor->padding() + row * lh + lh / 2;
    };
    auto sendMove = [this](const QPointF& p) {
        QMouseEvent mv(QEvent::MouseMove, p, p, Qt::NoButton, Qt::NoButton,
                       Qt::NoModifier);
        QVERIFY(QApplication::sendEvent(editor, &mv));
    };
    QSignalSpy hoverSpy(editor, &CodeEditor::mouseHovered);
    QSignalSpy cursorSpy(editor, &CodeEditor::cursorMoved);

    // Door OFF (default): a still pointer over "beta" reports NOTHING even
    // though the move arrived.
    const QPointF beta(editor->xForCol(0, 6) + cw / 2.0, rowY(0));
    sendMove(beta);
    QTest::qWait(700);
    QVERIFY2(hoverSpy.isEmpty(), "the door is OFF but the view reported");

    // Door ON: the same stillness reports the pointer's position EXACTLY
    // once — INSIDE "beta" is {0, 6}.
    editor->setMouseHoverEnabled(true);
    QVERIFY(editor->isMouseHoverEnabled());
    sendMove(beta);
    QTRY_COMPARE_WITH_TIMEOUT(hoverSpy.count(), 1, 2000);
    const qmn::view::TextPosition reported
        = qvariant_cast<qmn::view::TextPosition>(hoverSpy.at(0).at(0));
    QVERIFY2(reported == (qmn::view::TextPosition{0, 6}),
             qPrintable(QStringLiteral("dwell reported {%1, %2}, wanted "
                                       "{0, 6}")
                            .arg(reported.line).arg(reported.col)));
    QTest::qWait(700); // and it fires ONCE per stillness, not on repeat
    QCOMPARE(hoverSpy.count(), 1);
    // The caret and selection stayed exactly where they were: the dwell
    // never moves anything.
    QVERIFY(editor->position() == (qmn::view::TextPosition{0, 0}));
    QVERIFY(!editor->hasSelection());
    QCOMPARE(cursorSpy.count(), 0);

    // Gutter: arming in text then sliding into the gutter CANCELS.
    sendMove(beta);
    sendMove(QPointF(editor->contentLeft() - 10, rowY(0)));
    QTest::qWait(700);
    QCOMPARE(hoverSpy.count(), 1);

    // A VISIBLE HOVER POPUP under the pointer: no re-fetch, no report (the
    // popup never chases the mouse).
    editor->showHover({0, 0, 0, 5}, QStringLiteral("hover strip text"));
    QWidget* hp = editor->findChild<QWidget*>(QStringLiteral("qmn-hover-popup"));
    QVERIFY(hp);
    sendMove(beta); // arms
    sendMove(QPointF(hp->geometry().center())); // over the popup: cancels
    QTest::qWait(700);
    QCOMPARE(hoverSpy.count(), 1);
    editor->hideHover();

    // A press kills a pending dwell (the pointer gesture takes over).
    sendMove(beta);
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      beta.toPoint());
    QTest::mouseRelease(editor, Qt::LeftButton, Qt::NoModifier,
                        beta.toPoint());
    QTest::qWait(700);
    QCOMPARE(hoverSpy.count(), 1);
    // (The press itself moved the caret to the pointer: the press path, not
    // the dwell — the hover spy stayed frozen throughout.)
    QVERIFY(cursorSpy.count() >= 1);
    QVERIFY(editor->position() == (qmn::view::TextPosition{0, 6}));

    // leaveEvent cancels a pending dwell.
    sendMove(beta);
    QEvent leave(QEvent::Leave);
    QVERIFY(QApplication::sendEvent(editor, &leave));
    QTest::qWait(700);
    QCOMPARE(hoverSpy.count(), 1);

    // Door back OFF: back to total silence, tracking gate aside.
    editor->setMouseHoverEnabled(false);
    sendMove(beta);
    QTest::qWait(700);
    QCOMPARE(hoverSpy.count(), 1);
}

void TestCodeEditor::popupAnchorsTrackCaretFreezeScrollResizeAndFlip()
{
    // EXACT anchor formulas (the public API comments): completion x =
    // xForCol of the CARET at show time, top = the row slot BELOW the
    // caret's row; hover aligns to the range START's x and hangs below the
    // range END's slot. The y formulas are the a11y characterRect ones
    // (padding + slot*lineHeight - vScroll) — the test re-computes with the
    // SAME public doors (xForCol, visibleIndexOfModelLine, padding,
    // lineHeight): no new view geometry primitives exist to pin.
    editor->show();
    // GATE 8 portability: the scroll pins below need line 20 to sit PARTLY past the
    // bottom edge. A fixed 400px height does that at this host's line
    // height (~19 px) but not at a 17 px font (ubuntu 26.04: line 20 fit
    // entirely, vsAfterReveal read 0). Own the height: a viewport of
    // exactly 21 rows minus 4 px makes line 20's bottom overhang the
    // edge by 4 px on EVERY font, and the later "line 10 sits fully
    // inside" block keeps its 10-row slack.
    editor->resize(600, editor->padding() + 21 * editor->lineHeight() - 4);
    QStringList lines;
    for (int i = 0; i < 60; ++i)
        lines << QStringLiteral("l%1 one two").arg(i, 2, 10, QLatin1Char('0'));
    editor->setPlainText(lines.join(QLatin1Char('\n')));
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    QCOMPARE(editor->verticalScrollOffset(), 0);

    using CI = CodeEditor::CompletionItem;
    using HR = CodeEditor::HoverRange;
    editor->setPosition({5, 2});
    editor->showCompletionList(
        {CI{QStringLiteral("one.two.three"), QStringLiteral("detail")}});
    QWidget* cp = editor->findChild<QWidget*>(QStringLiteral("qmn-completion-popup"));
    QVERIFY(cp);
    const int xWant = int(std::floor(editor->xForCol(5, 2)));
    const int slot5 = editor->visibleIndexOfModelLine(5);
    QCOMPARE(slot5, 5); // no folds, no wrap: the slot map is the identity
    QCOMPARE(cp->x(), xWant);
    QCOMPARE(cp->y(), pad + (slot5 + 1) * lh); // BELOW the caret row
    QVERIFY(cp->geometry().bottom() < editor->height()); // the no-flip branch

    // The anchor FREEZES at show time: a later caret move never RE-ANCHORS
    // the visible popup (dismissal is hide, not follow). A caret move that
    // scrolls re-PLACES the popup (scroll contract) — the formula below
    // reads the live vScroll, so it pins BOTH: still line 5's anchor, and
    // tracking the scroll a caret-forced reveal produced. A fresh show DOES
    // re-anchor to the current caret (the show-time rule).
    editor->setPosition({20, 0});
    const int vsAfterReveal = editor->verticalScrollOffset(); // line 20 sits
                                                              // partly past
                                                              // the bottom
                                                              // edge: > 0
    QVERIFY(vsAfterReveal > 0);
    QCOMPARE(cp->pos(), QPoint(xWant, pad + (slot5 + 1) * lh - vsAfterReveal));
    // A fresh show RE-ANCHORS to the current caret (the show-time rule).
    // Line 10 sits fully inside the revealed viewport, so ensureCaretVisible
    // does not touch the scroll and the BELOW branch (no flip) keeps the
    // formula linear.
    editor->setPosition({10, 0});
    QCOMPARE(editor->verticalScrollOffset(), vsAfterReveal);
    editor->showCompletionList({CI{QStringLiteral("other"), QString()}});
    const int slot10 = editor->visibleIndexOfModelLine(10);
    QCOMPARE(cp->x(), int(std::floor(editor->xForCol(10, 0))));
    QCOMPARE(cp->y(), pad + (slot10 + 1) * lh - vsAfterReveal);

    // Hover anchors: x from the range START, y below the range END's slot
    // (the whole range stays uncovered — the PLAN hover shape).
    editor->showHover(HR{3, 1, 4, 2}, QStringLiteral("spans two lines"));
    QWidget* hp = editor->findChild<QWidget*>(QStringLiteral("qmn-hover-popup"));
    QVERIFY(hp);
    QCOMPARE(hp->x(), int(std::floor(editor->xForCol(3, 1))));
    QCOMPARE(hp->y(), pad + (editor->visibleIndexOfModelLine(4) + 1) * lh
                         - vsAfterReveal); // hover TRACKS the live scroll too
    editor->hideHover();

    // SCROLL RE-PLACES (documented choice, pin the contract): the wheel
    // moves the popup with its frozen anchor instead of hiding it.
    QWheelEvent wheel(QPointF(300, 200), QPointF(300, 200), QPoint(0, 0),
                      QPoint(0, -360), Qt::NoButton, Qt::NoModifier,
                      Qt::NoScrollPhase, false);
    QVERIFY(QApplication::sendEvent(editor, &wheel));
    const int vs = editor->verticalScrollOffset();
    QVERIFY(vs > 0);
    QCOMPARE(cp->x(), int(std::floor(editor->xForCol(10, 0)))); // unchanged
    QCOMPARE(cp->y(), pad + (slot10 + 1) * lh - vs);

    // RESIZE RE-PLACES (the FindBar place() precedent) and x CLAMPS into
    // the editor rect (never clips): shrink JUST past the anchor, so the
    // clamp must bite (the width cut lands left of the anchor x).
    const int cpW = cp->width();
    const int xAtResize = cp->x(); // the live anchor x (hScroll is 0)
    editor->resize(xAtResize + cpW - 10, editor->height());
    QVERIFY(cpW <= editor->width()); // the clamp is reachable, the popup fits
    QCOMPARE(cp->x(), editor->width() - cpW); // pinned flush to the right edge
    QCOMPARE(cp->x(), xAtResize - 10); // the clamp bit by exactly the cut
    QVERIFY(cp->x() >= 0);
    QVERIFY(cp->geometry().right() <= editor->width() - 1);
    QCOMPARE(cp->y(), pad + (slot10 + 1) * lh - vs); // height unchanged: y too

    // BOTTOM-EDGE FLIP: when the popup would run past the editor's bottom
    // edge BELOW its anchor row, it hangs ABOVE the row instead — the test
    // finds the first line where the below branch overflows and the above
    // branch fits, then pins the flipped formula (one line above the other
    // branch of the SAME placement rule).
    editor->hideCompletionList();
    const int popupH = cp->height();
    int flipLine = -1;
    for (int line = 0; line < 60; ++line) {
        const int slot = editor->visibleIndexOfModelLine(line);
        const int belowY = pad + (slot + 1) * lh - vs;
        const int aboveY = pad + slot * lh - vs - popupH;
        if (belowY + popupH > editor->height() && aboveY >= 0) {
            flipLine = line;
            break;
        }
    }
    QVERIFY2(flipLine >= 0, "no line overflows the bottom edge: flip untested");
    editor->setPosition({flipLine, 2});
    editor->showCompletionList({CI{QStringLiteral("flip"), QString()}});
    QCOMPARE(cp->height(), popupH);
    QCOMPARE(cp->y(), pad + editor->visibleIndexOfModelLine(flipLine) * lh - vs
                          - popupH);
    QVERIFY(cp->y() >= 0); // fully inside: the clamp never moved it (identity)
}

// --- Overview ruler (M7, Phase E1) ---------------------------------------

void TestCodeEditor::overviewRulerGeometryAndMapping()
{
    // Ruler GEOMETRY STATE (the E1 DoD entry): strip rect, the linear
    // doc-pixel mapping, and the viewport rectangle. The test duplicates
    // the ONE ratio formula (doc px space [0, 2*padding + lineCount*lh)
    // onto [0, height())): implementation and test must agree exactly,
    // because the click gesture, the viewport frame and the paint all
    // ride that single mapping.
    const int h = editor->height();
    const int w = editor->width();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();

    QVERIFY(editor->overviewRulerEnabled()); // default on: minimap parity
    QCOMPARE(CodeEditor::kOverviewRulerWidth, 44);
    QCOMPARE(editor->overviewRulerWidth(), CodeEditor::kOverviewRulerWidth);
    QCOMPARE(editor->overviewRulerGeometry(),
             QRect(w - CodeEditor::kOverviewRulerWidth, 0, CodeEditor::kOverviewRulerWidth, h));

    QString doc;
    for (int i = 0; i < 200; ++i) {
        if (i)
            doc += QLatin1Char('\n'); // NO trailing newline: lineCount is exact
        doc += QStringLiteral("line %1").arg(i);
    }
    editor->setPlainText(doc);
    const int lineCount = editor->lineCount();
    QCOMPARE(lineCount, 200);
    const int total = 2 * pad + lineCount * lh; // duplicated contract constant

    // One strip row at a time: rulerLineAt == the same integer math
    // (floor(y*total/h), then (docPx - pad)/lh clamped to the document).
    int prev = -1;
    QVector<bool> hit(lineCount, false);
    for (int y = 0; y < h; ++y) {
        const int yy = y < h - 1 ? y : h - 1;
        const int docPx = int(qint64(yy) * total / h);
        int want = (docPx - pad) / lh;
        want = want < 0 ? 0 : (want > lineCount - 1 ? lineCount - 1 : want);
        const int got = editor->rulerLineAt(y);
        QCOMPARE(got, want);
        QVERIFY2(got >= prev, qPrintable(QStringLiteral("mapping not monotonic at y=%1").arg(y)));
        prev = got;
        hit[got] = true;
    }
    QCOMPARE(editor->rulerLineAt(0), 0);
    QCOMPARE(editor->rulerLineAt(h - 1), lineCount - 1);
    // 200 lines on a 400px strip: ~2 strip px per line, so NO line may be
    // skipped by the sampling (each doc line owns >= 1 strip row).
    for (int line = 0; line < lineCount; ++line)
        QVERIFY2(hit[line], qPrintable(QStringLiteral("line %1 got no strip row").arg(line)));

    // Viewport rectangle: the strip's own scroll STATE, exact formula.
    const auto vpWant = [&](int vScroll) {
        const int y0 = int(qint64(vScroll) * h / total);
        const int y1 = int(qint64(std::min(total, vScroll + h)) * h / total);
        const int thick = y1 - y0;
        return QRect(w - CodeEditor::kOverviewRulerWidth, y0, CodeEditor::kOverviewRulerWidth,
                     thick < 1 ? 1 : thick);
    };
    QCOMPARE(editor->verticalScrollOffset(), 0);
    QCOMPARE(editor->overviewRulerViewportRect(), vpWant(0));

    QWheelEvent wheel(QPointF(300, 200), QPointF(300, 200), QPoint(0, 0), QPoint(0, -360),
                      Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QVERIFY(QApplication::sendEvent(editor, &wheel));
    const int scrolled = editor->verticalScrollOffset();
    QVERIFY(scrolled > 0); // the wheel throw moved the strip state
    QCOMPARE(editor->overviewRulerViewportRect(), vpWant(scrolled));
    QVERIFY(editor->overviewRulerViewportRect().top() > vpWant(0).top());

    // Disabled = the set_minimap_enabled(False) path: every geometry API
    // reads empty/zero/-1 (the binding never sees a phantom strip).
    editor->setOverviewRulerEnabled(false);
    QVERIFY(!editor->overviewRulerEnabled());
    QCOMPARE(editor->overviewRulerWidth(), 0);
    QVERIFY(editor->overviewRulerGeometry().isEmpty());
    QVERIFY(editor->overviewRulerViewportRect().isEmpty());
    QCOMPARE(editor->rulerLineAt(h / 2), -1);
    editor->setOverviewRulerEnabled(true);
    QCOMPARE(editor->overviewRulerGeometry(),
             QRect(w - CodeEditor::kOverviewRulerWidth, 0, CodeEditor::kOverviewRulerWidth, h));

    // The strip follows the right edge across a resize.
    editor->resize(700, h);
    QCOMPARE(editor->overviewRulerGeometry(),
             QRect(700 - CodeEditor::kOverviewRulerWidth, 0, CodeEditor::kOverviewRulerWidth, h));
    editor->resize(w, h); // keep the geometry contract stable for later slots
}

void TestCodeEditor::overviewRulerScrollGesture()
{
    // Strip clicks/drag scroll and NEVER touch the caret or the selection
    // (the strip is chrome, not a hit-test surface). Click-to-center uses
    // the same mapping math asserted in the geometry slot.
    QString doc;
    for (int i = 0; i < 500; ++i) {
        if (i)
            doc += QLatin1Char('\n');
        doc += QStringLiteral("line %1").arg(i);
    }
    editor->setPlainText(doc);
    QCOMPARE(editor->lineCount(), 500);
    QCOMPARE(editor->verticalScrollOffset(), 0);
    const int h = editor->height();
    const int w = editor->width();
    // Inside the strip, left of the vBar_ overlay (it only covers the
    // strip's right edge; direct sendEvent bypasses child hit-testing,
    // this x just keeps the gesture honest w.r.t. real mouse routing).
    const int stripX = w - CodeEditor::kOverviewRulerWidth + 4;

    const auto clickStrip = [&](int y, Qt::MouseButton button) {
        const QPointF p(stripX, y);
        QMouseEvent press(QEvent::MouseButtonPress, p, p, button, button, Qt::NoModifier);
        QMouseEvent release(QEvent::MouseButtonRelease, p, p, button, Qt::NoButton, Qt::NoModifier);
        QVERIFY(QApplication::sendEvent(editor, &press));
        QVERIFY(QApplication::sendEvent(editor, &release));
    };

    clickStrip(h - 2, Qt::LeftButton); // strip bottom: the doc end centers
    QVERIFY(editor->firstVisibleLine() > 450);
    QVERIFY(editor->verticalScrollOffset() > 0);

    clickStrip(2, Qt::LeftButton); // strip top: back to the doc start
    QCOMPARE(editor->verticalScrollOffset(), 0);
    QCOMPARE(editor->firstVisibleLine(), 0);

    // Drag pans continuously while the button is held (manual events:
    // QTest::mouseMove carries no button state).
    const QPointF p1(stripX, 30), p2(stripX, 250);
    QMouseEvent press(QEvent::MouseButtonPress, p1, p1, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent move(QEvent::MouseMove, p2, p2, Qt::NoButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease, p2, p2, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &press));
    const int afterPress = editor->firstVisibleLine();
    QVERIFY(afterPress > 5); // the press scrolled (near-top line centered)
    QVERIFY(QApplication::sendEvent(editor, &move));
    const int afterMove = editor->firstVisibleLine();
    QVERIFY2(afterMove > afterPress,
             qPrintable(QStringLiteral("ruler drag did not pan: %1 -> %2").arg(afterPress).arg(afterMove)));
    QVERIFY(QApplication::sendEvent(editor, &release));
    QCOMPARE(editor->firstVisibleLine(), afterMove); // release ends, does not move

    // Middle click inside the strip: scroll, but NO X11 paste and no caret
    // placement (the gesture intercept runs before the paste branch).
    clickStrip(h - 2, Qt::MiddleButton);
    QVERIFY(editor->firstVisibleLine() > 450);
    QCOMPARE(editor->position(), qmn::view::TextPosition(0, 0)); // caret never moved
    QVERIFY(!editor->hasSelection());
    QCOMPARE(editor->toPlainText(), doc); // no paste landed in the doc

    // Guard the other half of the contract: OUTSIDE the strip a normal
    // click still places the caret (the intercept is region-bounded).
    const QPointF outside(400, 200);
    QMouseEvent np(QEvent::MouseButtonPress, outside, outside, Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    QMouseEvent nr(QEvent::MouseButtonRelease, outside, outside, Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &np));
    QVERIFY(QApplication::sendEvent(editor, &nr));
    QVERIFY(editor->position().line > 400); // deep-scroll state: hit-test tracks it
}

void TestCodeEditor::overviewRulerMarkerPaintProbe()
{
    // Numeric strip-only probe (no vision): x bounded to the ruler window,
    // so every sampled pixel is ruler chrome. The chrome palette is cool
    // (R==G==B bg/stripes/viewport frame), hence all three predicates are
    // EXACTLY 0 as negative controls; each marker layer then lights its own
    // predicate and keeps the other two dark. Small doc: maxScroll == 0,
    // vBar_ hidden, nothing else paints into the window.
    editor->setPlainText(QStringLiteral("alpha\nbeta gamma\ndelta"));
    QCOMPARE(editor->lineCount(), 3);
    const int h = editor->height();
    const int w = editor->width();
    const int xs = w - CodeEditor::kOverviewRulerWidth;
    const auto countIf = [&](const std::function<bool(const QColor&)>& pred) {
        const QImage img = editor->grab().toImage();
        int n = 0;
        for (int y = 0; y < h; ++y)
            for (int x = xs; x < w; ++x)
                if (pred(img.pixelColor(x, y)))
                    ++n;
        return n;
    };
    const std::function<bool(const QColor&)> reddish = [](const QColor& c) {
        return c.red() > c.green() + 60 && c.red() > c.blue() + 60;
    };
    const std::function<bool(const QColor&)> warmish = [](const QColor& c) {
        return c.red() >= c.green() + 10 && c.green() >= c.blue() + 10 && c.red() <= 200
            && c.green() >= 55;
    };
    const std::function<bool(const QColor&)> coolBlue = [](const QColor& c) {
        return c.blue() > c.red() + 20 && c.blue() > c.green() + 5;
    };

    QCOMPARE(countIf(reddish), 0); // negative controls: chrome is cool
    QCOMPARE(countIf(warmish), 0);
    QCOMPARE(countIf(coolBlue), 0);

    editor->setBreakpointLines({1}); // M5 ink reuse: the gutter red dot is
    QVERIFY(countIf(reddish) >= 50); // OUTSIDE the window; only the ruler
    QCOMPARE(countIf(warmish), 0);   // band may light the predicates here
    QCOMPARE(countIf(coolBlue), 0);
    editor->setBreakpointLines({});
    QCOMPARE(countIf(reddish), 0);

    editor->setHighlightedLines(1, 1); // the M5 highlighted-line band
    QVERIFY(countIf(coolBlue) >= 50);
    QCOMPARE(countIf(reddish), 0);
    editor->clearHighlightedLines();
    QCOMPARE(countIf(coolBlue), 0);

    // M6 match ink, all-matches only (no findNext): the current-match ink
    // (246,169,0) is deliberately invisible to the warm predicate (R>200),
    // and the all-match ink (196,136,30) invisible to reddish — the bands
    // are exactly as colour-separated as in the text viewport.
    editor->setFindText(QStringLiteral("lpha")); // line 0
    QVERIFY(editor->matchCount() >= 1);
    QVERIFY(countIf(warmish) >= 20);
    QCOMPARE(countIf(reddish), 0);
    editor->clearFind();
    QCOMPARE(countIf(warmish), 0); // ruler ink follows the live find state

    // Disabled ruler = zero chrome: the probes stay dead even with every
    // marker layer armed (the paint pass is skipped, not recoloured).
    editor->setFindText(QStringLiteral("lpha"));
    editor->setBreakpointLines({0});
    editor->setOverviewRulerEnabled(false);
    QCOMPARE(countIf(reddish), 0);
    QCOMPARE(countIf(warmish), 0);
    QCOMPARE(countIf(coolBlue), 0);
    editor->setOverviewRulerEnabled(true);
    QVERIFY(countIf(warmish) >= 20); // and the band is back, live state intact
}

// --- Horizontal scroll (M9, Phase E1) ---

void TestCodeEditor::horizontalScrollExtentAndClamps()
{
    // The clamp contract in one line: max = docWidth + padding - window,
    // and the doc width is AMBIENT (public docs on maxHorizontalScroll):
    // it only exists once a line visit (paint/caret/hit-test) has measured
    // it. Before the first visit the bar must not budge even though the
    // document holds thousands of units.
    const double cw = editor->cellWidth();
    const int pad = editor->padding();
    editor->setPlainText(QStringLiteral("Z") + QString(3000, QLatin1Char('0')));
    QCOMPARE(editor->lineCount(), 1);
    QCOMPARE(editor->maxHorizontalScroll(), 0);
    QCOMPARE(editor->horizontalScrollOffset(), 0);

    const int win = editor->horizontalViewportWidth();
    QCOMPARE(win, editor->width() - editor->contentLeft() - editor->overviewRulerWidth());
    QVERIFY(win > 0);

    // Any caret visit re-seeds the extent: the visit measures the WHOLE
    // line (phantom-aware xInLine past the layout budget - ASCII monospace
    // is exactly col*cw), not just the caret column.
    QTest::keyClick(editor, Qt::Key_Right);
    const int docWidth = int(std::ceil(3001.0 * cw));
    QCOMPARE(editor->maxHorizontalScroll(), docWidth + pad - win);

    // setHorizontalScrollOffset is the one clamping writer (arrows, wheel,
    // the bar and the caret all ride it): overshoot lands EXACTLY on the
    // contract, negatives clamp to 0, an in-range value round-trips.
    editor->setHorizontalScrollOffset(999999);
    QCOMPARE(editor->horizontalScrollOffset(), docWidth + pad - win);
    editor->setHorizontalScrollOffset(-50);
    QCOMPARE(editor->horizontalScrollOffset(), 0);
    editor->setHorizontalScrollOffset(12345);
    QCOMPARE(editor->horizontalScrollOffset(), 12345);

    // xForCol is the widget-space (as-seen) x: it shifts left with the
    // offset by exactly col*cw on monospace (the M3 grid invariant).
    const double xe = editor->contentLeft() + 50 * cw - 12345;
    const double got = editor->xForCol(0, 50);
    QVERIFY2(std::abs(got - xe) < 0.01, qPrintable(QStringLiteral("xForCol %1 vs %2")
                                                      .arg(got).arg(xe)));

    // A document replace resets BOTH sides of the contract (offset and the
    // ambient extent), so a fresh doc starts its own bar growth.
    editor->setPlainText(QStringLiteral("one"));
    QCOMPARE(editor->horizontalScrollOffset(), 0);
    QCOMPARE(editor->maxHorizontalScroll(), 0);
}

void TestCodeEditor::caretKeptVisibleHorizontallyOnLongLines()
{
    // Monospace invariant: caret px is EXACTLY col*cw (the M3 grid test's
    // own finding), so the DoD "caret scroll-into-view" is assertable as a
    // closed form: the right-edge condition fires only at
    // ceil(caretX - win + 1) > hScroll, and Right is monotone.
    const double cw = editor->cellWidth();
    editor->setPlainText(QString(400, QLatin1Char('0')));
    const int win = editor->horizontalViewportWidth();
    const double lineEnd = 400.0 * cw;
    QVERIFY(lineEnd > win + 40 * cw); // far enough that the bar MUST move

    for (int k = 1; k <= 120; ++k) {
        QTest::keyClick(editor, Qt::Key_Right);
        const int expected = std::max(0, int(std::ceil(k * cw - win + 1.0)));
        QVERIFY2(editor->horizontalScrollOffset() == expected,
                 qPrintable(QStringLiteral("k=%1: h=%2 expected=%3")
                                .arg(editor->horizontalScrollOffset())
                                .arg(expected).arg(k)));
        // The caret is inside the window at every single step (that IS the
        // DoD): never past the right edge, never behind the left one.
        const double cx = editor->xForCol(0, k);
        QVERIFY(cx >= editor->contentLeft() - 0.01
                && cx < editor->contentLeft() + win + 0.01);
    }

    // End: flush right - and the 3px tail slack is exactly the padding_
    // term of the clamp formula (caret flushes at win-1 while maxScroll
    // keeps padding more px past the line end).
    QTest::keyClick(editor, Qt::Key_End);
    QCOMPARE(editor->position().col, 400);
    QCOMPARE(editor->horizontalScrollOffset(),
             editor->maxHorizontalScroll() - editor->padding() + 1);

    // Home walks the offset straight back to 0 (left-edge flush).
    QTest::keyClick(editor, Qt::Key_Home);
    QCOMPARE(editor->horizontalScrollOffset(), 0);

    // Scroll the caret into the middle, then Left near the start must NOT
    // shift the bar back (the caret is still inside the window).
    QTest::keyClick(editor, Qt::Key_End);
    editor->setHorizontalScrollOffset(editor->maxHorizontalScroll());
    for (int k = 0; k < 10; ++k)
        QTest::keyClick(editor, Qt::Key_Left);
    QVERIFY(editor->horizontalScrollOffset() > 0); // caret far from the bar

    // Backspace on the scrolled monster line: one char gone, the extent
    // reseeds on the edit visit and the clamp pulls the offset back with
    // it (never stranded past the new max) — flush at the new end.
    const int before = editor->horizontalScrollOffset();
    QTest::keyClick(editor, Qt::Key_Backspace);
    QCOMPARE(editor->toPlainText().size(), 399); // one char gone (single line)
    QVERIFY(editor->horizontalScrollOffset() <= before);
    QCOMPARE(editor->horizontalScrollOffset(), editor->maxHorizontalScroll());
}

void TestCodeEditor::shiftWheelAndClickMapThroughOffset()
{
    const double cw = editor->cellWidth();
    const int cellPx = int(std::ceil(cw)); // setHScroll steps in ceil(cw) px
    QStringList doc;
    doc << QString(400, QLatin1Char('0')); // long line 0 (h-extent source)
    for (int i = 0; i < 60; ++i)
        doc << QStringLiteral("line %1").arg(i); // vertical bar is real too
    editor->setPlainText(doc.join(QLatin1Char('\n')));
    QTest::keyClick(editor, Qt::Key_Right); // seeds the ambient extent
    QVERIFY(editor->maxHorizontalScroll() > 0);

    const auto wheel = [&](QPoint angle, Qt::KeyboardModifiers mods) {
        QWheelEvent ev(QPointF(300, 200), QPointF(300, 200), QPoint(0, 0), angle,
                       Qt::NoButton, mods, Qt::NoScrollPhase, false);
        QVERIFY(QApplication::sendEvent(editor, &ev));
    };

    // Shift + one notch down = 3 cells right (mirrors the hBar singleStep),
    // and vertical must NOT also move under Shift (the axis swaps, it does
    // not stack).
    wheel(QPoint(0, -120), Qt::ShiftModifier);
    QCOMPARE(editor->horizontalScrollOffset(), 3 * cellPx);
    QCOMPARE(editor->firstVisibleLine(), 0);

    // A trackpad's native horizontal axis needs no modifier at all: one
    // notch right rolls the offset back (angle.x > 0 scrolls content left).
    wheel(QPoint(120, 0), Qt::NoModifier);
    QCOMPARE(editor->horizontalScrollOffset(), 0);

    // Plain vertical is vertical ONLY (no accidental h-shift).
    wheel(QPoint(0, -120), Qt::NoModifier);
    QCOMPARE(editor->horizontalScrollOffset(), 0);
    QVERIFY(editor->firstVisibleLine() > 0);
    wheel(QPoint(0, 120), Qt::NoModifier);
    QCOMPARE(editor->firstVisibleLine(), 0);

    // The click hit-test maps THROUGH the offset: with h = 100 the visible
    // position of model col 25 is contentLeft + 25cw - 100 (+half a cell so
    // the monospace floor picks col 25, the established grid semantics).
    editor->setHorizontalScrollOffset(100);
    const QPoint click(editor->contentLeft() + int(25 * cw + cw / 2.0) - 100,
                       editor->padding() + editor->lineHeight() / 2);
    const qmn::view::TextPosition p = editor->positionAt(click);
    QCOMPARE(p.line, 0);
    QCOMPARE(p.col, 25);

    // A real press+release goes through the same mapping.
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, click);
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 25);
}

void TestCodeEditor::scrollBeyondLastLineFlagAndRulerTotal()
{
    // Parity hook (qtmonaco set_scroll_beyond_last_line_enabled): on, the
    // doc pixel space gains height()-lineHeight_ so the LAST line can sit
    // at the viewport TOP. Everything (vBar clamp, firstVisibleLine, the
    // ruler mapping) rides the same totalHeight() formula.
    QStringList doc;
    for (int i = 0; i < 30; ++i)
        doc << QStringLiteral("line %1").arg(i);
    editor->setPlainText(doc.join(QLatin1Char('\n')));
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int h = editor->height();
    const int n = editor->lineCount();
    QCOMPARE(n, 30);
    QVERIFY(!editor->scrollBeyondLastLineEnabled()); // deliberate default

    const int max0 = 2 * pad + n * lh - h; // flag-off max (positive here)
    QVERIFY(max0 > 0);
    const auto deepWheel = [&]() {
        QWheelEvent ev(QPointF(300, 200), QPointF(300, 200), QPoint(0, 0),
                       QPoint(0, -120 * 1000), Qt::NoButton, Qt::NoModifier,
                       Qt::NoScrollPhase, false);
        QVERIFY(QApplication::sendEvent(editor, &ev));
    };
    deepWheel();
    QCOMPARE(editor->firstVisibleLine(), (max0 - pad) / lh);

    editor->setScrollBeyondLastLineEnabled(true);
    const int max1 = max0 + (h - lh); // bonus = height - lineHeight
    deepWheel(); // clamp lands on the new max
    // The whole point of the flag: the LAST line flushes at the top.
    QCOMPARE(editor->firstVisibleLine(), n - 1);

    // Ruler viewport rect = the same linear rulerY mapping over the bonus
    // total (re-derived here — the DoD is ONE doc-space ratio everywhere).
    const int total = 2 * pad + n * lh + (h - lh);
    const int vs = max1;
    const QRect r = editor->overviewRulerViewportRect();
    QCOMPARE(r.y(), int(qint64(vs) * h / total));
    const int y1 = int(qint64(std::min(total, vs + h)) * h / total);
    QCOMPARE(r.height(), std::max(1, y1 - int(qint64(vs) * h / total)));

    // Flag OFF again: the clamp pulls vScroll back to the exact flag-off
    // max (one setScrollBeyond… call, no stale deep state).
    editor->setScrollBeyondLastLineEnabled(false);
    QCOMPARE(editor->firstVisibleLine(), (max0 - pad) / lh);
    deepWheel();
    QCOMPARE(editor->firstVisibleLine(), (max0 - pad) / lh);

    // H-scroll sanity across the toggle: horizontal offsets are untouched
    // by the vertical bonus.
    editor->setPlainText(doc.join(QLatin1Char('\n')) + QLatin1Char('\n')
                        + QString(500, QLatin1Char('7')));
    QTest::keyClick(editor, Qt::Key_End, Qt::ControlModifier); // last line =
    // the monster: the caret visit seeds the h-extent
    QVERIFY(editor->maxHorizontalScroll() > 0);
    editor->setHorizontalScrollOffset(100);
    editor->setScrollBeyondLastLineEnabled(true);
    QCOMPARE(editor->horizontalScrollOffset(), 100);
    editor->setScrollBeyondLastLineEnabled(false);
    QCOMPARE(editor->horizontalScrollOffset(), 100);
}

void TestCodeEditor::paintClusterWindowXOffsetProbe()
{
    // No-vision band probe (the DoD "caret scroll-into-view" and "no
    // off-screen paint cost" verified at the pixel level). Doc line 1 is
    // 200 spaces + "QQ" + 200 spaces: the Q cluster sits at 200*cw px,
    // OUTSIDE the text window at h=0 but inside the geoMaxUnits layout
    // budget - so the positive step below proves its glyphs exist and only
    // the windowed paint kept them unlit. The caret parks on line 0 so
    // line 1's band is caret-free for the zero-ink control.
    const double cw = editor->cellWidth();
    // M18: the selection-blend / caret-ink halves of this probe compare
    // against an exact Base backdrop; the current-line wash (ON by default
    // since M18) would blend under them, so pin the wash off.
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off);
    // M21: same spirit — the default-ON indent guides paint their gray in
    // the 200-space lead this probe asserts stays EXACTLY base. The probe
    // is about cluster window culling, not the ambient decoration.
    editor->options()->setIndentGuidesEnabled(false);
    editor->setPlainText(QStringLiteral("ab\n") + QString(200, QLatin1Char(' '))
                        + QStringLiteral("QQ") + QString(200, QLatin1Char(' ')));
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Right); // caretOn_ = true, deterministic
    editor->grab(); // paint pass visits both lines -> seeds the extent

    const int win = editor->horizontalViewportWidth();
    const int textLeft = editor->contentLeft();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const QColor base = editor->palette().color(QPalette::Base);
    const QColor textColor = editor->palette().color(QPalette::Text);
    QVERIFY(std::abs(textColor.redF() - base.redF()) + std::abs(textColor.blueF() - base.blueF()) > 0.3);
    const int winRight = textLeft + win;
    QCOMPARE(editor->maxHorizontalScroll(), int(std::ceil(402 * cw)) + pad - win);

    const auto inkCount = [&](const QImage& img, int x0, int x1, int yTop, int rows) {
        int n = 0;
        for (int x = x0; x < x1; ++x)
            for (int y = yTop; y < yTop + rows; ++y)
                if (img.pixelColor(x, y) != base)
                    ++n;
        return n;
    };
    auto countWhere = [&](const QImage& img, int x0, int x1, int yTop, int rows,
                          const std::function<bool(const QColor&)>& pred) {
        int n = 0;
        for (int x = x0; x < x1; ++x)
            for (int y = yTop; y < yTop + rows; ++y)
                if (pred(img.pixelColor(x, y)))
                    ++n;
        return n;
    };

    const QImage img0 = editor->grab().toImage();
    const int y1 = pad + lh; // band top of line 1
    QCOMPARE(inkCount(img0, textLeft, winRight, y1, lh), 0);

    // Bring the Q cluster 100px inside the window's left edge.
    const int H = int(std::floor(200 * cw)) - 100;
    editor->setHorizontalScrollOffset(H);
    const QImage imgH = editor->grab().toImage();
    const double qX = textLeft + 200 * cw - H; // predicted widget x of col 200

    // Leading spaces keep EXACT base up to the predicted Q edge (the
    // offset landed on an integer px; only the fractional cell residual
    // gets a 1px tolerance).
    QCOMPARE(inkCount(imgH, textLeft, int(std::floor(qX)) - 1, y1, lh), 0);
    // ...and the Q glyph lights exactly the 2-cell band at that predicted
    // x - the painted ink now lands at shifted widget x (the DoD).
    QVERIFY2(inkCount(imgH, int(std::floor(qX)) - 1, int(std::ceil(qX + 2 * cw)) + 1, y1, lh) >= 20,
             QStringLiteral("no Q ink at predicted shifted band (%1..%2)")
                 .arg(qX).arg(qX + 2 * cw).toUtf8().constData());
    QCOMPARE(inkCount(imgH, int(std::ceil(qX + 2 * cw)) + 3, winRight, y1, lh), 0);

    // Selection ink rides the same shift: park the caret at the Q start
    // (col 200 - caret-keep scrolls here, setHScroll(H) puts the window
    // back where the predictions below were made), then Shift+Right x7:
    // range 200..207 keeps the caret inside the window, so the offset
    // stays put while the selection paints. The deep right half of the
    // range is plain spaces after the Qs: an exact alpha-blend over Base,
    // no glyph AA inside.
    editor->setPosition({1, 200});
    editor->setHorizontalScrollOffset(H);
    for (int i = 0; i < 7; ++i) // one-by-one: reliable through QTest's queue
        QTest::keyClick(editor, Qt::Key_Right, Qt::ShiftModifier);
    QCOMPARE(editor->horizontalScrollOffset(), H);
    QCOMPARE(editor->position().col, 207);
    const QColor selColor = editor->palette().color(QPalette::Highlight);
    auto selBlend = [&](const QColor& c) {
        const qreal a = 90.0 / 255.0;
        const QColor want(static_cast<int>(qRound(base.red() + a * (selColor.red() - base.red()))),
                          static_cast<int>(qRound(base.green() + a * (selColor.green() - base.green()))),
                          static_cast<int>(qRound(base.blue() + a * (selColor.blue() - base.blue()))),
                          base.alpha());
        const QColor got = c.rgb(); // strip any alpha channel of the store
        return qAbs(got.red() - want.red()) <= 4 && qAbs(got.green() - want.green()) <= 4
            && qAbs(got.blue() - want.blue()) <= 4;
    };
    const int selCx = textLeft + int(204.5 * cw - H); // deep cell, fully inside
    const QImage imgS = editor->grab().toImage();
    QVERIFY(countWhere(imgS, selCx - 2, selCx + 3, y1, lh, selBlend) >= 10);

    // The caret bar (deterministic caretOn_ right after the key press) at
    // the model position follows the same shift: exact Text ink in its 2
    // columns, exact Base right next to them.
    const double cX = textLeft + 207 * cw - H; // predicted caret widget x
    const int cxi = qRound(cX);
    int caretInk = 0;
    for (int y = y1; y < y1 + lh; ++y) {
        if (imgS.pixelColor(cxi, y) == textColor)
            ++caretInk;
        if (imgS.pixelColor(cxi + 1, y) == textColor)
            ++caretInk;
    }
    QCOMPARE(caretInk, 2 * lh);
    QCOMPARE(countWhere(imgS, cxi + 3, cxi + 6, y1, lh,
                        [&](const QColor& c) {
                            return c.red() == base.red() && c.green() == base.green()
                                && c.blue() == base.blue();
                        }), 3 * lh);
    // And the very same model x was invisible in the h=0 control grab (it
    // existed off-window then too - culling is what kept it dark, not the
    // absence of the geometry): no Text ink anywhere in line 1's window.
    QCOMPARE(countWhere(img0, textLeft, winRight, y1, lh,
                        [&](const QColor& c) { return c == textColor; }), 0);
}

// --- M13 folding (Phase E2) ------------------------------------------------
// Fixture for the view-side indent rule (no grammar loaded): line 0 heads a
// depth-2 indent block spanning lines 1..3; "next"/"last" sit back at col 0.
static QString foldDoc()
{
    return QStringLiteral("root\n  child1\n  child2\n  child3\nnext\nlast");
}

void TestCodeEditor::foldMapBasicsIndentMode()
{
    editor->setPlainText(foldDoc());
    editor->grab(); // paint pass warms the viewport foldable cache
    QVERIFY(editor->isFoldable(0));
    QVERIFY(!editor->isFoldable(1)); // child1/child2 share the indent
    QVERIFY(!editor->isFolded(0));
    const auto ranges = editor->foldableRanges();
    QCOMPARE(ranges.size(), 1);
    QCOMPARE(ranges[0].startLine, 0);
    QCOMPARE(ranges[0].endLine, 3); // the indent scan stops at "next"

    QVERIFY(editor->foldLine(0));
    QVERIFY(editor->isFolded(0));
    QCOMPARE(editor->lineCount(), 6); // the model never learns about folds
    QCOMPARE(editor->visibleLineTotal(), 3);
    // map lookups across the fold boundary
    QCOMPARE(editor->visibleIndexOfModelLine(0), 0);
    QCOMPARE(editor->visibleIndexOfModelLine(1), -1);
    QCOMPARE(editor->visibleIndexOfModelLine(3), -1);
    QCOMPARE(editor->visibleIndexOfModelLine(4), 1);
    QCOMPARE(editor->visibleIndexOfModelLine(5), 2);
    QCOMPARE(editor->visibleIndexOfModelLine(6), -1); // out of document
    QCOMPARE(editor->modelLineForVisibleIndex(0), 0);
    QCOMPARE(editor->modelLineForVisibleIndex(1), 4);
    QCOMPARE(editor->modelLineForVisibleIndex(2), 5);
    QCOMPARE(editor->modelLineForVisibleIndex(9), 5); // clamped both ways
    QCOMPARE(editor->modelLineForVisibleIndex(-2), 0);
    // positionAt rides the map: a click on the second row gets line 4, never
    // a hidden line (DoD: map lookups across fold boundaries).
    const int lh = editor->lineHeight();
    QCOMPARE(editor->positionAt(QPoint(editor->contentLeft() + 2,
                                       editor->padding() + lh + lh / 2)).line,
             4);

    QVERIFY(!editor->foldLine(1)); // not a fold start: no state change
    QCOMPARE(editor->visibleLineTotal(), 3);

    QVERIFY(editor->unfoldLine(0));
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 6);
    for (int i = 0; i < 6; ++i) // identity map restored
        QCOMPARE(editor->visibleIndexOfModelLine(i), i);
    QCOMPARE(editor->toPlainText(), foldDoc()); // DoD: unfolded content unchanged
    // toggle round trip
    QVERIFY(editor->toggleFold(0));
    QCOMPARE(editor->visibleLineTotal(), 3);
    QVERIFY(editor->toggleFold(0));
    QCOMPARE(editor->visibleLineTotal(), 6);

    // collapseAll/expandAll over the whole document
    editor->setPlainText(QStringLiteral("root\n  a\n  b\nroot2\n  c"));
    editor->grab();
    editor->collapseAll();
    QCOMPARE(editor->visibleLineTotal(), 2);
    QVERIFY(editor->isFolded(0));
    QVERIFY(editor->isFolded(3));
    editor->expandAll();
    QCOMPARE(editor->visibleLineTotal(), 5);
    QCOMPARE(editor->toPlainText(), QStringLiteral("root\n  a\n  b\nroot2\n  c"));

    // The scrollbar space rides the map: on a tall doc the vBar clamp uses
    // SLOT count, not model lines (asserted through the public offset
    // getter + the public totalHeight formula recomputed from
    // visibleLineTotal()), and every hit test lands on a VISIBLE line.
    QStringList doc;
    doc << QStringLiteral("root") << QStringLiteral("  a") << QStringLiteral("  b")
        << QStringLiteral("  c");
    for (int i = 0; i < 200; ++i)
        doc << QStringLiteral("tail%1").arg(i);
    editor->setPlainText(doc.join(QLatin1Char('\n')));
    editor->grab();
    QVERIFY(editor->foldLine(0));
    const int pad = editor->padding();
    const int maxScroll = 2 * pad + editor->visibleLineTotal() * lh - editor->height();
    QVERIFY(maxScroll > 0); // tall enough to actually scroll
    QWheelEvent wheel(QPointF(300, 200), QPointF(300, 200), QPoint(0, 0),
                      QPoint(0, -120 * 1000), Qt::NoButton, Qt::NoModifier,
                      Qt::NoScrollPhase, false);
    QVERIFY(QApplication::sendEvent(editor, &wheel)); // deep wheel: clamps to max
    QCOMPARE(editor->verticalScrollOffset(), maxScroll); // slot-space max, exactly
    for (int y = 0; y < editor->height(); y += 5) { // no hit ever addresses a hidden line
        const int l = editor->positionAt(QPoint(editor->contentLeft() + 2, y)).line;
        QVERIFY2(editor->visibleIndexOfModelLine(l) >= 0,
                 qPrintable(QStringLiteral("hit y=%1 landed on hidden line %2")
                                .arg(y).arg(l)));
    }
}

void TestCodeEditor::caretJumpsOverFold()
{
    editor->setPlainText(foldDoc());
    editor->grab();
    QVERIFY(editor->foldLine(0));

    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Down); // slot-space step: lands on line 4
    QCOMPARE(editor->position().line, 4);
    QTest::keyClick(editor, Qt::Key_Down); // 5
    QCOMPARE(editor->position().line, 5);
    QTest::keyClick(editor, Qt::Key_Down); // last line: clamps to EOL
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 4);
    QTest::keyClick(editor, Qt::Key_Up); // back to 4, col re-clamped to len("next")
    QCOMPARE(editor->position().line, 4);
    QCOMPARE(editor->position().col, 4);
    QTest::keyClick(editor, Qt::Key_Up); // fold header 0 (col 4 survives the walk,
    QCOMPARE(editor->position().line, 0); //   len("root") == 4 keeps it exact)
    QCOMPARE(editor->position().col, 4);
    QTest::keyClick(editor, Qt::Key_Up); // already first: col 0
    QCOMPARE(editor->position().col, 0);

    // Shift+Down extends the selection across the hidden run in ONE step
    // (the fan-out target is the map's next visible line).
    editor->setPosition({0, 2});
    QTest::keyClick(editor, Qt::Key_Down, Qt::ShiftModifier);
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(),
             QStringLiteral("ot\n  child1\n  child2\n  child3\nne"));

    // PageDown is slot arithmetic too: a page walk NEVER lands on a hidden
    // line (the DoD property; the exact stride semantics predate M13).
    editor->setPosition({0, 0});
    for (int i = 0; i < 12; ++i) {
        QTest::keyClick(editor, Qt::Key_PageDown);
        QVERIFY2(editor->visibleIndexOfModelLine(editor->position().line) >= 0,
                 qPrintable(QStringLiteral("PageDown landed on hidden line %1")
                                .arg(editor->position().line)));
    }
    QCOMPARE(editor->position().line, 5); // saturated at the last visible slot
    for (int i = 0; i < 12; ++i) {
        QTest::keyClick(editor, Qt::Key_PageUp);
        QVERIFY(editor->visibleIndexOfModelLine(editor->position().line) >= 0);
    }
    QCOMPARE(editor->position().line, 0);

    // Multi-caret navigation walks the same map. Alt+Click on the SECOND
    // visible row adds a caret on model line 4 — the click can never
    // address a hidden line — and one Down then steps BOTH carets.
    editor->setPosition({0, 0});
    const int lh = editor->lineHeight();
    QTest::mousePress(editor, Qt::LeftButton, Qt::AltModifier,
                      QPoint(editor->contentLeft() + 5,
                             editor->padding() + lh + lh / 2));
    QTest::mouseRelease(editor, Qt::LeftButton, Qt::AltModifier,
                        QPoint(editor->contentLeft() + 5,
                               editor->padding() + lh + lh / 2));
    QCOMPARE(editor->additionalCaretCount(), 1);
    QTest::keyClick(editor, Qt::Key_Down);
    QVector<int> lines;
    lines << editor->position().line;
    const QVector<qmn::view::TextPosition> extras = editor->additionalCarets();
    for (const qmn::view::TextPosition& t : extras)
        lines << t.line;
    std::sort(lines.begin(), lines.end());
    QCOMPARE(lines, QVector<int>({4, 5})); // {0,4} -> slot-step -> {4,5}
    for (int l : lines)
        QVERIFY(editor->visibleIndexOfModelLine(l) >= 0);

    // A caret that a fold swallows is never stranded: the arrow steps and
    // the programmatic setPosition both route through the reveal rule.
    editor->setPlainText(foldDoc());
    editor->grab();
    editor->setPosition({2, 2}); // caret INSIDE what is about to collapse
    QVERIFY(editor->foldLine(0)); // allowed: folds under the caret
    QCOMPARE(editor->visibleIndexOfModelLine(2), -1); // caret's row is now hidden
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Down); // map step: header -> line 4
    QVERIFY(editor->visibleIndexOfModelLine(editor->position().line) >= 0);
    editor->setPosition({2, 2}); // programmatic move INTO a hidden line
    QVERIFY(!editor->isFolded(0)); // reveal opened the fold first
    QCOMPARE(editor->position().line, 2);
}

void TestCodeEditor::keyboardFoldUnfoldChords()
{
    editor->setPlainText(foldDoc());
    editor->grab();
    editor->setPosition({0, 0});

    // Ctrl+Shift+[ folds at the caret; the caret is NOT moved.
    QTest::keyClick(editor, Qt::Key_BracketLeft, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 3);
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 0);
    // Re-fold on an already-collapsed start: no-op (state + map unchanged).
    QTest::keyClick(editor, Qt::Key_BracketLeft, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 3);

    // Ctrl+Shift+] unfolds exactly this fold.
    QTest::keyClick(editor, Qt::Key_BracketRight, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 6);

    // Ctrl+Alt+[ / Ctrl+Alt+]: document-wide collapse/expand.
    QTest::keyClick(editor, Qt::Key_BracketLeft, Qt::ControlModifier | Qt::AltModifier);
    QVERIFY(editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 3);
    QTest::keyClick(editor, Qt::Key_BracketRight, Qt::ControlModifier | Qt::AltModifier);
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 6);
    QCOMPARE(editor->toPlainText(), foldDoc()); // chords never touch the model

    // The brace spellings (Key_BraceLeft/Right) work identically.
    QTest::keyClick(editor, Qt::Key_BraceLeft, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(editor->isFolded(0));
    QTest::keyClick(editor, Qt::Key_BraceRight, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(!editor->isFolded(0));

    // Non-foldable caret line: the chord is consumed but changes nothing.
    editor->setPosition({4, 1});
    QTest::keyClick(editor, Qt::Key_BracketLeft, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY(!editor->isFolded(4));
    QCOMPARE(editor->visibleLineTotal(), 6);
}

void TestCodeEditor::revealOnProgrammaticMove()
{
    editor->setPlainText(foldDoc());
    editor->grab();
    QVERIFY(editor->foldLine(0));

    // Mouse DRAG across a fold is always map-mapped (positionAt can never
    // address a hidden line): the fold STAYS closed and the selection
    // simply spans it, unfolded content included.
    const int lh = editor->lineHeight();
    const QPointF p0(editor->contentLeft() + 2, editor->padding() + lh / 2);
    const QPointF p1(editor->contentLeft() + 2, editor->padding() + lh + lh / 2);
    QMouseEvent pr(QEvent::MouseButtonPress, p0, p0, Qt::LeftButton, Qt::LeftButton,
                   Qt::NoModifier);
    QMouseEvent mv(QEvent::MouseMove, p1, p1, Qt::LeftButton, Qt::LeftButton,
                   Qt::NoModifier);
    QMouseEvent rl(QEvent::MouseButtonRelease, p1, p1, Qt::LeftButton, Qt::LeftButton,
                   Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(editor, &pr));
    QVERIFY(QApplication::sendEvent(editor, &mv));
    QVERIFY(QApplication::sendEvent(editor, &rl));
    QVERIFY(editor->isFolded(0)); // drag did NOT open the fold
    QVERIFY(editor->hasSelection());
    QCOMPARE(editor->selectedText(),
             QStringLiteral("root\n  child1\n  child2\n  child3\n")); // hidden text included
    QCOMPARE(editor->position().line, 4); // released row = model line 4

    // setPosition INTO a hidden line reveals the fold instead of stranding.
    editor->setPosition({2, 2});
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->position().line, 2);
    QCOMPARE(editor->position().col, 2);

    // The reveal choke point is ONE guard (ensureCaretVisible) that every
    // caret route funnels through — but the map-routed public entries
    // (mouse, keyboard, drag) can never even NAME a hidden line, so
    // setPosition is the only public door that must reveal, and it does.
}

void TestCodeEditor::mouseClickFoldZoneToggles()
{
    editor->setPlainText(foldDoc());
    editor->grab();
    const int lh = editor->lineHeight();
    const int fz = editor->foldZoneWidth();
    QVERIFY(fz > 0);
    const int zoneX = editor->contentLeft() - fz / 2; // middle of the strip
    auto zoneY = [&](int slot) { return editor->padding() + slot * lh + lh / 2; };

    // A marker-row click folds — and NEVER moves the caret (VS Code).
    editor->setPosition({5, 2});
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(0)));
    QVERIFY(editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 3);
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 2);
    // The SAME point now sits on line 0 again (slot 0) and unfolds.
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(0)));
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 6);
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 2);

    // M22: a zone click on a NON-MARKER row INSIDE a fold resolves the
    // innermost fold covering it and toggles THAT fold — still never
    // moving the caret.
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(1)));
    QVERIFY(editor->isFolded(0)); // row 1 sits inside fold [0..3]
    QCOMPARE(editor->visibleLineTotal(), 3);
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 2);
    // Unfold back through the marker row, then verify the map: mid-fold
    // state slot 1 is model line 4 (row covered by NO fold).
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(0)));
    QVERIFY(!editor->isFolded(0));

    // A zone click on a row covered by no fold falls through to plain caret
    // placement (col clamps to 0 inside the gutter). Fold again and click
    // slot 1 = model line 4 for that check.
    QVERIFY(editor->foldLine(0));
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(1)));
    QVERIFY(editor->isFolded(0)); // caret click did NOT toggle anything
    QCOMPARE(editor->position().line, 4);
    QCOMPARE(editor->position().col, 0);
    QVERIFY(editor->unfoldLine(0));

    // Alt+Click keeps its multi-caret meaning in the zone: no fold happens.
    editor->setPosition({5, 2});
    QTest::mouseClick(editor, Qt::LeftButton, Qt::AltModifier, QPoint(zoneX, zoneY(0)));
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->additionalCaretCount(), 1);

    // Left gutter (the numbers area) keeps caret behavior, marker row or not.
    const int leftX = editor->padding() + 2;
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(leftX, zoneY(0)));
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->position().line, 0);

    // With the fold intact, clicking the row BELOW the collapsed run
    // addresses the map: slot 1 is model line 4 even mid-fold.
    QVERIFY(editor->foldLine(0));
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier,
                      QPoint(editor->contentLeft() + 2, zoneY(1)));
    QCOMPARE(editor->position().line, 4);
}

void TestCodeEditor::foldTriangleInkProbe()
{
    // No-vision shape probe: ▾ (open) tapers top-to-bottom, ▸ (closed)
    // tapers left-to-right, in both cases ONLY foldInk pixels (150,150,150,
    // R==G==B) exist inside the zone band — the numbers stay left of it.
    editor->setPlainText(foldDoc());
    editor->grab();
    editor->setPosition({5, 2}); // current-line band away from row 0
    const int lh = editor->lineHeight();
    const int fz = editor->foldZoneWidth();
    const int zx0 = editor->contentLeft() - fz;
    const int zx1 = editor->contentLeft();
    const int y0 = editor->padding();
    const QColor ink(150, 150, 150);

    auto rowCounts = [&](const QImage& im) {
        QVector<int> out;
        for (int y = y0; y < y0 + lh; ++y) {
            int c = 0;
            for (int x = zx0; x < zx1; ++x)
                if (im.pixelColor(x, y) == ink)
                    ++c;
            out << c;
        }
        return out;
    };
    auto colCounts = [&](const QImage& im) {
        QVector<int> out;
        for (int x = zx0; x < zx1; ++x) {
            int c = 0;
            for (int y = y0; y < y0 + lh; ++y)
                if (im.pixelColor(x, y) == ink)
                    ++c;
            out << c;
        }
        return out;
    };
    auto firstLast = [](const QVector<int>& prof, int& first, int& last) {
        first = -1;
        last = -1;
        for (int i = 0; i < prof.size(); ++i) {
            if (prof[i] == 0)
                continue;
            if (first < 0)
                first = i;
            last = i;
        }
    };

    // OPEN fold: ▾ down-triangle. Rows: wide base up top, point at bottom.
    QImage open = editor->grab().toImage();
    const QVector<int> rows = rowCounts(open);
    int f = -1, l = -1;
    firstLast(rows, f, l);
    QVERIFY2(f >= 0, "no fold-triangle ink in the zone on a foldable row");
    QVERIFY2(rows[f] >= 5, QStringLiteral("▾ base only %1 px wide").arg(rows[f]).toUtf8().constData());
    QVERIFY2(rows[l] <= rows[f] - 3, "▾ does not taper downward");

    // CLOSED fold: ▸ right-triangle. Columns: full-height edge on the left,
    // point on the right.
    QVERIFY(editor->foldLine(0));
    QImage closed = editor->grab().toImage();
    const QVector<int> cols = colCounts(closed);
    firstLast(cols, f, l);
    QVERIFY2(f >= 0, "no fold-triangle ink on a collapsed fold row");
    QVERIFY2(cols[f] >= 4, QStringLiteral("▸ back edge only %1 px tall").arg(cols[f]).toUtf8().constData());
    QVERIFY2(cols[l] <= cols[f] - 3, "▸ does not taper rightward");

    // Markers only exist on foldable rows: every OTHER slot's zone band is
    // ink-free (the numbers sit left of the zone; fold ink never bleeds).
    auto bandInkOutside = [&](const QImage& im, int skipSlot) {
        int stray = 0;
        for (int y = editor->padding() + (skipSlot + 1) * lh; y < editor->height(); ++y)
            for (int x = zx0; x < zx1; ++x)
                if (im.pixelColor(x, y) == ink)
                    ++stray;
        return stray;
    };
    QCOMPARE(bandInkOutside(open, 0), 0);
    QCOMPARE(bandInkOutside(closed, 0), 0);
}

void TestCodeEditor::rulerReflectsFoldRanges()
{
    // DoD: the ruler rides the SAME one map — its mapping contract is the
    // M7 formula over SLOT space + modelLineForVisibleIndex, never model
    // arithmetic, and it can never address a hidden line.
    QStringList doc;
    doc << QStringLiteral("root") << QStringLiteral("  a") << QStringLiteral("  b")
        << QStringLiteral("  c");
    for (int i = 0; i < 200; ++i)
        doc << QStringLiteral("tail%1").arg(i);
    editor->setPlainText(doc.join(QLatin1Char('\n')));
    editor->grab();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int h = editor->height();
    QCOMPARE(editor->lineCount(), 204);

    // Unfolded baseline mid-strip value (identity map, M7 contract):
    const int totalU = 2 * pad + 204 * lh;
    const int midU = editor->rulerLineAt(h / 2);
    QCOMPARE(midU, (int(qint64(h / 2) * totalU / h) - pad) / lh);

    QVERIFY(editor->foldLine(0)); // hides lines 1..3 of 204
    const int vt = editor->visibleLineTotal();
    QCOMPARE(vt, 201);
    const int totalF = 2 * pad + vt * lh; // the strip ratio re-derives on slots
    int prev = -1;
    for (int y = 0; y < h; ++y) {
        const int docPx = int(qint64(y) * totalF / h);
        const int got = editor->rulerLineAt(y);
        QCOMPARE(got, editor->modelLineForVisibleIndex((docPx - pad) / lh));
        QVERIFY2(got >= prev, qPrintable(QStringLiteral("mapping not monotonic at y=%1").arg(y)));
        prev = got;
        QVERIFY2(editor->visibleIndexOfModelLine(got) >= 0, // NEVER a hidden line
                 qPrintable(QStringLiteral("ruler y=%1 mapped to hidden line %2")
                                .arg(y).arg(got)));
    }
    QCOMPARE(editor->rulerLineAt(0), 0);
    QCOMPARE(editor->rulerLineAt(h - 1), 203); // last line still reachable
    QVERIFY(editor->rulerLineAt(h / 2) != midU); // strip geometry actually moved
    // Hidden lines cost NO strip rows anymore (the fold is visible IN the
    // strip: the run simply does not exist there):
    for (int y = 0; y < h; ++y) {
        const int got = editor->rulerLineAt(y);
        QVERIFY2(got != 1 && got != 2 && got != 3,
                 qPrintable(QStringLiteral("strip row %1 shows hidden line %2").arg(y).arg(got)));
    }

    // The viewport rect rides the same slot-space total (vpWant math with
    // visibleLineTotal()): deep wheel lands the rect at the strip bottom.
    QWheelEvent wheel(QPointF(300, 200), QPointF(300, 200), QPoint(0, 0),
                      QPoint(0, -120 * 1000), Qt::NoButton, Qt::NoModifier,
                      Qt::NoScrollPhase, false);
    QVERIFY(QApplication::sendEvent(editor, &wheel));
    const int v = editor->verticalScrollOffset();
    QCOMPARE(v, totalF - h);
    const int y1 = int(qint64(std::min(totalF, v + h)) * h / totalF);
    QCOMPARE(editor->overviewRulerViewportRect().bottom(), h - 1); // flush at strip end
    QVERIFY(y1 >= h);
    // Ruler click-to-scroll now addresses slots too: click strip bottom and
    // the top row is the LAST slot's line (clamped), never a hidden line.
    const int w = editor->width();
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier,
                      QPoint(w - CodeEditor::kOverviewRulerWidth / 2, 2));
    QVERIFY(editor->visibleIndexOfModelLine(editor->firstVisibleLine()) >= 0);
    QCOMPARE(editor->firstVisibleLine(), 0); // strip top = slot 0 = model line 0
}

void TestCodeEditor::foldEditBookkeepingAndReset()
{
    // Reaching a fold BODY row with the caret is impossible (the reveal rule
    // opens the fold under any programmatic move; mouse/keys ride the map),
    // so the bookkeeping paths an edit can actually trigger are: an edit
    // entirely ABOVE a fold (whole fold shifts), a join AT the header EOL
    // (the END shifts; the fold survives shorter) and deletes collapsing
    // end <= start (the fold dies). Each path gets its own paragraph.

    // --- edit entirely above the fold: the whole fold slides down --------
    editor->setPlainText(QStringLiteral("head\nroot\n  child1\n  child2\n  child3\nend"));
    editor->grab();
    QVERIFY(editor->foldLine(1)); // {1,4}: "root" heads the block, "end" ends it
    QCOMPARE(editor->visibleLineTotal(), 3); // slots: head, root, end

    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Return); // a NEW line above the fold start
    QCOMPARE(editor->lineCount(), 7);
    QVERIFY(!editor->isFolded(1));
    QVERIFY(editor->isFolded(2)); // {1,4} -> {2,5}: the whole fold shifted
    QCOMPARE(editor->visibleLineTotal(), 4); // one more visible row, same body
    QCOMPARE(editor->visibleIndexOfModelLine(0), 0); // "" (caret's new line)
    QCOMPARE(editor->visibleIndexOfModelLine(1), 1); // "head"
    QCOMPARE(editor->visibleIndexOfModelLine(2), 2); // "root" (fold header)
    QCOMPARE(editor->visibleIndexOfModelLine(3), -1); // hidden body 3..5
    QCOMPARE(editor->visibleIndexOfModelLine(5), -1);
    QCOMPARE(editor->visibleIndexOfModelLine(6), 3); // "end": last slot

    // Undo re-shifts the fold back (fold state itself is not an undoable
    // action — documented v1 stance — but edits keep it consistent).
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->lineCount(), 6);
    QVERIFY(editor->isFolded(1)); // {2,5} -> {1,4}
    QCOMPARE(editor->visibleLineTotal(), 3);
    QCOMPARE(editor->visibleIndexOfModelLine(2), -1);
    QCOMPARE(editor->visibleIndexOfModelLine(5), 2); // "end" back at slot 2

    // --- delete spanning the hidden rows: the fold dies -------------------
    // (header through the line after the body — the only keyboard-reachable
    // selection spanning hidden rows — collapses end below the start)
    editor->setPlainText(foldDoc());
    editor->grab();
    QVERIFY(editor->foldLine(0)); // {0,3}
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Down, Qt::ShiftModifier); // map step to (4,0)
    QVERIFY(editor->hasSelection());
    QTest::keyClick(editor, Qt::Key_Delete);
    QCOMPARE(editor->lineCount(), 2);
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 2);
    QCOMPARE(editor->toPlainText(), QStringLiteral("next\nlast"));

    // --- join AT the fold header's EOL: the END shifts, fold survives -----
    // Delete at (0,4) eats the newline between the VISIBLE header and the
    // hidden body: child1's text lands on the header row, and the fold's
    // anchor (its start line) never moved — only the end shifts by delta.
    editor->setPlainText(foldDoc());
    editor->grab();
    QVERIFY(editor->foldLine(0)); // {0,3}, hidden run 1..3
    editor->setPosition({0, 4}); // EOL of "root" (the header, visible)
    QTest::keyClick(editor, Qt::Key_Delete); // anchor 0, delta -1: {0,3} -> {0,2}
    QCOMPARE(editor->lineCount(), 5);
    QVERIFY(editor->isFolded(0)); // the fold SURVIVED the join
    QCOMPARE(editor->visibleLineTotal(), editor->lineCount() - 2); // 5 - 2 hidden
    QCOMPARE(editor->toPlainText(),
             QStringLiteral("root  child1\n  child2\n  child3\nnext\nlast"));

    // setPlainText resets ALL fold state (fresh doc, fresh view).
    editor->setPlainText(foldDoc());
    editor->grab();
    QVERIFY(editor->foldLine(0));
    editor->setPlainText(QStringLiteral("x"));
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 1);
    QCOMPARE(editor->lineCount(), 1);
}

void TestCodeEditor::pythonGrammarFoldsAndCollapseAll()
{
    editor->setPlainText(QStringLiteral(
        "def outer():\n"
        "    x = 1\n"
        "    def inner():\n"
        "        return x\n"
        "    return inner\n"
        "print(outer())\n"));
    editor->setLanguage(QStringLiteral("python"));
    editor->grab(); // paint warms the windowed fold cache (paint-only pass)

    // tree-sitter @fold captures, NOT the indent heuristic: the inner def
    // is foldable even though the indent rule would also agree, and the
    // OUTER capture's end is the node's last body line (line 4) — the
    // print statement at line 5 is outside the function_definition node.
    QVERIFY(editor->isFoldable(0));
    QVERIFY(editor->isFoldable(2));
    QVERIFY(!editor->isFoldable(1));
    QVERIFY(!editor->isFoldable(4));
    const auto ranges = editor->foldableRanges();
    QCOMPARE(ranges.size(), 2);
    QCOMPARE(ranges[0].startLine, 0);
    QCOMPARE(ranges[0].endLine, 4);
    QCOMPARE(ranges[1].startLine, 2);
    QCOMPARE(ranges[1].endLine, 3);

    // Same-start collision rule (widest capture wins = outermost fold).
    QVERIFY(editor->foldLine(0)); // hides 1..4
    QCOMPARE(editor->visibleLineTotal(), 3); // lines 0, 5, 6 (7 incl. EOL line)
    QCOMPARE(editor->visibleIndexOfModelLine(4), -1);
    QCOMPARE(editor->visibleIndexOfModelLine(5), 1);

    // collapseAll: outer folds first, the inner start is then HIDDEN, and
    // foldLine's hidden-start rule skips it — nesting without a fold tree.
    editor->expandAll();
    QCOMPARE(editor->visibleLineTotal(), 7);
    editor->collapseAll();
    QCOMPARE(editor->visibleLineTotal(), 3);
    QVERIFY(editor->isFolded(0));
    QVERIFY(!editor->isFolded(2)); // inner skipped: its start row is gone
    editor->expandAll();
    QCOMPARE(editor->visibleLineTotal(), 7);
    QCOMPARE(editor->lineCount(), 7);
}

// Owner-reported bug: folding a big python document collapsed ONLY the
// lines that fit in the viewport. Root cause: on such documents the
// adaptive engine switches to viewport-RANGE parsing (kParseBudgetMs), and
// the range-clamped tree ends every fold node at the window seam, so
// foldEndForLine resolved the giant def to ~20 body lines. foldsFull() is
// the documented exactness door and had to escalate the PARSE like
// spansFor() does — forcing the whole tree, not just the whole query.
void TestCodeEditor::foldEndEscapesViewportParseClamp()
{
    // Timing note (second timing-sensitive test, see also
    // textRangeWalkStaysPrunedWithManyPieces): the mode flip needs the
    // cold full parse to bust the engine's 8ms budget. This doc (~600KB,
    // 30k lines) parses in ~70-110ms locally — an ~9x margin over the
    // budget, and a machine faster than the flip can only leave the doc
    // in Full mode, where this test passes vacuously (it never flakes
    // red, at worst it weakens).
    QStringList lines;
    lines.reserve(30001);
    lines << QStringLiteral("def outer():");
    for (int i = 0; i < 30000; ++i)
        lines << QStringLiteral("    a%1 = %1").arg(i);
    editor->setPlainText(lines.join(QLatin1Char('\n'))); // no trailing NL
    editor->setLanguage(QStringLiteral("python"));
    editor->grab(); // paint 1: cold full parse busts the budget => the
                    // engine flips to Viewport parse for the NEXT reparse

    // Dirty the buffer so paint 2 actually runs the viewport reparse (the
    // edit rides inside the header line, the caret stays on row 0 and the
    // window never scrolls; insertTextAt itself never repaints).
    editor->insertTextAt({0, 4}, QStringLiteral("q")); // "def qouter():"
    editor->grab(); // paint 2: window-tree — fold ends now truncated at
                    // the parse window seam (~line 20, not ~line 30000)

    const int docLines = editor->lineCount(); // 30001
    QVERIFY2(docLines > 30000, "doc must stay far taller than the viewport");
    QVERIFY(editor->isFoldable(0)); // header inside the painted window

    // The user symptom: foldLine(0) must hide the WHOLE body. Pre-fix it
    // returned true but hid only the seam-clamped ~window of lines.
    QVERIFY(editor->foldLine(0));
    QVERIFY(editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 1); // ONLY the header row remains
    QVERIFY(editor->unfoldLine(0));
    QCOMPARE(editor->visibleLineTotal(), docLines);

    // The exact public door reports the exact end too (its cached end came
    // from the clamped paint pass; foldEndForLine re-resolves exactly).
    const auto ranges = editor->foldableRanges();
    QCOMPARE(ranges.size(), 1);
    QCOMPARE(ranges[0].startLine, 0);
    QCOMPARE(ranges[0].endLine, docLines - 1);
}

void TestCodeEditor::jsonFoldHidesClosingBrace()
{
    // Grammar ends make the closing brace part of the fold: json object
    // nodes END ON the `}` line, so (start, end] hides it — the standard
    // editor behavior the header doc promises.
    const QString doc = QStringLiteral("{\n  \"a\": [\n    1,\n    2\n  ]\n}");
    editor->setPlainText(doc);
    editor->setLanguage(QStringLiteral("json"));
    editor->grab();
    const auto ranges = editor->foldableRanges();
    QCOMPARE(ranges.size(), 2); // object {0,5} + array {1,4}
    QCOMPARE(ranges[0].startLine, 0);
    QCOMPARE(ranges[0].endLine, 5);
    QCOMPARE(ranges[1].startLine, 1);
    QCOMPARE(ranges[1].endLine, 4);

    QVERIFY(editor->foldLine(0));
    QCOMPARE(editor->visibleLineTotal(), 1); // ONLY line 0 remains
    QCOMPARE(editor->visibleIndexOfModelLine(5), -1); // the `}` is hidden too
    QCOMPARE(editor->firstVisibleLine(), 0);
    QVERIFY(editor->unfoldLine(0));
    QCOMPARE(editor->visibleLineTotal(), 6);
    QCOMPARE(editor->toPlainText(), doc); // DoD: model untouched by folding
}

void TestCodeEditor::foldZoneGutterConstant()
{
    editor->setPlainText(foldDoc());
    editor->grab();
    const double cw = editor->cellWidth();
    const int fz = std::max(10, qRound(2.2 * cw));
    QCOMPARE(editor->foldZoneWidth(), fz);

    // The zone width is a constant chrome budget: independent of document
    // size, line-number width and fold state (the pre-M13 gutter tests
    // already pin digit/crossover math — this pins the fold-zone term).
    QStringList many;
    for (int i = 0; i < 500; ++i)
        many << QStringLiteral("line %1").arg(i);
    editor->setPlainText(many.join(QLatin1Char('\n')));
    editor->grab();
    QCOMPARE(editor->foldZoneWidth(), fz);
    const int wide = editor->gutterWidth();
    QVERIFY(editor->foldLine(0) == false); // "line 0" is not foldable here
    QCOMPARE(editor->gutterWidth(), wide); // fold state never resizes the gutter

    // Gutter Off IS the fold-chrome switch: the zone disappears from the
    // layout, the API reports 0, and folding itself keeps working.
    editor->setPlainText(foldDoc());
    editor->grab();
    const int wOn = editor->gutterWidth();
    QVERIFY(wOn >= fz);
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::Off);
    QCOMPARE(editor->foldZoneWidth(), 0);
    QCOMPARE(editor->gutterWidth(), 0); // Off = no gutter chrome at all
    editor->grab();
    QVERIFY(editor->foldLine(0)); // folding works without the chrome
    QCOMPARE(editor->visibleLineTotal(), 3);
    editor->expandAll();
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::On);
    QCOMPARE(editor->gutterWidth(), wOn); // zone back, same constant
}

// Owner-reported M13 fallout: the indent fallback fired in GRAMMAR modes
// too (the always-union design), so js/json got python-style pseudo-blocks
// following leading whitespace. Fix: the indent scan is a fallback for
// grammar-LESS modes (or a language whose fold query failed to compose);
// in grammar modes nesting is only what the brackets/syntax say. Bracket
// structures that js/json users expect to fold (multiline calls, python
// literals) therefore had to JOIN the grammar node lists.
void TestCodeEditor::grammarFoldsFollowBracketsNotIndent()
{
    // --- js: a deeper-indented line is NOT a block -----------------------
    editor->setPlainText(QStringLiteral(
        "a();\n"
        "    b();\n"
        "c(\n"
        "  x\n"
        ");\n"));
    editor->setLanguage(QStringLiteral("javascript"));
    editor->grab();
    QVERIFY(!editor->isFoldable(0)); // "b();" deeper: python nests, js must not
    // The multiline CALL still folds — now via the grammar's `arguments`
    // node (bracket semantics, VS Code-style), not via the indent scan:
    const auto ranges = editor->foldableRanges();
    QCOMPARE(ranges.size(), 1);
    QCOMPARE(ranges[0].startLine, 2);
    QCOMPARE(ranges[0].endLine, 4);
    QVERIFY(editor->foldLine(2));
    QCOMPARE(editor->visibleLineTotal(), editor->lineCount() - 2);
    editor->expandAll();
    QCOMPARE(editor->visibleLineTotal(), editor->lineCount());

    // Grammar mode: foldLine on an indent-only artifact finds nothing.
    QVERIFY(!editor->foldLine(0));
    QVERIFY(!editor->isFolded(0));

    // --- json: jagged key indents never create depth --------------------
    editor->setPlainText(QStringLiteral("{\n\"a\": 1,\n    \"b\": 2\n}"));
    editor->setLanguage(QStringLiteral("json"));
    editor->grab();
    QVERIFY(!editor->isFoldable(1)); // the deeper key line: no pseudo-fold
    const auto jr = editor->foldableRanges();
    QCOMPARE(jr.size(), 1); // the grammar object {0,3} is the ONLY fold
    QCOMPARE(jr[0].startLine, 0);
    QCOMPARE(jr[0].endLine, 3);

    // --- python: brackets own the multiline spans, the indent scan is gone
    editor->setPlainText(QStringLiteral("d = {\n  1: 2\n}\nif d:\n    pass"));
    editor->setLanguage(QStringLiteral("python"));
    editor->grab();
    const auto pr = editor->foldableRanges();
    QCOMPARE(pr.size(), 2);
    QCOMPARE(pr[0].startLine, 0);
    QCOMPARE(pr[0].endLine, 2); // dictionary node
    QCOMPARE(pr[1].startLine, 3);
    QCOMPARE(pr[1].endLine, 4); // if_statement node

    // The indent fallback stays alive exactly where the PLAN E2 spec put
    // it: grammar-LESS modes (here: the same js text with no language).
    editor->setLanguage(QString());
    editor->grab();
    QVERIFY(editor->isFoldable(0)); // plain text: the indent scan returns
    QVERIFY(editor->foldLine(0));
    QVERIFY(editor->isFolded(0));
}

void TestCodeEditor::foldAutoExpandOnSourceDeath()
{
    // Owner-requested symmetry (2026-11-11): an edit that kills a fold's
    // SOURCE auto-expands a COLLAPSED fold, exactly like the same edit
    // simply drops the marker of an unfolded one (whose line then gets no
    // foldable row at all). The check rides the paint-time fold-cache
    // recompute (grammar validation cannot run per keystroke on big docs),
    // so each edit below needs one paint (grab) to take effect.

    // --- indent mode, source DEAD: re-typing the header line with an
    // indent kills the pair rule (next line no longer DEEPER than the
    // header), while the edit bookkeeping (delta 0, alive end) happily
    // keeps {0,3} — the old stale-marker branch kept ▸ + hidden rows
    // forever; now only the source check decides, and it opens the fold.
    editor->setPlainText(foldDoc());
    editor->grab();
    QVERIFY(editor->foldLine(0)); // {0,3}, hidden run 1..3
    QCOMPARE(editor->visibleLineTotal(), 3);
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier); // select "root"
    QTest::keyClicks(editor, QStringLiteral("  root")); // indented header
    QVERIFY(editor->isFolded(0)); // bookkeeping alone: still collapsed
    editor->grab(); // the paint path runs the fold-source re-check
    QVERIFY(!editor->isFolded(0)); // ...and auto-expands the dead fold
    QCOMPARE(editor->lineCount(), 6);
    QCOMPARE(editor->visibleLineTotal(), 6); // the body came back
    QVERIFY(!editor->isFoldable(0)); // marker gone, like the twin case
    QVERIFY(!editor->foldLine(0));
    QCOMPARE(editor->toPlainText(),
             QStringLiteral("  root\n  child1\n  child2\n  child3\nnext\nlast"));

    // --- indent mode, source ALIVE: a blank line under the header must
    // not fake a dead pair (the blank skip is part of the foldEndForLine
    // source rule this probe mirrors).
    editor->setPlainText(QStringLiteral("root\n\n  child\nnext"));
    editor->grab();
    QVERIFY(editor->foldLine(0)); // {0,2}: born through the blank skip
    QCOMPARE(editor->visibleLineTotal(), 2);
    editor->setPosition({0, 4}); // EOL of "root" (the visible header)
    QTest::keyClicks(editor, QStringLiteral("!"));
    editor->grab();
    QVERIFY(editor->isFolded(0)); // pair (0 -> first NON-BLANK line 2) alive
    QCOMPARE(editor->visibleLineTotal(), 2);
    QVERIFY(editor->unfoldLine(0));

    // --- grammar mode, source DEAD: the @fold capture IS the source.
    // Replacing the header text kills the function_definition node (the
    // orphaned indent block lands in ERROR nodes, which no fold capture
    // matches) while delta bookkeeping keeps {0,2} intact — the grammar
    // re-check opens it, and useIndent=false means no indent second
    // opinion rescues it (grammar modes fold on syntax, not whitespace).
    editor->setPlainText(QStringLiteral("def f():\n    x = 1\n    y = 2\nz = 3\n"));
    editor->setLanguage(QStringLiteral("python"));
    editor->grab();
    QVERIFY(editor->isFoldable(0));
    QVERIFY(editor->foldLine(0)); // function_definition {0,2}, hides 1..2
    QCOMPARE(editor->visibleLineTotal(), 3); // 5 model lines - 2 hidden
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier); // select header
    QTest::keyClicks(editor, QStringLiteral("z = 3"));
    QVERIFY(editor->isFolded(0)); // bookkeeping kept it...
    editor->grab(); // ...the capture re-check opens it
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->lineCount(), 5);
    QCOMPARE(editor->visibleLineTotal(), 5);
    QVERIFY(!editor->isFoldable(0)); // no grammar capture starts line 0 now

    // --- grammar mode, source ALIVE: a harmless header edit (whitespace
    // after '{') moves no structure: the object capture still starts on
    // line 0, the fold SURVIVES — auto-expand only fires on source death.
    editor->setPlainText(QStringLiteral("{\n  \"a\": 1\n}"));
    editor->setLanguage(QStringLiteral("json"));
    editor->grab();
    QVERIFY(editor->foldLine(0)); // object {0,2}
    QCOMPARE(editor->visibleLineTotal(), 1); // 3 model lines - 2 hidden
    editor->setPosition({0, 1}); // right after '{'
    QTest::keyClicks(editor, QStringLiteral("  "));
    editor->grab();
    QVERIFY(editor->isFolded(0)); // capture alive: the fold stays closed
    QCOMPARE(editor->visibleLineTotal(), 1);
    QVERIFY(editor->unfoldLine(0));
    QCOMPARE(editor->visibleLineTotal(), 3);
}

void TestCodeEditor::foldlessEditKeepsPaintSlotCache()
{
    // Owner-reported bug (right after v1.0): pressing Enter at the end of
    // a FOLDLESS document grew the buffer but painted nothing - no caret
    // on the new last line, and further typing there stayed invisible
    // until ANY fold toggle "magically" fixed the display. Cause: with
    // collapsed_ empty, shiftFoldStateForEdit took its fast path and
    // returned WITHOUT refreshing foldVisibleTotal_ - the one value the
    // paint/hit/scroll slot space walks - and rebuildHiddenRuns() (a fold
    // op) was its only writer. Every fold test kept a fold OPEN (which
    // routes edits through the full delta bookkeeping + rebuild), so the
    // foldless fast path never had a tripwire. Pixels here are numeric
    // scans of a caret-colored bar / non-Base ink on a band that is
    // otherwise guaranteed empty (wash OFF), the proven no-vision pattern.
    const QRgb ink = editor->palette().color(QPalette::Text).rgb();
    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    const int cw = editor->cellWidth();
    const int scanL = editor->contentLeft();
    auto bandCount = [&](const QImage& img, int y0, int y1, int xL, int xR,
                        bool exactInk) {
        // exact caret-colored pixels, or any non-Base ink: {count, leftX}
        const QRgb base = img.pixel(0, 0); // padding corner = Base fill
        int n = 0, left = -1;
        for (int x = xL; x < xR; ++x)
            for (int y = y0; y < y1; ++y) {
                const QRgb c = img.pixel(x, y);
                const bool hit = exactInk ? (c == ink) : (c != base);
                if (hit) {
                    ++n;
                    if (left < 0)
                        left = x;
                }
            }
        return std::make_pair(n, left);
    };
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off); // clean bands

    // --- numeric tripwire on the exact repro: vt must equal lineCount()
    // on a foldless doc through EVERY line-count change, both ways -------
    editor->setPlainText(QStringLiteral("alpha\nbeta"));
    QCOMPARE(editor->visibleLineTotal(), 2);
    editor->setPosition({1, 4}); // EOL of "beta" - the user's cursor spot
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->lineCount(), 3);
    QCOMPARE(editor->visibleLineTotal(), 3); // was stale (2) in the bug
    QCOMPARE(editor->visibleIndexOfModelLine(2), 2); // identity map holds
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier); // undo the Enter
    QCOMPARE(editor->lineCount(), 2);
    QCOMPARE(editor->visibleLineTotal(), 2); // decreases must re-track too

    // --- pixel proof #1: the caret paints on the new (empty) last line.
    // The edit resets caretOn_ + restarts the blink timer and grab() is
    // synchronous, so the bar is deterministic Text ink without any
    // blink-API surgery (there is none). In the bug vt=2 clamped the
    // paint loop and this band never got painted at all.
    editor->setPosition({1, 4});
    QTest::keyClick(editor, Qt::Key_Return);
    QImage img = editor->grab().toImage();
    QCOMPARE(bandCount(img, pad + 2 * lh, pad + 3 * lh, scanL, scanL + 2, true),
             std::make_pair(2 * lh, scanL)); // 2px bar at col 0, full band

    // --- pixel proof #2: further typing on that line becomes visible ---
    QTest::keyClicks(editor, QStringLiteral("xy"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("alpha\nbeta\nxy"));
    img = editor->grab().toImage();
    // the two glyphs; the caret (col 2) is parked past the scan window,
    // the trick coloredPaintKeepsGlyphGeometry uses against blink drift
    QVERIFY(bandCount(img, pad + 2 * lh, pad + 3 * lh, scanL, scanL + 2 * cw - 2,
                      false)
                .first > 10);

    // --- the vBar range rides vt too: on a tall foldless doc a deep
    // wheel clamps at the slot-space max; after Enter at EOL that max
    // grew by exactly one line (the bug left the bar one line short) ----
    QStringList lines;
    for (int i = 0; i < 100; ++i)
        lines << QStringLiteral("l%1").arg(i);
    editor->setPlainText(lines.join(QLatin1Char('\n')));
    editor->grab(); // paint pass runs the extent probe (the bar wakes up)
    const int maxAt100 = 2 * pad + 100 * lh - editor->height();
    QVERIFY(maxAt100 > 0); // tall enough that the clamp is a live bound
    QWheelEvent deepDown(QPointF(300, 200), QPointF(300, 200), QPoint(0, 0),
                         QPoint(0, -120 * 1000), Qt::NoButton, Qt::NoModifier,
                         Qt::NoScrollPhase, false);
    QVERIFY(QApplication::sendEvent(editor, &deepDown)); // deep wheel: clamps
    QCOMPARE(editor->verticalScrollOffset(), maxAt100); // start state exact

    editor->setPosition({99, 3}); // EOL of "l99"
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->lineCount(), 101); // THE repro on a scrollable doc
    QCOMPARE(editor->visibleLineTotal(), 101); // THE tripwire
    QVERIFY(QApplication::sendEvent(editor, &deepDown)); // clamp follows:
    QCOMPARE(editor->verticalScrollOffset(), 2 * pad + 101 * lh - editor->height());
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier); // undo the Enter
    QCOMPARE(editor->lineCount(), 100);
    QCOMPARE(editor->visibleLineTotal(), 100); // and the bar re-shrinks:
    QVERIFY(QApplication::sendEvent(editor, &deepDown));
    QCOMPARE(editor->verticalScrollOffset(), maxAt100);
}

// --- M8b car C (C1): the fold PROVIDER seam (server folds) -----------------
// The design knot (PLAN Car C record): ONE provider per editor — while a
// foldingRange feed is installed the grammar `@fold` captures AND the indent
// fallback are SILENT; the feed is verbatim authority (read-time doc clamps
// only, edits never shift it) and SOURCE SWITCHES unfold everything (folded
// state belongs to its source). In server mode foldableRanges() reports the
// whole normalized feed — the built-in oracle for every assertion below.

void TestCodeEditor::serverFoldRangesDriveTheFoldStore()
{
    // Indent-mode doc (the indent source would make ONLY {0,3} foldable),
    // fed a deliberately unsorted, partly invalid set: normalization (drop
    // end<=start, clamp to the doc, one entry per start — OUTERMOST wins),
    // then the whole M13 machinery over server ranges, through public doors.
    editor->setPlainText(foldDoc()); // 6 lines
    editor->setFoldRanges({{4, 2},        // end <= start: DROPPED
                           {0, 10},       // end clamps to the doc: {0,5}
                           {0, 2},        // same start: inner loses
                           {1, 3},
                           {4, 5}});
    const auto ranges = editor->foldableRanges();
    QCOMPARE(ranges.size(), 3);
    QVERIFY(ranges == (QVector<CodeEditor::FoldRange>{
        {0, 5}, {1, 3}, {4, 5}})); // sorted start asc, clamped, deduped
    QVERIFY(editor->isFoldable(4)); // a line the indent source NEVER made
    QVERIFY(editor->isFoldable(1)); // foldable — the feed says so
    QVERIFY(editor->foldLine(4));   // {4,5} hides line 5 ("last")
    QCOMPARE(editor->visibleLineTotal(), 5);
    QCOMPARE(editor->visibleIndexOfModelLine(5), -1);
    QVERIFY(editor->unfoldLine(4));
    QCOMPARE(editor->visibleLineTotal(), 6);
    // nesting rides the same rules as grammar folds: foldLine on a hidden
    // start refuses (public contract)
    QVERIFY(editor->foldLine(0));   // {0,5} hides 1..5
    QCOMPARE(editor->visibleLineTotal(), 1);
    QVERIFY(!editor->foldLine(1));  // hidden start: unfold the outer first
    QVERIFY(editor->isFolded(0));
    editor->expandAll();
    QCOMPARE(editor->visibleLineTotal(), 6);
    // collapseAll over the FEED (outer-first: inner starts hide themselves
    // out of the run, exactly like the grammar pass)
    editor->collapseAll();
    QCOMPARE(editor->visibleLineTotal(), 1);
    QVERIFY(editor->isFolded(0));
    QVERIFY(!editor->isFolded(1));
    editor->expandAll();
    QCOMPARE(editor->visibleLineTotal(), 6);
    // an EMPTY feed is the authority "nothing is foldable" — STILL server
    // mode: the indent {0,3} stays mute, only clearFoldRanges frees it
    editor->setFoldRanges({});
    QCOMPARE(editor->foldableRanges().size(), 0);
    QVERIFY(!editor->isFoldable(0));
    QVERIFY(!editor->foldLine(0));
}

void TestCodeEditor::serverFoldRangesSilenceGrammarFolds()
{
    // The far-side pin of the one-provider knot: a js doc whose GRAMMAR fold
    // is {2,4} (the multiline call) stops folding its own braces the moment
    // a feed lands — and clearFoldRanges() restores grammar folds
    // byte-for-byte, triangle for triangle.
    editor->setPlainText(QStringLiteral(
        "a();\n    b();\nc(\n  x\n);\n"));
    editor->setLanguage(QStringLiteral("javascript"));
    editor->grab(); // paint-warm the grammar fold cache
    QVERIFY(editor->isFoldable(2)); // grammar fold before the override
    const auto grammarRanges = editor->foldableRanges();
    QCOMPARE(grammarRanges.size(), 1);
    QCOMPARE(grammarRanges[0].startLine, 2);

    editor->setFoldRanges({{0, 1}}); // a feed sharing NOTHING with it
    QVERIFY(!editor->isFoldable(2)); // grammar source mute while installed
    QVERIFY(!editor->foldLine(2));   // the grammar brace is NOT the user's
                                     // fold anymore (the knot, enforced)
    QVERIFY(editor->isFoldable(0));
    QVERIFY(editor->foldLine(0));    // hides line 1 ("    b();")
    QCOMPARE(editor->visibleLineTotal(), editor->lineCount() - 1);
    QVERIFY(editor->unfoldLine(0));

    editor->clearFoldRanges();       // grammar serves again...
    editor->grab();
    QVERIFY(editor->foldableRanges() == grammarRanges); // ...byte-for-byte
    QVERIFY(editor->isFoldable(2));
    QVERIFY(editor->foldLine(2));
    QCOMPARE(editor->visibleLineTotal(), editor->lineCount() - 2);
    editor->expandAll();
    editor->clearFoldRanges();       // clear on a NEVER-installed override
    QCOMPARE(editor->foldableRanges().size(), 1); // is a byte-for-byte no-op
}

void TestCodeEditor::providerSwitchResetsCollapsedFolds()
{
    // (a) A GRAMMAR fold collapsed at feed time comes back UNFOLDED — the
    // collapsed entry belongs to its source and must not survive into the
    // server set as an alien hidden run. Same-shape feed does not exempt
    // the reset: the SWITCH is the event, not the content.
    editor->setPlainText(foldDoc());
    editor->grab();
    QVERIFY(editor->foldLine(0));            // indent fold {0,3}, vt 6->3
    QCOMPARE(editor->visibleLineTotal(), 3);
    editor->setFoldRanges({{0, 3}});
    QVERIFY(!editor->isFolded(0));           // reset, no paint needed
    QCOMPARE(editor->visibleLineTotal(), 6);
    // (b) the mirror: a SERVER fold collapsed at clear time unfolds too
    QVERIFY(editor->foldLine(0));            // same span, server source now
    QVERIFY(editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 3);
    editor->clearFoldRanges();
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 6);
    editor->grab();
    QVERIFY(editor->isFoldable(0));          // grammar/indent serving again
    QVERIFY(editor->foldLine(0));            // ...and folding exactly as before
    QCOMPARE(editor->visibleLineTotal(), 3);
    editor->expandAll();

    // (c) A RE-FEED while active KEEPS collapsed state — the debounced
    // refresh must not fight the user's folds...
    editor->setFoldRanges({{0, 2}, {3, 4}});
    QVERIFY(editor->foldLine(0));            // hides 1..2
    QVERIFY(editor->foldLine(3));            // hides 4
    QCOMPARE(editor->visibleLineTotal(), 3);
    editor->setFoldRanges({{0, 2}, {3, 4}}); // same set re-fed: state KEPT
    QVERIFY(editor->isFolded(0));
    QVERIFY(editor->isFolded(3));
    QCOMPARE(editor->visibleLineTotal(), 3);
    // ...and a start the NEW feed drops auto-expands on the next paint
    // (the third removal route, next to the user's unfold and the sweep)
    editor->setFoldRanges({{3, 4}});
    editor->grab();
    QVERIFY(!editor->isFolded(0));           // dropped start: unfolded
    QVERIFY(editor->isFolded(3));            // kept start: the user's fold
    QCOMPARE(editor->visibleLineTotal(), 5);
}

void TestCodeEditor::serverFoldRangesStayVerbatimAcrossEdits()
{
    // The two halves of the VERBATIM stance in one test: the FEED never
    // shifts (the provider re-feeds; read-time doc clamps are all the view
    // applies), while a COLLAPSED fold born from the feed still rides the
    // M13 edit sweep (shift/die) like any other collapsed entry. The edits
    // here keep the caret on VISIBLE lines on purpose: a caret that ends up
    // hidden is unfolded by the reveal choke-point (ensureCaretVisible) —
    // the caret rule working correctly, not a fold-store failure.
    editor->setPlainText(foldDoc());         // 6 lines
    editor->setFoldRanges({{2, 4}});
    QVERIFY(editor->isFoldable(2));
    QVERIFY(editor->foldLine(2));            // hides 3..4, vt 6->4
    QVERIFY(editor->isFolded(2));
    QCOMPARE(editor->visibleLineTotal(), 4);
    editor->setPosition({0, 0});
    QTest::keyClicks(editor, QStringLiteral("x")); // +1 line ABOVE the fold
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->lineCount(), 7);
    // the sweep half: the collapsed entry shifted with its lines...
    QVERIFY(!editor->isFolded(2));
    QVERIFY(editor->isFolded(3));
    QCOMPARE(editor->visibleLineTotal(), 5); // 7 lines, run 4..5 hidden
    // ...while the FEED stayed doc-shape-blind, verbatim:
    QVERIFY(editor->foldableRanges() == (QVector<CodeEditor::FoldRange>{{2, 4}}));
    QVERIFY(editor->isFoldable(2));          // the feed, not the current shape
    QVERIFY(editor->unfoldLine(3));
    QCOMPARE(editor->visibleLineTotal(), 7);
    // read-time CLAMP: shrink the doc under the feed's end and past its
    // start — the stored feed is untouched, only the READS change (the next
    // hub re-feed is what actually fixes the truth).
    QTest::keyClick(editor, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(editor, Qt::Key_Backspace);
    QTest::keyClicks(editor, QStringLiteral("a")); // 3 lines
    QTest::keyClick(editor, Qt::Key_Return);
    QTest::keyClicks(editor, QStringLiteral("b"));
    QTest::keyClick(editor, Qt::Key_Return);
    QTest::keyClicks(editor, QStringLiteral("cd"));
    QCOMPARE(editor->foldableRanges().size(), 0); // end clamps to 2: a fold
    QVERIFY(!editor->isFoldable(2));              // hiding nothing is dead
    QTest::keyClick(editor, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(editor, Qt::Key_Backspace);
    QTest::keyClicks(editor, QStringLiteral("x")); // 2 lines
    QTest::keyClick(editor, Qt::Key_Return);
    QTest::keyClicks(editor, QStringLiteral("y"));
    QCOMPARE(editor->foldableRanges().size(), 0); // the start slid off the doc
    QVERIFY(!editor->isFoldable(2));
    QVERIFY(!editor->isFoldable(9));         // past-the-end reads: no crash
    // and the MODE survived every clamp: a RE-FEED while active installs
    // without any source-switch dance (the far side of "still server mode")
    editor->setFoldRanges({{0, 1}});
    QVERIFY(editor->foldLine(0));            // "x" hides "y"
    QCOMPARE(editor->visibleLineTotal(), 1);
}

void TestCodeEditor::documentReplaceClearsFoldOverride()
{
    // Ranges speak line numbers: stale by definition after a
    // setPlainText-class replace — the override goes exactly where M13
    // clears fold state, and the own source starts serving immediately
    // (the hub re-feeds after the next foldingRange answer).
    editor->setPlainText(foldDoc());
    editor->setFoldRanges({{1, 4}});
    QVERIFY(editor->isFoldable(1));
    QVERIFY(!editor->isFoldable(0)); // indent source mute BEFORE the replace
    editor->setPlainText(foldDoc());
    editor->grab();
    const auto ranges = editor->foldableRanges();
    QCOMPARE(ranges.size(), 1);      // the INDENT {0,3} serves again
    QVERIFY(ranges == (QVector<CodeEditor::FoldRange>{{0, 3}}));
    QVERIFY(editor->isFoldable(0));
    QVERIFY(!editor->isFoldable(1)); // the stale feed is GONE, not shifted
    QVERIFY(editor->foldLine(0));
    QCOMPARE(editor->visibleLineTotal(), 3);
}

// --- M22 fold-gutter hover (region paint + innermost click) ----------------

// A button-less move IS the hover channel (mouse tracking delivers exactly
// these; sendEvent reaches mouseMoveEvent regardless of tracking — the
// widget's own NoButton branch is the real gate). sendEvent's return is
// deliberately NOT asserted: the hover branch event->ignore()s, and
// "ignored" is the truthful state of a move the window system would never
// have delivered without tracking. Never wrapped in Q_ASSERT either (the
// manual-drag lesson: release builds strip the macro, events included).
static void sendHoverMove(CodeEditor* ed, const QPoint& p)
{
    const QPointF pt(p);
    QMouseEvent mv(QEvent::MouseMove, pt, pt, Qt::NoButton, Qt::NoButton,
                   Qt::NoModifier);
    QApplication::sendEvent(ed, &mv);
}

// The shared blend math for the M22 fill predicate: src-over alpha blend of
// the (150,150,150,46) foldRegionTint over the frame's actual Base (the
// offscreen palette is DARK #323232, so the exact blend value is derived
// from the palette, never hardcoded).
static QColor foldBandColor(const QColor& base)
{
    const QColor over(150, 150, 150);
    const qreal f = 46 / 255.0;
    return QColor(qRound(base.red() + f * (over.red() - base.red())),
                  qRound(base.green() + f * (over.green() - base.green())),
                  qRound(base.blue() + f * (over.blue() - base.blue())));
}

void TestCodeEditor::foldHoverRegionPaintsAndClears()
{
    // Pixel/state proof (no vision): hovering the fold strip paints the
    // foldRegionTint band over the strip cells of the INNERMOST fold
    // covering the hovered model row, and every invalidator (an uncovered
    // row, Leave, an edit, the fold doors, any press) wipes it.
    // Probe column xL-fz+2 is CLEAN (measured offscreen metrics: cellW 8.4,
    // lh 19, pad 4, contentLeft 46, fz 18): the ▾/▸ triangle spans
    // [xL-12.2, xL-5.8], the digits end at or left of xL-pad-fz, the
    // divider hairline sits at xL-1 — only the fill can light xL-16=30,
    // and fillRect is an exact integer rect, so a covered slot row reads
    // EXACTLY lh band pixels in that column, an uncovered row zero.
    editor->setPlainText(foldDoc()); // the single fold is [0..3]
    editor->grab();
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off); // clean frame
    const int lh = editor->lineHeight();
    const int fz = editor->foldZoneWidth();
    int xL = editor->contentLeft(); // re-derived in the scroll leg: the gutter
    int zx = xL - fz + 2;          // widens with the digit count (lambdas
                                   // capture these BY REFERENCE)
    const QColor band = foldBandColor(editor->palette().color(QPalette::Base));
    const auto bandLike = [&](const QColor& c) {
        return qAbs(c.red() - band.red()) <= 4 && qAbs(c.green() - band.green()) <= 4
            && qAbs(c.blue() - band.blue()) <= 4;
    };
    auto zoneY = [&](int slot) { return editor->padding() + slot * lh + lh / 2; };
    auto litAtSlot = [&](const QImage& im, int slot) {
        int lit = 0;
        const int yTop = editor->padding() + slot * lh - editor->verticalScrollOffset();
        for (int y = yTop; y < yTop + lh; ++y)
            if (bandLike(im.pixelColor(zx, y)))
                ++lit;
        return lit;
    };
    auto hoverTo = [&](int slot) { sendHoverMove(editor, QPoint(zx, zoneY(slot))); };

    QCOMPARE(litAtSlot(editor->grab().toImage(), 0), 0); // baseline: no region

    hoverTo(1); // "child1": covered ONLY by the outer [0..3]
    QImage lit = editor->grab().toImage();
    for (int slot = 0; slot <= 3; ++slot)
        QCOMPARE(litAtSlot(lit, slot), lh); // full-height fill (exact rect)
    QCOMPARE(litAtSlot(lit, 4), 0);
    QCOMPARE(litAtSlot(lit, 5), 0);

    // Hover on a row NO fold covers clears the region (and repaints):
    hoverTo(5);
    lit = editor->grab().toImage();
    for (int slot = 0; slot <= 5; ++slot)
        QCOMPARE(litAtSlot(lit, slot), 0);

    // Leaving the strip (out of the gutter, into the text) clears too —
    // the row lookup only runs inside the strip's x-frame:
    sendHoverMove(editor, QPoint(xL + 5, zoneY(1)));
    lit = editor->grab().toImage();
    QCOMPARE(litAtSlot(lit, 0), 0);

    // LeaveEvent clears:
    hoverTo(2);
    QCOMPARE(litAtSlot(editor->grab().toImage(), 2), lh);
    QEvent leave(QEvent::Leave);
    QApplication::sendEvent(editor, &leave);
    QCOMPARE(litAtSlot(editor->grab().toImage(), 2), 0);

    // Any edit clears (the buffer edit observer is the universal choke —
    // setPlainText funnels every mutation through it):
    hoverTo(2);
    QCOMPARE(litAtSlot(editor->grab().toImage(), 1), lh);
    editor->setPlainText(foldDoc()); // same content, fresh edits either way
    QCOMPARE(litAtSlot(editor->grab().toImage(), 1), 0);

    // The fold doors clear: fold, then re-hover on what is now the
    // collapsed header row — the region SHRINKS to the start row, because
    // the fold's interior rows are hidden (visibleIndex -1) and the paint
    // maps the model anchor through the slot map.
    hoverTo(2);
    QVERIFY(editor->foldLine(0));
    QCOMPARE(litAtSlot(editor->grab().toImage(), 0), 0); // door cleared it
    QCOMPARE(editor->visibleLineTotal(), 3);             // slots: rows 0,4,5
    hoverTo(0);
    lit = editor->grab().toImage();
    QCOMPARE(litAtSlot(lit, 0), lh); // the shrunken collapsed region: one row
    QCOMPARE(litAtSlot(lit, 1), 0);

    // Any press clears (the dragLeave lesson — the clear never RELIES on a
    // later leave/move arriving). A TEXT press first: no toggle, caret only:
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(xL + 5, zoneY(2)));
    QVERIFY(editor->isFolded(0));
    QCOMPARE(litAtSlot(editor->grab().toImage(), 0), 0);

    // A strip press on the header row toggles the fold back open and the
    // hover state stays cleared (the press resolved, never cached):
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zx, zoneY(0)));
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 6);
    lit = editor->grab().toImage();
    for (int slot = 0; slot <= 5; ++slot)
        QCOMPARE(litAtSlot(lit, slot), 0);

    // Scroll anchor (the M16 drop-caret pattern in pixels): a wheel scroll
    // is NOT an invalidator — the model-row anchor keeps the region glued to
    // the fold through scrolling. Long document with the deep fold [3..8]
    // (wheelEvent fact: one notch = 3 lines = 3*lh px): the post-scroll lit
    // set is STILL slots 3..8 — a screen-anchored region would sit on the
    // unscrolled pixel band instead, leaving slot 3 (band top now at row 4)
    // dark and bleeding into slot 9 (starts exactly where the fill ends).
    QStringList rows;
    rows << QStringLiteral("a") << QStringLiteral("b") << QStringLiteral("c")
         << QStringLiteral("  d") << QStringLiteral("    e1")
         << QStringLiteral("    e2") << QStringLiteral("    e3")
         << QStringLiteral("    e4") << QStringLiteral("    e5")
         << QStringLiteral("  f");
    for (int i = 0; i < 20; ++i)
        rows << QStringLiteral("p%1").arg(i);
    editor->setPlainText(rows.join(QLatin1Char('\n')));
    editor->grab();
    xL = editor->contentLeft(); // "p19" widens the number column: 46 -> 55
    zx = xL - fz + 2;           // (reference-captured lambdas follow)
    hoverTo(5); // row 5 (indent 4, mid-fold): resolves [3..8]
    lit = editor->grab().toImage();
    for (int slot = 3; slot <= 8; ++slot)
        QCOMPARE(litAtSlot(lit, slot), lh);
    QCOMPARE(litAtSlot(lit, 9), 0);
    QWheelEvent down(QPointF(300, 200), QPointF(300, 200), QPoint(0, 0),
                     QPoint(0, -120), Qt::NoButton, Qt::NoModifier,
                     Qt::NoScrollPhase, false);
    QVERIFY(QApplication::sendEvent(editor, &down)); // one notch = 3 lines
    QCOMPARE(editor->verticalScrollOffset(), 3 * lh);
    lit = editor->grab().toImage();
    for (int slot = 3; slot <= 8; ++slot) // the band TRAVELLED with the fold
        QCOMPARE(litAtSlot(lit, slot), lh);
    QCOMPARE(litAtSlot(lit, 2), 0); // clipped head row: dark
    QCOMPARE(litAtSlot(lit, 9), 0);  // and not one row past the fold's end
}

void TestCodeEditor::foldHoverTrackingGatedByFoldStrip()
{
    // The mouse-tracking gate IS the fold-strip gate: tracking is on exactly
    // while the strip chrome exists (the gutter Off switch kills folding,
    // and hover with it — PLAN M22).
    editor->setPlainText(foldDoc());
    editor->grab();
    QVERIFY(editor->hasMouseTracking()); // the ctor gate: mode On ⇒ tracking
    QVERIFY(editor->foldZoneWidth() > 0);

    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::Off);
    QVERIFY(!editor->hasMouseTracking()); // Off kills tracking…
    QCOMPARE(editor->foldZoneWidth(), 0);  // …and the strip in one gate
    // Belt-and-braces: even a FORCED button-less move (sendEvent bypasses the
    // window-level tracking gate) stays inert while the strip is gone — the
    // fz==0 gate resolves no row, so no state changes and NO repaint fires:
    const QImage before = editor->grab().toImage();
    sendHoverMove(editor, QPoint(30, 40));
    const QImage after = editor->grab().toImage();
    int diff = 0;
    for (int y = 0; y < before.height(); ++y)
        for (int x = 0; x < before.width(); ++x)
            if (before.pixelColor(x, y) != after.pixelColor(x, y))
                ++diff;
    QCOMPARE(diff, 0);

    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::On);
    QVERIFY(editor->hasMouseTracking()); // back on with the chrome
}

void TestCodeEditor::foldClickResolvesInnermostFold()
{
    // M22 click rule (indent source): a strip click resolves the INNERMOST
    // fold CONTAINING the row and toggles THAT fold — still never moving the
    // caret; a row that itself starts a fold resolves to its own fold; rows
    // covered by NO fold keep the old caret fall-through.
    // Document grid (outer [0..4], inner [1..3]):
    //   0 head / 1 "  a" / 2 "    d1" / 3 "    d2" / 4 "  b" / 5 tail
    editor->setPlainText(
        QStringLiteral("head\n  a\n    d1\n    d2\n  b\ntail"));
    editor->grab();
    const auto ranges = editor->foldableRanges(); // map tripwire first
    QCOMPARE(ranges.size(), 2);
    QCOMPARE(ranges[0].startLine, 0);
    QCOMPARE(ranges[0].endLine, 4); // the scan stops at "tail"
    QCOMPARE(ranges[1].startLine, 1);
    QCOMPARE(ranges[1].endLine, 3);

    const int lh = editor->lineHeight();
    const int fz = editor->foldZoneWidth();
    const int zoneX = editor->contentLeft() - fz / 2; // strip center
    auto zoneY = [&](int slot) { return editor->padding() + slot * lh + lh / 2; };
    editor->setPosition({5, 1}); // a caret the toggle clicks must never touch

    // (a) mid-fold click folds the INNER covering fold, caret frozen:
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(2)));
    QVERIFY(editor->isFolded(1)); // [1..3], NOT the outer [0..4]
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 4); // d1, d2 hidden
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 1);

    // (b) the collapsed header (slot 1 = model row 1) unfolds again:
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(1)));
    QVERIFY(!editor->isFolded(1));
    QCOMPARE(editor->visibleLineTotal(), 6);

    // (c) the same row now: it STARTS a fold — self wins over the enclosing
    // outer fold (the innermost rule on a start row):
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(1)));
    QVERIFY(editor->isFolded(1));
    QVERIFY(!editor->isFolded(0));

    // (d) subsumption through the public door (the click path rides the same
    // foldLine semantics): folding the outer drops the inner state —
    // "unfolding [1..3]" while the outer is closed is a hidden-row state the
    // mouse can never reach (foldLine's hidden-start contract).
    QVERIFY(editor->foldLine(0)); // folds [0..4] over the still-open inner
    QVERIFY(editor->isFolded(0));
    QVERIFY(!editor->isFolded(1)); // subsumed: the run would otherwise nest
    QCOMPARE(editor->visibleLineTotal(), 2); // head, tail
    QVERIFY(editor->unfoldLine(0));
    QCOMPARE(editor->visibleLineTotal(), 6);

    // (e) caret fall-through: "tail" is a row covered by NO fold (the outer
    // [0..4] stops at row 4) — the click places the caret (col clamps to 0
    // inside the gutter) instead of toggling:
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(5)));
    QVERIFY(!editor->isFolded(5));
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 0); // moved: the fall-through is live
    QCOMPARE(editor->toPlainText(),
             QStringLiteral("head\n  a\n    d1\n    d2\n  b\ntail"));
}

void TestCodeEditor::foldHoverGrammarInnermostClick()
{
    // Same innermost rule on the GRAMMAR source (python fold captures), and
    // the reverse-walk resolver: foldsFull is (start asc, end desc), the
    // tightest end of each start-group is what foldEndForLine would fold —
    // groups whose tightest end stops short of the row are unreachable and
    // the walk continues upward. Fixture = pythonGrammarFoldsAndCollapseAll:
    // captures (0,4) outer, (2,3) inner.
    editor->setPlainText(QStringLiteral(
        "def outer():\n"
        "    x = 1\n"
        "    def inner():\n"
        "        return x\n"
        "    return inner\n"
        "print(outer())\n"));
    editor->setLanguage(QStringLiteral("python"));
    editor->grab();
    const auto ranges = editor->foldableRanges();
    QCOMPARE(ranges.size(), 2);
    QCOMPARE(ranges[0].startLine, 0);
    QCOMPARE(ranges[0].endLine, 4);
    QCOMPARE(ranges[1].startLine, 2);
    QCOMPARE(ranges[1].endLine, 3);

    const int lh = editor->lineHeight();
    const int fz = editor->foldZoneWidth();
    const int xL = editor->contentLeft();
    const int zx = xL - fz + 2; // clean probe column (test 1's comment)
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off);
    const QColor band = foldBandColor(editor->palette().color(QPalette::Base));
    const auto bandLike = [&](const QColor& c) {
        return qAbs(c.red() - band.red()) <= 4 && qAbs(c.green() - band.green()) <= 4
            && qAbs(c.blue() - band.blue()) <= 4;
    };
    auto zoneY = [&](int slot) { return editor->padding() + slot * lh + lh / 2; };
    auto litAtSlot = [&](const QImage& im, int slot) {
        int lit = 0;
        const int yTop = editor->padding() + slot * lh - editor->verticalScrollOffset();
        for (int y = yTop; y < yTop + lh; ++y)
            if (bandLike(im.pixelColor(zx, y)))
                ++lit;
        return lit;
    };

    // Hover row 3 ("return x"): inside BOTH captures — the INNER one wins,
    // so the fill band is rows 2..3 only (rows 0,1,4 stay dark: this single
    // pixel fact proves innermost-over-outer on the grammar resolver).
    {
        const QPointF p(zx, zoneY(3));
        QMouseEvent mv(QEvent::MouseMove, p, p, Qt::NoButton, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(editor, &mv);
    }
    QImage lit = editor->grab().toImage();
    QCOMPARE(litAtSlot(lit, 0), 0);
    QCOMPARE(litAtSlot(lit, 1), 0);
    QCOMPARE(litAtSlot(lit, 2), lh);
    QCOMPARE(litAtSlot(lit, 3), lh);
    QCOMPARE(litAtSlot(lit, 4), 0);

    // Click row 3 (mid-inner-fold, no marker): toggles the INNER fold only.
    const int zoneX = xL - fz / 2;
    editor->setPosition({5, 3}); // caret frozen by every strip toggle
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(3)));
    QVERIFY(editor->isFolded(2));
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->visibleLineTotal(), 6); // line 3 hidden from 7
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 3);

    // Now row 4 ("return inner", slot 3) is covered by the OUTER capture
    // alone: its start-group tightest end is 4 >= 4 while the inner group's
    // tightest end (3) stops short — the walk must skip it and resolve
    // [0..4]. Clicking there folds the outer, subsuming the inner state.
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(3)));
    QVERIFY(editor->isFolded(0)); // (the click resolved the outer)
    QVERIFY(!editor->isFolded(2)); // subsumed while [2..3] was collapsed
    QCOMPARE(editor->visibleLineTotal(), 3); // lines 0, 5, 6

    // Slot 1 = model line 5 ("print(outer())"): no capture reaches it
    // (outer ends at 4) — caret fall-through on the grammar path too (slot
    // 2 would be the model's empty trailing line 6, also uncovered):
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(1)));
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 0);
    QVERIFY(!editor->isFolded(5));
}

// --- M23 language-scoped properties (first: tabStopWidth override) ---------
// DoD: tab-insert count + tab render advance + guide stops all flip with an
// override (state/numeric), clear falls back to the template, the settings
// object (and applyEditorSettings) stay TEMPLATE-based — the language layer
// rides ABOVE the global settings, never inside them.

void TestCodeEditor::languagePropertiesTriStateAndSharedRegistry()
{
    // The built-in registry starts EMPTY (DoD): every id is un-set, so the
    // effective stop equals the template (4) everywhere.
    qmn::view::LanguageProperties* py = editor->languageProperties(QStringLiteral("python"));
    QVERIFY(!py->hasTabStopWidth());
    QCOMPARE(py->tabStopWidth(), -1); // the un-set sentinel
    QCOMPARE(editor->tabStopWidth(), 4);

    // One shared object per NORMALIZED id (the HighlightEngine::setLanguage
    // rule: trimmed + lowercased), editor-owned child; distinct ids stay
    // distinct. availableLanguages() enumerates the GRAMMAR table only —
    // the property registry never touches it.
    QVERIFY(editor->languageProperties(QStringLiteral(" Python ")) == py);
    QVERIFY(editor->languageProperties(QStringLiteral("json")) != py);
    QVERIFY(py->parent() == editor);
    py->setTabStopWidth(8);
    QCOMPARE(CodeEditor::availableLanguages(),
             (QStringList{QStringLiteral("python"), QStringLiteral("json"),
                          QStringLiteral("javascript"), QStringLiteral("c"),
                          QStringLiteral("cpp")}));

    // Tri-state + signal contract: set carries the clamped NEW value, a
    // clear carries -1; same-value sets and double clears stay silent.
    QSignalSpy spy(py, &qmn::view::LanguageProperties::tabStopWidthChanged);
    QCOMPARE(spy.count(), 0);
    py->setTabStopWidth(8); // same value: silent
    QCOMPARE(spy.count(), 0);
    py->setTabStopWidth(0); // >=1 clamp, like the editor knob
    QCOMPARE(py->tabStopWidth(), 1);
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toInt(), 1);
    py->clearTabStopWidth();
    QVERIFY(!py->hasTabStopWidth());
    QCOMPARE(py->tabStopWidth(), -1);
    QCOMPARE(spy.count(), 2);
    QCOMPARE(spy.at(1).at(0).toInt(), -1);
    py->clearTabStopWidth(); // clearing an un-set state: silent
    QCOMPARE(spy.count(), 2);
}

void TestCodeEditor::languageTabStopOverrideFansOut()
{
    // Every tab-width consumer reads the EFFECTIVE stop live (geo-cache
    // wipe on change is what makes the RENDER consumer numeric-provable).
    editor->setLanguage(QStringLiteral("python"));
    qmn::view::LanguageProperties* py = editor->languageProperties(QStringLiteral("python"));
    py->setTabStopWidth(2);
    QCOMPARE(editor->tabStopWidth(), 2);

    // Consumer 1: soft-tab INSERT count (M14).
    editor->setPlainText(QStringLiteral("x"));
    QTest::keyClick(editor, Qt::Key_Tab); // col 0 -> stop at 2
    QCOMPARE(editor->toPlainText(), QStringLiteral("  x"));

    // Consumer 2: literal-tab RENDER advance — xForCol rides the line
    // layout, so the value proves the geo cache was wiped. "\tx": the tab
    // advances exactly `stop` cells.
    editor->setPlainText(QStringLiteral("\tx"));
    const int xL = editor->contentLeft();
    const double cw = editor->cellWidth();
    QVERIFY(qAbs(editor->xForCol(0, 1) - (xL + 2 * cw)) < 1e-9);

    // Same value set is a no-op; the CLEAR falls back to the template AND
    // the render advance flips back (cache wiped both ways).
    py->setTabStopWidth(2);
    QVERIFY(qAbs(editor->xForCol(0, 1) - (xL + 2 * cw)) < 1e-9);
    py->clearTabStopWidth();
    QCOMPARE(editor->tabStopWidth(), 4);
    QVERIFY(qAbs(editor->xForCol(0, 1) - (xL + 4 * cw)) < 1e-9);
    py->setTabStopWidth(2); // back ON for the next leg
    QVERIFY(qAbs(editor->xForCol(0, 1) - (xL + 2 * cw)) < 1e-9);

    // Consumer 3: autoIndent stop math (Enter after a trailing opener
    // adds ONE stop at the NEW stop; the `{|`-at-EOL rule also conjures
    // the closer on its own line — the stop math rides either way).
    // Language-aware indent rules (Python colon) are the named
    // out-of-scope hook; the stop MATH rides.
    editor->setPlainText(QStringLiteral("a{"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a{\n  \n}"));

    // And the same door with NO override: the template math (4) — the
    // override is the only thing that changed between these legs.
    py->clearTabStopWidth();
    editor->setPlainText(QStringLiteral("a{"));
    QTest::keyClick(editor, Qt::Key_End);
    QTest::keyClick(editor, Qt::Key_Return);
    QCOMPARE(editor->toPlainText(), QStringLiteral("a{\n    \n}"));
}

void TestCodeEditor::languageTabStopOverrideGuideStopsPaint()
{
    // Consumer 4 (numeric pixels, M21 idiom): indent-guide STOPS ride the
    // effective stop. Document (caret parked on the EMPTY line 2):
    //   0: "      x"  6 spaces -> stop 2: interior stops 2,4; stop 4: only 4
    //   1: "\t  x"    tab+2sp  -> stop 2: landing at 2 (interior), grid has
    //                             no 4 inside span 4; stop 4: tab lands on 4
    //                             (interior in span 6) -> guide at 4 only
    // (glyph ink sits >= 2 cells clear of every probed column, and the
    // full-height-run guard absorbs any AA strays — the M21 pattern.)
    editor->setCurrentLineMode(CodeEditor::CurrentLineMode::Off); // uniform Base
    editor->setLanguage(QStringLiteral("python"));
    qmn::view::LanguageProperties* py = editor->languageProperties(QStringLiteral("python"));
    py->setTabStopWidth(2);
    editor->setPlainText(QStringLiteral("      x\n\t  x\n"));
    QCOMPARE(editor->lineCount(), 3);
    editor->setPosition({2, 0});
    QCoreApplication::processEvents(); // settle any deferred invalidation

    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    const int xL = editor->contentLeft();
    const double cw = editor->cellWidth();
    const QColor baseC = editor->palette().color(QPalette::Base);
    const QColor inkC = editor->palette().color(QPalette::Text);
    const auto blendOver = [](const QColor& under, const QColor& over, int a) {
        const qreal f = a / 255.0;
        return QColor(qRound(under.red() + f * (over.red() - under.red())),
                      qRound(under.green() + f * (over.green() - under.green())),
                      qRound(under.blue() + f * (over.blue() - under.blue())));
    };
    const QColor guide = blendOver(baseC, inkC, 40); // the M18/M21 ink
    const auto guideLike = [&](const QColor& c) {
        return qAbs(c.red() - guide.red()) <= 4 && qAbs(c.green() - guide.green()) <= 4
            && qAbs(c.blue() - guide.blue()) <= 4;
    };
    const auto guideRows = [&](const QImage& img, int x, int line) {
        const int yTop = pad + line * lh;
        int n = 0;
        for (int y = yTop + 2; y < yTop + lh - 2; ++y)
            if (guideLike(img.pixelColor(x, y)))
                ++n;
        return n;
    };
    const auto hasGuide = [&](const QImage& img, int line, int stopCol) {
        const int cx = xL + qRound(stopCol * cw);
        for (int dx = -1; dx <= 1; ++dx) // absorb the 1px grid drift
            if (guideRows(img, cx + dx, line) >= lh - 6)
                return true;
        return false;
    };

    // Frame A: python override stop 2 is live (effective getter proved it).
    QCOMPARE(editor->tabStopWidth(), 2);
    const QImage stopped = editor->grab().toImage();
    QVERIFY(hasGuide(stopped, 0, 2));  // 6-space lead: interior 2…
    QVERIFY(hasGuide(stopped, 0, 4));  // …and 4
    QVERIFY(!hasGuide(stopped, 0, 6)); // span edge: never
    QVERIFY(hasGuide(stopped, 1, 2));  // tab landing covers the stop it hits
    QVERIFY(!hasGuide(stopped, 1, 4)); // span is 4 wide: 4 is the edge
    QVERIFY(!hasGuide(stopped, 2, 2)); // empty line: no guides at all

    // Frame B: clear -> template stop 4 exposes, the guide columns SHIFT.
    py->clearTabStopWidth();
    QCOMPARE(editor->tabStopWidth(), 4);
    const QImage template4 = editor->grab().toImage();
    QVERIFY(!hasGuide(template4, 0, 2)); // stop 4: 2 is not on the grid…
    QVERIFY(hasGuide(template4, 0, 4));  // …and 4 is interior in span 6
    QVERIFY(!hasGuide(template4, 1, 2));
    QVERIFY(hasGuide(template4, 1, 4));  // tab lands ON stop 4 (interior)
}

void TestCodeEditor::languageTabStopFollowsLanguageSwitch()
{
    // Overrides are keyed per language and only ride above the template
    // WHILE that language is active — switching editors' languages flips
    // the effective stop without touching any override.
    editor->languageProperties(QStringLiteral("python"))->setTabStopWidth(2);
    editor->languageProperties(QStringLiteral("json"))->setTabStopWidth(8);

    QCOMPARE(editor->tabStopWidth(), 4); // plain-text state: no language key
    editor->setLanguage(QStringLiteral("python"));
    QCOMPARE(editor->tabStopWidth(), 2);
    editor->setLanguage(QStringLiteral("JSON")); // engine normalizes; the
    QCOMPARE(editor->tabStopWidth(), 8);         // registry follows suit
    editor->setLanguage(QStringLiteral("python ")); // trimmed too
    QCOMPARE(editor->tabStopWidth(), 2);
    editor->setLanguage(QString()); // back to plain text: template
    QCOMPARE(editor->tabStopWidth(), 4);
    editor->setLanguage(QStringLiteral("rust")); // unknown -> plain fallback,
    QCOMPARE(editor->tabStopWidth(), 4);         // language() is empty

    // The EMPTY key addresses exactly that plain-text state.
    editor->languageProperties(QString())->setTabStopWidth(3);
    QCOMPARE(editor->tabStopWidth(), 3);
    editor->setLanguage(QStringLiteral("python")); // a language: the empty
    QCOMPARE(editor->tabStopWidth(), 2);           // key's override steps down
    editor->languageProperties(QString())->clearTabStopWidth();
}

void TestCodeEditor::languageTabStopRidesAboveTemplateAndSettings()
{
    // The DoD's global-settings rule: applyEditorSettings and the options
    // mirror are TEMPLATE doors; a live override never leaks into them.
    editor->setLanguage(QStringLiteral("python"));
    qmn::view::LanguageProperties* py = editor->languageProperties(QStringLiteral("python"));
    py->setTabStopWidth(2);

    CodeEditorOptions* opt = editor->options();
    QSignalSpy tmplSpy(opt, &CodeEditorOptions::tabStopWidthChanged);
    opt->setTabStopWidth(6); // template moves UNDER the override
    QCOMPARE(tmplSpy.count(), 1);
    QCOMPARE(tmplSpy.at(0).at(0).toInt(), 6); // the bus carries the TEMPLATE
    QCOMPARE(opt->tabStopWidth(), 6);         // the mirror reads the template
    QCOMPARE(editor->tabStopWidth(), 2);      // effective untouched by the move
    opt->setTabStopWidth(6); // same template value: silent, even masked
    QCOMPARE(tmplSpy.count(), 1);

    py->clearTabStopWidth(); // the FALL: straight onto the moved template
    QCOMPARE(editor->tabStopWidth(), 6);
    QCOMPARE(editor->language(), QStringLiteral("python")); // language stayed

    // Both doors (flat setter + options) keep writing the template, and a
    // settings round-trip mid-override reads the template, never 2:
    editor->setTabStopWidth(4);
    QCOMPARE(tmplSpy.count(), 2);
    QCOMPARE(tmplSpy.at(1).at(0).toInt(), 4);
    QCOMPARE(editor->tabStopWidth(), 4);
    py->setTabStopWidth(2); // override ON again, python is still active
    QCOMPARE(editor->tabStopWidth(), 2);
    QCOMPARE(opt->tabStopWidth(), 4);
    py->clearTabStopWidth();
    QCOMPARE(editor->tabStopWidth(), 4);
}

// ---- M24 themes ----------------------------------------------------------
//
// The DEFAULT (empty-map) theme reproducing the pre-M24 suite's pixels is
// tripwired by every untouched paint test above. The slots below prove the
// NEW surfaces: tri-state map discipline + signals, the presets (Dark's
// token map == HighlightEngine::colorFor per kind), and overrides actually
// REACHING the canvas (role flips invert the M5/M6/M13 probe predicates;
// token flips ride the themeChanged geo-cache wipe).

void TestCodeEditor::themeObjectTriStateSignalsAndKindTracker()
{
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();
    QVERIFY(th);
    QCOMPARE(th->parent(), static_cast<QObject*>(editor)); // child, like options_
    QCOMPARE(th->kind(), Theme::Preset::Default);
    QVERIFY(!th->hasColor(Theme::Role::Base));
    QVERIFY(!th->color(Theme::Role::Base).isValid()); // unset = INVALID QColor
    QVERIFY(!th->hasTokenColor(CodeEditor::TokenKind::Comment));

    QSignalSpy spy(th, &Theme::themeChanged);
    th->setColor(Theme::Role::Base, QColor()); // invalid over un-set: silent
    QCOMPARE(spy.count(), 0);
    th->clearColor(Theme::Role::Base);         // clear of un-set: silent
    QCOMPARE(spy.count(), 0);

    th->setColor(Theme::Role::Base, QColor(1, 2, 3));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(th->kind(), Theme::Preset::Custom); // a manual edit leaves the preset
    QVERIFY(th->hasColor(Theme::Role::Base));
    QCOMPARE(th->color(Theme::Role::Base), QColor(1, 2, 3)); // VERBATIM read-back
    th->setColor(Theme::Role::Base, QColor(1, 2, 3));        // same-value: silent
    QCOMPARE(spy.count(), 1);
    th->setColor(Theme::Role::Base, QColor()); // invalid = the OFF switch
    QCOMPARE(spy.count(), 2);
    QVERIFY(!th->hasColor(Theme::Role::Base));
    th->clearColor(Theme::Role::Base); // un-set again: silent
    QCOMPARE(spy.count(), 2);

    // Token map: a SEPARATE tri-state namespace, kind() tracker included.
    th->setTokenColor(CodeEditor::TokenKind::Comment, QColor(9, 9, 9));
    QCOMPARE(spy.count(), 3);
    QVERIFY(!th->hasColor(Theme::Role::Base)); // maps never cross

    // applyPreset replaces the WHOLE map and announces exactly once.
    th->applyPreset(Theme::Preset::Dark);
    QCOMPARE(spy.count(), 4);
    QCOMPARE(th->kind(), Theme::Preset::Dark);
    QVERIFY(th->hasColor(Theme::Role::Base));   // preset fills the map
    QVERIFY(th->hasTokenColor(CodeEditor::TokenKind::Comment));
    th->setTokenColor(CodeEditor::TokenKind::Comment, QColor(1, 1, 1));
    QCOMPARE(th->kind(), Theme::Preset::Custom); // manual edit off the preset
    QCOMPARE(spy.count(), 5);
    th->applyPreset(Theme::Preset::Default);     // even Default re-announces
    QCOMPARE(spy.count(), 6);
    QCOMPARE(th->kind(), Theme::Preset::Default);
    QVERIFY(!th->hasColor(Theme::Role::Base));
    QVERIFY(!th->hasTokenColor(CodeEditor::TokenKind::Comment));
}

void TestCodeEditor::themePresetSwapsGroundAndDarkTableMatchesEngine()
{
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();
    editor->setPlainText(QStringLiteral("alpha\n"));

    // Ground swap proven numerically: a patch BELOW the text line and LEFT
    // of the overview strip is pure Base. Default theme = live QPalette
    // (the pre-M24 behavior); Light = white; Dark = the pinned ground;
    // back to Default restores the palette ground (LIVE, no repaint hacks).
    // Sampled BEFORE any preset touches the map.
    const int probeX = 300; // < width - 44 ruler strip
    const int probeY = editor->height() - 3;
    auto groundAt = [&] { return editor->grab().toImage().pixelColor(probeX, probeY); };
    QCOMPARE(groundAt(), editor->palette().color(QPalette::Base));

    // M24 spec tripwire: Dark's TOKEN map is the very table the engine
    // ships — equality per kind, drift fails CI (token ink itself is then
    // identical Default vs Dark; the preset only PINS the chrome ground).
    th->applyPreset(Theme::Preset::Dark);
    QCOMPARE(th->kind(), Theme::Preset::Dark);
    static const CodeEditor::TokenKind kAllKinds[] = {
        CodeEditor::TokenKind::Comment, CodeEditor::TokenKind::Keyword,
        CodeEditor::TokenKind::Number, CodeEditor::TokenKind::String,
        CodeEditor::TokenKind::StringSpecial, CodeEditor::TokenKind::StringSpecialKey,
        CodeEditor::TokenKind::Escape, CodeEditor::TokenKind::Embedded,
        CodeEditor::TokenKind::Constant, CodeEditor::TokenKind::ConstantBuiltin,
        CodeEditor::TokenKind::Constructor, CodeEditor::TokenKind::Function,
        CodeEditor::TokenKind::FunctionBuiltin, CodeEditor::TokenKind::FunctionMethod,
        CodeEditor::TokenKind::Type, CodeEditor::TokenKind::Variable,
        CodeEditor::TokenKind::VariableBuiltin, CodeEditor::TokenKind::Property,
        CodeEditor::TokenKind::Operator, CodeEditor::TokenKind::Punctuation,
        CodeEditor::TokenKind::PunctuationBracket, CodeEditor::TokenKind::PunctuationDelimiter,
        CodeEditor::TokenKind::PunctuationSpecial,
    };
    for (CodeEditor::TokenKind k : kAllKinds) {
        QVERIFY2(th->hasTokenColor(k),
                 qPrintable(QStringLiteral("Dark preset leaves kind %1 un-mapped").arg(int(k))));
        QCOMPARE(th->tokenColor(k), HighlightEngine::colorFor(k));
    }
    // Text is never a themed token (invalid-QColor = default-pen rule).
    QVERIFY(!th->hasTokenColor(CodeEditor::TokenKind::Text));

    // The pinned grounds now swap the SAME probe pixel (LIVE repaints):
    th->applyPreset(Theme::Preset::Light);
    QCOMPARE(th->kind(), Theme::Preset::Light);
    QCOMPARE(groundAt(), QColor(255, 255, 255));
    th->applyPreset(Theme::Preset::Dark);
    QCOMPARE(groundAt(), QColor(0x1E, 0x1E, 0x1E));
    th->applyPreset(Theme::Preset::Default);
    QCOMPARE(groundAt(), editor->palette().color(QPalette::Base));
}

void TestCodeEditor::themeRoleSwapFlipsBaseAndTextInk()
{
    // DoD swap proof #1: the Base/Text pair. Offscreen controls: glyph ink
    // (palette Text) is neutral gray-white, never green-dominant; the
    // canvas ground equals palette Base. Both overrides REACH the canvas
    // and both clears restore the palette behavior LIVE.
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();
    editor->setPlainText(QStringLiteral("hello world"));
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int x0 = editor->contentLeft();
    const int x1 = x0 + qRound(11 * editor->cellWidth());
    const auto greenish = [](const QColor& c) {
        return c.green() > c.red() + 30 && c.green() > c.blue() + 30;
    };
    auto countGreenLine0 = [&] {
        const QImage img = editor->grab().toImage();
        int n = 0;
        for (int x = x0; x < x1 && x < img.width(); ++x)
            for (int y = pad; y < pad + lh && y < img.height(); ++y)
                if (greenish(img.pixelColor(x, y)))
                    ++n;
        return n;
    };
    QCOMPARE(countGreenLine0(), 0); // control: nothing green-dominant

    th->setColor(Theme::Role::Text, QColor(30, 220, 60)); // default PEN flips
    QVERIFY(countGreenLine0() >= 10);
    th->clearColor(Theme::Role::Text);
    QCOMPARE(countGreenLine0(), 0); // palette ink back (chrome reads live)

    // Base ground flip (opaque fill -> exact-color scan):
    const QPoint probe(300, editor->height() - 3);
    QCOMPARE(editor->grab().toImage().pixelColor(probe), editor->palette().color(QPalette::Base));
    th->setColor(Theme::Role::Base, QColor(250, 250, 250));
    QCOMPARE(editor->grab().toImage().pixelColor(probe), QColor(250, 250, 250));
    th->clearColor(Theme::Role::Base);
    QCOMPARE(editor->grab().toImage().pixelColor(probe), editor->palette().color(QPalette::Base));
}

void TestCodeEditor::themeTokenOverrideFlipsCommentInkAndRestores()
{
    // DoD swap proof #2: a known span's token ink per map. Fixture = the
    // coloredPaint one (green-dominant ink on line 1 comes ONLY from
    // Comment + Number). Overriding JUST Comment moves the comment run to
    // a red+blue-dominant ink; NO manual invalidation happens in between —
    // the themeChanged connection must be wiping the geo cache (token ink
    // rides the cached format ranges) for the pixel scan to move.
    using Theme = qmn::view::CodeEditorTheme;
    editor->setPlainText(QStringLiteral("def f(x):\n    return 1  # add\n"));
    editor->setLanguage(QStringLiteral("python"));
    Theme* th = editor->theme();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int yTop = pad + lh; // line 1 band
    auto countIf = [&](std::function<bool(const QColor&)> pred) {
        const QImage img = editor->grab().toImage();
        int n = 0;
        for (int x = 0; x < img.width(); ++x)
            for (int y = yTop; y < yTop + lh && y < img.height(); ++y)
                if (pred(img.pixelColor(x, y)))
                    ++n;
        return n;
    };
    const std::function<bool(const QColor&)> greenish = [](const QColor& c) {
        return c.green() > c.red() + 10 && c.green() > c.blue() + 10;
    };
    const std::function<bool(const QColor&)> pinkish = [](const QColor& c) {
        return c.red() > c.green() + 40 && c.blue() > c.green() + 40;
    };
    QVERIFY(countIf(greenish) >= 20); // Comment + Number ink (measured fact)
    QCOMPARE(countIf(pinkish), 0);    // no red+blue ink on these rows

    QSignalSpy spy(th, &Theme::themeChanged);
    th->setTokenColor(CodeEditor::TokenKind::Comment, QColor(230, 30, 230));
    QCOMPARE(spy.count(), 1);
    QVERIFY(countIf(pinkish) >= 20);  // comment run now magenta (geo wipe WORKED)
    QVERIFY(countIf(greenish) >= 5);  // Number "1" stays green: only Comment moved

    th->clearTokenColor(CodeEditor::TokenKind::Comment);
    QCOMPARE(countIf(pinkish), 0);    // clear also wipes + repaints
    QVERIFY(countIf(greenish) >= 20); // engine-table Comment ink is back LIVE
}

void TestCodeEditor::themeSeverityOverrideMovesDiagnosticInk()
{
    // DoD swap proof #3a: the severity family routes through the theme.
    // Same probe window as diagnosticUnderlinePaintsSeverityInk: Error
    // wavy ink is red-dominant; overriding the DiagnosticError ROLE makes
    // that ink green-dominant instead (wavy line, gutter dot and ruler
    // band all ride severityInk — one lookup proved here).
    using Theme = qmn::view::CodeEditorTheme;
    editor->setPlainText(QStringLiteral("plain\nmarked up\n"));
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const int yTop = pad + lh;
    const int x0 = editor->contentLeft();
    const int x1 = x0 + int(9 * editor->cellWidth());
    auto countIf = [&](std::function<bool(const QColor&)> pred) {
        const QImage img = editor->grab().toImage();
        int n = 0;
        for (int x = x0; x < x1 && x < img.width(); ++x)
            for (int y = yTop; y < yTop + lh && y < img.height(); ++y)
                if (pred(img.pixelColor(x, y)))
                    ++n;
        return n;
    };
    const std::function<bool(const QColor&)> reddish = [](const QColor& c) {
        return c.red() > c.green() + 60 && c.red() > c.blue() + 60;
    };
    const std::function<bool(const QColor&)> greenish = [](const QColor& c) {
        return c.green() > c.red() + 30 && c.green() > c.blue() + 30;
    };

    using Diag = CodeEditor::Diagnostic;
    editor->setDiagnostics({Diag{1, 0, 1, 9, CodeEditor::Severity::Error, QStringLiteral("boom")}});
    QVERIFY(countIf(reddish) >= 10); // the fixed red constant paints (Default theme)
    QCOMPARE(countIf(greenish), 0);

    editor->theme()->setColor(Theme::Role::DiagnosticError, QColor(40, 210, 90));
    QCOMPARE(countIf(reddish), 0);   // the role override REPLACED the fixed ink
    QVERIFY(countIf(greenish) >= 10);
    editor->theme()->clearColor(Theme::Role::DiagnosticError);
    QVERIFY(countIf(reddish) >= 10); // fallback restored LIVE
    QCOMPARE(countIf(greenish), 0);
}

void TestCodeEditor::themeChromeRoleOverridesFlipFoldBreakpointFindProbes()
{
    // DoD swap proof #3b: the fixed-constant chrome family (M13 fold
    // markers, M5/M7 breakpoint, M6 find quads) all left their hardcoded
    // helpers behind role lookups — each override inverts the probe
    // predicate that milestone established, each clear restores it live.
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();

    // (a) fold triangles: the M13 probe scans EXACT (150,150,150) inside
    // the zone; an override leaves zero exact gray and paints exact green
    // (brush polygon, same geometry — only the ink moved).
    editor->setPlainText(foldDoc());
    editor->grab();
    editor->setPosition({5, 2}); // current-line band off row 0
    const int lh = editor->lineHeight();
    const int fz = editor->foldZoneWidth();
    const int zx0 = editor->contentLeft() - fz;
    const int zx1 = editor->contentLeft();
    auto countInZone = [&](const QColor& ink) {
        const QImage img = editor->grab().toImage();
        int n = 0;
        for (int y = editor->padding(); y < editor->padding() + lh; ++y)
            for (int x = zx0; x < zx1; ++x)
                if (img.pixelColor(x, y) == ink)
                    ++n;
        return n;
    };
    QVERIFY(countInZone(QColor(150, 150, 150)) > 0); // ▾ gray present
    th->setColor(Theme::Role::FoldMarkers, QColor(20, 210, 40));
    QCOMPARE(countInZone(QColor(150, 150, 150)), 0); // routed through the role
    QVERIFY(countInZone(QColor(20, 210, 40)) >= 5);
    th->clearColor(Theme::Role::FoldMarkers);
    QVERIFY(countInZone(QColor(150, 150, 150)) > 0); // fixed fallback restored

    // (b) breakpoint: the M7 strip probe (ruler window only — chrome is
    // cool, so red-dominant ink means the marker band). The band and the
    // gutter dot share the Breakpoint role; the strip scan proves routing.
    editor->setPlainText(QStringLiteral("alpha\nbeta gamma\ndelta"));
    editor->setBreakpointLines({1});
    const int w = editor->width();
    const int xs = w - CodeEditor::kOverviewRulerWidth;
    auto countInStrip = [&](std::function<bool(const QColor&)> pred) {
        const QImage img = editor->grab().toImage();
        int n = 0;
        for (int y = 0; y < img.height(); ++y)
            for (int x = xs; x < w; ++x)
                if (pred(img.pixelColor(x, y)))
                    ++n;
        return n;
    };
    const std::function<bool(const QColor&)> reddish = [](const QColor& c) {
        return c.red() > c.green() + 60 && c.red() > c.blue() + 60;
    };
    const std::function<bool(const QColor&)> greenish = [](const QColor& c) {
        return c.green() > c.red() + 60 && c.green() > c.blue() + 60;
    };
    QVERIFY(countInStrip(reddish) >= 50); // the fixed red band paints
    th->setColor(Theme::Role::Breakpoint, QColor(60, 220, 80));
    QCOMPARE(countInStrip(reddish), 0);   // no fixed red left in the strip
    QVERIFY(countInStrip(greenish) >= 50);
    th->clearColor(Theme::Role::Breakpoint);
    QVERIFY(countInStrip(reddish) >= 50); // restored
    editor->setBreakpointLines({});

    // (c) find quads: the M6 warm predicate flips off under green role
    // overrides (the quad wash keeps its 80/130 paint-time fade on top —
    // the RGB override is what moves the dominance predicate).
    editor->setPlainText(QStringLiteral("foo bar foo baz foo"));
    editor->setFindText(QStringLiteral("foo"));
    QVERIFY(editor->matchCount() == 3);
    const int x0 = editor->contentLeft();
    const int yTop = editor->padding();
    QVERIFY(warmQuadPixels(editor->grab().toImage(), x0, yTop, yTop + lh) >= 60);
    th->setColor(Theme::Role::FindMatch, QColor(60, 220, 80));
    th->setColor(Theme::Role::FindCurrentMatch, QColor(20, 250, 60));
    QCOMPARE(warmQuadPixels(editor->grab().toImage(), x0, yTop, yTop + lh), 0);
    const std::function<bool(const QColor&)> gdom = [](const QColor& c) {
        return c.green() > c.red() + 10 && c.green() > c.blue() + 10;
    };
    int greenQuads = 0;
    {
        const QImage img = editor->grab().toImage();
        for (int x = x0; x < img.width(); ++x)
            for (int y = yTop; y < yTop + lh; ++y)
                if (gdom(img.pixelColor(x, y)))
                    ++greenQuads;
    }
    QVERIFY2(greenQuads >= 30, qPrintable(QStringLiteral("green quads only %1").arg(greenQuads)));
    th->clearColor(Theme::Role::FindMatch);
    th->clearColor(Theme::Role::FindCurrentMatch);
    QVERIFY(warmQuadPixels(editor->grab().toImage(), x0, yTop, yTop + lh) >= 60); // live restore
}

// ---- M25 CodeDocument (Gate 2, car 1) -------------------------------------

void TestCodeEditor::documentOwnedAndMirrorsThroughEditorDoors()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    QVERIFY(doc);
    // Lifetime pattern of options()/theme(): parented child of the editor.
    QCOMPARE(doc->parent(), static_cast<QObject*>(editor));

    editor->setPlainText(QStringLiteral("a\nbb\nccc"));
    QCOMPARE(doc->toPlainText(), editor->toPlainText());
    QCOMPARE(doc->lineCount(), 3); // >= 1 even empty; core invariant
    QCOMPARE(doc->lineText(1), QStringLiteral("bb"));
    QVERIFY(doc->lineText(-1).isEmpty()); // clamped getter (public-door safety)
    QVERIFY(doc->lineText(3).isEmpty());

    // The document-side replace door must DELEGATE to the editor's full
    // replace machinery — a bare buffer swap would leave the caret and the
    // fold/scroll bookkeeping of the attached view stale.
    editor->setPosition({0, 1});
    doc->setPlainText(QStringLiteral("x"));
    QCOMPARE(editor->toPlainText(), QStringLiteral("x"));
    QCOMPARE(doc->toPlainText(), QStringLiteral("x"));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0})); // caret reset proves the delegation
    QCOMPARE(editor->lineCount(), doc->lineCount());
}

void TestCodeEditor::documentEditDeltasReplayToExactText()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();

    // Server-side-model harness (the shape the LSP syncer test will ride):
    // a naive reference string rebuilt ONLY from editApplied deltas. The
    // bounds check inside is the frame trap: a delta emitted in a post-op
    // (or otherwise wrong) frame lands out of bounds or mis-splices.
    QString ref;
    QObject::connect(doc, &CodeDocument::editApplied,
                     [&ref](int start, int end, const QString& inserted) {
                         QVERIFY2(start >= 0 && start <= end && end <= ref.size(),
                                  qPrintable(QStringLiteral("delta %1..%2 out of frame, ref len %3")
                                                 .arg(start).arg(end).arg(ref.size())));
                         ref.replace(start, end - start, inserted);
                     });
    QSignalSpy appliedSpy(doc, &CodeDocument::editApplied);
    QSignalSpy pingSpy(editor, &CodeEditor::textChanged); // same coverage claim:
    QVERIFY(appliedSpy.isValid() && pingSpy.isValid());    // one delta per primitive mutation

    doc->setPlainText(QStringLiteral("hello world\nsecond\n")); // one whole-doc op
    QCOMPARE(appliedSpy.count(), 1);
    QCOMPARE(ref, doc->toPlainText());

    QTest::keyClicks(editor, "XY");    // typing at the caret (0,0): one insert op per char
    QTest::keyClicks(editor, "123");   // coalesces UNDO-wise, but each op still streams
    QTest::keyClick(editor, Qt::Key_Backspace); // pure delete (inserted empty)
    QTest::keyClick(editor, Qt::Key_Return);    // newline insert
    editor->selectAll();
    QTest::keyClicks(editor, "Z");     // selection replace: delete + insert, bracketed

    QCOMPARE(ref, doc->toPlainText()); // every delta spliced in frame

    // undo/redo replay through the SAME stream (core contract: one event
    // per replayed op, pre-op frame of the inverse). Group walk: replace-
    // selection, Enter (its own group — a newline breaks the typing chain),
    // the Backspace chunk, the typing burst. setText is NOT undoable (it
    // CLEARS the history), so four steps land back on the loaded text.
    editor->undo(); // the select-all replace group
    QCOMPARE(ref, doc->toPlainText());
    editor->undo(); // the Enter insert
    editor->undo(); // the Backspace chunk (inverse: re-inserts '3')
    editor->undo(); // the typing burst group (ops replay in order)
    QCOMPARE(ref, QStringLiteral("hello world\nsecond\n"));
    QVERIFY(!editor->canUndo());

    editor->redo();
    editor->redo();
    editor->redo();
    editor->redo();
    QCOMPARE(ref, doc->toPlainText());
    QCOMPARE(ref, QStringLiteral("Z"));

    // The counting contract: editApplied and the editor's textChanged ping
    // cover exactly the same moments (both ride the single observer pass).
    QCOMPARE(appliedSpy.count(), pingSpy.count());
}

void TestCodeEditor::documentSignalsOrderBeforeEditorTextChanged()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();

    QStringList bus;
    QObject::connect(doc, &CodeDocument::modificationChanged,
                     [&bus](bool m) { bus << (m ? QStringLiteral("mod:true") : QStringLiteral("mod:false")); });
    QObject::connect(doc, &CodeDocument::editApplied,
                     [&bus](int s, int e, const QString& t) {
                         bus << QStringLiteral("applied:%1:%2:%3").arg(s).arg(e).arg(t);
                     });
    QObject::connect(doc, &CodeDocument::textChanged,
                     [&bus] { bus << QStringLiteral("doc"); });
    QObject::connect(editor, &CodeEditor::textChanged,
                     [&bus] { bus << QStringLiteral("editor"); });

    // First mutation on a fresh document: flag transition leads, then the
    // delta, then the document ping, and ONLY THEN the editor's ping — the
    // v1.11 order, now carried byte-identically by the document's mux
    // slot (the LAST core-observer slot; D2) for any number of views.
    QTest::keyClick(editor, Qt::Key_X); // types lowercase 'x' (existing convention)
    QCOMPARE(bus, (QStringList{QStringLiteral("mod:true"), QStringLiteral("applied:0:0:x"),
                               QStringLiteral("doc"), QStringLiteral("editor")}));
    bus.clear();
    QTest::keyClick(editor, Qt::Key_Y); // flag already set: no transition signal
    QCOMPARE(bus, (QStringList{QStringLiteral("applied:1:1:y"), QStringLiteral("doc"),
                               QStringLiteral("editor")}));
}

void TestCodeEditor::documentModifiedLifecycleIsMarkSavedBounded()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    QSignalSpy modSpy(doc, &CodeDocument::modificationChanged);
    QVERIFY(modSpy.isValid());

    QVERIFY(!doc->isModified()); // fresh document: clean
    doc->markSaved();            // no-op on a clean document
    QCOMPARE(modSpy.count(), 0);

    // v1 semantics (documented interim): a programmatic load DIRTY-S the
    // document — the consumer's load pattern is set-then-markSaved.
    doc->setPlainText(QStringLiteral("loaded"));
    QVERIFY(doc->isModified());
    QCOMPARE(modSpy.count(), 1);
    QCOMPARE(modSpy.at(0).at(0).toBool(), true);

    doc->markSaved();
    QVERIFY(!doc->isModified());
    doc->markSaved(); // idempotent: only real transitions signal
    QCOMPARE(modSpy.count(), 2);
    QCOMPARE(modSpy.at(1).at(0).toBool(), false);

    QTest::keyClicks(editor, "!");
    QVERIFY(doc->isModified());
    QCOMPARE(modSpy.count(), 3);

    // The documented interim imprecision: undo back to the baseline does
    // NOT auto-clear the flag — ONLY markSaved() does (core undo-position
    // hook deferred). The text is back; the flag is not.
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier);
    QCOMPARE(editor->toPlainText(), QStringLiteral("loaded"));
    QVERIFY(doc->isModified());
    QCOMPARE(modSpy.count(), 3); // no modificationChanged during undo

    doc->markSaved();
    QVERIFY(!doc->isModified());
    QCOMPARE(modSpy.count(), 4);
}

void TestCodeEditor::documentUriDoorsAndPerEditorIsolation()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    QVERIFY(doc->documentUri().isEmpty()); // empty = unnamed (consumer's scheme business)

    QSignalSpy uriSpy(doc, &CodeDocument::documentUriChanged);
    QVERIFY(uriSpy.isValid());
    doc->setDocumentUri(QStringLiteral("file:///a.py"));
    QCOMPARE(doc->documentUri(), QStringLiteral("file:///a.py"));
    QCOMPARE(uriSpy.count(), 1);
    QCOMPARE(uriSpy.at(0).at(0).toString(), QStringLiteral("file:///a.py"));
    doc->setDocumentUri(QStringLiteral("file:///a.py")); // same value: NO signal
    QCOMPARE(uriSpy.count(), 1);
    doc->setDocumentUri(QStringLiteral("untitled:noname"));
    QCOMPARE(uriSpy.count(), 2);

    // Every argument-less editor owns its OWN document — no shared buffer,
    // no cross-talk between the separate documents' edit streams (sharing
    // is the car D attach ctor's business, pinned in the tests below).
    CodeEditor second;
    QVERIFY(second.document() != doc);
    QVERIFY(second.document()->parent() == static_cast<QObject*>(&second));
    second.setPlainText(QStringLiteral("second model"));
    QCOMPARE(doc->toPlainText(), QString()); // the first document never saw it
    QVERIFY(second.document()->isModified());
    QVERIFY(!doc->isModified());
    QSignalSpy firstSpy(doc, &CodeDocument::textChanged);
    QTest::keyClicks(&second, "x");
    QCOMPARE(firstSpy.count(), 0); // isolated observer slots
    QCOMPARE(doc->toPlainText(), QString());
}

// --- car D machine D2: the multi-observer core ---------------------------
// Attach-ctor + document-mux pins (contract: CodeDocument/CodeEditor
// headers). The headline trio: the v1.11 bus order survives at one view,
// and at N views it generalifies to [per-view passes in attach order] ->
// trio -> [textChanged tails in attach order] — ONE trio on the wire per
// mutation no matter how many views share the document. The replace knot:
// setText's whole-doc trio fires EXACTLY ONCE, AFTER every replace hook
// has run (the beginReplace/endReplace bracket; zero stale-state window).

void TestCodeEditor::attachSecondViewSharesDocumentTextAndPingFanout()
{
    using qmn::view::CodeDocument;
    CodeEditor second(editor->document()); // THE attach door (ctor 2)

    CodeDocument* doc = editor->document();
    QVERIFY(second.document() == doc);
    // Attach does NOT reparent: the editor-owned document keeps its owner
    // as parent — the lifetime contract (the document outlives every view)
    // is the consumer's, pinned by the two disposal-order tests here.
    QVERIFY(doc->parent() == static_cast<QObject*>(editor));

    QSignalSpy docSpy(doc, &CodeDocument::textChanged);
    QSignalSpy firstSpy(editor, &CodeEditor::textChanged);
    QSignalSpy secondSpy(&second, &CodeEditor::textChanged);

    QTest::keyClicks(&second, "abc"); // the SECOND view does the typing
    QCOMPARE(editor->toPlainText(), QStringLiteral("abc")); // shared buffer
    QCOMPARE(doc->toPlainText(), QStringLiteral("abc"));
    QCOMPARE(editor->lineCount(), second.lineCount());
    // One trio on the wire per primitive mutation, and the ping fans out
    // to EVERY view: 'abc' is three primitive inserts.
    QCOMPARE(docSpy.count(), 3);
    QCOMPARE(firstSpy.count(), 3);
    QCOMPARE(secondSpy.count(), 3);

    // Caret state is per-VIEW: the typing view moved by ITS OWN path; the
    // bystander's caret rides the D3 foreign mapping (it sat AT the insert
    // point, and a caret at an insert point stays behind the inserted text
    // — offset 0 never moves through an insert at 0). D3's full mapping
    // suite is the pins below this one.
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 3}),
             "the typing view's caret did not ride its own typing");
    QVERIFY2(editor->position() == (qmn::view::TextPosition{0, 0}),
             "the bystander view's caret left its at-insert-point stay");

    // The stack view dies at scope end — BEFORE the owner editor (the safe
    // order; its dtor detaches from the still-alive document).
}

void TestCodeEditor::attachedViewsBusIsTrioThenTailsInAttachOrder()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    CodeEditor second(doc); // attach order: the owner view first, then this

    QStringList bus;
    QObject::connect(doc, &CodeDocument::modificationChanged,
                     [&bus](bool m) { bus << (m ? QStringLiteral("mod:true")
                                                : QStringLiteral("mod:false")); });
    QObject::connect(doc, &CodeDocument::editApplied,
                     [&bus](int s, int e, const QString& t) {
                         bus << QStringLiteral("applied:%1:%2:%3").arg(s).arg(e).arg(t);
                     });
    QObject::connect(doc, &CodeDocument::textChanged, [&bus] { bus << QStringLiteral("doc"); });
    QObject::connect(editor, &CodeEditor::textChanged, [&bus] { bus << QStringLiteral("v1"); });
    QObject::connect(&second, &CodeEditor::textChanged, [&bus] { bus << QStringLiteral("v2"); });

    // The acting view is the SECOND one — the bus is document-shaped, not
    // actor-shaped: the bystander's tail fires too, in ATTACH order.
    QTest::keyClick(&second, Qt::Key_X);
    QCOMPARE(bus, (QStringList{QStringLiteral("mod:true"), QStringLiteral("applied:0:0:x"),
                               QStringLiteral("doc"), QStringLiteral("v1"),
                               QStringLiteral("v2")}));
    bus.clear();
    QTest::keyClick(&second, Qt::Key_Y); // flag already set: no transition
    QCOMPARE(bus, (QStringList{QStringLiteral("applied:1:1:y"), QStringLiteral("doc"),
                               QStringLiteral("v1"), QStringLiteral("v2")}));
}

void TestCodeEditor::replaceBracketFiresTrioOnceAfterTheHooks()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    CodeEditor second(doc);

    editor->setPlainText(QStringLiteral("one\ntwo\nthree"));
    editor->setPosition({2, 3}); // a caret deep in the old doc: the replace

    QSignalSpy appliedSpy(doc, &CodeDocument::editApplied);
    QSignalSpy docSpy(doc, &CodeDocument::textChanged);
    QSignalSpy firstSpy(editor, &CodeEditor::textChanged);
    QSignalSpy secondSpy(&second, &CodeEditor::textChanged);
    QSignalSpy selSpy(editor, &CodeEditor::selectionChanged);

    // The state the trio must NOT be able to see stale: an editApplied
    // handler that reads the acting view observes the POST-replace world
    // (caret reset, new lineCount) — the deferral knot, v1.11-style trio-
    // before-selectionChanged tail preserved.
    bool caretResetInside = false;
    bool newShapeInside = false;
    QObject::connect(doc, &CodeDocument::editApplied, [&](int, int, const QString&) {
        caretResetInside = (editor->position() == (qmn::view::TextPosition{0, 0}));
        newShapeInside = (doc->lineCount() == 2 && doc->toPlainText() == QStringLiteral("four\nfive"));
    });

    editor->setPlainText(QStringLiteral("four\nfive"));
    QCOMPARE(appliedSpy.count(), 1); // ONE whole-document event on the wire
    QCOMPARE(appliedSpy.at(0).at(0).toInt(), 0);
    QCOMPARE(appliedSpy.at(0).at(2).toString(), QStringLiteral("four\nfive"));
    QVERIFY2(caretResetInside, "the replace trio fired before the caret reset");
    QVERIFY2(newShapeInside, "the replace trio fired before the replace completed");
    // ...and the fan-out is once-per-view, with the tails still BEFORE
    // selectionChanged (the v1.11 tail order across the bracket).
    QCOMPARE(docSpy.count(), 1);
    QCOMPARE(firstSpy.count(), 1);
    QCOMPARE(secondSpy.count(), 1);
    QCOMPARE(selSpy.count(), 1);

    QStringList bus;
    QObject::connect(doc, &CodeDocument::editApplied, [&bus](int, int, const QString&) {
        bus << QStringLiteral("applied");
    });
    QObject::connect(doc, &CodeDocument::textChanged, [&bus] { bus << QStringLiteral("doc"); });
    QObject::connect(editor, &CodeEditor::textChanged, [&bus] { bus << QStringLiteral("v1"); });
    QObject::connect(&second, &CodeEditor::textChanged, [&bus] { bus << QStringLiteral("v2"); });
    QObject::connect(editor, &CodeEditor::selectionChanged, [&bus] { bus << QStringLiteral("sel"); });
    bus.clear();
    doc->setPlainText(QStringLiteral("routed through the first view")); // the DOC door
    QCOMPARE(appliedSpy.count(), 2); // routing doc->view->bracket: still ONE event
    QCOMPARE(bus, (QStringList{QStringLiteral("applied"), QStringLiteral("doc"),
                               QStringLiteral("v1"), QStringLiteral("v2"),
                               QStringLiteral("sel")}));
}

void TestCodeEditor::viewDeathDetachesAndTheMuxKeepsItsPlace()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    {
        CodeEditor second(doc);
        QTest::keyClicks(&second, "a");
        // second leaves BOTH the view list and the buffer's observer list
        // right here (the dtor detaches; the document outlives the view).
    }
    QSignalSpy appliedSpy(doc, &CodeDocument::editApplied);
    QSignalSpy firstSpy(editor, &CodeEditor::textChanged);
    QSignalSpy docSpy(doc, &CodeDocument::textChanged);
    QVERIFY(appliedSpy.isValid() && firstSpy.isValid() && docSpy.isValid());

    QTest::keyClicks(editor, "b"); // no zombie tail: exactly one each
    QCOMPARE(appliedSpy.count(), 1);
    QCOMPARE(firstSpy.count(), 1);
    QCOMPARE(docSpy.count(), 1);
    // Per-VIEW carets: the bystander's caret sat at 0 through the dead
    // view's typing, so "b" lands BEFORE the "a" the departed view typed.
    QCOMPARE(doc->toPlainText(), QStringLiteral("ba"));

    // And the list is re-attachable: a FRESH view re-asserts the mux last,
    // the old view's pass still runs first (order rides the bus test).
    CodeEditor third(doc);
    QStringList bus;
    QObject::connect(doc, &CodeDocument::textChanged, [&bus] { bus << QStringLiteral("doc"); });
    QObject::connect(editor, &CodeEditor::textChanged, [&bus] { bus << QStringLiteral("v1"); });
    QObject::connect(&third, &CodeEditor::textChanged, [&bus] { bus << QStringLiteral("v3"); });
    QTest::keyClicks(editor, "c");
    QCOMPARE(bus, (QStringList{QStringLiteral("doc"), QStringLiteral("v1"),
                               QStringLiteral("v3")}));
}

void TestCodeEditor::standaloneDocumentAttachesViewsAndOutlivesThem()
{
    using qmn::view::CodeDocument;
    // The LIFETIME CONTRACT, pinned as the safe order: the document (here
    // consumer-owned, the standalone ctor) outlives EVERY attached view.
    // Declaration order makes it so: doc dies LAST (reverse-order scope
    // exit), the two parentless views first — their dtors detach from the
    // still-alive document and buffer.
    QScopedPointer<CodeDocument> doc(new CodeDocument());
    CodeEditor a(doc.get());
    CodeEditor b(doc.get());

    QTest::keyClicks(&a, "hey");
    QCOMPARE(b.toPlainText(), QStringLiteral("hey")); // both views, one text
    QCOMPARE(doc->toPlainText(), QStringLiteral("hey"));

    // The document door with views attached routes through the FIRST
    // view's replace machinery (brackets and all): still one text, both
    // views consistent.
    doc->setPlainText(QStringLiteral("shared"));
    QCOMPARE(a.toPlainText(), QStringLiteral("shared"));
    QCOMPARE(b.toPlainText(), QStringLiteral("shared"));
    doc->setDocumentUri(QStringLiteral("untitled:twoview"));
    QCOMPARE(a.document()->documentUri(), QStringLiteral("untitled:twoview"));

    // Scope exit order: b, a, then the scoped doc — the contract-safe way.
}

// --- car D machine D3 (origin tags + foreign reconciliation) ---------------
// The pins below lean on the D3 diagnostic doors (undoMarkDepth()/
// redoMarkDepth()): every view's caret-mark mirror must equal the shared
// buffer's (undoDepth, redoDepth) at every QUIESCENT point — including a
// view that never typed a key. The whole pre-D3 suite (547 slots) is the
// byte-identical self-path tripwire: a MISSED origin tag double-shifts a
// caret or skews a mirror here, LOUD.

void TestCodeEditor::foreignEditMapsBystanderCaretAndSelection()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    editor->setPlainText(QStringLiteral("hello world")); // 11 units, 0..10
    CodeEditor second(doc);
    second.setPosition({0, 6});  // the ACTOR types INSIDE the word (before
    editor->setPosition({0, 11}); // the 'w'; the bystander sits at the 'd' end)

    QSignalSpy cursorSpy(editor, &CodeEditor::cursorMoved);
    QSignalSpy selSpy(editor, &CodeEditor::selectionChanged);
    QTest::keyClick(&second, Qt::Key_X); // actor = the SECOND view; the
                                         // OWNER bystanders (both ways tested)
    QCOMPARE(editor->toPlainText(), QStringLiteral("hello xworld"));
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 7}),
             "the acting view did not ride its own typing");
    QVERIFY2(editor->position() == (qmn::view::TextPosition{0, 12}),
             "the bystander caret did not ride the foreign insert algebra");
    // SILENT to the view's own motion signals (the hub's ask taps ride
    // those; the user of THIS view moved nothing).
    QCOMPARE(cursorSpy.count(), 0);
    QCOMPARE(selSpy.count(), 0);

    // A selection straddling the insert point survives: the end strictly
    // RIGHT of the insert shifts, the end left of it stays. (The a11y
    // setSelection channel is what THIS file used before GATE 4 car I1
    // and still exercises here — cf. the M11 pins; since I1 the RAW
    // door is public too and programmaticSetSelectionDoorReveals pins
    // it directly.)
    auto* ti = QAccessible::queryAccessibleInterface(editor)->textInterface();
    QVERIFY(ti);
    ti->setSelection(0, 3, 8); // offsets on the OWNER (the bystander here)
    QVERIFY(editor->hasSelection());
    QTest::keyClick(&second, Qt::Key_Q); // actor caret was at {0,6}
    QCOMPARE(editor->toPlainText(), QStringLiteral("hello xqworld"));
    QVERIFY(editor->hasSelection()); // the selection SURVIVES the foreign
                                     // insert (only an eaten one collapses)
    int a = -9, b = -9;
    ti->selection(0, &a, &b);
    QCOMPARE(a, 3); // left of the insert: stayed
    QCOMPARE(b, 9); // right of it: rode the +1
}

void TestCodeEditor::foreignLineDeleteLiftsBystanderCaretAbove()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    editor->setPlainText(QStringLiteral("alpha\nbeta\ngamma"));
    CodeEditor second(doc);
    editor->setPosition({2, 2}); // actor on the LAST line
    second.setPosition({2, 2});  // bystander deep on the same line

    editor->deleteLineAt(0); // ACTOR removes line 0 WHOLE ("alpha\n", the
                             // span [0,6)): the bystander's (2,2) = offset
                             // 13 rides the algebra to 7 and RE-RESOLVES
                             // through lineColAt in the POST-op frame —
                             // never a stale line number lazily forgiven
                             // by the selection math
    QCOMPARE(editor->toPlainText(), QStringLiteral("beta\ngamma"));
    QVERIFY2(second.position() == (qmn::view::TextPosition{1, 2}),
             "the bystander caret did not ride a foreign whole-line delete");
    QVERIFY2(editor->position() == (qmn::view::TextPosition{0, 0}),
             "the acting view's caret did not land on its own delete path");
}

void TestCodeEditor::foreignLineDeleteClampsBystanderSelection()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    editor->setPlainText(QStringLiteral("alpha\nbeta\ngamma"));
    CodeEditor second(doc);
    editor->setPosition({0, 0});
    auto* ti = QAccessible::queryAccessibleInterface(&second)->textInterface();
    QVERIFY(ti);
    ti->setSelection(0, 7, 9); // INSIDE line 1 ("beta" spans offsets 6..9)
    QVERIFY(second.hasSelection());

    editor->deleteLineAt(1); // the ACTOR eats the bystander's WHOLE line
                             // span [6,11): both ends clamp to the start
                             // and the selection COLLAPSES (never lingers
                             // as a phantom span)
    QCOMPARE(editor->toPlainText(), QStringLiteral("alpha\ngamma"));
    QVERIFY(!second.hasSelection());
    QVERIFY2(second.position() == (qmn::view::TextPosition{1, 0}),
             "the annihilated selection did not collapse to the clamp point");
    int a = -9, b = -9;
    ti->selection(0, &a, &b);
    QCOMPARE(a, -1); // the AT agrees: no selection survives the foreign
    QCOMPARE(b, -1); // line delete (its count dropped with it)
}

void TestCodeEditor::foreignUndoRestoresMappedCaretInBothViews()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    CodeEditor second(doc);
    QTest::keyClicks(editor, "hello"); // group 1, actor = owner
    second.setPosition({0, 5});
    QTest::keyClicks(editor, " worlxd"); // group 2 (caret break froze the chain)
    editor->setPosition({0, 12}); // park the ACTOR's caret at the end: the
                                  // undo restores it from its own mark
    QCOMPARE(doc->toPlainText(), QStringLiteral("hello worlxd"));

    second.undo(); // the BYSTANDER undoes a group it watched being typed:
                   // the self undo door on a shared stack — its SYNTHESIZED
                   // mark supplies the frame, the replay maps the caret
    QCOMPARE(doc->toPlainText(), QStringLiteral("hello"));
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 5}),
             "the bystander undo did not restore from its synthesized (arm-time) mark");
    QCOMPARE(second.redoMarkDepth(), 1); // the mark MOVED across: it carries
                                         // the mapped press-time frame {0,12}
    QVERIFY2(editor->position() == (qmn::view::TextPosition{0, 5}),
             "the other view's caret did not map through the foreign replay");
}

void TestCodeEditor::bystanderUndoesGroupsItNeverTyped()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    CodeEditor second(doc); // THE view that never types a single key
    QTest::keyClicks(editor, "hello"); // group 1
    second.setPosition({0, 5}); // caret BREAK (no group): coalescing fence
    QTest::keyClicks(editor, " world"); // group 2
    QCOMPARE(doc->toPlainText(), QStringLiteral("hello world"));
    QCOMPARE(second.undoMarkDepth(), 2); // the mirror SYNTHESIZED both marks
    QCOMPARE(editor->undoMarkDepth(), 2); // the ACTOR's v1-truth mirror
                                         // agrees, slot for slot

    second.undo(); // " world" goes: the mark is the ARM frame of group 2
    QCOMPARE(doc->toPlainText(), QStringLiteral("hello"));
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 5}),
             "the synthesized mark restored the wrong frame (arm-time)");
    QCOMPARE(second.undoMarkDepth(), 1);
    QCOMPARE(second.redoMarkDepth(), 1);

    second.undo(); // "hello" goes: mark = group 1's arm frame, the
                   // attach-time (0,0)
    QCOMPARE(doc->toPlainText(), QString());
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 0}),
             "the attach-frame mark did not pair with the first group");
    QCOMPARE(second.undoMarkDepth(), 0);
    QCOMPARE(second.redoMarkDepth(), 2);
    QCOMPARE(editor->redoMarkDepth(), 2); // the ACTOR's v1-truth mirror
    // agrees: the Q_ASSERT pair in the mirror is a REAL guard even for the
    // view that never typed a key
}

void TestCodeEditor::bystanderRedoAfterForeignUndoRestoresFrame()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    CodeEditor second(doc); // never types
    QTest::keyClicks(editor, "hello"); // group 1
    second.setPosition({0, 5}); // BREAK for group 2 (and the bystander stays put)
    QTest::keyClicks(editor, " world"); // group 2
    QCOMPARE(doc->toPlainText(), QStringLiteral("hello world"));

    editor->undo(); // the ACTOR undoes group 2 (its own marks ride)
    editor->undo(); // ...and group 1: both groups now live on the REDO branch
    QCOMPARE(doc->toPlainText(), QString());
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 0}),
             "the bystander caret did not map through two foreign replays");
    QCOMPARE(second.redoMarkDepth(), 2); // the mark MOVE-branch: each moved
                                         // mark is the frame this view LIVED
                                         // when the foreign undo was pressed
                                         // (its arm snapshot), never a frame
                                         // re-synthesized after the replay
    QCOMPARE(second.undoMarkDepth(), 0);

    second.redo(); // a foreign REDO branch consumed by the never-typed view:
    QCOMPARE(doc->toPlainText(), QStringLiteral("hello")); // its mark rode
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 5}), // back exactly
             "the moved redo mark restored the wrong frame");
    QCOMPARE(second.undoMarkDepth(), 1);
    QCOMPARE(second.redoMarkDepth(), 1);

    second.redo();
    QCOMPARE(doc->toPlainText(), QStringLiteral("hello world"));
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 5}),
             "the second redo mark (the frame LIVED at group 2's foreign "
             "undo press — the bystander sat at {0,5} then, NOT the actor's "
             "end-of-group frame) restored the wrong frame");
    QCOMPARE(second.redoMarkDepth(), 0);
    QCOMPARE(second.undoMarkDepth(), 2);

    editor->undo(); // the ACTOR undoes again across a frame the
    QCOMPARE(doc->toPlainText(), QStringLiteral("hello")); // bystander now
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 5}), // holds RAW:
             "a foreign replay did not map the bystander's caret back"); // marks
    editor->redo(); // ride the frame PAIRING, never a restamp (the core's
    QCOMPARE(doc->toPlainText(), QStringLiteral("hello world")); // tape lands
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 5}), // the text back
             "the re-replay moved a bystander caret that was AT the "
             "re-insert point: the at-insert-point stay rule keeps it at {0,5}"); // INTO them
}

void TestCodeEditor::foreignReplaceClearsBystanderMarksAndCaret()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    CodeEditor second(doc);
    QTest::keyClicks(editor, "hello"); // a group exists for BOTH mirrors
    second.setPosition({0, 2});

    editor->setPlainText(QStringLiteral("xy")); // the ACTOR's replace door:
    // the whole-doc event maps the bystander's caret to the ORIGIN (an
    // offset inside the eaten range clamps to the start), and the mirror's
    // COLLAPSE branch (setText clears the history, the serial rides on)
    // drops its mark stacks with the buffer's.
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 0}),
             "the bystander caret survived a foreign document replace");
    QCOMPARE(second.undoMarkDepth(), 0);
    QCOMPARE(second.redoMarkDepth(), 0);
    second.undo(); // honest refusal: there is NOTHING to undo (no stale
                   // mark pretending the old history still exists)
    QCOMPARE(editor->toPlainText(), QStringLiteral("xy"));
}

void TestCodeEditor::lateAttachAlignsMarksAtAttachTime()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    QTest::keyClicks(editor, "hey"); // ONE group before the attach
    CodeEditor second(doc); // attaches with history already in the buffer
    QCOMPARE(second.undoMarkDepth(), 1); // ALIGNED AT ATTACH, not only at
                                         // the first foreign action's diff
    second.setPosition({0, 3}); // the bystander's own caret move: a shared-
                                 // buffer SIDE EFFECT freezes the actor's
                                 // coalescing chain (the chain lives on the
                                 // buffer — a documented car-D coupling)
    QTest::keyClicks(editor, "!"); // fresh group (the chain was frozen above)
    QCOMPARE(editor->undoMarkDepth(), 2); // v1 truth on the ACTOR's mirror;
    // car D's invariant: every view of a shared doc carries the SAME depth
    QCOMPARE(second.undoMarkDepth(), 2); // the mirror grew ONE mark: the
                                         // ARM frame of this action ({0,3})
    QCOMPARE(editor->toPlainText(), QStringLiteral("hey!"));
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 3}),
             "the bystander caret sat AT the foreign insert point and must "
             "stay behind the inserted '!' (the at-insert-point stay rule)");

    second.undo(); // the ARM-frame mark pairs with this group exactly
    QCOMPARE(doc->toPlainText(), QStringLiteral("hey"));
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 3}),
             "the arm-frame mark restored the wrong frame");
    second.undo(); // and the ATTACH-frame mark pairs with the pre-attach
    QCOMPARE(doc->toPlainText(), QString()); // group (a never-typed view
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 0}), // undoes it too)
             "the attach-frame mark restored the wrong frame");
}

void TestCodeEditor::foreignEditClosesBystanderPopups()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    CodeEditor second(doc);
    second.show(); // the popup visibility gates read isVisible() (this
                   // file's popup-test pattern, offscreen-safe)
    second.showCompletionList({qmn::view::CodeEditor::CompletionItem{
        QStringLiteral("beta"), QStringLiteral("beta()"), qmn::view::CodeEditor::TextEdit{}}});
    second.showHover(qmn::view::CodeEditor::HoverRange{0, 0, 0, 2},
                     QStringLiteral("h"));
    QVERIFY(second.completionListVisible());
    QVERIFY(second.hoverVisible());

    QTest::keyClicks(editor, "z"); // a FOREIGN keystroke three feet away:
    // an open popup in a shared document whose text just moved under it is
    // a stale anchor, not a partial truth — the view dismisses it (the ask
    // itself rides the user's OWN next gesture, per the no-arm rule).
    QVERIFY(!second.completionListVisible());
    QVERIFY(!second.hoverVisible());
}

// The Qt6 a11y OBSERVATION door: QAccessible::installUpdateHandler installs
// a global function pointer that every updateAccessibility() call reaches
// while the bus is active; events are filtered by ev->object() so each
// view's events count apart. (File-scope statics because a capture-less
// lambda — the only callable the door takes — cannot carry counters.)
static QObject* s_foreignA11yWatch = nullptr;
static int s_foreignA11yCaret = 0, s_foreignA11ySel = 0, s_foreignA11yIns = 0;
static void foreignA11yProbe(QAccessibleEvent* ev)
{
    if (ev->object() != s_foreignA11yWatch)
        return;
    switch (ev->type()) {
    case QAccessible::TextCaretMoved:
        ++s_foreignA11yCaret;
        break;
    case QAccessible::TextSelectionChanged:
        ++s_foreignA11ySel;
        break;
    case QAccessible::TextInserted:
        ++s_foreignA11yIns;
        break;
    default:
        break;
    }
}

void TestCodeEditor::foreignEditSilentToMotionSignalsLoudToA11y()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    editor->setPlainText(QStringLiteral("hello")); // 5 units
    CodeEditor second(doc);
    second.setPosition({0, 5}); // a bystander caret at the END, typing nothing
    editor->setPosition({0, 0});

    QSignalSpy cursorSpy(&second, &CodeEditor::cursorMoved);
    QSignalSpy selSpy(&second, &CodeEditor::selectionChanged);

    QAccessible::UpdateHandler prevHandler =
        QAccessible::installUpdateHandler(foreignA11yProbe);
    const bool wasActive = QAccessible::isActive();
    QAccessible::setActive(true); // the isActive() gate reaches the FOREIGN
    QVERIFY(QAccessible::isActive()); // a11y leg too (D3 fires through the
    s_foreignA11yWatch = &second;    // same bus as the v1.11 self half)
    s_foreignA11yCaret = s_foreignA11ySel = s_foreignA11yIns = 0;

    QTest::keyClick(editor, Qt::Key_X); // ACTOR = the owner view types at 0

    // LOUD: the bystander's OWN interface sees the whole edit — one text
    // event from its per-view bus pass, and exactly one cursor + one
    // selection event from D3's foreign mapping (a broken mapping drops
    // them: 0, LOUD).
    QCOMPARE(s_foreignA11yIns, 1);
    QCOMPARE(s_foreignA11yCaret, 1);
    QCOMPARE(s_foreignA11ySel, 1);
    QVERIFY2(second.position() == (qmn::view::TextPosition{0, 6}),
             "the bystander caret did not ride the foreign append");
    // SILENT: the bystander's own motion signals stay unemitted (a screen
    // reader follows the text; the hub's hover/popup ask taps must NOT arm
    // on a foreign edit, and the user of THIS view moved nothing).
    QCOMPARE(cursorSpy.count(), 0);
    QCOMPARE(selSpy.count(), 0);

    s_foreignA11yWatch = nullptr;
    QAccessible::installUpdateHandler(prevHandler); // never leak global
    QAccessible::setActive(wasActive);              // a11y state
}

// --- car D machine D4: ONE HighlightEngine per document -------------------
// The parse is document state (one buffer, one tree). The oracle is the
// engine's counted refresh (parseCount) plus the viewport-SET doors —
// all state reads, never pixels. Contract: CodeDocument/HighlightEngine
// headers.

void TestCodeEditor::sharedParseOneReparseForTwoViews()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    editor->setPlainText(QStringLiteral("{\"k\": 1}\n{\"k\": 2}"));
    QVERIFY(!doc->existingParse()); // the lazy rule: TEXT alone never parses
    editor->setLanguage(QStringLiteral("json")); // naming a language IS a parse
    HighlightEngine* eng = doc->existingParse();
    QVERIFY(eng);

    {
        CodeEditor second(editor->document());
        editor->grab();  // both views feed their window into the SET...
        second.grab();   // ...ONE shared engine pays exactly ONE parse pass
        QCOMPARE(eng->parseCount(), 1);
        QCOMPARE(eng->viewportSurfaceCount(), 2);

        // One buffer, one tree: the two views' exact-span tables are the
        // SAME table (byte-equal, the design record's tripwire).
        const auto a = allSpans(editor);
        QVERIFY(!a.isEmpty());
        QCOMPARE(a, allSpans(&second));

        // The keystroke tripwire: "two views typing one keystroke ->
        // EXACTLY ONE reparse". The typing view's OWN paint reparses
        // once; the bystander's next paint finds the engine fresh and
        // pays nothing. (Small doc: under kViewportMinUnits the policy
        // stays unscoped/Full, so the count is deterministic.)
        const int c0 = eng->parseCount();
        QTest::keyClicks(&second, "7"); // the BYSTANDER view types
        QCOMPARE(eng->parseCount(), c0); // typing alone parses NOTHING
        editor->grab();                  // the paint-driven refresh...
        QCOMPARE(eng->parseCount(), c0 + 1);
        second.grab();                   // ...happened exactly once
        QCOMPARE(eng->parseCount(), c0 + 1);
        QCOMPARE(allSpans(editor), allSpans(&second)); // still byte-equal
    }
    // View death releases its window from the SET (detachView's D4 leg;
    // the engine itself stays — the parse is document state).
    QCOMPARE(eng->viewportSurfaceCount(), 1);
}

void TestCodeEditor::sharedLanguageLastWriterWinsAndPropsStayPerView()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    CodeEditor second(editor->document());
    editor->setPlainText(QStringLiteral("def f():\n    return 1\n"));

    // The language door stays a VIEW door but writes DOCUMENT state: a
    // name spoken on one view reports identically through the other.
    second.setLanguage(QStringLiteral("python"));
    QVERIFY(doc->existingParse()); // the bystander's door born the parse
    QCOMPARE(editor->language(), QStringLiteral("python"));
    QCOMPARE(second.language(), QStringLiteral("python"));
    // LAST-WRITER-WINS: the other view's name re-points the ONE parse.
    editor->setLanguage(QStringLiteral("json"));
    QCOMPARE(doc->existingParse()->language(), QStringLiteral("json"));
    QCOMPARE(editor->language(), QStringLiteral("json"));
    QCOMPARE(second.language(), QStringLiteral("json"));

    // Per-VIEW state stays per-view: the M23 override map is per-editor,
    // and the language fan-out re-resolves EVERY view's effective stop
    // against its OWN entry — never copies one view's override.
    editor->languageProperties(QStringLiteral("json"))->setTabStopWidth(11);
    editor->languageProperties(QStringLiteral("python"))->setTabStopWidth(9);
    second.languageProperties(QStringLiteral("json"))->setTabStopWidth(3);
    QCOMPARE(editor->tabStopWidth(), 11);
    QCOMPARE(second.tabStopWidth(), 3);
    // The shared language flips: each view re-keys LIVE against its own
    // map (A's python entry answers for A; B has no python entry, so B
    // falls back to the template — its json override does NOT ride over).
    second.setLanguage(QStringLiteral("python"));
    QCOMPARE(editor->tabStopWidth(), 9);
    QVERIFY2(second.tabStopWidth() != 3,
             "a bystander's json override rode a python language");
    editor->setLanguage(QStringLiteral("json")); // and back, both sides
    QCOMPARE(editor->tabStopWidth(), 11);
    QCOMPARE(second.tabStopWidth(), 3);
}

void TestCodeEditor::viewportUnionCoversBothViewsAndShrinksOnDetach()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    QStringList lines;
    for (int i = 0; i < 1600; ++i) // "def f0000():" = 12 units + its \n =
        lines << QStringLiteral("def f%1():").arg(i, 4, 10, QLatin1Char('0'));
    editor->setPlainText(lines.join(QLatin1Char('\n'))); // 13/line, 20799
    editor->setLanguage(QStringLiteral("python"));       // units total, > the
    HighlightEngine* eng = doc->existingParse();         // kViewportMinUnits
    QVERIFY(eng);                                       // gate (text FIRST:
                                                        // the line index rides
                                                        // already-fed text)
    editor->grab(); // A paints the TOP: its window is a few dozen lines
    QVERIFY2(eng->unionEnd() < 4000, "A's window alone is not a viewport");

    {
        CodeEditor second(editor->document());
        second.grab(); // FIRST paint builds this view's own row table and
                       // feeds a window ~A's (the real scroller's cadence:
                       // reveal BETWEEN paints)
        second.revealAt({1550, 0}, CodeEditor::RevealMode::NearTop);
        second.grab(); // ...and the scrolled paint feeds the far end

        // The SET carries two surfaces; the union is the BOUNDING BOX:
        // coverage INCLUDES the gap between far-apart windows (the
        // engine parses ONE contiguous range — the design record's
        // union-policy note read into the pin).
        QCOMPARE(eng->viewportSurfaceCount(), 2);
        const int bStart = 1550 * 13; // B's top line, exact units
        QCOMPARE(eng->unionStart(), 0);
        QVERIFY2(eng->unionEnd() > bStart, "the union did not reach view B");
        // The live tree really reaches BOTH halves of the union (this
        // fast grammar stays in Full mode at this size, so its coverage
        // spans the whole document — the oracle is coverage, never a
        // pixel, per the design record).
        QVERIFY2(eng->covStart() <= eng->unionStart(), "the tree left the union");
        QVERIFY2(eng->covEnd() >= eng->unionEnd(), "the tree left the union");
        QVERIFY2(eng->covEnd() > bStart, "the far half never parsed");
    }
    // Detach releases the entry: dropViewport's union recompute is
    // SYNCHRONOUS (no paint needed) — the dead view's window can never
    // keep the union (and a repainted A re-scopes the tree downward).
    QCOMPARE(eng->viewportSurfaceCount(), 1);
    QVERIFY2(eng->unionEnd() < 4000, "the dead view's window stayed in the SET");
}

void TestCodeEditor::registryRemapReachesSharedParseOnce()
{
    using qmn::view::CodeDocument;
    CodeDocument* doc = editor->document();
    CodeEditor second(editor->document());
    editor->setPlainText(QStringLiteral("{\"k\": 1}"));
    editor->setLanguage(QStringLiteral("json"));
    editor->grab();
    second.grab();
    QVERIFY(doc->existingParse());
    QCOMPARE(countKind(allSpans(editor), TK::Number), 1); // the literal 1

    QVERIFY(CodeEditor::setCaptureRole(QStringLiteral("json"),
                                       QStringLiteral("number"), TK::Keyword));
    // ONE paint — and only the OWNER view pays it. The registry
    // generation counter makes the SHARED engine reconcile once; the
    // bystander never owns an engine to reconcile per-view (pre-D4 this
    // was once-per-view work; the one-parse car made it once, full stop).
    editor->grab();
    QCOMPARE(countKind(allSpans(editor), TK::Number), 0);
    QCOMPARE(countKind(allSpans(editor), TK::Keyword), 1);
    // The bystander reads the SAME remapped spans (same engine).
    QCOMPARE(allSpans(&second), allSpans(editor));

    CodeEditor::clearCaptureRole(QStringLiteral("json"),
                                 QStringLiteral("number")); // registry hygiene
    QCOMPARE(countKind(allSpans(editor), TK::Number), 1);
}

// --- M25 soft wrap fixtures (the pure slot-map layer tests) -----------------
// Rows are derived from PUBLIC doors only (cellWidth, horizontalViewport-
// Width) so the expectations never lean on the wrap implementation: a line of
// 4-letter words separated by single spaces fills floor(win/cw)=k units per
// row, and a full row of w words occupies exactly 5w-1 units, so one row
// holds wpr = floor((k+1)/5) words and a line of n words takes
// ceil(n/wpr) rows. That is the independent arithmetic every assertion below
// recomputes.
static QString wordLine(int nWords)
{
    QStringList words;
    for (int i = 0; i < nWords; ++i)
        words << QStringLiteral("abcd");
    return words.join(QLatin1Char(' '));
}

static int ceilDiv(int a, int b) { return (a + b - 1) / b; }

struct WrapWindow {
    int win = 0; // the text window px the breaks must fit into
    double cw = 0.0; // the monospace cell width
    int k = 0; // units per row: the largest with k*cw <= win
    int wpr = 0; // words per row of a flush 4-letter word line
};

static WrapWindow wrapWindow(const CodeEditor* e)
{
    WrapWindow w;
    w.win = e->horizontalViewportWidth();
    w.cw = e->cellWidth();
    w.k = int(w.win / w.cw); // floor (both positive)
    w.wpr = (w.k + 1) / 5;
    return w;
}

// The wrap layer is viewport-lazy by design; every row-count expectation
// below needs the plans in place first, and the caret doors measure their
// line EAGERLY (revealAt/ensureCaretVisible) - so walking the caret down
// the document is the door-visible measurement trigger.
static void measureAllLines(CodeEditor* e)
{
    for (int l = 0; l < e->lineCount(); ++l)
        e->setPosition({l, 0});
}

// Full row-space state through the frozen v1 doors: the slot->line inverse
// and the line->first-slot map (the private totalHeight() math follows the
// same visibleLineTotal(), so the slot sum is the state's whole story).
static QString rowSpaceSnapshot(CodeEditor* e)
{
    const int vt = e->visibleLineTotal();
    QString out = QStringLiteral("total=%1").arg(vt);
    for (int s = 0; s < vt; ++s)
        out += QStringLiteral(" %1:%2").arg(s).arg(e->modelLineForVisibleIndex(s));
    for (int l = 0; l < e->lineCount(); ++l)
        out += QStringLiteral(" L%1=%2").arg(l).arg(e->visibleIndexOfModelLine(l));
    return out;
}

void TestCodeEditor::softWrapKnobIsOptionsOwnedAndDegradesHScroll()
{
    // The 14th knob follows the M19 ownership rule: editor-private doors,
    // the public door and the changed signal on options().
    QSignalSpy knobSpy(editor->options(), &CodeEditorOptions::softWrapEnabledChanged);
    QVERIFY(knobSpy.isValid());
    QVERIFY(!editor->options()->softWrapEnabled()); // default OFF (v1.6.1)

    editor->setPlainText(QString(300, QLatin1Char('z')) + QLatin1Char('\n')
                         + QStringLiteral("tail"));
    editor->grab(); // warms the geo layout (the docWidthPx_ feeder)
    QVERIFY(editor->maxHorizontalScroll() > 0); // wrap OFF: h-scroll is real
    editor->setHorizontalScrollOffset(120);
    QCOMPARE(editor->horizontalScrollOffset(), 120);

    editor->options()->setSoftWrapEnabled(true);
    QCOMPARE(knobSpy.count(), 1);
    QCOMPARE(knobSpy.at(0).at(0).toBool(), true);
    // The PLAN's degradation rule: the h-scroll doors stay but become no-ops
    // (ONE maxHorizontalScroll()==0 guard covers setter, bar, wheel, reveal).
    QCOMPARE(editor->maxHorizontalScroll(), 0);
    QCOMPARE(editor->horizontalScrollOffset(), 0); // the toggle parked it
    editor->setHorizontalScrollOffset(120);
    QCOMPARE(editor->horizontalScrollOffset(), 0);
    editor->grab(); // wrap-ON paint must not resurrect an h-scroll offset

    editor->options()->setSoftWrapEnabled(false);
    QCOMPARE(knobSpy.count(), 2);
    QVERIFY(editor->maxHorizontalScroll() > 0); // OFF: the space is back
    editor->setHorizontalScrollOffset(100);
    QCOMPARE(editor->horizontalScrollOffset(), 100);

    editor->options()->setSoftWrapEnabled(false); // M19: same-value sets silent
    QCOMPARE(knobSpy.count(), 2);
}

void TestCodeEditor::softWrapOffRowMapStaysTheV1FoldMap()
{
    // DoD tripwire (wrap-OFF byte-identical rule): toggling the knob ON and
    // OFF must leave the fold line-space map exactly as v1.6.1 answers it.
    // foldDoc's lines are ALL one-row, so with wrap ON the slot map must
    // also be door-for-door identical: the unit change is only visible when
    // a line takes more than one row.
    editor->setPlainText(foldDoc());
    editor->grab();
    const QString plainOff = rowSpaceSnapshot(editor);
    editor->foldLine(0);
    const QString folded = rowSpaceSnapshot(editor);
    QVERIFY(folded.contains(QStringLiteral(" L1=-1"))); // the v1 hidden answer
    editor->unfoldLine(0);
    const QString unfolded = rowSpaceSnapshot(editor);

    editor->options()->setSoftWrapEnabled(true);
    QCOMPARE(rowSpaceSnapshot(editor), plainOff);
    editor->foldLine(0);
    QCOMPARE(rowSpaceSnapshot(editor), folded);
    editor->unfoldLine(0);
    QCOMPARE(rowSpaceSnapshot(editor), unfolded);

    editor->options()->setSoftWrapEnabled(false);
    QCOMPARE(rowSpaceSnapshot(editor), plainOff);
    editor->foldLine(0);
    QCOMPARE(rowSpaceSnapshot(editor), folded);
    editor->unfoldLine(0);
    QCOMPARE(rowSpaceSnapshot(editor), unfolded);
}

void TestCodeEditor::softWrapRowsFillTheTextWindowExactly()
{
    // Same window both readings (same lineCount -> same gutter digits), so
    // the derived row counts must hold exactly.
    editor->setPlainText(QStringLiteral("1\n2\n3"));
    editor->options()->setSoftWrapEnabled(true);
    const WrapWindow w = wrapWindow(editor);
    QVERIFY2(w.k >= 12 && w.wpr >= 2,
             qPrintable(QStringLiteral("k=%1 wpr=%2 win=%3 cw=%4")
                            .arg(w.k)
                            .arg(w.wpr)
                            .arg(w.win)
                            .arg(w.cw)));
    QVERIFY(w.win >= w.k * w.cw); // the k boundary the breaks ride on
    QVERIFY(w.win < (w.k + 1) * w.cw);

    editor->setPlainText(wordLine(2 * w.wpr + 1) + QLatin1Char('\n')
                         + wordLine(w.wpr) + QLatin1Char('\n')
                         + wordLine(w.wpr + 1));
    measureAllLines(editor);
    // Independent arithmetic: 3 rows, 1 row, 2 rows.
    QCOMPARE(editor->visibleIndexOfModelLine(0), 0);
    QCOMPARE(editor->visibleIndexOfModelLine(1), 3);
    QCOMPARE(editor->visibleIndexOfModelLine(2), 4);
    QCOMPARE(editor->visibleLineTotal(), 6);

    QVector<int> tally(3, 0);
    for (int s = 0; s < 6; ++s)
        ++tally[editor->modelLineForVisibleIndex(s)];
    QCOMPARE(tally.at(0), 3);
    QCOMPARE(tally.at(1), 1);
    QCOMPARE(tally.at(2), 2);
}

void TestCodeEditor::softWrapUnbreakableTokenOverflowsItsRow()
{
    // PLAN §M25's never-char-break rule in numbers: a token longer than the
    // whole window gets EXACTLY one overflowing row (machine 2 clips the
    // tail; the caret motion still walks the full token).
    editor->setPlainText(QStringLiteral("x"));
    const WrapWindow w = wrapWindow(editor);
    const QString tok(w.k + 7, QLatin1Char('z')); // wider than the window
    editor->setPlainText(tok);
    editor->options()->setSoftWrapEnabled(true);
    measureAllLines(editor);
    QCOMPARE(editor->visibleLineTotal(), 1);
    QCOMPARE(editor->modelLineForVisibleIndex(0), 0);

    // Sandwiched: the neighbors break around it, the token keeps its ONE
    // row: [word row][overflow row][tail row].
    editor->setPlainText(wordLine(w.wpr) + QLatin1Char(' ') + tok
                         + QLatin1Char(' ') + QStringLiteral("end"));
    measureAllLines(editor);
    QCOMPARE(editor->visibleLineTotal(), 3);
}

void TestCodeEditor::softWrapSlotSumIdentityAndRoundTrip()
{
    editor->setPlainText(QStringLiteral("1\n2\n3\n4"));
    editor->options()->setSoftWrapEnabled(true);
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.wpr >= 2);
    editor->setPlainText(wordLine(w.wpr) + QLatin1Char('\n')
                         + wordLine(2 * w.wpr + 1) + QLatin1Char('\n')
                         + QStringLiteral("short") + QLatin1Char('\n')
                         + wordLine(3 * w.wpr + 2));
    measureAllLines(editor);
    const int rows[4] = { 1, 3, 1, 4 }; // ceil(n / wpr), independent math
    int total = 0;
    for (int l = 0; l < 4; ++l) {
        QCOMPARE(editor->visibleIndexOfModelLine(l), total); // = Σ weights above
        total += rows[l];
    }
    QCOMPARE(editor->visibleLineTotal(), total); // the slot-sum identity

    QVector<int> tally(4, 0);
    int last = -1;
    for (int s = 0; s < total; ++s) {
        const int line = editor->modelLineForVisibleIndex(s);
        ++tally[line];
        QVERIFY(line >= last); // the inverse is monotone (continuations stick)
        last = line;
    }
    for (int l = 0; l < 4; ++l)
        QCOMPARE(tally.at(l), rows[l]);

    // The v1 out-of-range contracts ride the slot space too.
    QCOMPARE(editor->visibleIndexOfModelLine(-1), -1);
    QCOMPARE(editor->visibleIndexOfModelLine(4), -1);
    QCOMPARE(editor->modelLineForVisibleIndex(-3), 0);
    QCOMPARE(editor->modelLineForVisibleIndex(total + 5), 3); // clamped

    // Turning the knob OFF restores the fold line space (v1.6.1 shape).
    editor->options()->setSoftWrapEnabled(false);
    QCOMPARE(editor->visibleLineTotal(), 4);
    for (int l = 0; l < 4; ++l)
        QCOMPARE(editor->visibleIndexOfModelLine(l), l);
}

void TestCodeEditor::w1CjkParagraphWrapsPerCluster()
{
    // GATE 6 W1's wrap axis: without a CJK break face, a Han run is ONE
    // unbreakable token and a CJK paragraph overflows as a monster row.
    // The break walk now rides the public QTextBoundaryFinder::Word (the
    // W0 lesson: trust the public ICU face) — every ideograph is its own
    // break unit, while the Latin legs of the wrap law ride UNCHANGED
    // (the v1 pins above are the before witness, byte-identical).
    editor->setPlainText(QStringLiteral("d"));
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.k >= 12 && w.wpr >= 2);
    const int cap = w.k / 2; // 2-cell clusters per row: floor(win / 2cw)
    QVERIFY(cap >= 4);
    const QString cjk(4 * cap + 1, QChar(0x6F22)); // 漢 × (4·cap+1)
    editor->setPlainText(cjk);
    editor->options()->setSoftWrapEnabled(true);
    measureAllLines(editor);
    QCOMPARE(editor->visibleLineTotal(), 5); // ceil((4cap+1)/cap) rows
    for (int s = 0; s < 5; ++s)
        QCOMPARE(editor->modelLineForVisibleIndex(s), 0);
    // Segment starts are CLUSTER edges (one unit per Han here): row k
    // starts at unit k·cap. Row 2's left edge clicks into that cluster.
    const int y2 = editor->padding() + 2 * editor->lineHeight()
                   + editor->lineHeight() / 2;
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier,
                      QPoint(editor->contentLeft() + int(0.4 * w.cw), y2));
    QCOMPARE(editor->position().col, 2 * cap); // row 2, first cell of its
                                               // first cluster
    editor->options()->setSoftWrapEnabled(false);
    QCOMPARE(editor->visibleLineTotal(), 1); // the knob-off restore rides
}

void TestCodeEditor::softWrapFoldHidesWholeWrappedLines()
{
    // One shared table (PLAN): folding removes a whole line's slot block -
    // a line's rows are never partially hidden. Counts are DERIVED from the
    // doors (c1, c2), so the 2-space indent never needs its own formula.
    editor->setPlainText(QStringLiteral("d"));
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.wpr >= 2 && w.k > 12);
    editor->setPlainText(QStringLiteral("def head:\n  ") + wordLine(4 * w.wpr)
                         + QLatin1Char('\n') + QStringLiteral("  ")
                         + wordLine(4 * w.wpr + 1) + QLatin1Char('\n')
                         + QStringLiteral("next\nlast"));
    editor->options()->setSoftWrapEnabled(true);
    editor->grab(); // the fold-cache warm-up (like the foldMap tests)
    measureAllLines(editor);
    QVERIFY(editor->isFoldable(0));

    const int s0 = editor->visibleIndexOfModelLine(0);
    const int s1 = editor->visibleIndexOfModelLine(1);
    const int s2 = editor->visibleIndexOfModelLine(2);
    const int s3 = editor->visibleIndexOfModelLine(3);
    const int s4 = editor->visibleIndexOfModelLine(4);
    const int total0 = editor->visibleLineTotal();
    const int c1 = s2 - s1; // line 1's rows
    const int c2 = s3 - s2; // line 2's rows
    QCOMPARE(s0, 0);
    QCOMPARE(s1 - s0, 1); // "def head:" is one short row
    QVERIFY(c1 >= 4); // 4*wpr indented words: >= 4 rows no matter the indent cut
    QVERIFY(c2 >= 4);
    QCOMPARE(total0, s4 + 1); // "last" ends the map with one row

    editor->foldLine(0);
    QCOMPARE(editor->visibleIndexOfModelLine(1), -1); // whole blocks vanish
    QCOMPARE(editor->visibleIndexOfModelLine(2), -1);
    QCOMPARE(editor->visibleLineTotal(), total0 - c1 - c2);
    QCOMPARE(editor->visibleIndexOfModelLine(0), 0);
    QCOMPARE(editor->visibleIndexOfModelLine(3), s3 - c1 - c2);
    QCOMPARE(editor->visibleIndexOfModelLine(4), s4 - c1 - c2);
    const QVector<int> want{ 0, 3, 4 }; // the slot walk skips the fold hole
    for (int s = 0; s < editor->visibleLineTotal(); ++s)
        QCOMPARE(editor->modelLineForVisibleIndex(s), want.value(s, -999));

    // The plans survived the fold (the zero block is a WEIGHT, not a wipe):
    // unfolding restores the exact prior map without re-measuring.
    editor->unfoldLine(0);
    QCOMPARE(editor->visibleLineTotal(), total0);
    const int pre[5] = { s0, s1, s2, s3, s4 };
    for (int l = 0; l < 5; ++l)
        QCOMPARE(editor->visibleIndexOfModelLine(l), pre[l]);
}

void TestCodeEditor::softWrapCaretRowDrivesScrollMath()
{
    // DoD numeric tripwire: in slot space a NearTop reveal is the line's
    // FIRST slot flush at the top edge, so the delta between two flush
    // reveals is exactly (slot distance) x lineHeight (padding cancels).
    QStringList lines;
    for (int i = 0; i < 30; ++i)
        lines << QStringLiteral("x");
    editor->setPlainText(lines.join(QLatin1Char('\n')));
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.wpr >= 2);
    lines.insert(30, wordLine(2 * w.wpr + 1)); // line 30 takes 3 rows
    while (lines.size() < 61)
        lines << QStringLiteral("x");
    editor->setPlainText(lines.join(QLatin1Char('\n')));
    editor->options()->setSoftWrapEnabled(true);
    const int lh = editor->lineHeight();
    const int pad = editor->padding();

    editor->revealAt({30, 0}, CodeEditor::RevealMode::NearTop);
    const int aOn = editor->verticalScrollOffset();
    editor->revealAt({31, 0}, CodeEditor::RevealMode::NearTop);
    const int bOn = editor->verticalScrollOffset();
    const int cLine = editor->visibleIndexOfModelLine(31) - editor->visibleIndexOfModelLine(30);
    QCOMPARE(cLine, 3); // the wrapped row was measured EAGERLY for the caret
    QVERIFY(aOn > 0); // the flush really scrolls (an unclamped interior line)
    QCOMPARE(aOn, editor->visibleIndexOfModelLine(30) * lh - pad);
    QCOMPARE(bOn - aOn, cLine * lh);

    // The same reveals in the wrap-OFF line space: one row apart.
    editor->options()->setSoftWrapEnabled(false);
    editor->revealAt({30, 0}, CodeEditor::RevealMode::NearTop);
    const int aOff = editor->verticalScrollOffset();
    editor->revealAt({31, 0}, CodeEditor::RevealMode::NearTop);
    const int bOff = editor->verticalScrollOffset();
    QCOMPARE(aOff, 30 * lh - pad);
    QCOMPARE(bOff - aOff, lh);
    QCOMPARE((bOn - aOn) - (bOff - aOff), (cLine - 1) * lh);
}

void TestCodeEditor::softWrapEditsAndResizeDropStalePlans()
{
    // All three staleness seams, in numbers: an IN-LINE edit drops the
    // touched line's plan (the caret door then remeasures the NEW content,
    // so the surviving counts prove the old plan really died); a NEWLINE
    // split drops both halves while the plans BELOW shift keys and stay
    // alive; a width change drops ALL plans.
    editor->setPlainText(QStringLiteral("1\n2\n3\n4\n5"));
    editor->options()->setSoftWrapEnabled(true);
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.wpr >= 2);
    const QString longLine = wordLine(2 * w.wpr + 1); // 3 rows
    editor->setPlainText(longLine + QLatin1Char('\n') + wordLine(w.wpr - 1)
                         + QLatin1Char('\n') + QStringLiteral("x\n") + longLine
                         + QLatin1Char('\n') + longLine);
    measureAllLines(editor);
    //      L0:3  L1:1  L2:1  L3:3  L4:3
    QCOMPARE(editor->visibleLineTotal(), 11);
    QCOMPARE(editor->visibleIndexOfModelLine(4), 8);

    // (a) in-line delta=0: L1 gains wpr four-letter words (wpr-1 -> 2wpr-1:
    // 2 rows, since one row holds exactly wpr of them). The plan died at the
    // seam and the caret remeasured the NEW content; had the old plan
    // survived, wpr-1 words would still say 1 row and the total 11.
    editor->insertTextAt({1, 100000}, QLatin1Char(' ') + wordLine(w.wpr)); // col clamps to EOL
    QCOMPARE(editor->visibleLineTotal(), 3 + 2 + 1 + 3 + 3);
    QCOMPARE(editor->visibleIndexOfModelLine(1), 3); // L0's plan untouched
    QCOMPARE(editor->visibleIndexOfModelLine(4), 9); // L4 alive at its own count...
    QCOMPARE(editor->visibleLineTotal() - editor->visibleIndexOfModelLine(4), 3); // ...= 3 rows

    // (b) newline split (delta=+1): cut L3 after wpr+2 words. The anchor
    // rule pins anchor=3 (lineColAt on the inserted '\n' resolves BEFORE
    // it) and lastTouched=4, so both halves fall to provisional 1 while
    // L4's plan shifts key 4 -> 5 ALIVE (its 3 rows ride the shifted key).
    // The caret lands on the new line (wpr-1 words: 1 row), measured eagerly.
    editor->insertTextAt({3, 5 * w.wpr + 10}, QStringLiteral("\n")); // after a space
    QCOMPARE(editor->lineCount(), 6);
    //      L0:3  L1:2  L2:1  L3:1  L4:1  L5:3 <- the shifted plan carries L5
    QCOMPARE(editor->visibleLineTotal(), 11);
    QCOMPARE(editor->visibleIndexOfModelLine(5), 8);
    editor->setPosition({3, 0}); // remeasure the top half: wpr+2 words -> 2 rows
    //      L0:3  L1:2  L2:1  L3:2  L4:1  L5:3
    QCOMPARE(editor->visibleLineTotal(), 12);
    QCOMPARE(editor->visibleIndexOfModelLine(4), 8);

    // (c) resize: the width watcher drops every plan - the whole document
    // falls back to the fold truth (one row per line) until the window walks.
    // The show(): Qt only delivers resizeEvent to a VISIBLE top-level (the
    // offscreen suite keeps the editor hidden, and resize events queue until
    // show) - production editors are visible, so this is the honest path.
    editor->show();
    editor->resize(700, 400);
    QCOMPARE(editor->visibleLineTotal(), 6);
    for (int l = 0; l < 5; ++l)
        QCOMPARE(editor->visibleIndexOfModelLine(l + 1) - editor->visibleIndexOfModelLine(l), 1);

    const WrapWindow w2 = wrapWindow(editor);
    QVERIFY(w2.k > w.k); // wider window, identical gutter (still one digit)
    // Same word counts, new fit: L0 2wpr+1, L1 2wpr-1, L2 "x", L3 wpr+2,
    // L4 wpr-1, L5 2wpr+1.
    const int total2 = ceilDiv(2 * w.wpr + 1, w2.wpr) + ceilDiv(2 * w.wpr - 1, w2.wpr) + 1
                       + ceilDiv(w.wpr + 2, w2.wpr) + ceilDiv(w.wpr - 1, w2.wpr)
                       + ceilDiv(2 * w.wpr + 1, w2.wpr);
    measureAllLines(editor);
    QCOMPARE(editor->visibleLineTotal(), total2);
}

// --- M25 machine 2: the row as the unit of interaction ----------------------
// The clicks, the Up/Down step and the scroll math all address ROWS through
// the same slot map machine 1 shipped. The exact-col expectations lean on
// the flush wordLine grid the fixtures already establish (4-letter words,
// single spaces, monospace cell = cellWidth exactly): a row of wpr words
// breaks at exactly 5*wpr code units, and a row-space x is an exact
// multiple of the cell width.

void TestCodeEditor::softWrapHitTestMapsClicksToRowSegments()
{
    editor->setPlainText(QStringLiteral("1\n2\n3"));
    editor->options()->setSoftWrapEnabled(true);
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.wpr >= 2 && w.k >= 12);
    const QString longLine = wordLine(2 * w.wpr + 1); // 3 rows: [5wpr, 10wpr)
    editor->setPlainText(longLine + QLatin1Char('\n') + QStringLiteral("tail"));
    measureAllLines(editor);
    QCOMPARE(editor->visibleLineTotal(), 4);
    editor->revealAt({0, 0}, CodeEditor::RevealMode::NearTop); // slot 0 flushes (clamped)
    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    const int cl = editor->contentLeft();
    const double cw = editor->cellWidth();
    const auto rowY = [&](int s) {
        return pad + s * lh - editor->verticalScrollOffset() + lh / 2;
    };

    // A click at the left edge of the SECOND row answers the break col (the
    // row's first word), and a mid-row click answers the row's own word
    // grid: 7.3 cells in is cell 7 of this row. The v1.6.1 answer for the
    // same widget x was col ~7 of the MODEL line (h-scroll was 0) — the
    // unit change made visible.
    auto p = editor->positionAt(QPoint(cl + 2, rowY(1)));
    QCOMPARE(p.line, 0);
    QCOMPARE(p.col, 5 * w.wpr);
    p = editor->positionAt(QPoint(cl + int(7.3 * cw), rowY(1)));
    QCOMPARE(p.col, 5 * w.wpr + 7);
    // The band past a row's last glyph clamps to THAT row's end — the break
    // col, which belongs to the next row (consistent with segIndexOfCol),
    // never to the model line's end two rows down (the v1 answer).
    p = editor->positionAt(QPoint(cl + w.win - 2, rowY(1)));
    QCOMPARE(p.col, 10 * w.wpr);
    // On the LAST row the row end IS the line end.
    p = editor->positionAt(QPoint(cl + w.win - 2, rowY(2)));
    QCOMPARE(p.col, longLine.size());
    // Row identity: every row's left edge equals the previous row's clamped
    // right edge (one continuous col space split between rows).
    for (int s = 1; s <= 2; ++s) {
        const int left = editor->positionAt(QPoint(cl, rowY(s))).col;
        const int right = editor->positionAt(QPoint(cl + w.win - 2, rowY(s - 1))).col;
        QCOMPARE(left, right);
    }
    // Regression guard (latent v1 crash shape): a click in the TOP PADDING
    // (y above the first row) rides the v1 clamp to row 0 — and the wrap
    // layer must never be handed a negative slot (the rowPlan guard).
    p = editor->positionAt(QPoint(cl, 0));
    QCOMPARE(p.line, 0);
    QCOMPARE(p.col, 0);
}

void TestCodeEditor::softWrapUpDownStepsVisualRowsAndColumns()
{
    editor->setPlainText(QStringLiteral("1\n2\n3"));
    editor->options()->setSoftWrapEnabled(true);
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.wpr >= 2 && w.k >= 12);
    editor->setPlainText(wordLine(2 * w.wpr + 1) + QLatin1Char('\n')
                         + wordLine(2 * w.wpr + 1) + QLatin1Char('\n')
                         + QStringLiteral("tail"));
    measureAllLines(editor);
    QCOMPARE(editor->visibleLineTotal(), 7); // 3 + 3 + 1 rows all live in the view

    // One key = one VISUAL row: from {0,0} three Downs land on the next
    // MODEL line's first row — and the row-local x (0) pins the col to the
    // row starts, i.e. the exact break cols 5wpr / 10wpr of the flush grid.
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 5 * w.wpr);
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().col, 10 * w.wpr);
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->position().col, 0);

    // Column proximity from mid-row: row-local x survives the row change
    // (2 cells in stays 2 cells in), and the Up path walks the exact same
    // cols back (the deterministic monospace grid).
    editor->setPosition({0, 5 * w.wpr + 2});
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 10 * w.wpr + 2);
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->position().col, 2);
    QTest::keyClick(editor, Qt::Key_Up);
    QCOMPARE(editor->position().col, 10 * w.wpr + 2);
    QTest::keyClick(editor, Qt::Key_Up);
    QCOMPARE(editor->position().col, 5 * w.wpr + 2); // exact round trip

    // The v1 document-edge collapses ride the slot space: up from the first
    // row stays at col 0, down from the last row flushes to the line end.
    editor->setPosition({0, 5 * w.wpr + 2});
    QTest::keyClick(editor, Qt::Key_Up); // back onto row 0: same row-local x
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 2);
    QTest::keyClick(editor, Qt::Key_Up); // document top: v1's collapse (col 0)
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 0);
    QTest::keyClick(editor, Qt::Key_Up); // and it stays pinned at the top
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 0);
    editor->setPosition({2, 2}); // "tail": the last row (slot 6)
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 2);
    QCOMPARE(editor->position().col, 4);

    // Wrap OFF the very same key is v1: one MODEL line per press, col kept.
    editor->options()->setSoftWrapEnabled(false);
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->position().col, 0);
}

void TestCodeEditor::softWrapContinuationRowScrollsIntoView()
{
    // DoD tripwire: the caret's OWN row drives the scroll — entering a
    // continuation row at the bottom edge flushes the viewport by one row,
    // while the same keys in the wrap-OFF line space do not scroll at all.
    editor->setPlainText(QStringLiteral("1\n2\n3"));
    editor->options()->setSoftWrapEnabled(true);
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.wpr >= 2);
    editor->setPlainText(wordLine(2 * w.wpr + 1) + QLatin1Char('\n')
                         + QStringLiteral("tailA\ntailB\ntailC"));
    const int pad = editor->padding();
    const int lh = editor->lineHeight();
    editor->resize(600, 2 * pad + 3 * lh); // exactly 3 rows fit
    measureAllLines(editor);
    QCOMPARE(editor->visibleLineTotal(), 6); // 3 + 1 + 1 + 1
    editor->revealAt({0, 0}, CodeEditor::RevealMode::NearTop); // slot 0 flushes
    QCOMPARE(editor->verticalScrollOffset(), 0);

    editor->setPosition({0, 0});
    // Rows 1 and 2 already live in the 3-row window: no scroll on entry.
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->verticalScrollOffset(), 0);
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->verticalScrollOffset(), 0);
    // The step into the next MODEL line sits one row below the window: v1's
    // bottom-flush formula (caretBottom + padding - height) lands exactly
    // one row further down than the flush that started the frame.
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->verticalScrollOffset(), lh - pad); // 4*lh + pad - (2*pad+3*lh)

    // The same keys in the wrap-OFF line space: the first press already
    // reaches line 1, and that line fits the window — nothing scrolls.
    editor->options()->setSoftWrapEnabled(false);
    editor->revealAt({0, 0}, CodeEditor::RevealMode::NearTop);
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->verticalScrollOffset(), 0);
}

void TestCodeEditor::softWrapFoldedRowsSkipWholeWrappedBlocks()
{
    // Fold x wrap caret stepping on ONE table: a hidden line is a zero-
    // weight whole block, so a step out of the fold header's LAST row lands
    // on the first row of the first line BELOW the hidden run — and the
    // column-proximity rule (row-local x) rides the jump. The hidden run's
    // exact row counts come from the doors (c1/c2/c3 below), never a formula.
    editor->setPlainText(QStringLiteral("1\n2\n3"));
    editor->options()->setSoftWrapEnabled(true);
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.wpr >= 2 && w.k >= 12);
    editor->setPlainText(QStringLiteral("root ") + wordLine(2 * w.wpr + 1)
                         + QLatin1Char('\n') + QStringLiteral("  one\n  ")
                         + wordLine(2 * w.wpr + 1) + QLatin1Char('\n')
                         + QStringLiteral("  three\nnext\nlast"));
    editor->grab(); // the fold-cache warm-up (like the foldMap tests)
    measureAllLines(editor);
    QVERIFY(editor->isFoldable(0));
    // Door-derived row counts (the fixture pattern of measured counts c1/c2):
    // rows0 = line 0's run; hidden = the run of rows lines 1..3 own together.
    const int rows0 = editor->visibleIndexOfModelLine(1) - editor->visibleIndexOfModelLine(0);
    const int hidden = editor->visibleIndexOfModelLine(4) - editor->visibleIndexOfModelLine(1);
    QVERIFY(rows0 >= 3); // "root " + 2wpr+1 words: the header itself wraps
    QVERIFY(hidden >= 3); // the long wrapped child guarantees a fat hidden block
    const int total0 = editor->visibleLineTotal();
    QVERIFY(editor->foldLine(0)); // hides lines 1..3 (the whole wrapped block)
    QCOMPARE(editor->visibleIndexOfModelLine(1), -1);
    QCOMPARE(editor->visibleLineTotal(), total0 - hidden);

    // Header rows: line 0 = "root " + wordLine(2wpr+1) = a flush 2wpr+2
    // word grid (prefix "root " is exactly 5 units), 3 rows. The caret
    // starts on its CONTINUATION row 1; the wrap-ON v1.6.1 world has no
    // such thing (the header was one row).
    const int cA = 5 * w.wpr + 2;
    editor->setPosition({0, cA});
    QTest::keyClick(editor, Qt::Key_Down); // header row 1 -> header row 2
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 10 * w.wpr + 2);
    QTest::keyClick(editor, Qt::Key_Down); // header row 2 -> "next" row 0
    QCOMPARE(editor->position().line, 4);
    QCOMPARE(editor->position().col, 2); // the row-local x (2 cells) rode the jump
    QTest::keyClick(editor, Qt::Key_Down); // -> "last" row 0
    QCOMPARE(editor->position().line, 5);
    QCOMPARE(editor->position().col, 2);
    // The exact round trip back over the fold gap...
    QTest::keyClick(editor, Qt::Key_Up);
    QCOMPARE(editor->position().line, 4);
    QCOMPARE(editor->position().col, 2);
    QTest::keyClick(editor, Qt::Key_Up);
    QCOMPARE(editor->position().line, 0);
    QCOMPARE(editor->position().col, 10 * w.wpr + 2);
    QTest::keyClick(editor, Qt::Key_Up);
    QCOMPARE(editor->position().col, cA);

    // Wrap OFF the fold step is v1: one model line per press, and the col
    // re-clamps to the short "next" line (no column proximity in v1).
    editor->options()->setSoftWrapEnabled(false);
    editor->setPosition({0, cA});
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 4);
    QCOMPARE(editor->position().col, 4); // re-clamped to len("next")
}

void TestCodeEditor::softWrapResizeStormStaysInsideTheEscalationBudget()
{
    // Timing note (the third timing-sensitive test, with precedent in
    // foldEndEscapesViewportParseClamp and textRangeWalkStaysPrunedMany-
    // Pieces): the real tripwire is STRUCTURAL — with lazy coverage the row
    // total can only grow by the measured head (viewport-capped: the walker
    // is aimed at lastModel + 2*rows + 8 model lines, and the width watcher
    // restarts it on every resize), so it stays O(viewport) above docLines.
    // A whole-document-per-paint implementation lands at ~5x docLines rows
    // and busts the bound deterministically — the wall-clock legs below can
    // only pass vacuously (measurement stayed bounded => paints are fast),
    // never flake red on a healthy implementation (measured margins >> the
    // observed cost on this machine in Release AND Debug).
    editor->options()->setSoftWrapEnabled(true);
    const WrapWindow w = wrapWindow(editor);
    QVERIFY(w.wpr >= 2);
    const QString wide = wordLine(4 * w.wpr + 1); // >= 5 rows at every width tried
    const int docLines = 12000;
    editor->setPlainText(QStringList(docLines, wide).join(QLatin1Char('\n')));
    const int fullTotal = 5 * docLines; // the fully-measured row count at the
                                        // seeded width (more at narrower ones)

    // First paint: eager viewport + escalation, but the escalation is
    // viewport-aimed — the measured head grows the total a little, nowhere
    // near the fully-measured 5x. The show(): resizeEvent only reaches a
    // VISIBLE top-level (same honest path as the width-watcher leg of
    // softWrapEditsAndResizeDropStalePlans).
    editor->show();
    // The overview ruler OFF for the storm's wall-clock legs: its v1 stripe
    // loop pays buffer_.offsetOfLine per stride sample, and on a ONE-PIECE
    // (loaded) document that scan is O(doc) — ~230 ms/paint measured here,
    // identical wrap-OFF (recorded as a known pre-existing cliff in PLAN,
    // its own car later). The DoD's escalation budget is about the WRAP
    // layer; with the ruler out, every paint ms belongs to wrap.
    editor->options()->setOverviewRulerEnabled(false);
    editor->grab();
    const int after1 = editor->visibleLineTotal();
    QVERIFY(after1 > docLines);                       // the head WAS measured
    QVERIFY(after1 < docLines + 6000);                // O(viewport), not O(doc)

    // The storm: 40 width jitters (any pixel delta flips the width key,
    // kills every live plan and rewinds the walker — the worst case for a
    // lazy layer) with a paint after each. Structural bound after EVERY
    // paint: the document is never fully measured mid-storm.
    QElapsedTimer t;
    int maxPaintMs = 0;
    qint64 totalMs = 0;
    for (int i = 0; i < 40; ++i) {
        t.start();
        editor->resize(600 - 12 + (i * 29) % 25, 400);
        editor->grab();
        const int ms = int(t.elapsed());
        totalMs += ms;
        maxPaintMs = std::max(maxPaintMs, ms);
        QVERIFY2(editor->visibleLineTotal() < fullTotal - 6 * 1000,
                 qPrintable(QStringLiteral("storm paint %1 fully measured: total %2 of %3")
                                .arg(i).arg(editor->visibleLineTotal()).arg(fullTotal)));
    }
    // Wall-clock legs (the escalation budget's own shape: the 8 ms walker
    // latency per paint over an O(viewport) eager head): the budgets are a
    // 5x+ margin over the MEASURED cost on this machine (Release max 17 ms,
    // Debug max 23 ms per storm paint) and 4x+ under the smallest broken
    // shape (a whole-doc re-measure is 500 ms-3 s per paint, ruler out).
    QVERIFY2(maxPaintMs < 120, qPrintable(QStringLiteral("worst storm paint %1 ms").arg(maxPaintMs)));
    QVERIFY2(totalMs < 40 * 120, qPrintable(QStringLiteral("storm total %1 ms").arg(totalMs)));

    // The map survives the storm intact: still lazily bounded at the end,
    // and the inverse map stays monotone along the sampled slots.
    QVERIFY(editor->visibleLineTotal() > docLines);   // head still measured
    QVERIFY(editor->visibleLineTotal() < fullTotal);  // ...still lazily bounded
    int last = -1;
    for (int s = 0; s < editor->visibleLineTotal(); s += 977) {
        const int line = editor->modelLineForVisibleIndex(s);
        QVERIFY2(line >= last, qPrintable(QStringLiteral("inverse map not monotone at slot %1").arg(s)));
        last = line;
    }
    QCOMPARE(editor->visibleIndexOfModelLine(0), 0);
}

// ---- M10 diff view (Gate 2, car 2 machine 2) -----------------------------
// The visible* doors are the probe: they carry the alignment-row axis, in
// MODIFIED-line space, across enter/clear, folds, the wrap knob, the
// debounce and the door rules. (The engine itself is tripwired headless in
// tst_diff; the two-column paint is machine 3.)

void TestCodeEditor::diffDoorsEnterStringFeedAndRestoreV1Map()
{
    using qmn::view::CodeDocument; // the seam tripwire looks the standalone
                                   // original up among the editor's children
    editor->setPlainText(QStringLiteral("old"));
    QCOMPARE(editor->visibleLineTotal(), 1);
    editor->setDiffDocuments(QStringLiteral("a\nX\nb\nc"),
                             QStringLiteral("a\nb\nc"), QString());
    QVERIFY(editor->isDiffMode());
    // The string door feeds BOTH sides: modified into the editor's own
    // document (through the replace machinery: caret/scroll/undo reset).
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\nb\nc"));
    QCOMPARE(editor->document()->lineCount(), 3);
    // (a,a) (X,-1) (b,b) (c,c): the deleted X is a weight-1 blank cell.
    QCOMPARE(editor->visibleLineTotal(), 4);
    editor->clearDiffDocuments();
    QVERIFY(!editor->isDiffMode());
    QCOMPARE(editor->visibleLineTotal(), 3); // the v1 map restored for free
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\nb\nc")); // mode-off keeps the text
    // The door re-opens cleanly (the lazy standalone original is re-fed):
    editor->setDiffDocuments(QStringLiteral("z"), QStringLiteral("z\nw"), QString());
    QCOMPARE(editor->visibleLineTotal(), 2); // (z,z),(-1,w)
    // The re-watch tripwire (car 2 release bug hunt): the first clear
    // DISCONNECTED this very doc (it was the then-current original), so a
    // dead seam on re-entry means the original side diffs blind forever.
    // The lazy standalone doc is findable as the editor's other CodeDocument
    // child (parenting, not attaching — the string door's contract):
    CodeDocument* orig = nullptr;
    const auto docs = editor->findChildren<CodeDocument*>();
    for (CodeDocument* d : docs)
        if (d != editor->document())
            orig = d;
    QVERIFY(orig);
    orig->setPlainText(QStringLiteral("q\nz"));
    QTest::qWait(300); // the 120 ms debounce fired the recompute...
    // ...and the NEW original text entered it: [q,z] vs [z,w] pairs the z's,
    // deleting q and inserting w around the match: 3 rows.
    QCOMPARE(editor->visibleLineTotal(), 3);
    editor->clearDiffDocuments();
}

void TestCodeEditor::diffRowAxisDoorsSpeakModifiedLines()
{
    editor->setDiffDocuments(QStringLiteral("a\nb\nc\nd"),
                             QStringLiteral("a\nX\nc\nd"), QString());
    // A 1-for-1 replacement PAIRS side-by-side (the tst_diff replaceBlock
    // golden): four rows, no blanks.
    QCOMPARE(editor->visibleLineTotal(), 4);
    QCOMPARE(editor->visibleIndexOfModelLine(0), 0);
    QCOMPARE(editor->visibleIndexOfModelLine(1), 1); // X on the paired row
    QCOMPARE(editor->visibleIndexOfModelLine(3), 3);
    QCOMPARE(editor->visibleIndexOfModelLine(4), -1); // out of range (v1 rule)
    QCOMPARE(editor->modelLineForVisibleIndex(1), 1);
    QCOMPARE(editor->modelLineForVisibleIndex(99), 3); // total clamp (v1 rule)
}

void TestCodeEditor::diffBlankSlotsResolveToNearestModifiedLine()
{
    // Middle blank (a delete INSIDE the alignment): nearest-below first.
    editor->setDiffDocuments(QStringLiteral("a\nX\nb\nc"),
                             QStringLiteral("a\nb\nc"), QString());
    QCOMPARE(editor->visibleLineTotal(), 4);
    QCOMPARE(editor->visibleIndexOfModelLine(1), 2); // "b" at slot 2 (X owns slot 1)
    QCOMPARE(editor->modelLineForVisibleIndex(1), 1); // blank cell -> the line below
    editor->clearDiffDocuments();
    // Trailing blank (a delete at the end): no line below -> nearest ABOVE.
    editor->setDiffDocuments(QStringLiteral("a\nb"), QStringLiteral("a"), QString());
    QCOMPARE(editor->visibleLineTotal(), 2);
    QCOMPARE(editor->modelLineForVisibleIndex(1), 0);
    editor->clearDiffDocuments();
}

void TestCodeEditor::diffUpDownStepsOverBlankRows()
{
    // The demo-found stall (machine 2): Up under a delete band walked the
    // fold-map's prevVisibleModelLine slot step, whose blank-cell inverse
    // (nearest modified, tie-below-first) ECHOED the current line — every
    // Up was a no-op. Consecutive blanks make it unmissable; the fix is
    // the direct modified-line neighbor walk in both step doors.
    editor->setDiffDocuments(QStringLiteral("a\nX\nY\nb"), QStringLiteral("a\nb"),
                             QString());
    QCOMPARE(editor->visibleLineTotal(), 4); // (a,a) (X,-1) (Y,-1) (b,b)
    editor->setPosition({1, 1}); // "b" col 1, under the two blank rows
    QTest::keyClick(editor, Qt::Key_Up);
    QCOMPARE(editor->position().line, 0); // over the band in one step...
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 1); // ...and Down back down as before
    editor->setPosition({0, 1});
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 1);
    QTest::keyClick(editor, Qt::Key_Up);
    QCOMPARE(editor->position().line, 0);
    // Part 2: the demo's EXACT scenario (python grammar, the blank from
    // the deleted "# old sum", caret on the modified line right under it):
    const QString original = QStringLiteral(
        "def greet(name):\n"
        "    message = f\"hello {name}\"\n"
        "    print(message)\n"
        "    return message\n"
        "\n"
        "def add(a, b):\n"
        "    # old sum\n"
        "    total = a + b\n"
        "    return total\n"
        "\n"
        "greet(\"world\")\n"
        "add(1, 2)\n");
    const QString modified = QStringLiteral(
        "def greet(name: str) -> str:\n"
        "    message = f\"hello {name}\"\n"
        "    print(message)\n"
        "    return message\n"
        "\n"
        "def add(a, b):\n"
        "    total = a + b\n"
        "    return a + b\n"
        "\n"
        "def sub(a, b):\n"
        "    return a - b\n"
        "\n"
        "greet(\"world\")\n"
        "add(1, 2)\n");
    editor->clearDiffDocuments();
    editor->setDiffDocuments(original, modified, QStringLiteral("python"));
    // (probe asserts below once the alignment/paths are pinned down)
    editor->setPosition({6, 0}); // "    total = a + b": under the band
    QTest::keyClick(editor, Qt::Key_Up);
    QCOMPARE(editor->position().line, 5); // must land on "def add(a, b):"
    QTest::keyClick(editor, Qt::Key_Down);
    QCOMPARE(editor->position().line, 6);
}

void TestCodeEditor::diffRejectsAttachedOriginalAndForeignModified()
{
    CodeEditor other;
    other.resize(300, 200);
    other.setPlainText(QStringLiteral("x"));
    editor->setPlainText(QStringLiteral("a\nb"));
    // The original must be STANDALONE — an attached doc belongs to some
    // editor's caret/undo world the diff view must never make editable:
    editor->setDiffDocuments(other.document(), editor->document(), QString());
    QVERIFY(!editor->isDiffMode());
    // A modified attached to ANOTHER editor is that editor's writable truth:
    editor->setDiffDocuments(editor->document(), other.document(), QString());
    QVERIFY(!editor->isDiffMode());
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\nb")); // NOTHING was fed
    QCOMPARE(other.toPlainText(), QStringLiteral("x"));
}

void TestCodeEditor::diffPointerDoorOriginalIsNonOwning()
{
    using qmn::view::CodeDocument; // the M25 test-file pattern
    editor->setPlainText(QStringLiteral("a\nb"));
    auto* original = new CodeDocument(); // consumer-OWNED standalone doc
    original->setPlainText(QStringLiteral("a\nX\nb"));
    editor->setDiffDocuments(original, editor->document(), QString());
    QVERIFY(editor->isDiffMode());
    QCOMPARE(editor->visibleLineTotal(), 3); // (a,a) (X,-1) (b,b)
    delete original; // the consumer drops it: the destroyed() hookup MUST
                     // clear the mode (no dangling original, no crash)
    QVERIFY(!editor->isDiffMode());
    QCOMPARE(editor->visibleLineTotal(), 2); // the v1 map, restored
    QCOMPARE(editor->toPlainText(), QStringLiteral("a\nb"));
}

void TestCodeEditor::diffFoldZeroesRowsOfHiddenModifiedLines()
{
    const QString text = QStringLiteral("h\n  a\n  b\ntail");
    editor->setDiffDocuments(text, text, QString()); // plain language: the
                                                     // indent fold is active
    QCOMPARE(editor->visibleLineTotal(), 4); // identical docs: 4 aligned rows
    QVERIFY(editor->foldLine(0)); // hides MODIFIED lines 1-2...
    QCOMPARE(editor->visibleLineTotal(), 2); // ...and with them their rows
    QCOMPARE(editor->visibleIndexOfModelLine(1), -1);
    QCOMPARE(editor->visibleIndexOfModelLine(2), -1);
    QCOMPARE(editor->visibleIndexOfModelLine(3), 1);
    QCOMPARE(editor->modelLineForVisibleIndex(1), 3);
    QVERIFY(editor->unfoldLine(0));
    QCOMPARE(editor->visibleLineTotal(), 4); // fold changes ride the table
                                             // WITHOUT a recompute (the rows
                                             // alignment never moved)
    // Fold STATE is the editor's truth across the mode boundary: the
    // restored fold map zeroes the very same lines.
    QVERIFY(editor->foldLine(0));
    editor->clearDiffDocuments();
    QVERIFY(!editor->isDiffMode());
    QCOMPARE(editor->visibleLineTotal(), 2); // the untouched v1 fold map
}

void TestCodeEditor::diffModeKeepsSoftWrapInertAndRestoresWrapMap()
{
    QStringList words;
    for (int i = 0; i < 60; ++i) // ~390 chars: many rows in a 600px window
        words << QStringLiteral("word%1").arg(i);
    const QString text = words.join(QLatin1Char(' ')) + QLatin1Char('\n')
                       + QStringLiteral("tail");
    editor->options()->setSoftWrapEnabled(true);
    editor->setPlainText(text);
    editor->grab(); // warm the walker: the wrap map covers the window
    QVERIFY2(editor->visibleLineTotal() >= 3,
             qPrintable(QStringLiteral("wrap ON: total %1").arg(editor->visibleLineTotal())));
    editor->setDiffDocuments(text, text, QString());
    // diff > wrap: ONE live row space — the axis is the 2 aligned rows and
    // the long line is NOT wrapped (the inert-wrap decision, PLAN §M10).
    QCOMPARE(editor->visibleLineTotal(), 2);
    QCOMPARE(editor->visibleIndexOfModelLine(1), 1);
    // The wrap seam kept feeding underneath; the map must come back whole:
    editor->clearDiffDocuments();
    editor->grab();
    QVERIFY2(editor->visibleLineTotal() >= 3,
             qPrintable(QStringLiteral("wrap map survived diff: total %1")
                            .arg(editor->visibleLineTotal())));
    editor->options()->setSoftWrapEnabled(false);
}

void TestCodeEditor::diffEditBurstRecomputesOnceAndKeepsCaretSlot()
{
    using qmn::view::CodeDocument; // signal-pointer spelling (the M25 pattern)
    QStringList lines;
    for (int i = 0; i < 20; ++i)
        lines << QStringLiteral("l%1").arg(i);
    const QString text = lines.join(QLatin1Char('\n'));
    editor->setDiffDocuments(text, text, QString()); // identical: 20 rows
    QCOMPARE(editor->visibleLineTotal(), 20);
    QSignalSpy edits(editor->document(), &CodeDocument::editApplied);
    editor->setPosition({0, 0});
    QTest::keyClick(editor, Qt::Key_Return); // splits line 0: +1 modified line
    QCOMPARE(editor->document()->lineCount(), 21);
    // The debounce contract (PLAN §M10): NO recompute on the key path —
    // the axis is still the previous table right after the mutation.
    QCOMPARE(editor->visibleLineTotal(), 20);
    QTest::qWait(300); // the 120 ms single-shot fires once: one recompute
    QCOMPARE(editor->visibleLineTotal(), 21); // rows: (blank original cell,
                                              // inserted mod line 0) then the
                                              // shifted pairs
    QCOMPARE(edits.count(), 1); // one primitive mutation entered the spy
    // Caret anchoring: the caret's LINE kept its slot across the swap...
    QCOMPARE(editor->position().line, 1);
    QCOMPARE(editor->visibleIndexOfModelLine(1), 1);
    // ...and the top slot is the INSERT row: its MODIFIED line (the new
    // empty line 0) is real and addressable — the blank cell is the
    // ORIGINAL side (the engine's Insert rows carry a modified line; only
    // Delete rows are blank on the modified side).
    QCOMPARE(editor->firstVisibleLine(), 0);
}

void TestCodeEditor::diffOriginalEditsAlsoTriggerRecompute()
{
    using qmn::view::CodeDocument; // the M25 test-file pattern
    auto* original = new CodeDocument(); // standalone: its OWN observer
                                         // multiplexes the edit stream
    original->setPlainText(QStringLiteral("a\nb\nc"));
    editor->setPlainText(QStringLiteral("a\nb\nc"));
    editor->setDiffDocuments(original, editor->document(), QString());
    QCOMPARE(editor->visibleLineTotal(), 3); // identical docs
    QSignalSpy spy(original, &CodeDocument::editApplied);
    original->setPlainText(QStringLiteral("a\nX\nb\nc"));
    QCOMPARE(spy.count(), 1); // the standalone feed FIRED (the header
                              // contract the diff car decided)
    QCOMPARE(editor->visibleLineTotal(), 3); // still the stale table
    QTest::qWait(300);
    QCOMPARE(editor->visibleLineTotal(), 4); // (a,a) (-1,X) (b,b) (c,c)
    delete original;
    QVERIFY(!editor->isDiffMode()); // destroyed() -> cleared
    QCOMPARE(editor->visibleLineTotal(), 3);
}

void TestCodeEditor::diffNavigationStrictEdgeNoWrap()
{
    editor->setDiffDocuments(QStringLiteral("a\n1\nb\nc\nd\ne"),
                             QStringLiteral("a\nb\nc\nd\nX\ne"), QString());
    // (a,a) (1,-1) (b,b) (c,c) (d,d) (-1,X) (e,e)
    QCOMPARE(editor->visibleLineTotal(), 7);
    editor->setPosition({0, 0});
    editor->nextChange();
    QCOMPARE(editor->position().line, 1); // the delete hunk's modified line
    editor->nextChange();
    QCOMPARE(editor->position().line, 4); // the insert hunk owns line 4 ("X")
    editor->nextChange();
    QCOMPARE(editor->position().line, 4); // past the last hunk: NO wrap-around
    editor->previousChange();
    QCOMPARE(editor->position().line, 1); // strict edge back to the first hunk
    editor->previousChange();
    QCOMPARE(editor->position().line, 1); // before the first hunk: NO wrap
}

void TestCodeEditor::diffNavChordsWalkHunksInDiffAndNoOpInPlainMode()
{
    // S1-1: the KEY SIDE of the pair (the door semantics stay M10's test
    // above). The corpus is the tour's frozen diff pair (PLAN S1-4 leg 4):
    // two replace-hunks at MODIFIED lines 1 and 3, one line apart, so the
    // strict-edge rule gets no slack — from inside hunk 1 `next` must land
    // on hunk 2, and `previous` must mirror.
    const QString original = QStringLiteral("alpha\none\nbeta\ntwo\ngamma");
    const QString modified = QStringLiteral("alpha\nONE\nbeta\nTWO\ngamma");
    editor->setDiffDocuments(original, modified, QString());
    QVERIFY(editor->isDiffMode());
    editor->setPosition({0, 0});
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0}));

    QTest::keyClick(editor, Qt::Key_F7);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0})); // hunk 1
    QTest::keyClick(editor, Qt::Key_F7);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{3, 0})); // hunk 2 (strict edge)
    QTest::keyClick(editor, Qt::Key_F7);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{3, 0})); // bottom: no wrap
    QTest::keyClick(editor, Qt::Key_F7, Qt::ShiftModifier);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0})); // mirrored
    QTest::keyClick(editor, Qt::Key_F7, Qt::ShiftModifier);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0})); // top: no wrap

    // The unclaimed-chrome half: Ctrl+F7 / Alt+F7 stay free (the fold-
    // chord masking policy) and must not even move the caret.
    QTest::keyClick(editor, Qt::Key_F7, Qt::ControlModifier);
    QTest::keyClick(editor, Qt::Key_F7, Qt::AltModifier);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{1, 0}));

    // Out of diff mode the chord is an HONEST no-op (the doors are diff-
    // gated, CodeEditor.cpp:2752/2773) — never a hunk axis over a plain
    // document, and never swallowed text either.
    editor->clearDiffDocuments();
    QVERIFY(!editor->isDiffMode());
    editor->setPosition({2, 2});
    QTest::keyClick(editor, Qt::Key_F7);
    QTest::keyClick(editor, Qt::Key_F7, Qt::ShiftModifier);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{2, 2}));
    QCOMPARE(editor->toPlainText(), modified); // nothing typed, nothing fed
}

// --- M10 machine 3 helpers ------------------------------------------------
// The ORIGINAL-column frame REBUILT from the public doors + the re-derived
// v1 inner pad (an independent reconstruction: a drift between the paint
// frame and the probe frame is a real failure, which is the point). The
// drag is the established manual press+move+release synthesis (Qt routes
// button-carrying moves to mouseMoveEvent only when they go through
// sendEvent; QTest::mouseMove carries no button state; the sendEvent
// calls are never wrapped in an assert-style macro — release builds strip
// the whole expression, events included).
static int m3Pad(CodeEditor* e) { return std::max(3, qRound(e->cellWidth())); }

struct M3Frame {
    int left, textL, textR, stripL, stripR, pad;
};
static M3Frame m3frame(CodeEditor* e)
{
    M3Frame f;
    f.pad = m3Pad(e);
    const int bpPad = e->breakpointLines().isEmpty() ? 0 : 2 * m3Pad(e);
    // GATE 7 car P (layout Y): the thin git column is the gutter's
    // leftmost strip in BOTH modes, so the flipped fold zone starts after
    // it — the probe frame re-derives the same law from public doors.
    f.left = e->padding() + e->baseMarksGutterWidth() + bpPad + e->foldZoneWidth();
    f.textL = f.left + e->diffChromeDigitsCol();
    f.textR = f.textL + e->diffChromeTextCol();
    f.stripL = f.textR;
    f.stripR = f.left + e->diffChromeWidth(); // the chrome block's right
    return f;                                 // edge == stripL + gap
}

static QPoint origTextPoint(CodeEditor* e, int slot, int col, double xNudge = 0.4)
{
    const M3Frame f = m3frame(e);
    return QPoint(f.textL + int(col * e->cellWidth() + e->cellWidth() / 2 + xNudge),
                  e->padding() + slot * e->lineHeight() + e->lineHeight() / 2);
}

static void origDrag(CodeEditor* e, const QPoint& from, const QPoint& to)
{
    const QPointF a(from), b(to);
    QMouseEvent press(QEvent::MouseButtonPress, a, a, Qt::LeftButton,
                      Qt::LeftButton, Qt::NoModifier);
    QMouseEvent move(QEvent::MouseMove, b, b, Qt::NoButton, Qt::LeftButton,
                     Qt::NoModifier);
    QMouseEvent release(QEvent::MouseButtonRelease, b, b, Qt::LeftButton,
                        Qt::NoButton, Qt::NoModifier);
    QVERIFY(QApplication::sendEvent(e, &press));
    QVERIFY(QApplication::sendEvent(e, &move));
    QVERIFY(QApplication::sendEvent(e, &release));
}

static QColor imgPixel(CodeEditor* e, int x, int y)
{
    const QImage img = e->grab().toImage();
    if (x < 0 || y < 0 || x >= img.width() || y >= img.height())
        return QColor(Qt::magenta); // out of frame: an exact-match assert
                                    // then fails loudly, never vacuously
    return img.pixelColor(x, y);
}

// car B machine B2 (the inline word wash): exact-color scans. The probes
// force theme inks FAR from every glyph/ground blend envelope (anti-
// aliased text can only produce convex combinations of glyph ink and
// the ground under it, never a third exact color), so an exact hit can
// only be the wash ground itself — and an exact MISS (count == 0) is a
// real negative, not a sampling fluke.
static int countInk(const QImage& img, const QColor& ink, int x0, int y0,
                    int x1, int y1)
{
    const QRgb rgb = ink.rgb();
    int n = 0;
    for (int y = std::max(0, y0); y < std::min(img.height(), y1); ++y)
        for (int x = std::max(0, x0); x < std::min(img.width(), x1); ++x)
            if (img.pixel(x, y) == rgb)
                ++n;
    return n;
}

static int countInk(const QImage& img, const QColor& ink)
{
    return countInk(img, ink, 0, 0, img.width(), img.height());
}

// B3 (car B): the expected wrap cut for an EXPECTED value, built by
// SIMULATING the engine's measurement walk (M25's pinning discipline —
// never read back the engine's own tables). Exact for the test docs:
// monospace (every advance is cellWidth_), break chars ' ', no tabs,
// every token fitting one row. The engine's rules re-derivable from
// measureWrap: a chunk keeps its row when its right edge fits (<= the
// window from the row origin; a strict overflow breaks); a ws run never
// starts a continuation row (the jump skips the whole run); an oversized
// first chunk on a fresh row re-enters and overflows (never triggered
// here); a ws run at the line end never opens a trailing empty row.
struct FragCut {
    QVector<int> starts; // continuation-row starts (the WrapInfo shape)
    int slotCount() const { return int(starts.size()) + 1; }
    int startOf(int f) const { return f == 0 ? 0 : starts[f - 1]; }
    int endOf(int f, int len) const
    {
        return f < int(starts.size()) ? starts[f] : len;
    }
    int fragOf(int col) const
    {
        int f = 0;
        while (f < int(starts.size()) && col >= starts[f])
            ++f;
        return f;
    }
};
static FragCut lineFragCut(CodeEditor* e, const QString& line, int width)
{
    FragCut fc;
    const double cw = e->cellWidth();
    const int n = line.size();
    int rowStart = 0;
    double ox = 0.0; // xAt(rowStart): the row origin's line-space x
    int col = 0;
    while (col < n) {
        const int chunkStart = col;
        const bool ws = line.at(col) == QLatin1Char(' ');
        do
            ++col;
        while (col < n && (line.at(col) == QLatin1Char(' ')) == ws);
        // The engine skips the fits test for the FIRST chunk of a row
        // (its chunkStart sits at the row origin: ws never pays, an
        // oversized token re-enters and overflows). A LAST chunk is not
        // exempt: a trailing token that overflows still starts its own
        // row (only a trailing WS run dangles, killed by newStart == n).
        // The test is ABSOLUTE (the engine compares xAt(col) against the
        // row origin plus the window): a continuation row gets the full
        // window from its own origin.
        const bool stays = (chunkStart == rowStart)
                           || (double(col) * cw <= ox + double(width));
        if (stays)
            continue;
        const int newStart = ws ? col : chunkStart; // ws-sticky rows
        if (newStart > rowStart && newStart < n) {
            fc.starts.push_back(newStart);
            rowStart = newStart;
            ox = newStart * cw;
            col = newStart; // the token chunk re-enters the fresh row
        }
    }
    return fc;
}

// M10 machine 3 (the two-column chrome): geometry identity, click routing,
// the ORIGINAL gesture, the copy path and the paint frames. chrome == 0
// outside diff mode is the v1 byte-identity tripwire; inside diff mode the
// numbers and the fold zone keep their exact v1 frames (the contentLeft
// delta splits into the chrome terms with ZERO slop).

void TestCodeEditor::diffChromeGeometryAndGutterOffStaysV1()
{
    editor->setPlainText(QStringLiteral("alpha\nbeta"));
    const int clV1 = editor->contentLeft();
    const int fz = editor->foldZoneWidth();
    const int gwV1 = editor->gutterWidth();
    QVERIFY(fz > 0);
    QCOMPARE(editor->foldZoneLeft(), clV1 - fz); // v1: the gutter's right edge
    QCOMPARE(editor->diffChromeWidth(), 0);

    editor->setDiffDocuments(QStringLiteral("alpha\nbeta\ngamma"),
                             QStringLiteral("alpha\nbeta"), QString());
    QVERIFY(editor->isDiffMode());
    QVERIFY(editor->diffChromeTextCol() > 0);
    const int chrome = editor->diffChromeWidth();
    QCOMPARE(chrome, editor->diffChromeDigitsCol() + editor->diffChromeTextCol()
                         + editor->diffChromeGap());
    // The whole modified column shifts right by the chrome term, and the
    // digits column keeps its v1 right alignment against textLeft - pad
    // (the exact split, no slop):
    QCOMPARE(editor->contentLeft(), clV1 + chrome);
    QCOMPARE(editor->gutterWidth(), gwV1 + chrome);
    // The fold zone flips to the gutter's LEFT CHROME EDGE — after the
    // GATE 7 car P git column, which is now the gutter's leftmost strip
    // (the pre-car "flush against the widget's own padding" is where the
    // thin git column lives). The whole frame CLOSES with zero slop: the
    // git column, the zone, the chrome block and the v1 number column tile
    // the gutter from padding_ to contentLeft():
    QCOMPARE(editor->foldZoneLeft(), editor->padding() + editor->baseMarksGutterWidth());
    QCOMPARE(editor->foldZoneLeft() + (editor->gutterWidth()
                                           - editor->baseMarksGutterWidth()),
             editor->contentLeft()); // GATE 7 car P: the git column sits
    // LEFT of the flipped zone, so the tiling spans start at padding_ + git
    // (the zone + chrome + v1 number column tile the rest, zero slop).
    // The chrome block's right edge lands exactly where the MODIFIED
    // number column (v1 digits + both pads + the problems column) begins:
    const M3Frame f = m3frame(editor);
    QCOMPARE(f.stripR + (gwV1 - fz - editor->baseMarksGutterWidth()),
             editor->contentLeft());
    QVERIFY(f.stripR > f.stripL); // the connector strip is drawable
    QVERIFY(f.textL < f.textR);   // and so is the read window

    // The 50/50 split (the live-check fix of 2026-11-17: the flat 30%
    // read window left the left half visibly NARROWER than the right
    // side): the MODIFIED text region — contentLeft() to the widget's
    // right padding — gets the same width as the read window, up to the
    // qRound slop of the halving (≤1px).
    const int T = editor->diffChromeTextCol();
    const int rightW =
        editor->width() - editor->padding() - editor->contentLeft();
    QVERIFY2(std::abs(rightW - T) <= 1,
             qPrintable(QStringLiteral("read window %1 vs modified text region %2")
                            .arg(T).arg(rightW)));
    // Both clamps stay in force at the window-size extremes (tiny windows
    // keep a readable column; giant ones never let the chrome swallow
    // the editing side): doors only, no painting in the degenerate sizes.
    const QSize sz0 = editor->size();
    editor->resize(4000, sz0.height());
    QCOMPARE(editor->diffChromeTextCol(), qRound(60 * editor->cellWidth()));
    editor->resize(120, sz0.height());
    QCOMPARE(editor->diffChromeTextCol(), qRound(12 * editor->cellWidth()));
    editor->resize(sz0);

    // Gutter Off kills the chrome (the fold zone's own switch, mirrored):
    // contentLeft == padding, the v1 Off-mode click frames stay verbatim.
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::Off);
    QCOMPARE(editor->diffChromeWidth(), 0);
    QCOMPARE(editor->contentLeft(), editor->padding());
    editor->grab();
    const QPoint mid(editor->padding() + 5,
                     editor->padding() + editor->lineHeight() / 2);
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, mid);
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 0})); // v1 click
    QVERIFY(editor->originalSelectionText().isEmpty()); // no column to select
    editor->setLineNumbersMode(CodeEditor::LineNumbersMode::On);
}

void TestCodeEditor::diffFoldZoneShiftAndChromeClickRouting()
{
    editor->setDiffDocuments(QStringLiteral("one\ntwo\nthree"), foldDoc(),
                             QString());
    editor->grab(); // warm the foldable cache (the v1 fold-test pattern)
    QVERIFY(editor->isFoldable(0)); // the MODIFIED side folds, v1 doors
    const int lh = editor->lineHeight();
    const int fz = editor->foldZoneWidth();
    const int zoneX = editor->foldZoneLeft() + fz / 2; // the shifted frame
    auto zoneY = [&](int slot) { return editor->padding() + slot * lh + lh / 2; };
    QVERIFY(editor->foldZoneLeft() < editor->contentLeft() - fz); // shifted

    // A fold-zone click in the shifted frame toggles, caret never moves.
    editor->setPosition({5, 2});
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(0)));
    QVERIFY(editor->isFolded(0));
    QVERIFY(editor->visibleLineTotal() < 6); // the hidden run zeroes its rows
    QCOMPARE(editor->position(), (qmn::view::TextPosition{5, 2}));
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(zoneX, zoneY(0)));
    QVERIFY(!editor->isFolded(0));

    // Just right of the zone sits the ORIGINAL column: the same y clicks
    // now run the chrome gesture — no fold, no caret move, no modified
    // selection; only the ORIGINAL's own selection moves.
    const int origX = editor->foldZoneLeft() + fz
                      + editor->diffChromeDigitsCol() + 5; // in the window
    QVERIFY(origX < editor->contentLeft()); // inside the gutter block
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier, QPoint(origX, zoneY(1)));
    QVERIFY(!editor->isFolded(0));
    QCOMPARE(editor->position(), (qmn::view::TextPosition{5, 2}));
    QVERIFY(!editor->hasSelection());
    QVERIFY(editor->originalSelectionText().isEmpty()); // a caret-point

    // The numbers zone keeps its v1 meaning (caret to col 0), and so does
    // the text side.
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier,
                      QPoint(editor->contentLeft() - 4, zoneY(2)));
    QCOMPARE(editor->position().line, 2);
    QCOMPARE(editor->position().col, 0);
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier,
                      caretPixel(editor, 3, 1));
    QCOMPARE(editor->position().line, 3);
    QVERIFY(editor->position().col > 0);
}

void TestCodeEditor::diffOriginalColumnGestures()
{
    editor->setDiffDocuments(QStringLiteral("one\ntwo\nthree"),
                             QStringLiteral("one\nXwo\nthree"), QString());
    editor->grab();
    editor->setPosition({0, 1}); // a caret elsewhere: untouched throughout

    // A plain click places a caret-point: no live selection ('').
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier,
                      origTextPoint(editor, 0, 0));
    QVERIFY(editor->originalSelectionText().isEmpty());
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));

    // Drag selects the ORIGINAL span (inclusive-start, exclusive-end); row
    // 1 of this diff is the paired replace row, ORIGINAL line "two".
    origDrag(editor, origTextPoint(editor, 0, 0), origTextPoint(editor, 1, 3));
    QCOMPARE(editor->originalSelectionText(), QStringLiteral("one\ntwo"));

    // Shift+click extends from the selection's ANCHOR (the drag's start
    // stayed (0,0); only the far end moves) — the v1 shift-click rule, so
    // this backward shift shrinks the span to "o", exactly like the
    // modified side would.
    QTest::mouseClick(editor, Qt::LeftButton, Qt::ShiftModifier,
                      origTextPoint(editor, 0, 1));
    QCOMPARE(editor->originalSelectionText(), QStringLiteral("o"));

    // A plain click collapses (the selection dies, '' again).
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier,
                      origTextPoint(editor, 2, 2));
    QVERIFY(editor->originalSelectionText().isEmpty());
    // Shift from a bare caret-point extends v1-style (back to the top).
    QTest::mouseClick(editor, Qt::LeftButton, Qt::ShiftModifier,
                      origTextPoint(editor, 0, 0));
    QCOMPARE(editor->originalSelectionText(), QStringLiteral("one\ntwo\nth"));

    // Chained double-clicks in the read window run the v1 chain in
    // ORIGINAL space (word -> whole line + newline -> block growth; QTest
    // stamps synthetic events 0 = chained).
    const QPoint p = origTextPoint(editor, 1, 1);
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->originalSelectionText(), QStringLiteral("two"));
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->originalSelectionText(), QStringLiteral("two\n"));
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->originalSelectionText(), QStringLiteral("two\nthree"));
    // The 4th grows again; at the document bottom the direction FLIPS and
    // the block keeps growing from the other end (v1's edge rule).
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->originalSelectionText(), QStringLiteral("one\ntwo\nthree"));

    // A far re-press kills the chain (fresh word, v1 x-slop rule).
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier,
                      origTextPoint(editor, 2, 3));
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier,
                       origTextPoint(editor, 2, 1));
    QCOMPARE(editor->originalSelectionText(), QStringLiteral("three"));

    // The modified caret never moved, and the modified selection never
    // happened: the ORIGINAL is a different space entirely.
    QCOMPARE(editor->position(), (qmn::view::TextPosition{0, 1}));
    QVERIFY(!editor->hasSelection());
}

void TestCodeEditor::diffOriginalSelectionReadOnlyAndDropped()
{
    editor->setDiffDocuments(QStringLiteral("keep"), QStringLiteral("mod"),
                             QString());
    editor->grab();
    const QPoint p = origTextPoint(editor, 0, 1);

    // A typed key DROPS the original selection and edits the MODIFIED
    // side only (the read side carries no verbs).
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QCOMPARE(editor->originalSelectionText(), QStringLiteral("keep"));
    QTest::keyClick(editor, Qt::Key_Z);
    QVERIFY(editor->originalSelectionText().isEmpty());
    QCOMPARE(editor->toPlainText(), QStringLiteral("zmod"));

    // A click on the modified TEXT drops it too (and places the caret).
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QVERIFY(!editor->originalSelectionText().isEmpty());
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier,
                      caretPixel(editor, 0, 1));
    QVERIFY(editor->originalSelectionText().isEmpty());
    QCOMPARE(editor->position().line, 0);

    // A modified-side Ctrl+A does not reach the original: the original
    // buffer is byte-identical, its selection stays empty.
    const auto docs = editor->findChildren<qmn::view::CodeDocument*>();
    qmn::view::CodeDocument* orig = nullptr;
    for (qmn::view::CodeDocument* d : docs)
        if (d != editor->document())
            orig = d;
    QVERIFY(orig);
    QCOMPARE(orig->toPlainText(), QStringLiteral("keep"));
    QTest::keyClick(editor, Qt::Key_A, Qt::ControlModifier);
    QVERIFY(editor->hasSelection()); // the MODIFIED side selected
    QVERIFY(editor->originalSelectionText().isEmpty());
    QCOMPARE(orig->toPlainText(), QStringLiteral("keep"));

    // clearDiffDocuments drops everything with the state (and the
    // ORIGINAL door goes permanently quiet).
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QVERIFY(!editor->originalSelectionText().isEmpty());
    editor->clearDiffDocuments();
    QVERIFY(editor->originalSelectionText().isEmpty());
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QVERIFY(editor->originalSelectionText().isEmpty());
}

void TestCodeEditor::diffOriginalCopyCutClipboardRouting()
{
    using qmn::view::CodeDocument; // the M25 test-file pattern
    QApplication::clipboard()->clear();
    editor->setDiffDocuments(QStringLiteral("keep"), QStringLiteral("mod"),
                             QString());
    editor->grab();
    const QPoint p = origTextPoint(editor, 0, 1);

    // Ctrl+C reads the live ORIGINAL selection (the ONLY exit).
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QTest::keyClick(editor, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("keep"));
    QVERIFY(!editor->hasSelection()); // the modified side never selected

    // Ctrl+X NEVER cuts the ORIGINAL: cut() drops the live original
    // selection first, then the v1 verb runs on the MODIFIED side — the
    // caret-only cut takes the whole (modified) line, clipboard without
    // the newline. The ORIGINAL document is untouched by any of it.
    CodeDocument* origDoc = nullptr;
    for (CodeDocument* d : editor->findChildren<CodeDocument*>())
        if (d != editor->document())
            origDoc = d; // the string door's lazy editor-owned standalone
    QVERIFY(origDoc);
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QTest::keyClick(editor, Qt::Key_X, Qt::ControlModifier);
    QCOMPARE(origDoc->toPlainText(), QStringLiteral("keep")); // untouchable
    QVERIFY(editor->originalSelectionText().isEmpty()); // the cut dropped it
    QCOMPARE(editor->toPlainText(), QString()); // the modified line was cut
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("mod")); // the v1 line-cut rode the modified side

    // Re-enter diff mode, then a MODIFIED-side selection copies v1-style
    // while no original selection is live (the selection focus rule).
    editor->setDiffDocuments(QStringLiteral("keep"), QStringLiteral("mod"),
                             QString());
    QTest::mouseClick(editor, Qt::LeftButton, Qt::NoModifier,
                      caretPixel(editor, 0, 0));
    QVERIFY(editor->originalSelectionText().isEmpty()); // the click dropped it
    QTest::keyClick(editor, Qt::Key_End, Qt::ShiftModifier);
    QVERIFY(editor->hasSelection());
    QTest::keyClick(editor, Qt::Key_C, Qt::ControlModifier);
    QCOMPARE(QApplication::clipboard()->text(QClipboard::Clipboard),
             QStringLiteral("mod"));

    // Paste drops the original selection and pastes the CLIPBOARD (never
    // the live original text): the read side carries no verbs at all. The
    // caret sits at the MODIFIED line's end, so the clipboard rides in.
    QTest::mouseDClick(editor, Qt::LeftButton, Qt::NoModifier, p);
    QVERIFY(!editor->originalSelectionText().isEmpty());
    editor->setPosition({0, 3}); // a programmatic move rides the MODIFIED side
    QTest::keyClick(editor, Qt::Key_V, Qt::ControlModifier);
    QVERIFY(editor->originalSelectionText().isEmpty());
    QCOMPARE(editor->toPlainText(), QStringLiteral("modmod"));
}

void TestCodeEditor::diffChromePaintPixels()
{
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();
    const QColor base(1, 2, 3);
    const QColor modBand(4, 5, 6);
    const QColor conn(7, 8, 9);
    const QColor mark(10, 11, 12);
    const QColor delInk(13, 14, 15);
    th->setColor(Theme::Role::Base, base);
    th->setColor(Theme::Role::DiffAddedBand, QColor(16, 17, 18));
    th->setColor(Theme::Role::DiffModifiedBand, modBand);
    th->setColor(Theme::Role::DiffConnectorFill, conn);
    th->setColor(Theme::Role::DiffChangeGutterMark, mark);
    th->setColor(Theme::Role::DiffDeletedMarker, delInk);

    // A 1-for-1 replace (tst_diff's paired-row golden): band + connector +
    // mark on row 0, a plain row below.
    editor->setDiffDocuments(QStringLiteral("one\ntwo"),
                             QStringLiteral("uno\ntwo"), QString());
    editor->grab();
    const M3Frame f = m3frame(editor);
    const int lh = editor->lineHeight();
    const int yR0 = editor->padding();
    const int yR1 = editor->padding() + lh;

    auto inkNear = [&](int x, int yTop, const QColor& ink) {
        // GATE 8 portability (2027-01-02, measured): an exact-equality
        // glyph probe is a COVERAGE probe in disguise. This slot's ink
        // is FIXED (200,201,202) over the near-black (1,2,3) ground -
        // palette-free - and it still died on the ubuntu font: DejaVu
        // Mono at this size has NO fully-covered pixel on the "one"
        // stems (host JetBrainsMono and arch Noto both do). So accept a
        // pixel within 2/3 of the ink-to-ground distance per channel
        // (coverage >= 1/3): the ground sits at distance ~199 (span is
        // 132 - out), and every OTHER fixed role ink of this slot
        // (4..18) stays distance >= 182 away - out by the same span.
        // The control that proved the teeth died first as a HARNESS
        // defect: the first control run edited both inkNear lambdas but
        // only executed the slot whose probe is thick-stroked - a
        // verdict about the slot list, not the pins (the mutation law:
        // a control must run the slot that CONSUMES the mutation).
        const QColor ground(1, 2, 3); // this slot's OWN overridden Base
        const int spanR = qMax(2, qAbs(ink.red() - ground.red()) * 2 / 3);
        const int spanG = qMax(2, qAbs(ink.green() - ground.green()) * 2 / 3);
        const int spanB = qMax(2, qAbs(ink.blue() - ground.blue()) * 2 / 3);
        const QImage img = editor->grab().toImage();
        for (int y = yTop; y < yTop + lh; ++y)
            for (int xx = std::max(0, x - 4); xx <= x + 4; ++xx)
                if (xx < img.width() && y < img.height()) {
                    const QColor c = img.pixelColor(xx, y);
                    if (qAbs(c.red() - ink.red()) <= spanR
                        && qAbs(c.green() - ink.green()) <= spanG
                        && qAbs(c.blue() - ink.blue()) <= spanB)
                        return true;
                }
        return false;
    };

    // The chrome ground: opaque Base across the whole block (any v1
    // current-line/highlight bleed is overpainted — the read side has its
    // own frame). Sampled where no glyph can be: the read window's empty
    // right tail, and the gap strip on an UNCHANGED row (no connector, no
    // hatch, no mark there).
    QCOMPARE(imgPixel(editor, f.textR - 3, yR0 + lh / 2), base);
    QCOMPARE(imgPixel(editor, f.stripL + 1, yR1 + lh / 2), base);
    // THE REGRESSION TRIPWIRE (the live-check catch of 2026-11-17): the
    // ORIGINAL text is actually inked inside the read window. QTextLine::
    // draw's pos is the layout TOP-LEFT (the engine adds line.y()+ascent
    // itself — the v1 text-loop comment); a baseline anchor there slid
    // every chrome line one ascent down, and the row clip ate it whole:
    // the window stayed an empty ground strip while every numeric and
    // geometry door stayed green. Default-theme chrome ink rides the
    // palette, so force a fixed GutterDigits color for the sample.
    const QColor chromeInk(200, 201, 202);
    th->setColor(Theme::Role::GutterDigits, chromeInk);
    editor->grab();
    QVERIFY2(inkNear(f.textL + 4, yR0, chromeInk),
             "no ORIGINAL glyphs in the read window");
    // The MODIFIED band of the replace row (the number column's cell,
    // right of the chrome block); the unchanged row below carries NO band.
    QCOMPARE(imgPixel(editor, f.stripR + 2, yR0 + lh / 2), modBand);
    QCOMPARE(imgPixel(editor, f.stripR + 2, yR1 + lh / 2), base);
    // The connector wedge fills the gap strip on the paired hunk's rows.
    QVERIFY(inkNear(f.stripL + (f.stripR - f.stripL) / 2, yR0, conn));
    // The change mark at the strip's right edge (replace rows).
    QCOMPARE(imgPixel(editor, f.stripR - 1, yR0 + lh / 2), mark);
    // The fold-zone column (left of the chrome block) is NOT banded and
    // NOT covered by the chrome's opaque ground (the ground starts at the
    // chrome block's left edge): it rides the v1 passes verbatim — the
    // current-line wash on the caret's row, plain Base below. The test
    // theme is Default (only Base is overridden), so the wash is the
    // documented fallback ink: Text@30 — offscreen's Text role is
    // #1F2021, and over the black widget ground it composites to that
    // same RGB, exactly what the probe measured.
    QCOMPARE(imgPixel(editor, editor->foldZoneLeft() + 1, yR0 + lh / 2),
             QColor(0x1F, 0x20, 0x21));
    QCOMPARE(imgPixel(editor, editor->foldZoneLeft() + 1, yR1 + lh / 2),
             base);

    // A pure delete: the hatch rides the BLANK MODIFIED cell, and the
    // ORIGINAL text column stays plain ground right beside it.
    editor->clearDiffDocuments();
    editor->setDiffDocuments(QStringLiteral("one\ntwo\nthree"),
                             QStringLiteral("one\nthree"), QString());
    editor->grab();
    const M3Frame g = m3frame(editor);
    const int yDel = editor->padding() + lh; // the (two,-1) blank row
    QVERIFY(inkNear(g.stripR + 6, yDel, delInk)); // the 45-deg hatch
    QCOMPARE(imgPixel(editor, g.textR - 3, yDel + lh / 2), base); // the
                                                                  // read
    // window's empty tail stays plain chrome ground beside the hatch.

    th->clearColor(Theme::Role::Base);
    th->clearColor(Theme::Role::DiffAddedBand);
    th->clearColor(Theme::Role::DiffModifiedBand);
    th->clearColor(Theme::Role::DiffConnectorFill);
    th->clearColor(Theme::Role::DiffChangeGutterMark);
    th->clearColor(Theme::Role::DiffDeletedMarker);
    th->clearColor(Theme::Role::GutterDigits);
}

void TestCodeEditor::diffOriginalChromeSyntaxHighlight()
{
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();
    const QColor kwInk(10, 220, 10);
    const QColor strInk(20, 20, 220);
    th->setTokenColor(CodeEditor::TokenKind::Keyword, kwInk);
    th->setTokenColor(CodeEditor::TokenKind::String, strInk);

    // The ORIGINAL rides an EXTERNAL standalone doc (the non-owning
    // pointer door). D4: the chrome has NO engine of its own — its ink
    // rides the parse the ORIGINAL document owns. Two faces of the same
    // rule are pinned here: the NO-CLOBBER face (a caller-supplied
    // document with no parse of its own inks PLAIN: the diff widget
    // never writes a language into a document it does not own) and the
    // BORROW face (give that document a parse the honest way — a view
    // of its own naming the language — and the chrome inks through it,
    // live-edited from that document's own doors).
    qmn::view::CodeDocument doc;
    doc.setPlainText(QStringLiteral("def f():\n    return \"hi\""));
    editor->setPlainText(QStringLiteral("def f():\n    return \"ho\""));
    editor->setDiffDocuments(&doc, editor->document(), QStringLiteral("python"));
    QVERIFY(editor->isDiffMode());
    editor->grab();
    QVERIFY2(!doc.existingParse(),
             "beginDiffMode wrote a parse into a document it does not own");
    const M3Frame f = m3frame(editor);
    const int lh = editor->lineHeight();
    const int yR0 = editor->padding();
    const int yR1 = editor->padding() + lh;

    auto inkNear = [&](int x, int yTop, const QColor& ink) {
        const QImage img = editor->grab().toImage();
        for (int y = yTop; y < yTop + lh; ++y)
            for (int xx = std::max(0, x - 4); xx <= x + 4; ++xx)
                if (xx < img.width() && y < img.height()
                    && img.pixelColor(xx, y) == ink)
                    return true;
        return false;
    };
    // GATE 8 portability NOTE: exact equality HERE was measured green
    // on host + ubuntu + arch (these saturated inks have fully-covered
    // pixels in every font of the fleet) - unlike the coverage-tolerant
    // probe in diffChromePaintPixels, where the thin-stroke face is real.
    auto inkInRow = [&](int yTop, const QColor& ink) {
        // Bounded to the CHROME read window [f.textL, f.textR]: the same
        // row band carries the MODIFIED side too, and its ink is live —
        // scanning the full row would find it (the pin speaks the
        // ORIGINAL side only).
        const QImage img = editor->grab().toImage();
        for (int y = yTop; y < yTop + lh; ++y)
            for (int xx = f.textL - 4; xx <= f.textR; ++xx)
                if (xx >= 0 && xx < img.width() && y < img.height()
                    && img.pixelColor(xx, y) == ink)
                    return true;
        return false;
    };

    // NO-CLOBBER face: the ORIGINAL rows paint plain (the MODIFIED side
    // keeps its ink — the session's language went to the document the
    // diff view DOES own).
    QVERIFY2(!inkInRow(yR0, kwInk),
             "an unparsed external ORIGINAL was inked by a borrowed language");

    // BORROW face: a view of the external document's own (the D2 attach
    // ctor) names the language — THAT is what creates the document's
    // parse. The chrome borrows it from then on: `def` (row 0, cols
    // 0..2) rides Keyword...
    CodeEditor borrowed(&doc);
    borrowed.setLanguage(QStringLiteral("python"));
    QVERIFY(doc.existingParse());
    QVERIFY2(inkNear(f.textL + 6, yR0, kwInk),
             "no Keyword ink on the ORIGINAL's def in the read window");
    // ...and the literal (row 1's `return "hi"`, cols 11..14) rides
    // String.
    QVERIFY2(inkNear(f.textL + int(12.5 * editor->cellWidth()), yR1, strInk),
             "no String ink on the ORIGINAL's literal in the read window");

    // The live seam: edit the ORIGINAL through its OWN document door —
    // the document's parse rides the buffer's core observer list
    // DIRECTLY (D4: the editApplied -> chrome-engine onEdit relay is
    // gone; only the debounce signal leg remains), the debounce
    // recomputes the rows, and the NEXT paint re-colors the NEW text
    // (a parse left stale would keep painting the OLD text's roles: the
    // `if` cell would carry plain ink, not Keyword).
    doc.setPlainText(QStringLiteral("if x == 1:\n    pass"));
    QTest::qWait(300); // the 120 ms diff debounce fires the recompute
    QVERIFY2(inkNear(f.textL + 3, yR0, kwInk),
             "chrome highlight not refreshed after an ORIGINAL edit");

    // Session close releases the chrome's BORROW window from the foreign
    // parse (the parse itself belongs to the document and stays).
    editor->clearDiffDocuments();
    QVERIFY(doc.existingParse());

    th->clearTokenColor(CodeEditor::TokenKind::Keyword);
    th->clearTokenColor(CodeEditor::TokenKind::String);
}

// car B machine B2 (PLAN §GATE 3 / car B): the inline word wash. The
// probe inks are forced off the AA blend envelope (see countInk): the
// default-theme glyph inks are near-gray, so every anti-aliased blend
// pixel keeps the ground's channel deltas — the wash inks carry huge
// deltas and can only appear as EXACT opaque fills. The token geometry
// is golden: "alpha " is the equal token prefix, "beta" [6,10) is the
// deleted span, "gamma" [6,11) the inserted one.
void TestCodeEditor::diffInlineWordWashPixels()
{
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();
    const QColor base(1, 2, 3);
    const QColor addedWord(250, 12, 7);
    const QColor deletedWord(9, 250, 21);
    th->setColor(Theme::Role::Base, base);
    th->setColor(Theme::Role::DiffAddedWord, addedWord);
    th->setColor(Theme::Role::DiffDeletedWord, deletedWord);

    editor->setDiffDocuments(QStringLiteral("alpha beta\nkeep"),
                             QStringLiteral("alpha gamma\nkeep"), QString());
    editor->grab();
    const QImage img = editor->grab().toImage();
    const M3Frame f = m3frame(editor);
    const int lh = editor->lineHeight();
    const int yR0 = editor->padding();
    const double cw = editor->cellWidth();
    const int textL = editor->contentLeft();

    // MODIFIED column (the text zone; the v1 band rides the NUMBER cell
    // only — the word wash is the text zone's whole inline story): the
    // wash exists INSIDE the inserted word's cell window and never in
    // the equal prefix's window on the same row (the prefix window also
    // covers the inter-word space cell, col 5: exact-color negatives read
    // the ground there without naming it — the caret row's current-line
    // blend ground would make a positive ground assert mechanism-dependent).
    QVERIFY2(countInk(img, addedWord, textL + int(6 * cw), yR0,
                      textL + int(11 * cw) + 1, yR0 + lh) > 0,
             "no inserted-word wash on the modified row");
    QCOMPARE(countInk(img, addedWord, textL, yR0, textL + int(6 * cw), yR0 + lh), 0);
    // The equal row below carries NO wash anywhere across the frame (the
    // pass skips equal pairs; the row is not even kind 0).
    QCOMPARE(countInk(img, addedWord, 0, yR0 + lh, img.width(), yR0 + 2 * lh), 0);

    // ORIGINAL column (the chrome ground is OPAQUE Base — v1-pinned — so
    // the space cell right by the span can be probed exactly): the
    // deleted wash inside "beta", the equal prefix window clean, the
    // space cell at col 5 exactly Base.
    QVERIFY2(countInk(img, deletedWord, f.textL + int(6 * cw), yR0,
                      f.textL + int(10 * cw) + 1, yR0 + lh) > 0,
             "no deleted-word wash on the original row");
    QCOMPARE(countInk(img, deletedWord, f.textL, yR0, f.textL + int(6 * cw), yR0 + lh), 0);
    QCOMPARE(imgPixel(editor, f.textL + int(5 * cw + cw / 2.0), yR0 + lh / 2), base);
    QCOMPARE(countInk(img, deletedWord, 0, yR0 + lh, img.width(), yR0 + 2 * lh), 0);

    // The whole wash story is diff-mode ink: clearing the session drops
    // it even though the role overrides stay set (a stray row-kind gate
    // outside diff mode would keep painting exact wash pixels here).
    editor->clearDiffDocuments();
    const QImage cleared = editor->grab().toImage();
    QCOMPARE(countInk(cleared, addedWord), 0);
    QCOMPARE(countInk(cleared, deletedWord), 0);
}

void TestCodeEditor::diffInlineWashSkipsPureInsertDeleteRows()
{
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();
    th->setColor(Theme::Role::Base, QColor(1, 2, 3));
    th->setColor(Theme::Role::DiffAddedBand, QColor(16, 17, 18));
    th->setColor(Theme::Role::DiffAddedWord, QColor(250, 12, 7));
    th->setColor(Theme::Role::DiffDeletedWord, QColor(9, 250, 21));
    th->setColor(Theme::Role::DiffDeletedMarker, QColor(13, 14, 15));
    th->setColor(Theme::Role::DiffConnectorFill, QColor(7, 8, 9));

    // The unambiguous delete+insert shape (the equal line "keep me" is
    // the ONLY common line — a replace reading would cost strictly more
    // edits, and the edit-count-minimal frame is what LineDiff's oracle
    // tests pin): rows delete/equal/insert, no PAIR to inline anywhere.
    // The v1 band/hatch/connector chrome must stay fully painted (the
    // scene is live) while both wash inks stay absent.
    editor->setDiffDocuments(QStringLiteral("solo one\nkeep me"),
                             QStringLiteral("keep me\nadded two"), QString());
    const QImage img = editor->grab().toImage();
    QVERIFY(countInk(img, QColor(16, 17, 18)) > 0); // the insert row's band
    QVERIFY(countInk(img, QColor(13, 14, 15)) > 0); // the delete hatch
    QVERIFY(countInk(img, QColor(7, 8, 9)) > 0);    // the hunk's connector wedges
    QCOMPARE(countInk(img, QColor(250, 12, 7)), 0);
    QCOMPARE(countInk(img, QColor(9, 250, 21)), 0);
}

void TestCodeEditor::diffInlinePassCapsLeaveLowerRowsBareBand()
{
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();
    const QColor modBand(4, 5, 23); // b-r delta 19: off every gray-glyph AA
    const QColor addedWord(250, 12, 7); // blend line off the Base ground (delta 2)
    th->setColor(Theme::Role::DiffModifiedBand, modBand);
    th->setColor(Theme::Role::DiffAddedWord, addedWord);

    // 600 replace pairs (the line engine's auto budget 2048 stays clear
    // at 1200 line edits), more than the view's inline pass cap (400,
    // CodeEditor's private constants). Pair order IS row order, so the
    // cap leaves the LOWER rows uncached: the top of the document washes,
    // the bottom stays plain-inked rows over the full v1 band chrome —
    // coarse but valid, never a half-washed row.
    QString orig, mod;
    for (int i = 0; i < 600; ++i) {
        if (i) { orig += QLatin1Char('\n'); mod += QLatin1Char('\n'); }
        orig += QStringLiteral("t%1 one").arg(i);
        mod += QStringLiteral("t%1 two").arg(i);
    }
    editor->setDiffDocuments(orig, mod, QString());
    editor->grab();
    const QImage top = editor->grab().toImage();
    const int lh = editor->lineHeight();
    const int yR0 = editor->padding();
    const double cw = editor->cellWidth();
    const int textL = editor->contentLeft();
    // Row 0 (inside the cap): "t0" rides cols 0..1, the space col 2, the
    // changed word "one"/"two" cols 3..5 — the wash is exactly there.
    QVERIFY2(countInk(top, addedWord, textL + int(3 * cw), yR0,
                      textL + int(6 * cw) + 1, yR0 + lh) > 0,
             "the first replace rows did not get the inline wash");

    // Jump to the document end: every VISIBLE row is past the cap — the
    // wash inks vanish WHOLE (the rows stay banded + marked: the band
    // chrome is unconditional per kind, existence-scanned across the
    // number cells so digit glyphs and row clipping cannot bite).
    QTest::keyClick(editor, Qt::Key_End, Qt::ControlModifier);
    const QImage bottom = editor->grab().toImage();
    QCOMPARE(countInk(bottom, addedWord), 0);
    const M3Frame f = m3frame(editor);
    QVERIFY(countInk(bottom, modBand, f.stripR, 0, editor->contentLeft(),
                     bottom.height()) > 0);
}

// B3 (car B): the wrap knob is LIVE inside diff mode. The row axis is
// weighted (max of the two sides' fragment counts), both sides' clicks
// ride their own fragments, the inline wash cuts at the fragment break,
// and the original-selection hairline spans the whole ROW. Every pin
// below keeps its wrap-OFF twin: the same v1 tripwires above stay green
// byte-for-byte.

void TestCodeEditor::diffWrapKnobInsideDiffWeightsTheRowAxis()
{
    // The knob flips the axis from alignment rows (weight 1) to WEIGHTED
    // runs; the total stays HONEST — unmeasured rows are provisional-1
    // (M25's discipline) and the paint's eager window coverage grows it
    // monotonically to the measured truth. Wrap OFF restores the v1 axis
    // exactly (the plans free, the weighted keys vanish).
    const QString long9 = wordLine(9);
    const QString short3 = wordLine(3);
    const QString mod = QStringLiteral("keep0\n") + long9 + QStringLiteral("\nkeep2");
    const QString orig = QStringLiteral("keep0\n") + short3 + QStringLiteral("\nkeep2");
    editor->setDiffDocuments(orig, mod, QString());
    const int modW = editor->horizontalViewportWidth(); // the MOD window:
                                                        // stable under the
                                                        // knob (chrome is
                                                        // there either way)
    const int origW = editor->diffChromeTextCol();      // the READ window
    QVERIFY(modW > 0 && origW > 0);
    const FragCut mc = lineFragCut(editor, long9, modW);
    const FragCut oc = lineFragCut(editor, short3, origW);
    const int w = std::max(mc.slotCount(), oc.slotCount());
    // (The wrap table TRAILS the diff table while the mode is live: the
    // walkers are row-keyed, so the tail lines' plans arrive with the
    // paint. Only the MIDDLE line's weight is pinned here — the keep
    // rows are measured eagerly with their short 1-slot plans.)
    QVERIFY2(mc.slotCount() >= 2, "the 9-word line does not wrap in the mod window");
    QCOMPARE(editor->visibleLineTotal(), 3); // the weight-1 alignment axis

    editor->options()->setSoftWrapEnabled(true);
    QCOMPARE(editor->visibleLineTotal(), 3); // provisional-1: nothing measured
    editor->grab(); // prepareDiffWrapWindow: eager coverage of the window
    const int tail = 2 + w; // the fully-measured expectation
    QVERIFY2(editor->visibleLineTotal() >= std::min(2, w) + 1 + 1
                 && editor->visibleLineTotal() <= tail,
             "the weighted total grew outside the honest provisional band");
    QCOMPARE(editor->visibleIndexOfModelLine(0), 0);
    QCOMPARE(editor->visibleIndexOfModelLine(1), 1);
    if (editor->visibleLineTotal() == tail) // the tail lines' plans have
        QCOMPARE(editor->visibleIndexOfModelLine(2), 1 + w); // arrived (or
    QCOMPARE(editor->modelLineForVisibleIndex(0), 0);
    QCOMPARE(editor->modelLineForVisibleIndex(w), 1); // last slot of the run
    QCOMPARE(editor->modelLineForVisibleIndex(1 + w), 2);

    // The mirror image: now the ORIGINAL side wraps deeper (the weight
    // is a max over BOTH sides, not a mod-only rule).
    editor->setDiffDocuments(mod, orig, QString());
    const FragCut mc2 = lineFragCut(editor, short3, modW);
    const FragCut oc2 = lineFragCut(editor, long9, origW);
    const int w2 = std::max(mc2.slotCount(), oc2.slotCount());
    QVERIFY2(oc2.slotCount() >= 2, "the 9-word line does not wrap in the read window");
    QCOMPARE(editor->visibleLineTotal(), 3); // the plans died with the rows:
    editor->grab(); // provisional-1 again, then the measured weighted run
    QCOMPARE(editor->visibleLineTotal(), 2 + w2);
    QCOMPARE(editor->modelLineForVisibleIndex(w2), 1);
    QCOMPARE(editor->visibleIndexOfModelLine(2), 1 + w2);

    editor->options()->setSoftWrapEnabled(false);
    QCOMPARE(editor->visibleLineTotal(), 3);
    QCOMPARE(editor->visibleIndexOfModelLine(2), 2);
    editor->grab();
    QCOMPARE(editor->visibleLineTotal(), 3); // the axis re-keyed back, paint
                                             // stable
}

void TestCodeEditor::diffWrapOriginalFragmentClicksSelectTheirFragments()
{
    // The read column wraps WITH the knob: the slot index INSIDE the
    // weighted row is the original line's fragment number; each click
    // rides that fragment's own origin, and the band right of a row's
    // last glyph clamps to the FRAGMENT end (the M25 rule mirrored onto
    // the read side), never to the model line's end rows below.
    const QString origLine = wordLine(24); // 119 units: the read window
                                           // (257px ~ 30.6 cells) puts it
                                           // on 4 fragments
    // GATE 7 car P (layout Y): the two new chrome columns (git + problems)
    // cost the read window 2 inner pads. The fixture's fragment arithmetic
    // is pinned at the pre-car window face (257px), so the slot WIDENS the
    // widget by the same two pads — the honest record of the cost, not a
    // silent re-derivation of the fragment table.
    editor->resize(editor->width() + 2 * qRound(editor->cellWidth()),
                   editor->height());
    const QString orig = QStringLiteral("keep0\n") + origLine + QStringLiteral("\nkeep2");
    const QString mod = QStringLiteral("keep0\n") + wordLine(3) + QStringLiteral("\nkeep2");
    editor->setDiffDocuments(orig, mod, QString());
    const FragCut oc = lineFragCut(editor, origLine, editor->diffChromeTextCol());
    QVERIFY2(oc.slotCount() >= 3, "the read window must put the 12-word line on 3+ rows");
    QVERIFY2(lineFragCut(editor, wordLine(3), editor->horizontalViewportWidth()).slotCount()
                 == 1,
             "the mod short line must stay one fragment (over-tail row)");
    editor->options()->setSoftWrapEnabled(true);
    editor->grab(); // measure both sides, key the weighted axis
    const int w = oc.slotCount();
    QCOMPARE(editor->visibleLineTotal(), 2 + w);

    const M3Frame f = m3frame(editor);
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    // A point at ORIGINAL col `col` on the row slot `slot` (row 1 starts
    // at slot 1): the x rides the FRAGMENT's window (col - fragment
    // start), the half-cell + nudge centering of origTextPoint.
    const auto fragPoint = [&](int slot, int col) {
        const int frg = slot - 1;
        const double rel = double(col) - double(oc.startOf(frg));
        return QPoint(f.textL + int(rel * cw + cw / 2.0 + 0.4),
                      pad + slot * lh + lh / 2);
    };
    // (1) a drag INSIDE fragment 1 (the run's second slot): cols resolve
    // through the fragment's [startOf(1), endOf(1)) window.
    origDrag(editor, fragPoint(2, oc.startOf(1) + 1),
             fragPoint(2, oc.startOf(1) + 4));
    QCOMPARE(editor->originalSelectionText(), origLine.mid(oc.startOf(1) + 1, 3));
    // (2) the band right of fragment 1's LAST glyph clamps to the
    // fragment's END — the line's own end lives two rows deeper.
    // GATE 8 portability: the band right of the last cell is only a few px wide here
    // (30-cell fragments in a ~30.6-cell window), and the old fixed
    // `f.textR - 4` slid INSIDE the last cell at the ubuntu font (cw
    // 8.42: 30 cells end at 252.7, the point sat at 252). Land the point
    // one round-half-cell right of the fragment's last edge - in the band
    // on every font - and cap it inside the read window.
    origDrag(editor, fragPoint(2, oc.startOf(1) + 1),
             QPoint(qMin(f.textL + int(double(oc.endOf(1, origLine.size())
                                            - oc.startOf(1)) * cw)
                             + qRound(cw / 2.0),
                         f.textR - 1),
                    pad + 2 * lh + lh / 2));
    QCOMPARE(editor->originalSelectionText(),
             origLine.mid(oc.startOf(1) + 1,
                          oc.endOf(1, origLine.size()) - oc.startOf(1) - 1));
    // (3) the DEEPEST fragment (last slot of the run): its own origin.
    const int last = w - 1;
    origDrag(editor, fragPoint(1 + last, oc.startOf(last) + 1),
             fragPoint(1 + last, oc.startOf(last) + 3));
    QCOMPARE(editor->originalSelectionText(),
             origLine.mid(oc.startOf(last) + 1, 2));
}

void TestCodeEditor::diffWrapModifiedFragmentClicksAndOverTailSlots()
{
    // The same over-tail row read from the WRITE side: a slot WITHOUT a
    // modified fragment (the original line wraps deeper) carries no mod
    // ink; a click there degrades to col 0 of the row's modified line
    // (the map's nearest-below answer), never to phantom cols; the caret
    // stays on the REAL row — its 2px bar paints zero pixels on every
    // over-tail slot.
    const QString modLine = wordLine(3);
    const int len = modLine.size();
    const QString orig = QStringLiteral("keep0\n") + wordLine(24) + QStringLiteral("\nkeep2");
    const QString mod = QStringLiteral("keep0\n") + modLine + QStringLiteral("\nkeep2");
    editor->setDiffDocuments(orig, mod, QString());
    const int modW = editor->horizontalViewportWidth();
    QVERIFY(int(modW / editor->cellWidth()) >= 16); // the caret sanity fits
    const FragCut mc = lineFragCut(editor, modLine, modW);
    const FragCut oc = lineFragCut(editor, wordLine(24), editor->diffChromeTextCol());
    QVERIFY(mc.slotCount() == 1 && oc.slotCount() >= 2);
    editor->options()->setSoftWrapEnabled(true);
    editor->grab();
    const int w = oc.slotCount();
    QCOMPARE(editor->visibleLineTotal(), 2 + w);

    const int textL = editor->contentLeft();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const auto posEq = [&](qmn::view::TextPosition p, int l, int c) {
        QVERIFY2(p.line == l && p.col == c,
                 qPrintable(QStringLiteral("caret at %1:%2, expected %3:%4")
                                .arg(p.line).arg(p.col).arg(l).arg(c)));
    };
    const auto textPoint = [&](int slot, int col) {
        return QPoint(textL + int(col * cw + cw / 2.0 + 0.4),
                      pad + slot * lh + lh / 2);
    };
    // (1) the real fragment (the row's first slot): the mod plan's own
    // window at that slot.
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, textPoint(1, 1));
    posEq(editor->position(), 1, 1);
    // (2) the band right of the single fragment's last glyph: clamped to
    // the line end (the row-local M25 clamp; the mod line IS one row).
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, textPoint(1, 60));
    posEq(editor->position(), 1, len);
    // (3) the DEEPEST over-tail slot (original-only ink there): no mod
    // fragment -> col 0 of the mapped modified line.
    QTest::mousePress(editor, Qt::LeftButton, Qt::NoModifier, textPoint(w, 5));
    posEq(editor->position(), 1, 0);

    // (4) caret presence: parked at the line end (held by the ONLY real
    // fragment's segEnd), the caret bar is present on slot 1 and paints
    // ZERO Cursor pixels on each over-tail slot band.
    using Theme = qmn::view::CodeEditorTheme;
    const QColor caretInk(240, 240, 10);
    editor->theme()->setColor(Theme::Role::Cursor, caretInk);
    editor->setPosition({1, len});
    const QImage img = editor->grab().toImage();
    QVERIFY2(countInk(img, caretInk, textL + int(13 * cw), pad + lh + 2,
                      textL + int(15 * cw) + 3, pad + 2 * lh - 2) > 0,
             "the caret bar did not paint on the mod fragment's row");
    for (int s = 2; s <= w; ++s)
        QCOMPARE(countInk(img, caretInk, textL, pad + s * lh + 2,
                          textL + modW, pad + (s + 1) * lh - 2), 0);
}

void TestCodeEditor::diffWrapInlineWashCutAtTheFragmentBreak()
{
    // The inline word wash (B2) cuts at the row's fragment break: the
    // wash appears ONLY on the slot whose fragment owns the changed
    // word's cols, and NEVER bleeds onto the row's other fragment slots
    // (the B2 uncut xForCol/origXAdvance anchor would paint it there —
    // these negatives are the tripwire for that leak). Both sides: the
    // added wash in the MOD window, the deleted wash in the chrome.
    using Theme = qmn::view::CodeEditorTheme;
    Theme* th = editor->theme();
    const QColor addedWord(250, 12, 7);
    const QColor deletedWord(9, 250, 21);
    th->setColor(Theme::Role::DiffAddedWord, addedWord);
    th->setColor(Theme::Role::DiffDeletedWord, deletedWord);

    const QString oLine = wordLine(8); // "abcd abcd ..." (8 words, 39)
    // The cut depends on the WIDTHS, the test words on the cut, the
    // widths only exist inside diff mode: open the chrome first with a
    // placeholder pair (content never changes the windows), derive the
    // break, then set the real documents.
    editor->setDiffDocuments(oLine, oLine, QString());
    const FragCut mc =
        lineFragCut(editor, oLine, editor->horizontalViewportWidth());
    QVERIFY2(mc.slotCount() >= 2, "the 8-word line must wrap in the mod window");
    const int b = mc.starts.back() / 5; // first WORD of the mod's last
                                        // fragment (breaks land on word
                                        // starts: multiples of 5)
    const int a = b - 1;                // the word right before the break
    QVERIFY(a >= 0);
    QString mA = oLine, mB = oLine;
    mA.replace(5 * a, 4, QStringLiteral("bbbb")); // changed word ends at
                                                  // the break, INSIDE frag f
    mB.replace(5 * b, 4, QStringLiteral("bbbb")); // and starts the next
    editor->setDiffDocuments(QStringLiteral("%1\n%2").arg(oLine, oLine),
                             QStringLiteral("%1\n%2").arg(mA, mB), QString());
    const FragCut oc =
        lineFragCut(editor, oLine, editor->diffChromeTextCol()); // both orig
                                                                 // rows: oLine
    editor->options()->setSoftWrapEnabled(true);
    editor->grab(); // sync inline pass + eager measures BEFORE the first ink
    const int w = std::max(mc.slotCount(), oc.slotCount());
    QCOMPARE(editor->visibleLineTotal(), 2 * w); // two weighted replace rows

    const M3Frame f = m3frame(editor);
    const int textL = editor->contentLeft();
    const int winW = editor->horizontalViewportWidth();
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const QImage img = editor->grab().toImage();
    const auto yOf = [&](int slot) { return pad + slot * lh; };
    const auto holder = [&](const FragCut& c, int col) {
        const int s = c.startOf(c.fragOf(col));
        return qMakePair(c.fragOf(col), int(std::round((col - s) * cw)));
    };
    // Row 0 (pair A): the changed word [5a, 5a+4) lives wholly in one
    // fragment on EACH side (breaks never split a word here).
    const auto [fMa, xa] = holder(mc, 5 * a);
    const auto [fOa, xo] = holder(oc, 5 * a);
    QVERIFY2(countInk(img, addedWord, textL + xa + 2, yOf(fMa) + 2,
                      textL + xa + int(4 * cw) - 2, yOf(fMa) + lh - 2) > 0,
             "the changed word before the break lost its wash (mod side)");
    QVERIFY2(countInk(img, deletedWord, f.textL + xo + 2, yOf(fOa) + 2,
                      f.textL + xo + int(4 * cw) - 2,
                      yOf(fOa) + lh - 2) > 0,
             "the changed word before the break lost its wash (orig side)");
    for (int fr = 0; fr < w; ++fr) {
        if (fr != fMa)
            QCOMPARE(countInk(img, addedWord, textL, yOf(fr) + 2, textL + winW,
                              yOf(fr) + lh - 2), 0); // no leak on the OTHER
        if (fr != fOa)                               // fragments of row 0
            QCOMPARE(countInk(img, deletedWord, f.textL + 2, yOf(fr) + 2,
                              f.stripL - 1, yOf(fr) + lh - 2), 0);
    }
    // Row 1 (pair B): the changed word [5b, 5b+4) opens the mod's LAST
    // fragment (rel 0) — its slots ride rowPrefix[1] = w onward.
    const auto [fMb, xb] = holder(mc, 5 * b);
    const auto [fOb, xq] = holder(oc, 5 * b);
    QVERIFY2(countInk(img, addedWord, textL + xb + 2, yOf(w + fMb) + 2,
                      textL + xb + int(4 * cw) - 2,
                      yOf(w + fMb) + lh - 2) > 0,
             "the changed word after the break lost its wash (mod side)");
    QVERIFY2(countInk(img, deletedWord, f.textL + xq + 2, yOf(w + fOb) + 2,
                      f.textL + xq + int(4 * cw) - 2,
                      yOf(w + fOb) + lh - 2) > 0,
             "the changed word after the break lost its wash (orig side)");
    for (int fr = 0; fr < w; ++fr) {
        if (fr != fMb)
            QCOMPARE(countInk(img, addedWord, textL, yOf(w + fr) + 2,
                              textL + winW, yOf(w + fr) + lh - 2), 0);
        if (fr != fOb)
            QCOMPARE(countInk(img, deletedWord, f.textL + 2, yOf(w + fr) + 2,
                              f.stripL - 1, yOf(w + fr) + lh - 2), 0);
    }
}

void TestCodeEditor::diffWrapOrigSelectionFrameSpansTheRowNotTheSlot()
{
    // The original-selection's hairline frame (DiffChangeGutterMark)
    // rides the ROW: one top line on the run's FIRST slot, one bottom
    // line on its LAST, and NO interior hairline cutting a wrapped line
    // (wrap OFF keeps the v1 per-row frame byte-for-byte — the M10
    // gesture tests above pin it).
    using Theme = qmn::view::CodeEditorTheme;
    const QColor mark(250, 250, 7);
    editor->theme()->setColor(Theme::Role::DiffChangeGutterMark, mark);

    QString xLine; // all-x-height: no ascender/descender can touch the
    for (int i = 0; i < 24; ++i) { // frame lines being counted (the read
        if (i)                     // window puts this on 4 fragments)
            xLine += QLatin1Char(' ');
        xLine += QStringLiteral("aaaa");
    }
    const QString orig = QStringLiteral("keep0\n") + xLine + QStringLiteral("\nkeep2");
    const QString mod = QStringLiteral("keep0\n") + QStringLiteral("aaaa aaaa aaaa")
                        + QStringLiteral("\nkeep2");
    editor->setDiffDocuments(orig, mod, QString());
    const FragCut oc = lineFragCut(editor, xLine, editor->diffChromeTextCol());
    QVERIFY2(oc.slotCount() >= 3, "the read window must put the x-line on 3+ rows");
    QVERIFY2(lineFragCut(editor, QStringLiteral("aaaa aaaa aaaa"),
                         editor->horizontalViewportWidth())
                 .slotCount() == 1,
             "the mod line must stay one fragment");
    editor->options()->setSoftWrapEnabled(true);
    editor->grab();
    const int w = oc.slotCount();
    QCOMPARE(editor->visibleLineTotal(), 2 + w);

    // A drag INSIDE the first fragment: the selection lives on row 1,
    // so the frame spans its whole weighted run.
    const M3Frame f = m3frame(editor);
    const double cw = editor->cellWidth();
    const int lh = editor->lineHeight();
    const int pad = editor->padding();
    const auto fragPoint = [&](int slot, int rel) {
        return QPoint(f.textL + int(rel * cw + cw / 2.0 + 0.4),
                      pad + slot * lh + lh / 2);
    };
    origDrag(editor, fragPoint(1, 1), fragPoint(1, 3));
    QCOMPARE(editor->originalSelectionText(), xLine.mid(1, 2));
    const QImage img = editor->grab().toImage();
    // The frame scan lives in the read window's TEXT zone only (the
    // kind-0 2px bar sits at the strip's right edge, OUTSIDE stripL, and
    // the frame's own span reaches only to stripRight - 1).
    const int scan0 = f.textL, scan1 = f.stripL;
    QVERIFY2(countInk(img, mark, scan0, pad + lh, scan1, pad + lh + 1) > 0,
             "the wrapped row lost its top hairline");
    QVERIFY2(countInk(img, mark, scan0, pad + (w + 1) * lh - 1,
                      scan1, pad + (w + 1) * lh) > 0,
             "the wrapped row lost its bottom hairline");
    for (int t = 2; t <= w; ++t) // the interior slot joints: 2px band
        QCOMPARE(countInk(img, mark, scan0, pad + t * lh - 1,
                          scan1, pad + t * lh + 1),
                 0); // no bottom line for slot t-1 AND no top line for
                    // slot t (the frame spans the whole row instead)
    QCOMPARE(countInk(img, mark, scan0, pad + (w + 1) * lh, scan1,
                      pad + (w + 1) * lh + 1),
             0); // the keep2 row below: unselected, bare
}

void TestCodeEditor::standaloneCodeDocumentSignalsFire()
{
    using qmn::view::CodeDocument; // the M25 test-file pattern
    CodeDocument doc; // the no-editor ctor: the diff car's original form
    QSignalSpy edits(&doc, &CodeDocument::editApplied);
    QSignalSpy text(&doc, &CodeDocument::textChanged);
    QSignalSpy mod(&doc, &CodeDocument::modificationChanged);
    QVERIFY(!doc.isModified());
    doc.setPlainText(QStringLiteral("a\nb"));
    QCOMPARE(doc.lineCount(), 2);
    QCOMPARE(edits.count(), 1); // setText = ONE whole-document op
    QCOMPARE(text.count(), 1);
    QCOMPARE(mod.count(), 1); // false -> true, exactly one transition
    QVERIFY(doc.isModified());
    doc.markSaved();
    QVERIFY(!doc.isModified());
    QCOMPARE(doc.toPlainText(), QStringLiteral("a\nb"));
}

// --- M8 machine 7: the parity wrap (custom actions + stored config) --------
// The app's custom context-menu actions ride BELOW the built-in block; the
// trigger key is the ID, so idempotency by id replaces the label but keeps
// the slot (the id never changes, and the trigger never announces a stale one).
void TestCodeEditor::contextMenuCustomActionsAppendAndTriggerById()
{
    MenuProbe probe;
    probe.resize(600, 400);
    probe.setPlainText(QStringLiteral("abc\ndef"));
    probe.setPosition({0, 0});

    QSignalSpy triggered(&probe, &CodeEditor::contextActionTriggered);
    QVERIFY(probe.contextActionIds().isEmpty());
    probe.addContextAction(QString(), QStringLiteral("idless")); // the honest
    // local refuse: an action with no id could never announce itself
    probe.addContextAction(QStringLiteral("scan"), QStringLiteral("Add Scan"));
    probe.addContextAction(QStringLiteral("fmt"), QStringLiteral("Format File"));
    QCOMPARE(probe.contextActionIds(),
             (QStringList{QStringLiteral("scan"), QStringLiteral("fmt")}));
    probe.addContextAction(QStringLiteral("scan"), QStringLiteral("Re-scan"));
    QCOMPARE(probe.contextActionIds(),
             (QStringList{QStringLiteral("scan"), QStringLiteral("fmt")}));

    QMenu* menu = probe.createContextMenu();
    QAction* scan = menuAction(menu, QStringLiteral("Re-scan"));
    QAction* fmt = menuAction(menu, QStringLiteral("Format File"));
    QAction* all = menuAction(menu, QStringLiteral("Select All"));
    QVERIFY(scan && fmt && all);
    QVERIFY(!menuAction(menu, QStringLiteral("Add Scan"))); // the REPLACED
                                                            // label is gone
    // Below the built-ins, in REGISTRATION order (the app's list, not the
    // menu's alphabet).
    const QList<QAction*> acts = menu->actions();
    QVERIFY(acts.indexOf(scan) > acts.indexOf(all));
    QVERIFY(acts.indexOf(fmt) > acts.indexOf(scan));

    scan->trigger();
    fmt->trigger();
    QCOMPARE(triggered.size(), 2);
    QCOMPARE(triggered.at(0).at(0).toString(), QStringLiteral("scan"));
    QCOMPARE(triggered.at(1).at(0).toString(), QStringLiteral("fmt"));
    delete menu;

    // A fresh menu REBUILDS its QActions (the menu and its actions die with
    // every exec — the M16 pattern the paired-run segfault proved): the ids
    // survive the rebuild and the trigger still carries the id.
    QMenu* again = probe.createContextMenu();
    QAction* againScan = menuAction(again, QStringLiteral("Re-scan"));
    QVERIFY(againScan);
    againScan->trigger();
    QCOMPARE(triggered.size(), 3);
    QCOMPARE(triggered.at(2).at(0).toString(), QStringLiteral("scan"));
    delete again;
}

// The stored workspace configuration: the view is the OPAQUE BUFFER (it never
// parses and never applies — the app-side LSP glue is the only reader), and
// the signal rides a REAL change only (the M23 changed-not-touched rule).
void TestCodeEditor::storedWorkspaceConfigurationStaysOpaqueAndSignalsOnce()
{
    CodeEditor widget; // a fresh one: the fixture editor stays untouched
    widget.resize(600, 400);
    QSignalSpy changed(&widget, &CodeEditor::workspaceConfigurationChanged);
    QVERIFY(widget.storedWorkspaceConfiguration().isEmpty()); // never set = the
                                                              // spec default
    widget.setStoredWorkspaceConfiguration(QStringLiteral("{\"a\":1}"));
    QCOMPARE(changed.size(), 1);
    QCOMPARE(widget.storedWorkspaceConfiguration(), QStringLiteral("{\"a\":1}"));
    widget.setStoredWorkspaceConfiguration(QStringLiteral("{\"a\":1}"));
    QCOMPARE(changed.size(), 1); // changed-not-touched: no signal, no re-push

    // OPAQUE is contractual: even a value that is not JSON at all is stored
    // verbatim (the glue refuses it at push time; the view has no opinion).
    widget.setStoredWorkspaceConfiguration(QStringLiteral("plain, not json"));
    QCOMPARE(widget.storedWorkspaceConfiguration(),
             QStringLiteral("plain, not json"));
    QCOMPARE(changed.size(), 2);
    // Empty again = "never configured" (the glue then sends NOTHING).
    widget.setStoredWorkspaceConfiguration(QString());
    QVERIFY(widget.storedWorkspaceConfiguration().isEmpty());
    QCOMPARE(changed.size(), 3);
}

// THE MUTATION CONTROLS RUN FOR THIS CAR'S VIEW LEGS — a pointer, so the runs
// are findable where the pins are (each failure below is witnessed in PLAN's I5
// close record; a control that does NOT fail is recorded as VACUOUS, never
// quietly dropped):
//   1 `gutterWidth()` grows by 6 when a base is armed -> baseMarksNeverMove…
//     FAILS with four separate reports (the pin checks the four reads
//     separately, and every one of them moves: gutter 48 vs 42 at the first pin
//     round and 64 vs 58 at the second): the "a base never moves anything" law
//     has teeth, and it is a test
//   2 `baseStripeLeft()` = gutterWidth() + 4 (the stripe crossing into the
//     numbers) -> baseStripePaintsInItsOwnLeftColumn FAILS: the probe
//     looks INSIDE the fold zone's strip and finds no ink there
//   3 the live-cap branch made inert -> baseMarksFaceTheTwoCaps… FAILS at the
//     Stale leg (the face never arrives; the marks would be silently current)
//   4 the absolute pair cap made inert -> the same slot FAILS at the TooLarge
//     leg (the pair would be silently diffed, ~90 ms per burst)
//   5 the kind collapsed to Modify -> baseMarksProjectHunksWithTheirKinds FAILS
//     at index 0 (kind 2 where kind 0/Insert is the layer's own reading)
//   6 the role map's Modify fallback moved to BaseChangeAdded ->
//     themeRoleOverrideMovesTheBaseMarkInk FAILS ("the override did not move the
//     stripe's ink"): the colors are THEME-ROUTED, not painted by a literal
//   7 the overview ruler's base band suppressed -> overviewRulerBaseBandPaintProbe
//     FAILS ("no base band in the overview ruler")
//   …and ONE control RETIRED AS VACUOUS: remapping ONLY `Insert` to
//     BaseChangeModified — the ink pin rides a MODIFY hunk, so nothing observed
//     changed. It is listed here because an unreported vacuous control is worse
//     than the gap it was meant to close; run 6 above is its replacement.

// --- GATE 5 car U0: inlay display mode + the anchor paint policy ----------
// Contract: the CodeEditor.hpp mode-enum + count-door blocks and PLAN's U0
// opening record. The two symptoms this car fixes: hints painted OVER text
// (the M5 anchor promise live clangd broke: 93 % anchored on text) and no
// display setting at all. Pins are numbers and vectors — the fed list's
// byte-equality proves the view hides by PAINT POLICY only (the producers
// own setInlayHints: the single-writer/fed-bit law).

void TestCodeEditor::inlayModeKnobRoundTripsAndSignalsQuietly()
{
    // The 15th knob on options() (M19 shape: no flat public setter), the
    // default Always, and the no-op rule the other M19+ setters share.
    CodeEditorOptions* opt = editor->options();
    using Mode = CodeEditor::InlayHintsMode;
    QCOMPARE(opt->inlayHintsMode(), Mode::Always); // shipped behavior default
    QSignalSpy spy(opt, &CodeEditorOptions::inlayHintsModeChanged);
    opt->setInlayHintsMode(Mode::Off);
    QCOMPARE(opt->inlayHintsMode(), Mode::Off);
    QCOMPARE(spy.size(), 1);
    opt->setInlayHintsMode(Mode::Off); // same-value set: silent (M19 rule)
    QCOMPARE(spy.size(), 1);
    opt->setInlayHintsMode(Mode::WhileCtrl);
    QCOMPARE(opt->inlayHintsMode(), Mode::WhileCtrl);
    QCOMPARE(spy.size(), 2);
    // The signal carries the NEW value and arrives on the OPTIONS object —
    // the editor emits it there (the two-doors-one-room pattern).
    QCOMPARE(spy.at(1).at(0).toInt(), int(Mode::WhileCtrl));
    opt->setInlayHintsMode(Mode::Always);
    QCOMPARE(opt->inlayHintsMode(), Mode::Always);
}

void TestCodeEditor::inlayAnchorPolicyHidesTextOverlapsAndCountsThem()
{
    // Faces of the anchor-fit rule (all under the default Always mode):
    // anchored ON text, ws-run fits the label, ws-run too short, EOL anchors
    // (the Dap-style ones ride free — producer-blind, a face not an
    // exception), and an out-of-document line. hidden = fed - painted.
    editor->setPlainText(QStringLiteral(
        "aaa bbb\n"     // 0: a hint ON 'b' (col 4) is the 93 % face
        "aaa   bbb\n"   // 1: run of 3 spaces at col 3 fits a 2-char label
        "aaa  bbb\n"    // 2: run of 2 spaces refuses a 3-char label
        "aaa\n"));      // 3: two EOL anchors (col == size, col > size)
    using Hint = CodeEditor::InlayHint;
    const QVector<Hint> fed{
        Hint{0, 4, QStringLiteral("X")},   // on text: hidden
        Hint{1, 3, QStringLiteral("ab")},  // 3-run >= 2: painted
        Hint{2, 3, QStringLiteral("abc")}, // 2-run <  3: hidden
        Hint{3, 3, QStringLiteral("= 1")}, // EOL at col == line size: painted
        Hint{3, 9, QStringLiteral("x")},   // past EOL: painted
        Hint{9, 0, QStringLiteral("gone")},// no such line: hidden
    };
    editor->setInlayHints(fed);
    QCOMPARE(editor->paintedInlayHintCount(), 3);
    QCOMPARE(editor->hiddenInlayHintCount(), 3);
    // THE single-writer pin: the doors and the policy NEVER touch the fed
    // list — after every classification it is byte-identical (an isEmpty()
    // shortcut here would be the vacuous reading this law refuses).
    QCOMPARE(editor->inlayHints(), fed);
    // A paint run with the policy live must not disturb the counts either
    // (the doors answer current truth, not a paint-pass residue).
    editor->grab();
    QCOMPARE(editor->paintedInlayHintCount(), 3);
    QCOMPARE(editor->hiddenInlayHintCount(), 3);
    // Editing the TEXT reclassifies: typing a space at the line-2 anchor
    // turns its 2-run into a 3-run — the label now fits.
    editor->setPosition({2, 3});
    QTest::keyClick(editor, Qt::Key_Space);
    QCOMPARE(editor->paintedInlayHintCount(), 4);
    QCOMPARE(editor->hiddenInlayHintCount(), 2);
}

void TestCodeEditor::inlayCountsAnswerWholeFeedOnTwoViewsAlike()
{
    // Two CAR D laws at once: the doors classify the WHOLE fed list (not
    // just the viewport rows), and views of ONE document answer identically
    // — including a never-painted view (the doors compute from current
    // truth, so no last-paint cache can make the hidden view lie).
    QString text;
    for (int i = 0; i < 200; ++i)
        text += QStringLiteral("line %1\n").arg(i);
    editor->setPlainText(text);
    QVERIFY(editor->visibleLineCount() < 100); // ~21 rows at 600x400:
    QVERIFY(editor->firstVisibleLine() + editor->visibleLineCount() < 199);
    // the tail line has NO row — the doors count it anyway (WHOLE feed, not
    // the viewport rows)

    CodeEditor joined(editor->document(), nullptr); // the attach ctor
    using Hint = CodeEditor::InlayHint;
    const QVector<Hint> fed{
        Hint{0, 0, QStringLiteral("// top")},      // col 0 on 'l': on text
        Hint{199, 8, QStringLiteral(" // tail")},  // EOL, 180 rows down
    };
    editor->setInlayHints(fed);
    joined.setInlayHints(fed); // the hub fans feeds out per view (car D/E)

    QCOMPARE(editor->paintedInlayHintCount(), 1);
    QCOMPARE(editor->hiddenInlayHintCount(), 1);
    QCOMPARE(joined.paintedInlayHintCount(), editor->paintedInlayHintCount());
    QCOMPARE(joined.hiddenInlayHintCount(), editor->hiddenInlayHintCount());
    // The mode is PER VIEW (an options knob rides the editor): joining a
    // second view with Off changes only that view's answer.
    joined.options()->setInlayHintsMode(CodeEditor::InlayHintsMode::Off);
    QCOMPARE(joined.paintedInlayHintCount(), 0);
    QCOMPARE(joined.hiddenInlayHintCount(), 2);
    QCOMPARE(editor->paintedInlayHintCount(), 1); // the owner unaffected
}

void TestCodeEditor::inlayFoldedAwayHintsCountHiddenAndReturnOnUnfold()
{
    // The fold face: a hint whose line has NO row counts hidden (there is
    // nothing to ink), and the fold's own FIRST line stays paintable. The
    // return on unfold is SYNCHRONOUS — the doors answer current truth, no
    // re-arm, no race (the I5 base-marks posture, the same law).
    editor->setPlainText(QStringLiteral(
        "int main(void) {\n"
        "    if (x) {\n"
        "        return 0;\n"
        "    }\n"
        "    return 1;\n"
        "}\n"));
    editor->setLanguage(QStringLiteral("c"));
    editor->grab();
    QVERIFY(editor->isFoldable(0));
    using Hint = CodeEditor::InlayHint;
    editor->setInlayHints({
        Hint{0, 16, QStringLiteral(" // fn")},  // fold start line: keeps a row
        Hint{2, 17, QStringLiteral(" // away")},// inside the collapsed run
    });
    QCOMPARE(editor->paintedInlayHintCount(), 2);
    QVERIFY(editor->foldLine(0));
    QCOMPARE(editor->paintedInlayHintCount(), 1);
    QCOMPARE(editor->hiddenInlayHintCount(), 1);
    QVERIFY(editor->unfoldLine(0));
    QCOMPARE(editor->paintedInlayHintCount(), 2);
    QCOMPARE(editor->hiddenInlayHintCount(), 0);
}

void TestCodeEditor::inlayModeOffHidesAllAndNeverRewritesTheFeed()
{
    // Off is the mode face, NOT a feed wipe: painted=0, hidden=fed, and the
    // fed list byte-identical before/after (a view that cleared the feed
    // would also silently kill the hub's fed bit for the IDE's
    // recommendation gate — U0-2 reads that bit through the producers).
    editor->setPlainText(QStringLiteral(
        "aaa\n"
        "aaa   bbb\n"));
    using Hint = CodeEditor::InlayHint;
    const QVector<Hint> fed{
        Hint{1, 3, QStringLiteral("ab")}, // would paint under Always
        Hint{1, 9, QStringLiteral("z")},  // EOL at col == line size: the same
    };
    editor->setInlayHints(fed);
    QCOMPARE(editor->paintedInlayHintCount(), 2); // the Always baseline
    editor->options()->setInlayHintsMode(CodeEditor::InlayHintsMode::Off);
    QCOMPARE(editor->paintedInlayHintCount(), 0);
    QCOMPARE(editor->hiddenInlayHintCount(), 2);
    QCOMPARE(editor->inlayHints(), fed);
    editor->grab(); // paint with the mode gate; state, not pixels
    QCOMPARE(editor->inlayHints(), fed);
    // Back to Always: the SAME table answers again (no re-feed needed).
    editor->options()->setInlayHintsMode(CodeEditor::InlayHintsMode::Always);
    QCOMPARE(editor->paintedInlayHintCount(), 2);
    QCOMPARE(editor->hiddenInlayHintCount(), 0);
}

void TestCodeEditor::inlayWhileCtrlArmsWithOwnCtrlCounterFaces()
{
    // The WhileCtrl faces, one per probe law (probe_ctrl_offscreen.log):
    // detection is by KEY (the global modifier query reads stale offscreen),
    // autoRepeat presses do NOT double-arm (a held Ctrl re-emits the press —
    // counting them would leave the layer ON after a real single release),
    // focus-out zeroes the counter (the release can be stolen by a window
    // switch), and a stray release clamps at zero. The negative control at
    // the end re-runs the Ctrl flow the keyPressEvent hook rides through.
    editor->setPlainText(QStringLiteral(
        "aaa\n"
        "aaa   bbb\n"));
    using Hint = CodeEditor::InlayHint;
    using Mode = CodeEditor::InlayHintsMode;
    editor->setInlayHints({Hint{1, 3, QStringLiteral("ab")}});
    editor->options()->setInlayHintsMode(Mode::WhileCtrl);
    QCOMPARE(editor->paintedInlayHintCount(), 0); // not held: hidden
    QCOMPARE(editor->hiddenInlayHintCount(), 1);

    auto key = [](QEvent::Type type, bool autoRepeat) {
        return QKeyEvent(type, Qt::Key_Control, Qt::ControlModifier,
                         QString(), autoRepeat);
    };
    { // press (genuine), then an autoRepeat echo, then ONE release:
        QKeyEvent press = key(QEvent::KeyPress, false);
        QTEST_ASSERT(QApplication::sendEvent(editor, &press));
        QCOMPARE(editor->paintedInlayHintCount(), 1); // held: the policy set
        QCOMPARE(editor->hiddenInlayHintCount(), 0);
        QKeyEvent echo = key(QEvent::KeyPress, true); // isAutoRepeat: ignored
        QTEST_ASSERT(QApplication::sendEvent(editor, &echo));
        QKeyEvent release = key(QEvent::KeyRelease, false);
        QTEST_ASSERT(QApplication::sendEvent(editor, &release));
        QCOMPARE(editor->paintedInlayHintCount(), 0); // single release CLOSED
    }
    { // press and KEEP holding, then focus-out zeroes:
        QKeyEvent press = key(QEvent::KeyPress, false);
        QTEST_ASSERT(QApplication::sendEvent(editor, &press));
        QCOMPARE(editor->paintedInlayHintCount(), 1);
        QFocusEvent out(QEvent::FocusOut, Qt::OtherFocusReason);
        QTEST_ASSERT(QApplication::sendEvent(editor, &out));
        QCOMPARE(editor->paintedInlayHintCount(), 0);
        QKeyEvent stray = key(QEvent::KeyRelease, false); // the stolen release
        QTEST_ASSERT(QApplication::sendEvent(editor, &stray));
        QCOMPARE(editor->paintedInlayHintCount(), 0);    // clamped, never armed
        // ...and the clamp has TEETH: the next genuine press must re-arm.
        // (A release that decremented below zero would answer 0 here.)
        QKeyEvent rePress = key(QEvent::KeyPress, false);
        QTEST_ASSERT(QApplication::sendEvent(editor, &rePress));
        QCOMPARE(editor->paintedInlayHintCount(), 1);
        QKeyEvent endHold = key(QEvent::KeyRelease, false);
        QTEST_ASSERT(QApplication::sendEvent(editor, &endHold));
    }
    // NEGATIVE CONTROL (the Alt+J shape from I5): the bare-Ctrl hook must not
    // disturb the ordinary Ctrl flow — Ctrl+Z still UNDOes after a
    // press/release pair rode the new branch.
    editor->options()->setInlayHintsMode(Mode::Always);
    QTest::keyClicks(editor, "ab");
    const QString typed = editor->toPlainText();
    QVERIFY2(typed.startsWith(QStringLiteral("ab")), "the fixture typing died");
    QTest::keyClick(editor, Qt::Key_Z, Qt::ControlModifier); // one undo
    QVERIFY(editor->toPlainText() != typed); // flow intact: the hook ate nothing
}

void TestCodeEditor::inlayTabRunAnchorsCountConservativelyNeverOverlay()
{
    // The tab face (frozen at the opening): the run counts CHARACTERS
    // against the label's code units, SAFE in the conservative direction —
    // every space/tab advances at least one mono cell, so a passing count
    // can never overlay, and a hint that ONLY a tab's grid advance would fit
    // is a counted-and-shown skip, never an overlap. The run's cell width
    // is deliberately NOT measured (a new geometry primitive — the frozen
    // surface law).
    editor->setPlainText(QStringLiteral(
        "\treturn;\n"      // col 0 is a tab; its run is ONE char
        "\tcode\t\t\n"));  // cols 5,6 are tabs; their run is TWO chars
    using Hint = CodeEditor::InlayHint;
    const QVector<Hint> fed{
        Hint{0, 0, QStringLiteral("ab")}, // 1-char tab run < 2: SKIPPED even
                                          // though the tab advances 4 cells
        Hint{0, 0, QStringLiteral("z")},  // 1-char run >= 1: painted (safe)
        Hint{1, 5, QStringLiteral("ok")}, // 2 tab chars >= 2: painted
    };
    // Both anchors on line 0: the fixture keeps fed sorted.
    editor->setInlayHints({fed[1], fed[2], fed[0]});
    const QVector<Hint> sorted = editor->inlayHints(); // re-fed in sorted order
    QCOMPARE(editor->paintedInlayHintCount(), 2);
    QCOMPARE(editor->hiddenInlayHintCount(), 1);
    QCOMPARE(editor->inlayHints(), sorted); // the single-writer pin again
}

void TestCodeEditor::inlayPolicyPaintInkProbeHidesTheRefusedAnchor()
{
    // The PAINT half of the policy, pinned as numbers (no vision here). The
    // probe is a PIXEL DIFF of two frames whose ONLY state difference is the
    // hint layer: caret/blink (the blink timer never starts without focus),
    // the current-line wash and the chrome are byte-identical between the
    // frames, so every differing pixel is hint ink — this also sidesteps the
    // glyph-AA fragility that kept every earlier ink probe in this file to
    // solid fills and rectangles. Two-sided by construction: the painted
    // hint MUST produce diff pixels on its row (the probe is not blind —
    // without this half the absence pin below would be a vacuous
    // zero-everywhere pass), and a refused anchor must produce NOTHING on
    // its own row (no shift, no clamp — the label is ABSENT).
    using Theme = qmn::view::CodeEditorTheme;
    editor->theme()->setColor(Theme::Role::InlayHints, QColor(250, 250, 7));
    editor->setPlainText(QStringLiteral(
        "aaa   bbb\n"  // 0: EOL anchor -> PAINTS
        "ccc ddd\n")); // 1: anchor ON 'd' -> hidden, never shifted, never inked
    using Hint = CodeEditor::InlayHint;
    editor->setInlayHints({
        Hint{0, 9, QStringLiteral("= 42")},
        Hint{1, 4, QStringLiteral("ZZ")},
    });
    const int lh = editor->lineHeight();
    const auto countDiffAll = [](const QImage& a, const QImage& b) {
        int n = 0;
        for (int y = 0; y < a.height(); ++y)
            for (int x = 0; x < a.width(); ++x)
                if (a.pixel(x, y) != b.pixel(x, y))
                    ++n;
        return n;
    };
    const auto bandDiff = [this, lh](const QImage& a, const QImage& b, int line) {
        const int slot = editor->visibleIndexOfModelLine(line);
        if (slot < 0)
            return -1; // fixture guard: caller compares the slot back
        int n = 0;
        for (int y = slot * lh + 6; y < slot * lh + lh - 7; ++y)
            for (int x = 0; x < a.width(); ++x)
                if (a.pixel(x, y) != b.pixel(x, y))
                    ++n;
        return n;
    };

    const QImage with = editor->grab().toImage(); // Always: one painted + one hidden
    editor->options()->setInlayHintsMode(CodeEditor::InlayHintsMode::Off);
    const QImage without = editor->grab().toImage(); // Off: the layer is gone

    QVERIFY2(bandDiff(with, without, 0) > 0,
             "the probe is blind: the painted EOL hint made no pixels move");
    QVERIFY2(bandDiff(with, without, 1) == 0,
             "the refused on-text hint inked pixels on its own row — the "
             "policy gate is not the PAINT half's, only the counters'");

    // WhileCtrl through the SAME diff lens: held -> the painted set returns;
    // released -> zero. The events ride the same synthetic press/release the
    // state leg uses.
    auto key = [](QEvent::Type type) {
        return QKeyEvent(type, Qt::Key_Control, Qt::ControlModifier,
                         QString(), false);
    };
    editor->options()->setInlayHintsMode(CodeEditor::InlayHintsMode::WhileCtrl);
    {
        QKeyEvent press = key(QEvent::KeyPress);
        QTEST_ASSERT(QApplication::sendEvent(editor, &press));
        const QImage held = editor->grab().toImage();
        QVERIFY(bandDiff(held, without, 0) > 0);  // held: the set paints again
        QCOMPARE(bandDiff(held, without, 1), 0);  // the refused anchor stays refused
        QKeyEvent release = key(QEvent::KeyRelease);
        QTEST_ASSERT(QApplication::sendEvent(editor, &release));
        const QImage let = editor->grab().toImage();
        QCOMPARE(countDiffAll(without, let), 0);  // released: back to NOTHING
    }
}

// ================= GATE 5 car U0: THE MUTATION CONTROLS, RECORD (U0-1 VIEW)
// A pointer, not a test — the runs and their witnesses belong to PLAN's U0-1
// close record. All four ran against the built tree, each REVERTED by a
// targeted patch of the removed line (never a checkout — the I6 law), each
// re-greened after its revert:
//   C-V1 paint drops the anchor-fit skip  -> the ink probe FAILS at the
//        ABSENCE pin while the state legs stay green (the paint half is not
//        carried by the counters);
//   C-V2 paint drops the mode gate        -> the ink probe FAILS at the
//        BLINDNESS pin (both frames paint, the pixel diff is zero);
//   C-V3 the release clamp removed        -> WhileCtrl FAILS at the RE-ARM
//        pin (the earlier "still 0" leg alone IS the vacuous reading — the
//        teeth pin was written before running, and this control proves why);
//   C-V4 the autoRepeat guard removed     -> WhileCtrl FAILS at the first
//        post-release pin.
// Four runs, four with teeth, zero retired as vacuous.

// GATE 8 portability (test portability, 2027-01-02): THE INK PROBES OWN THE
// ENVIRONMENT THE INK RIDES (the I5 locale law, spent on paint). Two
// faces the distro legs measured, both environment, neither the view:
// (1) FONTCONFIG_FILE -> tests/portable_fonts.conf: Ubuntu 26.04's
//     fontconfig turns LCD subpixel antialiasing on, and its colored
//     edge fringes made the zero-ink controls read false red/green
//     pixels (71 red-dominant pixels on PLAIN text; control: the same
//     slot goes green with rgba=none). Grayscale AA keeps edges neutral
//     on every image; the font itself is untouched (the include).
// (2) The pinned palette: the theme Default is the LIVE palette
//     (CodeEditorTheme::ink reads palette() per call), and the offscreen
//     palette is an image lottery - this host resolves dark
//     (Window/Base #323232, Text #ffffff, PlaceholderText #9b9b9b, via
//     the desktop platform theme), both distro containers resolve the
//     light Fusion default (#ffffff/#000000). Every color pin in this
//     file was written against the dark face (e.g. the current-line
//     wash pin #1F2021 IS Text@30 composited over the near-black
//     override Base (1,2,3) - it only computes with white Text). Pin the
//     measured host palette here and every image paints the SAME face;
//     the host itself does not move (these ARE the host's colors).
//     Set on the QApplication BEFORE the first editor exists (init()
//     creates it per slot; ink() would read either way, but the
//     geometry chrome takes the palette at polish time).
int main(int argc, char** argv)
{
    qputenv("FONTCONFIG_FILE", QByteArray(QMN_TEST_FCCONF));
    QApplication app(argc, argv);
    QPalette pal = app.palette();
    pal.setColor(QPalette::Window, QColor(0x32, 0x32, 0x32));
    pal.setColor(QPalette::WindowText, QColor(0xff, 0xff, 0xff));
    pal.setColor(QPalette::Base, QColor(0x32, 0x32, 0x32));
    pal.setColor(QPalette::Text, QColor(0xff, 0xff, 0xff));
    pal.setColor(QPalette::PlaceholderText, QColor(0x9b, 0x9b, 0x9b));
    pal.setColor(QPalette::Highlight, QColor(0x15, 0x53, 0x9e));
    pal.setColor(QPalette::HighlightedText, QColor(0xff, 0xff, 0xff));
    pal.setColor(QPalette::Button, QColor(0x32, 0x32, 0x32));
    pal.setColor(QPalette::ButtonText, QColor(0xff, 0xff, 0xff));
    pal.setColor(QPalette::Link, QColor(0x30, 0x8c, 0xc6));
    app.setPalette(pal);
    TestCodeEditor tc;
    return QTest::qExec(&tc, argc, argv);
}
#include "tst_codeeditor.moc"
