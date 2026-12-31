// qmn-ide-demo's thin main (GATE 4 car I0): ALL window/panel logic lives
// in the qmn_ide_app static lib (IdeWindow) so tst_ide drives the exact
// doors the UI calls, offscreen (the qmn-demo shape, mirrored).
//
// The CLI face: one positional DIRECTORY = the project root (a file is a
// LOUD refusal on stderr + exit 1 — the tour law's CLI sibling: a door
// asked to do something that never happens never rides on silently);
// --exit-after-ms is the headless smoke door; --lsp arms the hub door
// (default OFF — tst_ide never spawns a server, and CI has no clangd
// guarantee, the demo law rides whole).

#include "IdeWindow.hpp"

#include <QApplication>
#include <QCommandLineParser>
#include <QDir> // car I5: the git report resolves git's repo-relative map onto
                // the disk (the same join the window's own doors do)
#include <QFile>    // GATE 5 car U2-3: the --settings up-front existence face
#include <QFileInfo>
#include <QTimer>

// THE CLI TASK FACE'S EXIT MAPPING (decided at the I4 close, see the site at
// the end of main): the shell's exit slot holds 0…255, and the runner's own
// sentinels — IdeWindow::kTaskExitCrashed (signal death / killed),
// kTaskExitFailedToStart, kTaskExitPending (which never reaches this mapping:
// the poll only calls it once the run ENDED) — plus any code over 255 do not
// fit, so those all become 1 ("not success") while the printed summary carries
// WHICH kind. A real child code 1…255 rides VERBATIM: the far side's exit code
// is the oracle (the fakeserver/dapfake/faketask law).
int cliTaskExitStatus(int taskExitCode)
{
    if (taskExitCode == 0)
        return 0;
    if (taskExitCode > 0 && taskExitCode <= 255)
        return taskExitCode;
    return 1;
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName(QStringLiteral("qmn-ide-demo"));
    // Configured, never typed (the clientInfo version law from the 1.8.0
    // close audit): CMake hands this target QMN_PACKAGE_VERSION.
    QCoreApplication::setApplicationVersion(QStringLiteral(QMN_PACKAGE_VERSION));

    QCommandLineParser parser;
    parser.setApplicationDescription(
        QStringLiteral("qtmonaco-native IDE (GATE 4 dogfood): project tree + "
                       "editor tabs + Find-in-Files over qmn::search. "
                       "Positional: ONE project directory."));
    parser.addHelpOption();
    parser.addPositionalArgument(QStringLiteral("project"),
                                 QStringLiteral("Project directory to open"),
                                 QStringLiteral("<project-dir>"));
    parser.addOption({QStringLiteral("exit-after-ms"),
                      QStringLiteral("Quit automatically after the given delay "
                                     "(headless smoke runs)"),
                      QStringLiteral("ms")});
    parser.addOption({QStringLiteral("lsp"),
                      QStringLiteral("Arm the LSP hub (built-in specs + "
                                     ".qmn/lsp.json under the project root) — "
                                     "off by default, like the demo's door")});
    parser.addOption({QStringLiteral("task"),
                      QStringLiteral("Run ONE configured task from .qmn/tasks.json "
                                     "and quit when it finishes (car I4). Explicit "
                                     "by construction — a task NEVER auto-runs; "
                                     "--exit-after-ms is a cap here, not the "
                                     "lifetime."),
                      QStringLiteral("label")});
    parser.addOption({QStringLiteral("task-default"),
                      QStringLiteral("Run the \"default\": true task instead of "
                                     "naming one (same I4 face as Ctrl+Shift+B)")});
    parser.addOption({QStringLiteral("settings"),
                      QStringLiteral("Layer ONE settings file on TOP of the chain "
                                     "(app file -> project .qmn/settings.json -> this "
                                     "one). GATE 5 car U2-3: an ASKED file that does "
                                     "not exist makes the ASK impossible — loud, exit "
                                     "1 — while a malformed one is a REFUSAL the chain "
                                     "prints and runs on the layers below (the answer "
                                     "set's precedence table, the --git-report "
                                     "posture for the impossible face)."),
                      QStringLiteral("file")});
    parser.addOption({QStringLiteral("git-report"),
                      QStringLiteral("Print the project's git face and the change "
                                     "marks of the files git itself names (car I5). "
                                     "READ-ONLY by construction: the report spawns "
                                     "git's read commands and nothing else, and it "
                                     "is the LIVE RITUAL's face — a real repo's real "
                                     "numbers, never a ctest entry.")});
    parser.process(app);

    const QStringList positionals = parser.positionalArguments();
    if (positionals.size() > 1) {
        fprintf(stderr, "qmn-ide-demo: exactly ONE project directory "
                        "expected, got %d paths — run --help\n",
                positionals.size());
        return 1;
    }

    // GATE 5 car U2-3: THE --settings LAYER — the table's top row, asked from the
    // CLI. THE UP-FRONT CHECK is the `--git-report` posture's CLI face: an ASKED
    // file that is not there makes the ASK IMPOSSIBLE — LOUD, exit 1, in EVERY
    // mode, before any window exists (the same shape as the directory refusal
    // above). It does NOT replace the reader's own `settings-missing-file` /
    // `settings-unreadable` faces: a file that exists at check time and dies
    // before the read refuses through the chain, and the palette re-read reports
    // it — the up-front check is the deterministic CLI half of one name, not a
    // second face. A file that EXISTS but is MALFORMED is NOT this face: it is a
    // REFUSAL, the chain runs on the layers below, and the exit code stays the
    // RUN's own (answer 5: a settings typo is not the reason a report did not
    // run — the I4 exit-code law cuts both ways).
    const QString explicitSettings = parser.value(QStringLiteral("settings"));
    if (parser.isSet(QStringLiteral("settings"))) {
        // The empty-value half is MEASURED face, not a guess: the parser answers an
        // unset option as an empty string, so `isEmpty()` WITHOUT `isSet` means
        // "never asked" (Skipped, not an event), while `isSet` with an EMPTY value
        // is an asked path that names nothing — the ask-is-impossible face too (an
        // empty string is not a file).
        if (explicitSettings.isEmpty() || !QFile::exists(explicitSettings)) {
            fprintf(stderr, "qmn-ide-demo: --settings file not found: '%s' — the ask "
                            "is impossible (run --help)\n",
                    explicitSettings.toLocal8Bit().constData());
            return 1;
        }
    }

    qmn::app::IdeWindow window;
    // The explicit layer is REGISTERED before the project door so the ONE chain
    // read openProject performs already carries it — the chain has no second read
    // moment, and a layer handed over too late would be a second behavior of the
    // door (the two-sources class). No project at all = the chain never reads at
    // startup: the window then runs on the VIEW-default floor, and the palette's
    // re-read row is the lever (the trigger rule's honest face, pinned).
    window.setExplicitSettingsFile(explicitSettings);
    if (!positionals.isEmpty()) {
        const QFileInfo info(positionals.first());
        if (!info.isDir()) {
            fprintf(stderr, "qmn-ide-demo: the project must be a DIRECTORY "
                            "(got '%s') — run --help\n",
                    positionals.first().toLocal8Bit().constData());
            return 1;
        }
        // The root FIRST, the hub SECOND: openProject folds .qmn/lsp.json
        // into the session and setLspEnabled replays the already-read
        // config (the demo reads config at ctor time; the IDE knows its
        // root earlier and folds at the root door).
        // GATE 5 car U2 machine U2-4: the project door can now REFUSE, and the CLI must
        // honor that (the door used to be `void`). At STARTUP it cannot: the switch
        // refuses only while a tab it would close is DIRTY, and a startup has no tabs at
        // all — so this branch is the door's contract, not a routine event, and it stays
        // because a door that ignores its own refusal is a door that lies. Exit 1 is the
        // `--git-report` "the ask was impossible" face.
        if (!window.openProject(info.absoluteFilePath())) {
            fprintf(stderr, "qmn-ide-demo: project switch refused: %s\n",
                    window.sessionSummary().toLocal8Bit().constData());
            return 1;
        }
        // THE SESSION FACE, printed exactly when it has something to say (U2-3's
        // answer-5 posture, re-spent: the CLI reads the SAME door as the palette and the
        // status bar, a REFUSAL prints, and the exit code stays the RUN's own — a broken
        // session file is not the reason a report did not run. Absence is NOT printed: a
        // project that was never opened has no session file, and printing that on every
        // real run is noise, not truth.)
        if (!window.sessionReadFace().isEmpty() || !window.sessionWriteFace().isEmpty()
            || !window.sessionStateFace().isEmpty() || window.sessionTabsSkipped() > 0
            || window.sessionCapSkippedRead() > 0 || window.sessionCapSkippedWrite() > 0) {
            fprintf(stderr, "%s\n", window.sessionSummary().toLocal8Bit().constData());
        }
        // Answer 5's PRINT half, as a DOOR not a substring: the CLI modes read the
        // chain at the SAME one door, and a REFUSAL prints into the run's output —
        // the exit code stays the run's own. `settingsRefusalCount()` is the count
        // the face was built from; the sentence itself is the reader's ONE summary
        // builder (no second sentence factory in main).
        if (window.settingsRefusalCount() > 0)
            fprintf(stderr, "%s\n", window.settingsSummary().toLocal8Bit().constData());
    }
    if (parser.isSet(QStringLiteral("lsp")))
        window.setLspEnabled(true);
    window.show();

    // ---- car I4: the task face (the CLI door of the runner) --------------
    // Explicit by construction: a task NEVER auto-runs, and the CLI asks
    // LOUDLY when it is asked to run one with no project to read the config
    // from (the tour law's CLI sibling). The MEASURED face prints to stderr
    // when the run ENDS — that is what the repo-build ritual's numbers ride
    // (PLAN's opening record: a live ritual, never a ctest entry, and NO
    // wall-clock ever pinned).
    const QString taskLabel = parser.value(QStringLiteral("task"));
    const bool askDefault = parser.isSet(QStringLiteral("task-default"));
    if (!taskLabel.isEmpty() && askDefault) {
        fprintf(stderr, "qmn-ide-demo: --task and --task-default are two asks — "
                        "pick one\n");
        return 1;
    }
    const bool askTask = !taskLabel.isEmpty() || askDefault;
    int taskRc = 0; // the CLI's own exit code when a task was asked (see the
                    // mapping helper above; a never-finishing run leaves 0)
    if (askTask) {
        if (positionals.isEmpty()) {
            fprintf(stderr, "qmn-ide-demo: --task needs a project directory "
                            "(the config lives in <root>/.qmn/tasks.json)\n");
            return 1;
        }
        const bool started = askDefault ? window.runDefaultTask()
                                        : window.runTask(taskLabel);
        if (!started) {
            fprintf(stderr, "qmn-ide-demo: задача отклонена: %s\n",
                    window.taskRunSummary().toLocal8Bit().constData());
            return 1;
        }
        auto* poll = new QTimer(&app);
        poll->setInterval(25);
        QObject::connect(poll, &QTimer::timeout, &app, [&window, poll, &taskRc] {
            if (window.taskRunning())
                return; // the run's own state is the only face polled (NO
            poll->stop(); //  wall-clock is ever asserted — the far side's
            taskRc = cliTaskExitStatus(window.taskExitCode());
            fprintf(stderr, "%s\n", //  exit code is the oracle)
                    window.taskRunSummary().toLocal8Bit().constData());
            QApplication::quit();
        });
        poll->start();
    }

    // ---- car I5: the git report (the LIVE RITUAL's CLI door) --------------
    // READ-ONLY BY CONSTRUCTION: the report only ever asks the window's own
    // doors, and every git call behind them is a read. The door exists because a
    // live ritual needs a FACE — what a REAL repository produces: which faces the
    // untracked/ignored pair takes, which blobs the size cap refuses, how many
    // hunks a real edit yields — printed where a human can read them. NEVER a
    // ctest entry: git's own bytes are a version-stable contract (the reason the
    // deterministic faketask/fakeserver/dapfake class is not needed for THIS
    // spawn), while a real repo's CONTENT is exactly what must stay out of CI.
    // THE EXIT CODE: 0 = the report RAN (a reported face — "this is not a
    // repository", "this blob is over the cap" — is the TRUTH, not a failure);
    // 1 = the ask was impossible (no project directory to ask about).
    if (parser.isSet(QStringLiteral("git-report"))) {
        if (positionals.isEmpty()) {
            fprintf(stderr, "qmn-ide-demo: --git-report needs a project directory "
                            "(the same one positional as the project door)\n");
            return 1;
        }
        // THE CAPS OF THE REPORT ITSELF, named, with the excess PRINTED (the
        // skip-honesty law I2 froze, riding the ritual face too): a report that
        // silently truncates is a report that lies about the repository's size.
        constexpr int kReportListMax = 50;  // status rows printed
        constexpr int kReportFileMax = 12;  // files opened for the mark table
        constexpr int kReportRowsMax = 8;   // mark rows printed per file
        // car I6 J2: THE RENAME FACE, asked and ANSWERED here (the owner's decision
        // at J2's opening: the report grows the face, the caps of the report itself
        // bound it, and the excess is PRINTED like every other cap here). Over THIS
        // repository the honest answer is zero candidates — a real working tree with
        // no `D ` and no `?? ` pair to link — and a report that printed nothing at
        // all would leave a reader unable to tell "zero" from "not implemented", so
        // the line names the counts even when they are zero.
        constexpr int kReportRenamePairsMax = 12;    // pair rows printed
        constexpr int kReportRenameRefuseMax = 12;   // refusal rows printed
        // GATE 5 car U2-3: the settings chain joins the report's face list — the
        // report prints EVERY project-level face it owns, and the chain is one
        // (printed UNCONDITIONALLY here: a clean "применено полей N" line is a face
        // too, and the report that prints nothing for a working chain would leave
        // "read and clean" indistinguishable from "never read"). The refusal-only
        // print above stays the rule for the OTHER modes, where the run's own
        // summary owns the output and settings prose rides out only when it has a
        // name to carry.
        fprintf(stderr, "%s\n", window.settingsSummary().toLocal8Bit().constData());
        // GATE 5 car U2-4: THE SESSION LINE, printed UNCONDITIONALLY like the settings
        // line for the SAME reason — a report that prints nothing leaves "read and
        // found nothing" indistinguishable from "never read". This face matters to the
        // REPORT specifically: the project door just WROTE `.qmn/session.json` into the
        // tree the report describes, so the report's own status rows now contain a file
        // this app made, and the line right above them says so out loud instead of
        // leaving a reader to wonder where the row came from.
        fprintf(stderr, "%s\n", window.sessionSummary().toLocal8Bit().constData());
        fprintf(stderr, "%s\n", window.gitSummary().toLocal8Bit().constData());
        const QStringList listed = window.gitStatusPaths();
        int printed = 0;
        for (const QString& rel : listed) {
            if (printed >= kReportListMax)
                break;
            const QString abs =
                QDir(window.gitRepoRoot()).absoluteFilePath(rel); // the map's frame
            const QColor ink = qmn::app::IdeWindow::gitTreeColorFor(
                window.gitTreeFaceForPath(abs));
            fprintf(stderr, "  статус: «%s» XY='%s' лицо='%s' ink=%s\n",
                    rel.toLocal8Bit().constData(),
                    window.gitStatusCodeForPath(abs).toLocal8Bit().constData(),
                    window.gitTreeFaceForPath(abs).toLocal8Bit().constData(),
                    ink.isValid() ? ink.name().toLocal8Bit().constData() : "по умолчанию");
            ++printed;
        }
        if (listed.size() > printed)
            fprintf(stderr, "  (строк статуса пропущено: %lld)\n",
                    static_cast<long long>(listed.size() - printed));
        // ---- THE PAIRING, as DATA: the accepted pairs, the refusals BY NAME, and
        // the counted caps. No sentence is invented here — every value is a window
        // door, and the window is where the pairing was computed.
        fprintf(stderr, "  переименования: пар %d (git назвал %d) · сравнено %d · "
                        "кандидатов: удалённых %d, новых %d\n",
                window.renamePairCount(), window.renameGitNamedCount(),
                window.renameComputes(), window.renameDeletedCandidates(),
                window.renameAddedCandidates());
        if (window.renameComputeSkips() > 0)
            fprintf(stderr, "  (капка сравнений: не смотрели %d пар)\n",
                    window.renameComputeSkips());
        if (window.renameAmbiguousCount() > 0)
            fprintf(stderr, "  (неоднозначных отказов: %d)\n",
                    window.renameAmbiguousCount());
        const QStringList pairs = window.renamePairsText();
        int printedPairs = 0;
        for (const QString& row : pairs) {
            if (printedPairs >= kReportRenamePairsMax)
                break;
            fprintf(stderr, "  пара: %s\n", row.toLocal8Bit().constData());
            ++printedPairs;
        }
        if (pairs.size() > printedPairs)
            fprintf(stderr, "  (пар пропущено: %lld)\n",
                    static_cast<long long>(pairs.size() - printedPairs));
        const QStringList refusals = window.renameRefusals();
        int printedRefusals = 0;
        for (const QString& row : refusals) {
            if (printedRefusals >= kReportRenameRefuseMax)
                break;
            // THE NAME ONLY, like every other report row (the status rows print
            // `лицо='untracked'`, not prose): the report is DATA, and the sentence
            // has exactly ONE maker — the window's own truth lines, which a human
            // reads in the dock label and in `gitBaseSummary()`.
            fprintf(stderr, "  отказ: %s\n", row.toLocal8Bit().constData());
            ++printedRefusals;
        }
        if (refusals.size() > printedRefusals)
            fprintf(stderr, "  (отказов пропущено: %lld)\n",
                    static_cast<long long>(refusals.size() - printedRefusals));
        int opened = 0;
        for (const QString& rel : listed) {
            if (opened >= kReportFileMax)
                break;
            const QString abs = QDir(window.gitRepoRoot()).absoluteFilePath(rel);
            if (!QFileInfo(abs).isFile())
                continue; // a COLLAPSED directory entry (git's -u normal form):
                          // there is no file to open, and saying so is the face
            if (!window.openFile(abs)) {
                fprintf(stderr, "  файл «%s»: не открыт\n", rel.toLocal8Bit().constData());
                continue;
            }
            ++opened;
            fprintf(stderr, "  файл «%s»: лицо-база='%s' · лицо-пара='%s' · %s\n",
                    rel.toLocal8Bit().constData(),
                    window.gitBaseFaceForPath(abs).toLocal8Bit().constData(),
                    window.renameFaceForPath(abs).toLocal8Bit().constData(),
                    window.gitBaseSummary().toLocal8Bit().constData());
            const int changes = window.changeCount();
            for (int row = 0; row < qMin(changes, kReportRowsMax); ++row) {
                int line = 0, span = 0, baseLine = 0, baseSpan = 0;
                QString kind;
                if (!window.changeAt(row, &line, &span, &baseLine, &baseSpan, &kind))
                    break; // the out-of-range face: the row is NOT guessed
                fprintf(stderr, "    #%d %s буфер:%d+%d базовая:%d+%d · %s\n",
                        row, kind.toLocal8Bit().constData(), line, span, baseLine,
                        baseSpan, window.changeTextAt(row).toLocal8Bit().constData());
            }
            if (changes > kReportRowsMax)
                fprintf(stderr, "    (строк разметки пропущено: %d)\n",
                        changes - kReportRowsMax);
        }
        if (listed.size() > opened)
            fprintf(stderr, "  (файлов открыто для разметки: %d, записей статуса: "
                            "%lld — капка репорта %d)\n",
                    opened, static_cast<long long>(listed.size()), kReportFileMax);
        return 0;
    }

    const QString exitAfterMs = parser.value(QStringLiteral("exit-after-ms"));
    if (!exitAfterMs.isEmpty())
        QTimer::singleShot(exitAfterMs.toInt(), &app, &QApplication::quit);
    app.exec();
    // THE CLI'S EXIT CODE IS THE TASK'S (decided at the I4 close): the face is
    // "run this task and tell me the truth", and a build wrapper that reports 0
    // for a failing build is a LIE. The mapping and its honest limit:
    //   0            -> 0
    //   1…255        -> the child's own code, VERBATIM (the far-side oracle law)
    //   anything else-> 1 — the shell's exit slot cannot hold a signal death,
    //                   a failed spawn or a code over 255, so the process says
    //                   "not success" and the printed summary carries WHICH
    //                   kind (crashed / killed / could not start). Never a fake
    //                   0, never an invented child number.
    // A run that never finished (the --exit-after-ms cap quit the app first)
    // leaves taskRc at 0 for the APP's own success — the cap is the smoke door,
    // and the run's face stays in the window's doors, not in the exit code.
    return taskRc;
}
