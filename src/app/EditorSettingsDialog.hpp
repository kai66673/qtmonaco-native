#pragma once

// qmn-demo settings dialog: edits one EditorSettings template. The main
// window seeds it (from its template, or from the focused editor when one
// is open), and on ACCEPT the chosen settings go to every open editor —
// and become the template for future tabs. The dialog itself only maps
// controls to the struct: setSettings()/settings() are the two doors, so
// the mapping is testable without ever exec()ing the dialog.

#include <QDialog>

#include "EditorSettings.hpp"

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QFontComboBox;
class QLabel;
class QSpinBox;

namespace qmn::app {

class EditorSettingsDialog : public QDialog {
    Q_OBJECT
public:
    EditorSettingsDialog(QWidget* parent, const EditorSettings& initial);

    void setSettings(const EditorSettings& s); // push values into controls
    EditorSettings settings() const;          // pull the control state out

    // GATE 5 car U0: the LIVE LINE next to the inlay-mode combo. The dialog
    // maps controls to the struct and knows nothing about editors (that is
    // the whole point of the two-door design), so the numbers come IN as a
    // pre-composed face sentence the seeding app built from its focused
    // editor's own count doors (in the demo: painted/hidden there; in the
    // IDE the same face lives on its palette doors and the status bar). The
    // combo then only restates what each mode MEANS — never inventing a
    // second counting place.
    void setInlayHintsFace(const QString& face);
    QString inlayHintsFaceText() const; // the label's current text (a read
                                        // door for tests, like the rest)

private:
    QComboBox* lineNumbersCombo_;
    QComboBox* currentLineCombo_;
    QComboBox* themeCombo_; // M24 (14th knob): theme preset rows
    QSpinBox* rulerSpin_;
    QSpinBox* tabStopSpin_;
    QCheckBox* autoIndentCheck_;
    QCheckBox* tabFocusCheck_;
    QCheckBox* overviewRulerCheck_;
    QCheckBox* scrollPastEndCheck_;
    QCheckBox* autoCloseCheck_;
    QCheckBox* readOnlyCheck_;
    QCheckBox* indentGuidesCheck_;
    QCheckBox* softWrapCheck_; // M25 (14th options knob): word wrap
    // GATE 5 car U0 (15th options knob): the inlay DISPLAY mode. The combo's
    // row order IS the enum order (Off, Always, WhileCtrl) — the mapping is
    // the row index, never a name table, so it cannot drift silently. The
    // label beside it carries the app-seeded live face + the per-mode
    // meaning line that moves with the combo.
    QComboBox* inlayModeCombo_;
    QLabel* inlayFaceLabel_;
    QString inlayFaceSeed_; // the app-composed counts sentence, kept for the
                            // combo slot to re-append its meaning line to
    void updateInlayFaceLabel(); // seed + the SELECTED mode's meaning line —
                                 // re-composed on every combo move, never a
                                 // second counting place
    // M20 font/zoom trio. The dialog edits only family + pixel size +
    // factor; seedFont_ (pushed by setSettings) carries the font's REST
    // (weight, style, the no-hinting strategy the editor's metrics rule
    // depends on) through settings(), so a seed->controls->collect round
    // trip yields a QFont EQUAL to the seed, not merely similar. (A
    // QFontComboBox currentFont() is not usable wholesale: it carries
    // its own size and style.) The template's fonts are pixel-sized by
    // the demo contract (the library default recipe is too).
    QFontComboBox* fontCombo_;
    QSpinBox* fontPxSpin_;
    QDoubleSpinBox* zoomSpin_;
    QFont seedFont_;
};

} // namespace qmn::app
