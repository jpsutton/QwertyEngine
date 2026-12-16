// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/AudioEngine.h"
#include "gfx/Stage.h"
#include "shell/Assets.h"
#include "shell/Dialog.h"
#include "shell/Feature.h"
#include "shell/GameInstall.h"
#include "shell/Movie.h"
#include "shell/ScreenScript.h"

#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QSet>
#include <QTimer>

#include <functional>
#include <memory>
#include <vector>

namespace qe {

class ListBox;
class TextBox;
class EditBox;
class Session;

// What features ask of a named element (spec 03 §7.2).
enum class ButtonOp { Show = 0, Hide = 1, Highlight = 2, Disable = 3, Enable = 4 };

// The three switches of the Audio preferences page (spec 07 §2.3). The shell asks
// these before every sound.
struct AudioPrefs {
    bool voice = true;
    bool music = true;
    bool effects = true;
};

// One thing on the screen that reacts to the pointer: a script button, a menu
// title or item, a title-bar box, or a control-panel button (spec 03 §8).
struct Hot {
    enum class Kind { ScreenButton, SubMenu, MenuItem, TitleButton, Control };
    enum class State { Normal, Hover, Pressed };

    Kind kind = Kind::ScreenButton;
    QString name;
    QString action;
    int controlId = 0;           // Kind::Control
    bool radio = false;          // 5-frame radio button of a control panel
    bool radioChecked = false;
    SpritePtr sprite;
    int frameHeight = 0;
    int frameCount = 4;
    bool highlight = true;       // YES_HIGHLIGHT
    bool disabled = false;
    bool hidden = false;
    bool forcedHighlight = false; // ButtonOp::Highlight
    bool focused = false;
    State state = State::Normal;

    // Rollover popup and tip clip.
    SpritePtr popup;
    int popupFrameHeight = 0;
    QString tipName;
    int tipId = -1;
    bool popupShown = false;
    qint64 hoverStart = 0;

    // Menus.
    Hot *parent = nullptr;       // MenuItem: its sub-menu
    std::vector<Hot *> items;    // SubMenu
    bool open = false;
    QRect itemArea;              // SubMenu: the hot area over its open items

    int frame() const;
};

// The application shell (spec 03): screens built from scripts, navigation, the
// widget set, help, message boxes, sound policy and input routing.
class Shell : public QObject
{
    Q_OBJECT
public:
    using FeatureFactory = std::function<Feature *(Shell &)>;
    using ActionHandler = std::function<void(Shell &)>;

    Shell(GameInstall &install, AudioEngine &audio, QObject *parent = nullptr);
    ~Shell() override;

    Stage &stage() { return m_stage; }
    Assets &assets() { return m_assets; }
    GameInstall &install() { return m_install; }
    AudioEngine &audio() { return m_audio; }
    AudioPrefs &prefs() { return m_prefs; }
    Session *session() const { return m_session; }
    void setSession(Session *s) { m_session = s; }
    // File choosers are provided by the application (the core has no widgets).
    // `save` chooses a file to write; the result is empty when cancelled.
    using FileChooser = std::function<QString(const QString &title, const QString &filter, bool save, const QString &defaultName)>;
    void setFileChooser(FileChooser f) { m_fileChooser = std::move(f); }
    QString chooseFile(const QString &title, const QString &filter, bool save, const QString &defaultName = QString()) const
    {
        return m_fileChooser ? m_fileChooser(title, filter, save, defaultName) : QString();
    }
    QString str(int stringId) const { return m_install.str(stringId); }

    // Screen features (named by FEATURE lines and by navigation to a bare name) and
    // modal actions (Progress, About, ...).
    void registerFeature(const QString &name, FeatureFactory factory);
    void registerAction(const QString &name, ActionHandler handler);
    Feature *feature() const { return m_feature.get(); }
    QString featureName() const { return m_featureName; }

    // Navigate to the first script (INI `FirstScript`, default mvLogo.fsc).
    bool start();

    // Input in 640x480 stage coordinates.
    void mouseMove(const QPoint &p);
    void mousePress(const QPoint &p, Qt::MouseButton b);
    void mouseRelease(const QPoint &p, Qt::MouseButton b);
    void keyPress(QKeyEvent *e);
    void keyRelease(QKeyEvent *e);
    void setApplicationActive(bool active);
    // The window was asked to close.
    void closeRequested();

    // Navigation (spec 03 §6): a `.fsc` target loads a script, anything else is a
    // named action or feature. postNavigate() runs on the next idle pass.
    void navigate(const QString &target);
    void postNavigate(const QString &target);
    // The idle pass: feature idle, transitions, deferred navigation. Driven by a
    // timer in the application, called directly by tests.
    void idle();

    // Current screen: name of the SCREEN or TRANSITION script (e.g. "MAIN").
    const QString &screenName() const { return m_screenName; }
    const QStringList &history() const { return m_history; }
    // The script loaded before the current one (the original keeps an unbounded list of every
    // screen script it loaded, separate from the click history), or empty.
    QString screenBefore() const { return m_loadedScripts.size() >= 2 ? m_loadedScripts[m_loadedScripts.size() - 2] : QString(); }
    QString currentHistoryEntry() const { return m_history.isEmpty() ? QString() : m_history.last(); }
    int appMode() const { return m_appMode; }
    void setAppMode(int mode) { m_appMode = mode; }

    // Feature -> shell operations on named elements (spec 03 §7.2). A name that
    // matches nothing is ignored.
    void setElement(const QString &name, ButtonOp op);
    bool elementEnabled(const QString &name) const;
    bool elementVisible(const QString &name) const;
    // The standard menu state for non-game features (spec 03 §7.2).
    void applyCommonFeatureState();
    // The state of a game: pause/exit on, go-to off.
    void applyGameState();

    // A full-screen feature draws its own background: `mavis.res` bitmap `id`, whose
    // palette becomes the screen palette (spec 07 §4.3).
    void setBackground(int mavisBitmapId);

    // Control panel (CONTROLS) access by control id.
    void setControl(int id, ButtonOp op);
    bool controlEnabled(int id) const;
    bool controlVisible(int id) const;
    Hot *controlHot(int id);
    ListBox *listBox(int id) const;
    TextBox *textBox(int id) const;
    EditBox *editBox(int id) const;
    void setControlFocus(int id);
    void clearControlFocus() { focusHot(nullptr); }
    // Windows sends a synthetic pointer move when a window opens or closes under a resting pointer
    // (spec 03 §8.5): hover is re-evaluated at the last known position.
    void scheduleHoverRefresh();
    void setRadioChecked(int id, bool checked);

    // Help and message boxes (spec 03 §9).
    int helpBoard() const { return m_helpBoard; }
    int mavisBoard() const { return m_mavisBoard; }
    void setHelpText(int stringId) { m_helpStringId = stringId; }
    int helpTextId() const { return m_helpStringId; }
    void showHelpForString(int stringId);
    void showScreenHelp();
    void toggleHelpMode();
    bool helpMode() const { return m_helpMode; }
    void showMessage(const QString &text, const std::vector<int> &buttons = {1}, std::function<void(int)> result = {}, int focusButton = 0);

    // Dialogs.
    void openDialog(std::unique_ptr<Dialog> dialog);
    void closeDialog(Dialog *which = nullptr);
    bool dialogOpen() const { return m_dialog != nullptr; }
    // How many dialogs are open (stacked ones included): later ones paint above earlier ones.
    int dialogDepth() const { return int(m_dialogStack.size()) + (m_dialog ? 1 : 0); }

    // Sound (spec 07 §2): every call honours the user's switches.
    void playVoice(const QString &clipName);
    void playVoiceId(int clipId, const QString &container = QStringLiteral("sound.res"));
    // Plays only when `key` is not yet set, then sets it. Returns whether it played.
    bool playVoiceOnce(const QString &key, int clipId);
    bool playVoiceOnce(const QString &key, const QString &clipName);
    void fadeVoice(int ms = 500);
    void playEffect(int clipId, const QString &container = QStringLiteral("sound.res"));
    void playEffectNamed(const QString &container, const QString &name);
    // Music by file name (a name with '.' is a disk file) with the lookup of spec 07 §2.4.
    void playMusic(const QString &name, bool loop);
    void stopMusic();
    void stopAllSounds(int fadeMs = 500);
    bool onceKeySet(const QString &key) const { return m_onceKeys.contains(key); }
    void setOnceKey(const QString &key) { m_onceKeys.insert(key); }
    void clearOnceKeys() { m_onceKeys.clear(); }

    // "Click on Mavis" (spec 03 §7.3).
    void playWaveDeck();

    // Time source (milliseconds); tests replace it.
    qint64 now() const { return m_clock ? m_clock() : m_realClock.elapsed(); }
    void setClock(std::function<qint64()> clock) { m_clock = std::move(clock); }
    // The shared 500 ms hover timer; tests call this instead of waiting.
    void hoverTick();

    // Called by a movie host when playback ended or was skipped.
    void movieFinished();
    // Plays a movie; returns false when it cannot be played (the shell then goes on
    // as if it had finished). Set by the application.
    void setMoviePlayer(std::function<bool(const QString &path, const QPoint &pos, bool skippable)> player)
    {
        m_moviePlayer = std::move(player);
    }
    bool movieActive() const { return m_movieActive; }
    // Play a Smacker or FLC movie over the screen with its top-left at `pos` (spec 07 §3.2).
    // `done` runs when it ended or was skipped; false when the file cannot be played (the caller
    // then goes on as if it had finished). A skippable movie ends on a key, a click or when the
    // application is deactivated.
    bool playMovie(const QString &path, const QPoint &pos, bool skippable, std::function<void()> done, bool holdLast = false);
    void endMovie();

    // Shut the application down.
    void quit();

signals:
    void quitRequested();
    void cursorShapeChanged(Qt::CursorShape shape);
    void windowTitleChanged(const QString &title);
    void minimizeRequested();
    void moveWindowBy(const QPoint &delta);
    // The pointer should be moved to this stage position (spec 08 §5.4).
    void warpCursorRequested(const QPoint &stagePos);

private:
    struct Controls;

    // Script loading (spec 03 §5.4).
    bool loadScript(const QString &fileName, bool chainedFromScreen = false);
    void buildScreen(const ScreenScript &s);
    void buildExtension(const ScreenScript &s, bool chainedFromScreen);
    void buildTransition(const ScreenScript &s);
    void buildMenu(const QString &menuScriptName);
    void applyHelpDefaults(const ScreenScript &s, bool inherit);
    void destroyScreen(bool keepBackground);
    void destroyControls();
    void destroyMenu();
    void destroyFeature();
    void addButtonHot(const ButtonDef &def, Hot::Kind kind, int z);
    void addControlHot(const ControlDef &def);
    void createFeature(const QString &name);
    void runAction(const QString &name);

    // Hot handling.
    Hot *hotAt(const QPoint &p) const;
    bool overTransparentButton(const QPoint &p) const;
    Hot *hotForSprite(const Sprite *s) const;
    void refreshHot(Hot &h);
    void enterHot(Hot *h);
    void leaveHot(Hot *h);
    void pressHot(Hot *h);
    void releaseHot(Hot *h, const QPoint &p);
    void activateHot(Hot *h);
    void hidePopup(Hot &h);
    void showPopup(Hot &h);
    void recordHistory(const QString &action);
    void openMenu(Hot *sub);
    void closeMenu();
    void revealNextMenuItems();
    void showHelpForHot(Hot *h);
    int helpStringForName(const QString &name) const;
    int helpStringForControl(int id) const;
    void layoutMenuItems(Hot &sub);
    void focusHot(Hot *h);
    std::vector<Hot *> focusOrder() const;
    Hot *findHot(const QString &name) const;
    void clearHover();

    GameInstall &m_install;
    AudioEngine &m_audio;
    Assets m_assets;
    Stage m_stage;
    AudioPrefs m_prefs;
    Session *m_session = nullptr;
    FileChooser m_fileChooser;

    // Current screen.
    QString m_screenName;
    SpritePtr m_background;
    bool m_scriptBackground = false; // the background came from a screen script's BACKGROUND line
    std::vector<std::unique_ptr<Hot>> m_hots;     // all buttons, menu entries and controls
    std::vector<SpritePtr> m_menuSprites;         // menu bar and title bar
    ScreenScript m_menuScript;
    bool m_hasMenu = false;
    std::unique_ptr<Controls> m_controls;
    std::unique_ptr<Feature> m_feature;
    QString m_featureName;
    bool m_featurePartScreen = false;
    QPoint m_pointer;
    bool m_pointerKnown = false, m_hoverRefreshPending = false;
    bool m_layered = false; // spec 03 §5.3 "layered" flag for EXTENSION scripts
    QStringList m_history;
    QStringList m_visited;
    QStringList m_loadedScripts;
    int m_appMode = 0;
    int m_helpStringId = 0;
    int m_helpBoard = 13107;
    int m_mavisBoard = 13100;
    bool m_helpMode = false;
    qint64 m_lastHelpToggle = -1000;
    bool m_disclaimerAccepted = false;

    // Input state.
    Hot *m_hovered = nullptr;
    Hot *m_pressed = nullptr;
    Hot *m_spaceHot = nullptr; // the push button held down with Space
    Hot *m_openMenu = nullptr;
    Hot *m_focus = nullptr;
    int m_menuReveal = 0;
    QTimer m_menuTimer;
    QTimer m_tipTimer;
    bool m_draggingTitle = false;
    QPoint m_dragStart;
    SpritePtr m_titleBar;
    bool m_active = true;

    // Dialogs.
    std::unique_ptr<Dialog> m_dialog;                    // the top dialog
    std::vector<std::unique_ptr<Dialog>> m_dialogStack;  // dialogs buried under it
    std::vector<std::unique_ptr<Dialog>> m_graveyard;

    // Transitions and deferred navigation.
    QString m_transitionResult;
    bool m_movieActive = false;
    bool m_movieSkippable = true;
    std::unique_ptr<Movie> m_movie;
    std::function<void()> m_movieDone;
    bool m_transitionDone = false;
    QStringList m_pendingNavigation;
    std::function<bool(const QString &, const QPoint &, bool)> m_moviePlayer;

    // Registries.
    QHash<QString, FeatureFactory> m_features;
    QHash<QString, ActionHandler> m_actions;

    // Sound policy.
    QSet<QString> m_onceKeys;
    QList<int> m_waveDeck;
    int m_waveNext = 0;

    QElapsedTimer m_realClock;
    std::function<qint64()> m_clock;
};

} // namespace qe
