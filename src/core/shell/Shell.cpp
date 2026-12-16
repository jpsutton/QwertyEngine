// SPDX-License-Identifier: GPL-3.0-or-later
#include "shell/Shell.h"

#include "shell/Controls.h"
#include "shell/Text.h"

#include <QPainter>
#include <QRandomGenerator>

#include <algorithm>

namespace qe {

// ------------------------------------------------------------------------ Hot

int Hot::frame() const
{
    if (radio) {
        if (disabled)
            return 3;
        if (radioChecked)
            return focused ? 4 : 2;
        return focused ? 1 : 0;
    }
    if (disabled)
        return 3;
    if (kind == Kind::SubMenu && open)
        return 0; // an open sub-menu's title is drawn normal (spec 03 §8.4)
    if (!highlight && kind != Kind::Control)
        return 0; // NO_HIGHLIGHT: the frame never changes
    if (state == State::Pressed)
        return 2;
    if (state == State::Hover || forcedHighlight || focused)
        return 1;
    return 0;
}

struct Shell::Controls {
    std::vector<std::unique_ptr<ListBox>> lists;
    std::vector<std::unique_ptr<TextBox>> texts;
    std::vector<std::unique_ptr<EditBox>> edits;
};

namespace {

constexpr int kZButtons = 100;
constexpr int kZMenuBar = 20;
constexpr int kZMenuItems = 120;
constexpr int kZControls = 150;

// Click sound of a hotspot by its name (spec 03 §8.2).
int clickSoundFor(const QString &name)
{
    static const QHash<QString, int> named = {
        {QStringLiteral("IDC_LESSON_AREA"), 3604}, {QStringLiteral("IDC_FUN_AND_GAMES"), 3605},
        {QStringLiteral("IDC_GLOBE"), 3607},       {QStringLiteral("IDC_VCR"), 3608},
        {QStringLiteral("IDC_LES_DESIGN"), 3609},  {QStringLiteral("IDC_MEDIA_CTR"), 3700},
        {QStringLiteral("IDC_ERGONOMICS"), 3701},  {QStringLiteral("IDC_PRACTICE"), 3702},
    };
    const auto it = named.constFind(name);
    if (it != named.constEnd())
        return it.value();
    static const QSet<QString> games = {
        QStringLiteral("IDC_SUB_GAME"),       QStringLiteral("IDC_SPACE_GAME"),   QStringLiteral("IDC_CHAMELEON_GAME"),
        QStringLiteral("IDC_RACE_GAME"),      QStringLiteral("IDC_SUPERMARKET_GAME"), QStringLiteral("IDC_FLY_GAME"),
        QStringLiteral("IDC_PENGUIN_GAME"),   QStringLiteral("IDC_CRTRLAB_GAME")};
    if (games.contains(name))
        return 3606;
    return 3600;
}

int rand15()
{
    return int(QRandomGenerator::global()->bounded(32768));
}

// Random(lo, hi) as the original computes it (spec 04 §12): inclusive bounds.
int randomRange(int lo, int hi)
{
    return lo + rand15() * (hi - lo + 1) / 32768;
}

} // namespace

// ------------------------------------------------------------------------ Shell

Shell::Shell(GameInstall &install, AudioEngine &audio, QObject *parent)
    : QObject(parent), m_install(install), m_audio(audio), m_assets(install)
{
    m_realClock.start();
    m_tipTimer.setInterval(500);
    connect(&m_tipTimer, &QTimer::timeout, this, &Shell::hoverTick);
    m_menuTimer.setSingleShot(false);
    connect(&m_menuTimer, &QTimer::timeout, this, &Shell::revealNextMenuItems);
    m_controls = std::make_unique<Controls>();
}

Shell::~Shell()
{
    destroyFeature();
}

void Shell::registerFeature(const QString &name, FeatureFactory factory)
{
    m_features.insert(name.toLower(), std::move(factory));
}

void Shell::registerAction(const QString &name, ActionHandler handler)
{
    m_actions.insert(name.toLower(), std::move(handler));
}

bool Shell::start()
{
    const QString first = m_install.ini().value(QStringLiteral("Mavis Beacon 10"), QStringLiteral("FirstScript"),
                                                QStringLiteral("mvLogo.fsc"));
    // The title and logo sequence is silent apart from the movies' own sound
    // (spec 07 §2.4).
    stopMusic();
    navigate(first);
    return !m_screenName.isEmpty();
}

// ------------------------------------------------------------------ navigation

void Shell::navigate(const QString &target)
{
    if (target.isEmpty())
        return;
    // Navigating discards pending input; nothing is queued here.
    if (target.contains(QStringLiteral(".fsc"), Qt::CaseInsensitive)) {
        if (!loadScript(target))
            showMessage(str(41219));
        return;
    }
    runAction(target);
}

void Shell::postNavigate(const QString &target)
{
    m_pendingNavigation.append(target);
}

void Shell::runAction(const QString &name)
{
    const QString key = name.toLower();
    if (key == QLatin1String("popup") || key == QLatin1String("help"))
        return;
    if (key == QLatin1String("pause")) {
        if (m_feature)
            m_feature->pause();
        return;
    }
    if (key == QLatin1String("exit")) {
        stopAllSounds(500);
        destroyFeature();
        quit();
        return;
    }
    if (key == QLatin1String("minimize")) {
        emit minimizeRequested();
        return;
    }
    if (key == QLatin1String("goback")) {
        if (m_history.size() >= 2) {
            const QString previous = m_history[m_history.size() - 2];
            m_history.removeLast();
            navigate(previous);
        }
        return;
    }
    if (key == QLatin1String("quickhelp")) {
        toggleHelpMode();
        return;
    }
    if (key == QLatin1String("playwave")) {
        playWaveDeck();
        return;
    }
    if (key == QLatin1String("tryspeedtest")) {
        // The original does nothing here; the Speed Test button of the game menu is
        // meant to open the speed-test screen (spec 99 A2).
        navigate(QStringLiteral("mvSpeedTst.fsc"));
        return;
    }
    if (key == QLatin1String("systemprefs") || key == QLatin1String("launchbrowser"))
        return;
    if (key == QLatin1String("aboutmavis")) {
        dialogs::showAbout(*this);
        return;
    }
    if (key == QLatin1String("disclaimer")) {
        // The video viewer's disclaimer (spec 03 §9.6): shown until accepted once per session.
        if (m_disclaimerAccepted) {
            navigate(QStringLiteral("mvVCR.fsc"));
            return;
        }
        dialogs::showSystemMessage(*this, QStringLiteral("Please Read This Important Information"), str(65), true,
                                     [this](int result) {
                                         if (result == 1) {
                                             m_disclaimerAccepted = true;
                                             navigate(QStringLiteral("mvVCR.fsc"));
                                         }
                                     },
                                     QSize(482, 244));
        return;
    }
    const auto action = m_actions.constFind(key);
    if (action != m_actions.constEnd()) {
        action.value()(*this);
        if (m_feature)
            m_feature->reactivated();
        return;
    }
    if (m_features.contains(key)) {
        stopAllSounds(500);
        m_featurePartScreen = true; // a bare feature is layered on the current screen
        createFeature(name);
        return;
    }
    // Unknown names do nothing.
}

void Shell::recordHistory(const QString &action)
{
    static const QSet<QString> excluded = {
        QStringLiteral("POPUP"),       QStringLiteral("PAUSE"),         QStringLiteral("mvExit.fsc"),
        QStringLiteral("MvLogin.fsc"), QStringLiteral("PlayWave"),      QStringLiteral("MINIMIZE"),
        QStringLiteral("Disclaimer"),  QStringLiteral("AboutMavis"),    QStringLiteral("LaunchBrowser"),
        QStringLiteral("TrySpeedTest"), QStringLiteral("mvFly.fsc"),    QStringLiteral("mvSub.fsc"),
        QStringLiteral("mvGroc.fsc"),  QStringLiteral("mvCham.fsc"),    QStringLiteral("mvPeng.fsc"),
        QStringLiteral("mvCreLab.fsc"), QStringLiteral("mvRace.fsc"),   QStringLiteral("mvSpace.fsc")};
    if (action.isEmpty() || excluded.contains(action))
        return;
    if (action.endsWith(QStringLiteral("Prefs")) && !m_history.isEmpty() && m_history.last().endsWith(QStringLiteral("Prefs")))
        return;
    m_history.append(action);
    while (m_history.size() > 7)
        m_history.removeFirst();
}

void Shell::idle()
{
    if (!m_graveyard.empty())
        m_graveyard.clear();
    m_audio.tick();
    if (m_movie) {
        m_movie->update();
        if (!m_movie->playing() && !m_movie->holding())
            m_movie.reset();
    }
    if (m_feature && !m_dialog)
        m_feature->idle();
    if (m_transitionDone) {
        m_transitionDone = false;
        const QString next = m_transitionResult;
        m_transitionResult.clear();
        if (!next.isEmpty())
            postNavigate(next);
    }
    if (!m_pendingNavigation.isEmpty()) {
        const QString next = m_pendingNavigation.takeFirst();
        navigate(next);
    }
}

void Shell::quit()
{
    emit quitRequested();
}

void Shell::closeRequested()
{
    if (m_screenName == QLatin1String("CREDITS") || m_screenName == QLatin1String("TITLE")) {
        runAction(QStringLiteral("EXIT"));
        return;
    }
    stopAllSounds(500);
    navigate(m_install.ini().value(QStringLiteral("Mavis Beacon 10"), QStringLiteral("ExitScript"), QStringLiteral("mvExit.fsc")));
}

void Shell::setApplicationActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    m_audio.setPaused(!active);
    if (m_dialog)
        m_dialog->applicationActivated(active);
    if (m_feature)
        m_feature->applicationActivated(active);
    if (!active && m_movieActive && m_movieSkippable)
        endMovie(); // deactivation ends a skippable movie
}

void Shell::movieFinished()
{
    m_movieActive = false;
    m_transitionDone = true;
}

bool Shell::playMovie(const QString &path, const QPoint &pos, bool skippable, std::function<void()> done, bool holdLast)
{
    m_movie = std::make_unique<Movie>(m_stage, m_audio, [this]() { return now(); });
    const bool sound = m_prefs.effects && m_install.digitalAudio();
    if (path.isEmpty() || !m_movie->open(path, pos, sound)) {
        m_movie.reset();
        return false;
    }
    m_movie->setHoldLast(holdLast);
    m_movieActive = true;
    m_movieSkippable = skippable;
    m_movieDone = std::move(done);
    fadeVoice(0);
    m_movie->start([this]() {
        m_movieActive = false;
        auto d = std::move(m_movieDone);
        m_movieDone = nullptr;
        if (d)
            d();
    });
    return true;
}

void Shell::endMovie()
{
    if (!m_movieActive)
        return;
    if (m_movie)
        m_movie->stop();
    m_movieActive = false;
    auto d = std::move(m_movieDone);
    m_movieDone = nullptr;
    if (d)
        d();
}

// ------------------------------------------------------------- script loading

bool Shell::loadScript(const QString &fileName, bool chainedFromScreen)
{
    const QString text = m_assets.scriptText(fileName);
    if (text.isEmpty())
        return false;
    const ScreenScript s = parseScreenScript(text);
    if (!s.ok)
        return false;
    switch (s.type) {
    case ScreenScript::Type::Screen:
        m_loadedScripts.append(fileName);
        buildScreen(s);
        return true;
    case ScreenScript::Type::Transition:
        m_loadedScripts.append(fileName);
        buildTransition(s);
        return true;
    case ScreenScript::Type::Extension:
        buildExtension(s, chainedFromScreen);
        return true;
    case ScreenScript::Type::Menu:
        return false; // menus are only loaded through a MENU line
    }
    return false;
}

void Shell::applyHelpDefaults(const ScreenScript &s, bool inherit)
{
    if (!s.help.present) {
        if (!inherit) {
            m_helpStringId = 0;
            m_helpBoard = 13107;
        }
    } else {
        if (s.help.stringId > 0)
            m_helpStringId = s.help.stringId;
        m_helpBoard = s.help.bitmap > 0 ? s.help.bitmap : 13107;
    }
    if (!s.hasMavisBoard) {
        if (!inherit)
            m_mavisBoard = 13100;
    } else {
        m_mavisBoard = s.mavisBoard > 0 ? s.mavisBoard : 13100;
    }
}

void Shell::destroyControls()
{
    m_controls = std::make_unique<Controls>();
}

void Shell::destroyMenu()
{
    closeMenu();
    for (auto it = m_hots.begin(); it != m_hots.end();) {
        const Hot::Kind k = (*it)->kind;
        if (k == Hot::Kind::SubMenu || k == Hot::Kind::MenuItem || k == Hot::Kind::TitleButton) {
            if (m_hovered == it->get())
                m_hovered = nullptr;
            if (m_pressed == it->get())
                m_pressed = nullptr;
            if (m_focus == it->get())
                m_focus = nullptr;
            m_stage.remove((*it)->sprite);
            if ((*it)->popup)
                m_stage.remove((*it)->popup);
            it = m_hots.erase(it);
        } else {
            ++it;
        }
    }
    for (const SpritePtr &s : m_menuSprites)
        m_stage.remove(s);
    m_menuSprites.clear();
    m_titleBar.reset();
    m_hasMenu = false;
}

void Shell::destroyFeature()
{
    if (!m_feature)
        return;
    std::unique_ptr<Feature> f = std::move(m_feature);
    m_featureName.clear();
    f->shutdown();
}

void Shell::destroyScreen(bool keepBackground)
{
    if (m_movie && !m_movie->playing())
        m_movie.reset(); // a held last frame goes with the screen
    clearHover();
    destroyFeature();
    m_featurePartScreen = false;
    destroyControls();
    for (auto &h : m_hots) {
        m_stage.remove(h->sprite);
        if (h->popup)
            m_stage.remove(h->popup);
    }
    m_spaceHot = nullptr;
    m_hots.clear();
    m_hovered = m_pressed = m_openMenu = m_focus = nullptr;
    for (const SpritePtr &s : m_menuSprites)
        m_stage.remove(s);
    m_menuSprites.clear();
    m_titleBar.reset();
    m_hasMenu = false;
    if (!keepBackground && m_background) {
        m_stage.remove(m_background);
        m_background.reset();
    }
}

void Shell::clearHover()
{
    m_tipTimer.stop();
    m_menuTimer.stop();
    m_helpMode = false;
}

void Shell::addButtonHot(const ButtonDef &def, Hot::Kind kind, int z)
{
    auto h = std::make_unique<Hot>();
    h->kind = kind;
    h->name = def.name;
    h->action = def.action;
    h->highlight = def.highlight;
    h->hidden = def.hidden;
    h->frameHeight = def.size.height();
    Bitmap bm = def.bitmapId >= 0 ? m_assets.ctrl(def.bitmapId) : Bitmap();
    if (bm.isNull() && def.bitmapId >= 0)
        bm = m_assets.anyBitmap(def.bitmapId);
    if (!bm.isNull()) {
        h->sprite = makeBitmapSprite(bm, m_stage.palette(), true, 0); // key 0 (spec 07 §4.2)
        h->sprite->source = QRect(0, 0, qMin(def.size.width(), bm.image.width()), def.size.height())
                                .intersected(h->sprite->image.rect());
    } else {
        h->sprite = std::make_shared<Sprite>();
        h->sprite->image = QImage(def.size, QImage::Format_ARGB32_Premultiplied);
        h->sprite->image.fill(Qt::transparent);
        h->sprite->source = h->sprite->image.rect();
        h->sprite->passThrough = true;
    }
    h->sprite->pos = def.pos;
    h->sprite->z = z;
    h->sprite->visible = !def.hidden;
    m_stage.add(h->sprite);

    if (def.hasPopup) {
        const Bitmap pb = m_assets.ctrl(def.popupBitmap);
        if (!pb.isNull()) {
            h->popup = makeBitmapSprite(pb, m_stage.palette(), true, -1); // popup labels are opaque
            h->popupFrameHeight = def.popupSize.height();
            h->popup->source = QRect(0, 0, qMin(def.popupSize.width(), pb.image.width()), def.popupSize.height())
                                   .intersected(h->popup->image.rect());
            h->popup->pos = def.popupPos;
            h->popup->z = z;
            h->popup->visible = false;
            h->popup->passThrough = true;
            m_stage.add(h->popup);
        }
    }
    h->tipName = def.tipName;
    h->tipId = def.tipId;
    m_hots.push_back(std::move(h));
}

void Shell::addControlHot(const ControlDef &def)
{
    switch (def.kind) {
    case ControlDef::Kind::Button:
    case ControlDef::Kind::RadioButton: {
        auto h = std::make_unique<Hot>();
        h->kind = Hot::Kind::Control;
        h->controlId = def.id;
        h->name = QString::number(def.id);
        h->radio = def.kind == ControlDef::Kind::RadioButton;
        h->frameCount = h->radio ? 5 : 4;
        h->hidden = def.button.hidden;
        const Bitmap bm = m_assets.anyBitmap(def.id);
        if (!bm.isNull()) {
            h->sprite = makeBitmapSprite(bm, m_stage.palette(), true, 0);
            h->frameHeight = bm.image.height() / h->frameCount;
            h->sprite->source = QRect(0, 0, bm.image.width(), h->frameHeight);
            h->sprite->hitFrame0 = true;
        } else {
            h->sprite = std::make_shared<Sprite>();
            h->sprite->image = QImage(def.button.size, QImage::Format_ARGB32_Premultiplied);
            h->sprite->image.fill(Qt::transparent);
            h->sprite->source = h->sprite->image.rect();
            h->sprite->passThrough = true;
            h->frameHeight = def.button.size.height();
        }
        h->sprite->pos = def.button.pos;
        h->sprite->z = kZControls;
        h->sprite->visible = !h->hidden;
        m_stage.add(h->sprite);
        m_hots.push_back(std::move(h));
        break;
    }
    case ControlDef::Kind::ListBox:
        m_controls->lists.push_back(std::make_unique<ListBox>(m_assets, m_stage, def.id, def.rect, def.sorted,
                                                              m_screenName == QLatin1String("VCR") ? 12145 : 20, kZControls));
        {
            // The feature on the screen hears about selections and double clicks of its lists.
            const int listId = def.id;
            ListBox *lb = m_controls->lists.back().get();
            lb->onSelectionChanged = [this, listId]() {
                if (m_feature)
                    m_feature->listSelectionChanged(listId);
            };
            lb->onActivated = [this, listId]() {
                if (m_feature)
                    m_feature->listActivated(listId);
            };
        }
        break;
    case ControlDef::Kind::Text:
        m_controls->texts.push_back(std::make_unique<TextBox>(m_stage, def.id, def.rect, kZControls));
        break;
    case ControlDef::Kind::Edit:
        m_controls->edits.push_back(std::make_unique<EditBox>(m_stage, def.id, def.rect, kZControls));
        break;
    }
}

void Shell::buildMenu(const QString &menuScriptName)
{
    destroyMenu();
    const ScreenScript s = parseScreenScript(m_assets.scriptText(menuScriptName));
    if (!s.ok || s.type != ScreenScript::Type::Menu)
        return;
    m_menuScript = s;
    m_hasMenu = true;
    const MenuDef &m = s.menu;

    const Bitmap bar = m_assets.mavis(m.barBitmap);
    if (!bar.isNull()) {
        SpritePtr sp = makeBitmapSprite(bar, m_stage.palette(), true, -1); // the menu bar is opaque
        sp->pos = m.barPos;
        sp->z = kZMenuBar;
        m_stage.add(sp);
        m_menuSprites.push_back(sp);
    }
    if (m.hasTitleBar) {
        const Bitmap tb = m_assets.mavis(m.titleBitmap);
        if (!tb.isNull()) {
            SpritePtr sp = makeBitmapSprite(tb, m_stage.palette(), true, -1); // so is the title bar
            sp->pos = m.titlePos;
            sp->z = kZMenuBar;
            m_stage.add(sp);
            m_menuSprites.push_back(sp);
            m_titleBar = sp;
        }
    }

    for (const SubMenuDef &sd : m.subMenus) {
        ButtonDef bd;
        bd.name = sd.name;
        bd.bitmapId = sd.bitmapId;
        bd.size = sd.size;
        bd.pos = sd.pos;
        bd.highlight = true;
        bd.action = sd.action;
        addButtonHot(bd, Hot::Kind::SubMenu, kZMenuItems);
        Hot *sub = m_hots.back().get();
        for (const MenuItemDef &id : sd.items) {
            ButtonDef ib;
            ib.name = id.name;
            ib.bitmapId = id.bitmapId;
            ib.size = id.size;
            ib.highlight = true;
            ib.action = id.action;
            addButtonHot(ib, Hot::Kind::MenuItem, kZMenuItems + 1);
            Hot *item = m_hots.back().get();
            item->sprite->visible = false; // shown while its menu is open
            item->parent = sub;
            sub->items.push_back(item);
        }
        layoutMenuItems(*sub);
    }
    for (const ButtonDef &bd : m.titleButtons)
        addButtonHot(bd, Hot::Kind::TitleButton, kZMenuItems);
}

void Shell::layoutMenuItems(Hot &sub)
{
    // Items stack upwards from the bar; x follows the width rules of spec 03 §8.4.
    const QPoint subPos = sub.sprite->pos;
    const int subW = sub.sprite->source.width();
    int previousX = subPos.x();
    QRect area = QRect(subPos, sub.sprite->source.size());
    for (size_t k = 0; k < sub.items.size(); ++k) {
        Hot *item = sub.items[k];
        const int itemW = item->sprite->source.width();
        const int itemH = item->frameHeight;
        int x;
        if (itemW == subW) {
            x = subPos.x();
        } else if (itemW > subW) {
            x = subPos.x() - (itemW - subW) / 2;
            if (x < 0)
                x = 15;
        } else {
            x = previousX;
        }
        previousX = x;
        item->sprite->pos = QPoint(x, subPos.y() - itemH * int(k + 1));
        area = area.united(QRect(item->sprite->pos, item->sprite->source.size()));
    }
    sub.itemArea = area;
}

void Shell::buildScreen(const ScreenScript &s)
{
    // Spec 03 §5.4: leaving a screen destroys the feature, buttons, controls, menu
    // and background; the new script then builds its own.
    destroyScreen(false);
    m_screenName = s.name.toUpper();
    m_visited.append(m_screenName);
    applyHelpDefaults(s, false);
    m_layered = false; // spec 03 §5.3: a SCREEN script clears the "layered" flag ...

    if (s.backgroundId >= 0) {
        const Bitmap bg = m_assets.mavis(s.backgroundId);
        if (!bg.isNull()) {
            m_background = makeBackground(bg.image);
            m_scriptBackground = true;
            m_background->z = 0;
            m_stage.setPalette(paletteOf(bg.image)); // the background's palette becomes the screen palette
            m_stage.add(m_background);
        }
    }
    if (!s.menuScript.isEmpty())
        buildMenu(s.menuScript);
    for (const ButtonDef &bd : s.buttons)
        addButtonHot(bd, Hot::Kind::ScreenButton, kZButtons);
    m_stage.touch();
    scheduleHoverRefresh();
    // The trailing EXTENSION line goes through Navigate: a script name or a feature.
    if (!s.extension.isEmpty()) {
        m_layered = true; // ... and one that ends with an EXTENSION line sets it
        if (s.extension.contains(QStringLiteral(".fsc"), Qt::CaseInsensitive))
            loadScript(s.extension, true);
        else
            runAction(s.extension);
    }
}

void Shell::buildExtension(const ScreenScript &s, bool chainedFromScreen)
{
    // An extension whose feature is a modal action (the quit dialog) runs it over
    // the current screen and feature without replacing anything.
    if (m_actions.contains(s.feature.toLower())) {
        runAction(s.feature);
        return;
    }
    if (m_movie && !m_movie->playing())
        m_movie.reset(); // a held last movie frame goes when a new script loads (REPLAY, START OVER)
    // Spec 03 §5.3: the Mavis-says / help boards are kept while the "layered" flag left by the
    // previous script is set; the script's own SIZE line then sets or clears it.
    (void)chainedFromScreen;
    applyHelpDefaults(s, m_layered);
    m_layered = !s.fullScreen;
    destroyFeature();
    if (s.fullScreen) {
        stopAllSounds(500);
        // Destroy the screen's buttons, controls and menu; build the extension's own
        // menu and controls; then drop the screen background too (spec 03 §5.4).
        clearHover();
        destroyControls();
        for (auto &h : m_hots) {
            m_stage.remove(h->sprite);
            if (h->popup)
                m_stage.remove(h->popup);
        }
        m_spaceHot = nullptr;
        m_hots.clear();
        m_hovered = m_pressed = m_openMenu = m_focus = nullptr;
        for (const SpritePtr &sp : m_menuSprites)
            m_stage.remove(sp);
        m_menuSprites.clear();
        m_titleBar.reset();
        m_hasMenu = false;
    } else {
        destroyControls();
    }
    if (!s.menuScript.isEmpty())
        buildMenu(s.menuScript);
    if (s.hasControls) {
        for (const ControlDef &c : s.controls)
            addControlHot(c);
    }
    if (s.fullScreen && m_background) {
        m_stage.remove(m_background);
        m_background.reset();
    }
    m_featurePartScreen = !s.fullScreen;
    createFeature(s.feature);
    m_stage.touch();
    scheduleHoverRefresh();
}

void Shell::buildTransition(const ScreenScript &s)
{
    destroyScreen(false);
    m_screenName = s.name.toUpper();
    m_visited.append(m_screenName);
    applyHelpDefaults(s, false);
    m_layered = false;
    m_transitionResult = s.result;
    m_transitionDone = false;
    const QString movie = !s.smacker.isEmpty() ? s.smacker : s.flic;
    const QString path = m_install.contentFile(movie);
    // A movie that cannot be opened counts as finished (spec 07 §3.2).
    if (!playMovie(path, QPoint(0, 0), true, [this]() { movieFinished(); }))
        movieFinished();
}

void Shell::createFeature(const QString &name)
{
    destroyFeature();
    const auto it = m_features.constFind(name.toLower());
    if (it == m_features.constEnd())
        return;
    static const QSet<QString> restricted = {
        QStringLiteral("chameleon"), QStringLiteral("grocery"), QStringLiteral("fly"),   QStringLiteral("race"),
        QStringLiteral("space"),     QStringLiteral("sub"),     QStringLiteral("penguin"), QStringLiteral("laboratory"),
        QStringLiteral("laptop")};
    if (restricted.contains(name.toLower())) {
        setElement(QStringLiteral("IDC_SETTNGS"), ButtonOp::Disable);
        setElement(QStringLiteral("IDC_TO_PROGRESS"), ButtonOp::Disable);
        setElement(QStringLiteral("IDHELP"), ButtonOp::Disable);
    }
    m_feature.reset(it.value()(*this));
    m_featureName = name;
    if (m_feature)
        m_feature->start();
}

// ------------------------------------------------------------------ elements

Hot *Shell::findHot(const QString &name) const
{
    // Screen buttons first, then sub-menu titles, then menu items (spec 03 §7.2).
    for (Hot::Kind kind : {Hot::Kind::ScreenButton, Hot::Kind::SubMenu, Hot::Kind::MenuItem, Hot::Kind::TitleButton}) {
        for (const auto &h : m_hots) {
            if (h->kind == kind && h->name == name)
                return h.get();
        }
    }
    return nullptr;
}

void Shell::refreshHot(Hot &h)
{
    if (!h.sprite)
        return;
    h.sprite->setFrame(h.frame(), h.frameHeight);
    h.sprite->visible = !h.hidden && !(h.kind == Hot::Kind::MenuItem && !(h.parent && h.parent->open));
    m_stage.touch();
}

void Shell::setElement(const QString &name, ButtonOp op)
{
    Hot *h = findHot(name);
    if (!h)
        return;
    switch (op) {
    case ButtonOp::Show:
        h->hidden = false;
        break;
    case ButtonOp::Hide:
        h->hidden = true;
        hidePopup(*h);
        break;
    case ButtonOp::Highlight:
        h->forcedHighlight = true;
        showPopup(*h);
        break;
    case ButtonOp::Disable:
        h->disabled = true;
        h->state = Hot::State::Normal;
        hidePopup(*h);
        break;
    case ButtonOp::Enable:
        h->disabled = false;
        h->forcedHighlight = false;
        hidePopup(*h);
        break;
    }
    refreshHot(*h);
}

bool Shell::elementEnabled(const QString &name) const
{
    const Hot *h = findHot(name);
    return h && !h->disabled;
}

bool Shell::elementVisible(const QString &name) const
{
    const Hot *h = findHot(name);
    return h && !h->hidden;
}

void Shell::applyCommonFeatureState()
{
    setElement(QStringLiteral("IDC_PAUSE"), ButtonOp::Disable);
    setElement(QStringLiteral("IDC_GOTO"), ButtonOp::Enable);
    static const QSet<QString> settingsOk = {QStringLiteral("mvClsRm.fsc"), QStringLiteral("mvmedctr.fsc"),
                                             QStringLiteral("mvGmHl.fsc"),  QStringLiteral("mvFLY.fsc"),
                                             QStringLiteral("mvSpeedTst.fsc"), QStringLiteral("Ergonomics"),
                                             QStringLiteral("QUICKHELP")};
    setElement(QStringLiteral("IDC_SETTNGS"), settingsOk.contains(currentHistoryEntry()) ? ButtonOp::Enable : ButtonOp::Disable);
}

void Shell::applyGameState()
{
    setElement(QStringLiteral("IDC_PAUSE"), ButtonOp::Enable);
    setElement(QStringLiteral("IDC_EXIT"), ButtonOp::Enable);
    setElement(QStringLiteral("IDC_GOTO"), ButtonOp::Disable);
}

void Shell::setBackground(int mavisBitmapId)
{
    if (m_background) {
        m_stage.remove(m_background);
        m_background.reset();
    }
    const Bitmap bg = m_assets.mavis(mavisBitmapId);
    if (bg.isNull())
        return;
    m_background = makeBackground(bg.image);
    m_scriptBackground = false;
    m_background->z = 0;
    m_stage.setPalette(paletteOf(bg.image));
    m_stage.add(m_background);
}

Hot *Shell::controlHot(int id)
{
    for (const auto &h : m_hots) {
        if (h->kind == Hot::Kind::Control && h->controlId == id)
            return h.get();
    }
    return nullptr;
}

void Shell::setControl(int id, ButtonOp op)
{
    if (Hot *h = controlHot(id)) {
        switch (op) {
        case ButtonOp::Show: h->hidden = false; break;
        case ButtonOp::Hide: h->hidden = true; break;
        case ButtonOp::Highlight: h->forcedHighlight = true; break;
        case ButtonOp::Disable: h->disabled = true; h->state = Hot::State::Normal; break;
        case ButtonOp::Enable: h->disabled = false; h->forcedHighlight = false; break;
        }
        refreshHot(*h);
        return;
    }
    if (ListBox *l = listBox(id)) {
        if (op == ButtonOp::Show || op == ButtonOp::Hide)
            l->setVisible(op == ButtonOp::Show);
        else
            l->setEnabled(op == ButtonOp::Enable);
    } else if (TextBox *t = textBox(id)) {
        if (op == ButtonOp::Show || op == ButtonOp::Hide)
            t->setVisible(op == ButtonOp::Show);
    } else if (EditBox *e = editBox(id)) {
        if (op == ButtonOp::Show || op == ButtonOp::Hide)
            e->setVisible(op == ButtonOp::Show);
    }
}

bool Shell::controlEnabled(int id) const
{
    for (const auto &h : m_hots) {
        if (h->kind == Hot::Kind::Control && h->controlId == id)
            return !h->disabled;
    }
    return false;
}

bool Shell::controlVisible(int id) const
{
    for (const auto &h : m_hots) {
        if (h->kind == Hot::Kind::Control && h->controlId == id)
            return !h->hidden;
    }
    return false;
}

ListBox *Shell::listBox(int id) const
{
    for (const auto &l : m_controls->lists) {
        if (l->controlId() == id)
            return l.get();
    }
    return nullptr;
}

TextBox *Shell::textBox(int id) const
{
    for (const auto &t : m_controls->texts) {
        if (t->controlId() == id)
            return t.get();
    }
    return nullptr;
}

EditBox *Shell::editBox(int id) const
{
    for (const auto &e : m_controls->edits) {
        if (e->controlId() == id)
            return e.get();
    }
    return nullptr;
}

void Shell::setControlFocus(int id)
{
    for (const auto &e : m_controls->edits)
        e->setFocused(e->controlId() == id);
    if (Hot *h = controlHot(id))
        focusHot(h);
    else
        focusHot(nullptr); // an edit field holds the focus: no push button is in frame 1
}

void Shell::setRadioChecked(int id, bool checked)
{
    if (Hot *h = controlHot(id)) {
        h->radioChecked = checked;
        refreshHot(*h);
    }
}

// ------------------------------------------------------------- hit and hover

Hot *Shell::hotForSprite(const Sprite *s) const
{
    if (!s)
        return nullptr;
    for (const auto &h : m_hots) {
        if (h->sprite.get() == s)
            return h.get();
    }
    return nullptr;
}

// A press or release on a transparent pixel of a push button's rectangle is swallowed (spec 03 §8.5).
bool Shell::overTransparentButton(const QPoint &p) const
{
    for (const auto &h : m_hots) {
        if (h->kind != Hot::Kind::Control || !h->sprite || h->sprite->passThrough || !h->sprite->visible || h->radio)
            continue;
        if (h->sprite->rect().contains(p) && !h->sprite->hits(p))
            return true;
    }
    return false;
}

Hot *Shell::hotAt(const QPoint &p) const
{
    return hotForSprite(m_stage.hitTest(p).get());
}

void Shell::showPopup(Hot &h)
{
    if (!h.popup)
        return;
    h.popup->setFrame(0, h.popupFrameHeight);
    h.popup->visible = true;
    h.popupShown = true;
    m_stage.touch();
}

void Shell::hidePopup(Hot &h)
{
    if (h.popup && h.popup->visible) {
        h.popup->visible = false;
        m_stage.touch();
    }
    h.popupShown = false;
}

void Shell::enterHot(Hot *h)
{
    m_hovered = h;
    if (!h || h->disabled)
        return;
    // Hovering a push button gives it the keyboard focus, whose frame 1 stays after the pointer
    // left (spec 03 §8.5); radios and tabs do not take the focus this way.
    if (h->kind == Hot::Kind::Control && !h->radio)
        focusHot(h);
    if (h->highlight && h->state == Hot::State::Normal) {
        h->state = Hot::State::Hover;
        refreshHot(*h);
        playEffect(3601);
    }
    if ((h->popup || !h->tipName.isEmpty() || h->tipId >= 0) && !h->popupShown) {
        h->hoverStart = now();
        m_tipTimer.start();
    }
    if (h->kind == Hot::Kind::Control && m_feature)
        m_feature->controlHover(h->controlId);
}

void Shell::leaveHot(Hot *h)
{
    if (!h)
        return;
    if (h->kind == Hot::Kind::Control && m_feature)
        m_feature->controlHover(0);
    if (!h->disabled && h->state != Hot::State::Normal) {
        h->state = Hot::State::Normal;
        refreshHot(*h);
    }
    if (!h->forcedHighlight)
        hidePopup(*h);
    if (m_hovered == h)
        m_hovered = nullptr;
}

void Shell::hoverTick()
{
    Hot *h = m_hovered;
    if (!h || h->disabled)
        return;
    const qint64 t = now() - h->hoverStart;
    if (t <= 1000)
        return;
    const bool hasTip = !h->tipName.isEmpty() || h->tipId >= 0;
    if (t < 2000) {
        showPopup(*h);
        if (!hasTip)
            m_tipTimer.stop();
        return;
    }
    if (!h->popupShown)
        showPopup(*h);
    if (hasTip) {
        if (!h->tipName.isEmpty())
            playVoice(h->tipName);
        else
            playVoiceId(h->tipId);
    }
    m_tipTimer.stop();
}

// ------------------------------------------------------------------- menus

void Shell::openMenu(Hot *sub)
{
    if (m_openMenu == sub)
        return;
    closeMenu();
    m_openMenu = sub;
    sub->open = true;
    sub->state = Hot::State::Normal;
    refreshHot(*sub);
    playEffect(3602);
    if (sub->items.empty())
        return;
    m_menuReveal = 0;
    revealNextMenuItems();
    if (m_menuReveal < int(sub->items.size())) {
        const int rollup = m_install.ini().intValue(QStringLiteral("Undocumented"), QStringLiteral("MenuRollupTime"), 20);
        const int fastCount = m_install.ini().intValue(QStringLiteral("Undocumented"), QStringLiteral("DblSpdItemCount"), 3);
        m_menuTimer.start(int(sub->items.size()) > fastCount ? qMax(1, rollup / 2) : rollup);
    }
}

void Shell::revealNextMenuItems()
{
    Hot *sub = m_openMenu;
    if (!sub) {
        m_menuTimer.stop();
        return;
    }
    const int fastCount = m_install.ini().intValue(QStringLiteral("Undocumented"), QStringLiteral("DblSpdItemCount"), 3);
    const int perStep = int(sub->items.size()) > fastCount
        ? m_install.ini().intValue(QStringLiteral("Undocumented"), QStringLiteral("DblSpdNumItems"), 3)
        : 1;
    for (int i = 0; i < perStep && m_menuReveal < int(sub->items.size()); ++i, ++m_menuReveal)
        refreshHot(*sub->items[size_t(m_menuReveal)]);
    if (m_menuReveal >= int(sub->items.size()))
        m_menuTimer.stop();
}

void Shell::closeMenu()
{
    m_menuTimer.stop();
    if (!m_openMenu)
        return;
    Hot *sub = m_openMenu;
    m_openMenu = nullptr;
    sub->open = false;
    for (Hot *item : sub->items) {
        item->state = Hot::State::Normal;
        refreshHot(*item);
    }
    sub->state = Hot::State::Normal;
    refreshHot(*sub);
}

// -------------------------------------------------------------------- input

void Shell::mouseMove(const QPoint &p)
{
    m_pointer = p;
    m_pointerKnown = true;
    if (m_dialog) {
        m_dialog->mouseMove(p);
        return;
    }
    if (m_draggingTitle) {
        emit moveWindowBy(p - m_dragStart);
        return;
    }
    for (const auto &l : m_controls->lists)
        l->mouseMove(p);
    if (m_feature)
        m_feature->mouseMove(p);
    // The hand-over of the hovered object (spec 03 §8.4): the top-most stage object under the
    // pointer decides; only an empty spot or another accepting button changes anything.
    Hot *under = nullptr;
    bool anyObject = false;
    const auto &sprites = m_stage.sprites();
    for (auto it = sprites.rbegin(); it != sprites.rend(); ++it) {
        const Sprite *sp = it->get();
        if (!sp->visible || !sp->rect().contains(p))
            continue;
        if (sp->opaque && sp->z == 0)
            continue; // screen backgrounds do not count for the hover of buttons
        bool popup = false;
        for (const auto &hot : m_hots)
            popup |= hot->popup.get() == sp;
        if (popup)
            continue;
        Hot *owner = hotForSprite(sp);
        if (owner) {
            if (owner->kind == Hot::Kind::MenuItem && !(owner->parent && owner->parent->open))
                continue;
            under = owner;
            anyObject = true;
            break;
        }
        if (sp->passThrough)
            continue;
        anyObject = true; // a sprite that is not a button
        break;
    }
    // A click-opened sub-menu does not close when the pointer moves to no object, to the background, to a
    // screen button or to another title (spec 03 §8.4); it closes on a choice, on the next press elsewhere or
    // from the keyboard. Only on the full-screen feature screens (lesson, practice, speed test, games, VCR,
    // designer) does moving off the menu close it at once.
    const bool fullFeatureScreen = m_feature && !m_featurePartScreen;
    auto onOpenMenu = [&](Hot *h) {
        return m_openMenu && h && (h == m_openMenu || std::find(m_openMenu->items.begin(), m_openMenu->items.end(), h) != m_openMenu->items.end());
    };
    if (!anyObject) {
        if (m_openMenu && fullFeatureScreen)
            closeMenu();
        if (m_hovered) {
            leaveHot(m_hovered);
            m_hovered = nullptr;
        }
        return;
    }
    if (!under)
        return; // over a non-button sprite: nothing changes
    const bool accepts = !under->disabled && under->sprite && under->sprite->hits(p);
    if (!accepts || under == m_hovered)
        return;
    if (m_openMenu && fullFeatureScreen && !onOpenMenu(under))
        closeMenu();
    leaveHot(m_hovered);
    enterHot(under);
}

void Shell::pressHot(Hot *h)
{
    m_pressed = h;
    if (h->highlight || h->kind == Hot::Kind::Control) {
        h->state = Hot::State::Pressed;
        refreshHot(*h);
    }
    hidePopup(*h);
}

void Shell::mousePress(const QPoint &p, Qt::MouseButton b)
{
    if (!m_dialog && b == Qt::LeftButton && m_controls) {
        for (const auto &l : m_controls->lists) {
            const bool inside = l->visible() && l->rect().contains(p);
            l->setFocused(inside);
            if (inside) {
                focusHot(nullptr);
                // A hovered push button holds the keyboard focus in the original: the list taking it
                // makes the button repaint in frame 0 (spec 03 §8.6).
                if (m_hovered && m_hovered->kind == Hot::Kind::Control) {
                    leaveHot(m_hovered);
                    m_hovered = nullptr;
                }
            }
        }
    }
    if (m_movieActive) {
        if (m_movieSkippable && b == Qt::LeftButton)
            endMovie();
        return;
    }
    if (m_dialog) {
        m_dialog->mousePress(p, b);
        return;
    }
    if (b == Qt::LeftButton)
        fadeVoice(500);
    if (b == Qt::LeftButton && overTransparentButton(p))
        return;
    if (m_feature && m_feature->mousePress(p, b))
        return;
    if (b != Qt::LeftButton)
        return;
    // Controls get the press before the buttons: list boxes and edit fields.
    for (const auto &l : m_controls->lists) {
        if (l->mousePress(p, b, now()))
            return;
    }
    for (const auto &e : m_controls->edits) {
        if (e->mousePress(p)) {
            setControlFocus(e->controlId());
            return;
        }
    }
    Hot *h = hotAt(p);
    if (m_titleBar && m_stage.hitTest(p) == m_titleBar) {
        m_draggingTitle = true;
        m_dragStart = p;
        return;
    }
    if (m_openMenu && (!h || h->kind != Hot::Kind::MenuItem) && !(h && h == m_openMenu)) {
        closeMenu();
    }
    if (!h || h->disabled)
        return;
    if (h->kind == Hot::Kind::SubMenu && h->action == QLatin1String("POPUP")) {
        h->state = Hot::State::Pressed;
        refreshHot(*h);
        openMenu(h);
        m_pressed = h;
        return;
    }
    pressHot(h);
}

void Shell::mouseRelease(const QPoint &p, Qt::MouseButton b)
{
    if (m_dialog) {
        m_dialog->mouseRelease(p, b);
        return;
    }
    for (const auto &l : m_controls->lists)
        l->mouseRelease(p);
    m_draggingTitle = false;
    if (b == Qt::LeftButton && !m_pressed && overTransparentButton(p))
        return;
    if (m_feature && m_feature->mouseRelease(p, b))
        return;
    if (b == Qt::RightButton) {
        if (m_feature && m_feature->contextClick(p))
            return;
        Hot *h = hotAt(p);
        if (h && h->kind == Hot::Kind::MenuItem && !(h->parent && h->parent->open))
            h = nullptr;
        if (h && h->kind != Hot::Kind::Control && p.y() >= 461) {
            showHelpForHot(h);
        } else if (h && h->sprite && h->sprite->z >= 31) {
            showHelpForHot(h);
        } else if (m_feature && m_feature->helpStringAt(p) > 0) {
            showHelpForString(m_feature->helpStringAt(p));
        } else {
            showScreenHelp();
        }
        return;
    }
    if (b != Qt::LeftButton)
        return;

    Hot *pressed = m_pressed;
    m_pressed = nullptr;
    Hot *h = hotAt(p);
    if (h && h->kind == Hot::Kind::MenuItem && !(h->parent && h->parent->open))
        h = nullptr;

    if (m_helpMode) {
        // Help mode: the next click shows help instead of acting (spec 03 §9.3).
        if (pressed) {
            pressed->state = Hot::State::Normal;
            refreshHot(*pressed);
        }
        if (h)
            showHelpForHot(h);
        else
            showScreenHelp();
        toggleHelpMode();
        return;
    }

    if (pressed) {
        pressed->state = (pressed == h) ? Hot::State::Hover : Hot::State::Normal;
        refreshHot(*pressed);
    }
    // A menu item takes the release even when the press began on the title.
    if (m_openMenu && h && h->kind == Hot::Kind::MenuItem && !h->disabled) {
        Hot *item = h;
        closeMenu();
        activateHot(item);
        return;
    }
    if (pressed && pressed == h && !h->disabled && !(h->kind == Hot::Kind::SubMenu && h->action == QLatin1String("POPUP")))
        activateHot(h);
}

void Shell::activateHot(Hot *h)
{
    const bool soundOn = h->highlight || h->kind == Hot::Kind::Control;
    if (soundOn)
        playEffect(clickSoundFor(h->name));
    if (h->kind == Hot::Kind::Control) {
        if (m_feature) {
            const QString next = m_feature->controlClicked(h->controlId);
            if (!next.isEmpty())
                navigate(next);
        }
        return;
    }
    recordHistory(h->action);
    navigate(h->action);
}

std::vector<Hot *> Shell::focusOrder() const
{
    std::vector<Hot *> out;
    for (const auto &h : m_hots) {
        if (h->kind == Hot::Kind::ScreenButton && h->highlight && !h->disabled && !h->hidden)
            out.push_back(h.get());
    }
    return out;
}

void Shell::focusHot(Hot *h)
{
    if (m_focus && m_focus != h) {
        m_focus->focused = false;
        refreshHot(*m_focus);
    }
    m_focus = h;
    if (h) {
        h->focused = true;
        refreshHot(*h);
    }
}

void Shell::keyPress(QKeyEvent *e)
{
    if (m_movieActive) {
        if (m_movieSkippable)
            endMovie();
        return;
    }
    if (m_dialog) {
        m_dialog->keyPress(e);
        return;
    }
    if (m_feature && m_feature->keyPress(e))
        return;
    if (m_focus == nullptr) {
        for (const auto &l : m_controls->lists) {
            if (l->keyPress(e))
                return;
        }
    }
    for (const auto &ed : m_controls->edits) {
        if (ed->keyPress(e)) {
            if (m_feature)
                m_feature->editChanged(ed->controlId());
            return;
        }
    }
    switch (e->key()) {
    case Qt::Key_Escape:
        if (m_feature)
            m_feature->pause();
        emit cursorShapeChanged(Qt::ArrowCursor);
        return;
    case Qt::Key_F1:
        toggleHelpMode();
        return;
    case Qt::Key_Tab:
    case Qt::Key_Backtab: {
        const std::vector<Hot *> order = focusOrder();
        if (order.empty())
            return;
        const int step = e->key() == Qt::Key_Backtab ? -1 : 1;
        int index = -1;
        for (size_t i = 0; i < order.size(); ++i) {
            if (order[i] == m_focus)
                index = int(i);
        }
        index = (index + step + int(order.size())) % int(order.size());
        focusHot(order[size_t(index)]);
        return;
    }
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (m_openMenu) {
            for (Hot *item : m_openMenu->items) {
                if (item->state == Hot::State::Hover && !item->disabled) {
                    closeMenu();
                    activateHot(item);
                    return;
                }
            }
        }
        if (m_focus && !m_focus->disabled) {
            // Enter simulates a click without recording back-history.
            playEffect(clickSoundFor(m_focus->name));
            navigate(m_focus->action);
        }
        return;
    case Qt::Key_Space:
        // The focused push button is pressed by Space exactly like a click (spec 03 §8.5): Space down shows the
        // pressed frame, Space up delivers the click.
        if (!e->isAutoRepeat() && m_focus && m_focus->kind == Hot::Kind::Control && !m_focus->radio && !m_focus->disabled
            && !m_focus->hidden && !m_spaceHot) {
            m_spaceHot = m_focus;
            m_spaceHot->state = Hot::State::Pressed;
            refreshHot(*m_spaceHot);
        }
        return;
    case Qt::Key_Left:
    case Qt::Key_Right: {
        std::vector<Hot *> subs;
        for (const auto &h : m_hots) {
            if (h->kind == Hot::Kind::SubMenu && !h->disabled)
                subs.push_back(h.get());
        }
        if (subs.empty())
            return;
        int index = -1;
        for (size_t i = 0; i < subs.size(); ++i) {
            if (subs[i] == m_focus)
                index = int(i);
        }
        const int step = e->key() == Qt::Key_Right ? 1 : -1;
        index = index < 0 ? 0 : (index + step + int(subs.size())) % int(subs.size());
        closeMenu();
        focusHot(subs[size_t(index)]);
        return;
    }
    case Qt::Key_Up:
    case Qt::Key_Down: {
        if (!m_focus || m_focus->kind != Hot::Kind::SubMenu)
            return;
        if (!m_openMenu)
            openMenu(m_focus);
        if (m_openMenu && !m_openMenu->items.empty()) {
            auto &items = m_openMenu->items;
            int cur = -1;
            for (size_t i = 0; i < items.size(); ++i) {
                if (items[i]->state == Hot::State::Hover)
                    cur = int(i);
            }
            // Items stack upwards: Up moves visually up, i.e. to the next item.
            const int step = e->key() == Qt::Key_Up ? 1 : -1;
            const int next = cur < 0 ? (step > 0 ? 0 : int(items.size()) - 1)
                                     : (cur + step + int(items.size())) % int(items.size());
            for (Hot *it : items) {
                it->state = Hot::State::Normal;
                refreshHot(*it);
            }
            items[size_t(next)]->state = Hot::State::Hover;
            refreshHot(*items[size_t(next)]);
        }
        return;
    }
    default:
        break;
    }
}

void Shell::keyRelease(QKeyEvent *e)
{
    if (m_dialog)
        return;
    if (e->key() == Qt::Key_Space && !e->isAutoRepeat() && m_spaceHot) {
        Hot *h = m_spaceHot;
        m_spaceHot = nullptr;
        h->state = Hot::State::Normal;
        refreshHot(*h);
        if (!h->disabled && !h->hidden)
            activateHot(h);
        return;
    }
    if (m_feature)
        m_feature->keyRelease(e);
}

// --------------------------------------------------------------- help, dialogs

int Shell::helpStringForName(const QString &name) const
{
    static const QHash<QString, int> table = {
        {QStringLiteral("IDC_MEDIA_CTR"), 51201},      {QStringLiteral("IDC_WHITEBOARD"), 63711},
        {QStringLiteral("IDC_WBOARD_LOGO"), 63712},    {QStringLiteral("IDC_MINIMIZE"), 63708},
        {QStringLiteral("IDC_SHUT_DOWN"), 63710},      {QStringLiteral("IDC_ERGONOMICS"), 63673},
        {QStringLiteral("IDC_MAVIS_BUTTON"), 51204},   {QStringLiteral("IDC_LESSON_AREA"), 51202},
        {QStringLiteral("IDC_FUN_AND_GAMES"), 51203},  {QStringLiteral("IDC_VCR"), 51401},
        {QStringLiteral("IDC_LES_DESIGN"), 51402},     {QStringLiteral("IDC_PRACTICE"), 51404},
        {QStringLiteral("IDC_GLOBE"), 51405},          {QStringLiteral("IDC_SUB_GAME"), 51905},
        {QStringLiteral("IDC_SPACE_GAME"), 51901},     {QStringLiteral("IDC_CHAMELEON_GAME"), 51904},
        {QStringLiteral("IDC_RACE_GAME"), 51902},      {QStringLiteral("IDC_SUPERMARKET_GAME"), 51903},
        {QStringLiteral("IDC_FLY_GAME"), 51908},       {QStringLiteral("IDC_PENGUIN_GAME"), 51906},
        {QStringLiteral("IDC_CRTRLAB_GAME"), 51907},
    };
    return table.value(name, 0);
}

int Shell::helpStringForControl(int id) const
{
    static const QHash<int, int> table = {
        {9, 52806},     {1001, 52805},  {1019, 51305},  {1020, 51301},  {1161, 51302},  {1164, 63705},
        {1165, 51306},  {1175, 51601},  {1176, 51600},  {1178, 51304},  {1277, 52801},  {1293, 51100},
        {5006, 52803},  {5010, 52804},  {12000, 51604}, {12001, 51605}, {12002, 51606}, {12003, 51607},
        {12004, 51608}, {12005, 51609}, {12006, 51610}, {12012, 51504}, {12017, 52802}, {12024, 52803},
        {12031, 51303}, {12129, 51100}, {12143, 51701}, {12147, 51501}, {12158, 52804}, {12162, 51100},
        {12164, 51100}, {12172, 63702}, {12173, 63702}, {12174, 63702}, {12176, 63745}, {12178, 63747},
        {12179, 63749}, {12511, 51100}, {63755, 63757},
    };
    return table.value(id, id);
}

void Shell::showHelpForHot(Hot *h)
{
    if (!h)
        return;
    int id = 0;
    if (h->kind == Hot::Kind::Control) {
        id = helpStringForControl(h->controlId);
    } else if (h->kind == Hot::Kind::SubMenu || h->kind == Hot::Kind::MenuItem || h->kind == Hot::Kind::TitleButton) {
        // A menu entry's numeric id is its bitmap id in ctrl.res.
        id = helpStringForName(h->name);
        if (id == 0) {
            for (const SubMenuDef &sd : m_menuScript.menu.subMenus) {
                if (sd.name == h->name)
                    id = helpStringForControl(sd.bitmapId);
                for (const MenuItemDef &mi : sd.items) {
                    if (mi.name == h->name)
                        id = helpStringForControl(mi.bitmapId);
                }
            }
        }
    } else {
        id = helpStringForName(h->name);
    }
    if (id <= 0) {
        showScreenHelp();
        return;
    }
    showHelpForString(id);
}

void Shell::showHelpForString(int stringId)
{
    dialogs::showHelp(*this, str(stringId), m_helpBoard);
}

void Shell::showScreenHelp()
{
    dialogs::showHelp(*this, str(m_helpStringId > 0 ? m_helpStringId : 63530), m_helpBoard);
}

void Shell::toggleHelpMode()
{
    // Toggles closer than 60 ms apart are ignored (spec 03 §9.3).
    const qint64 t = now();
    if (t - m_lastHelpToggle < 60)
        return;
    m_lastHelpToggle = t;
    m_helpMode = !m_helpMode;
    emit cursorShapeChanged(m_helpMode ? Qt::WhatsThisCursor : Qt::ArrowCursor);
}

void Shell::showMessage(const QString &text, const std::vector<int> &buttons, std::function<void(int)> result, int focusButton)
{
    // Yes/No boxes (DIALOG 209) always use board 13100, whatever the screen's own board is (spec 03 §9.4).
    const bool yesNo = buttons.size() == 2 && buttons[0] == 6 && buttons[1] == 7;
    dialogs::showMavisSays(*this, text, buttons, std::move(result), yesNo ? 13100 : m_mavisBoard,
                             focusButton ? focusButton : (yesNo ? 7 : 0)); // Yes/No boxes start with No focused (03 §9.4)
}

void Shell::openDialog(std::unique_ptr<Dialog> dialog)
{
    // A dialog opened over another one (a Mavis-says box over the registration wizard) stacks
    // on top; the one underneath stays visible but gets no input.
    if (m_dialog) {
        m_dialog->loseFocus();
        m_dialogStack.push_back(std::move(m_dialog));
    }
    // The box takes the keyboard focus from the control-panel button that opened it, and gives it back to nobody.
    focusHot(nullptr);
    // The screen underneath stops reacting while the dialog is up.
    if (m_hovered)
        leaveHot(m_hovered);
    m_tipTimer.stop();
    m_dialog = std::move(dialog);
    scheduleHoverRefresh();
}

void Shell::scheduleHoverRefresh()
{
    if (!m_pointerKnown || m_hoverRefreshPending)
        return;
    m_hoverRefreshPending = true;
    QTimer::singleShot(0, this, [this]() {
        m_hoverRefreshPending = false;
        mouseMove(m_pointer);
    });
}

void Shell::closeDialog(Dialog *which)
{
    if (!m_dialog)
        return;
    if (!which || which == m_dialog.get()) {
        m_dialog->remove();
        m_graveyard.push_back(std::move(m_dialog));
        if (!m_dialogStack.empty()) {
            m_dialog = std::move(m_dialogStack.back());
            m_dialogStack.pop_back();
        }
    } else {
        for (size_t i = 0; i < m_dialogStack.size(); ++i) {
            if (m_dialogStack[i].get() == which) {
                which->remove();
                m_graveyard.push_back(std::move(m_dialogStack[i]));
                m_dialogStack.erase(m_dialogStack.begin() + long(i));
                break;
            }
        }
    }
    m_stage.touch();
    scheduleHoverRefresh();
}

// ---------------------------------------------------------------------- sound

void Shell::playVoice(const QString &clipName)
{
    if (!m_prefs.voice)
        return;
    if (const PcmClipPtr clip = m_assets.sound(QStringLiteral("sound.res"), clipName))
        m_audio.playVoice(clip);
}

void Shell::playVoiceId(int clipId, const QString &container)
{
    if (!m_prefs.voice)
        return;
    if (const PcmClipPtr clip = m_assets.sound(container, clipId))
        m_audio.playVoice(clip);
}

bool Shell::playVoiceOnce(const QString &key, int clipId)
{
    if (!m_prefs.voice || m_onceKeys.contains(key))
        return false;
    m_onceKeys.insert(key);
    playVoiceId(clipId);
    return true;
}

bool Shell::playVoiceOnce(const QString &key, const QString &clipName)
{
    if (!m_prefs.voice || m_onceKeys.contains(key))
        return false;
    m_onceKeys.insert(key);
    playVoice(clipName);
    return true;
}

void Shell::fadeVoice(int ms)
{
    m_audio.stopVoice(ms);
}

void Shell::playEffect(int clipId, const QString &container)
{
    if (!m_prefs.effects)
        return;
    if (const PcmClipPtr clip = m_assets.sound(container, clipId))
        m_audio.playEffect(clip);
}

void Shell::playEffectNamed(const QString &container, const QString &name)
{
    if (!m_prefs.effects)
        return;
    if (const PcmClipPtr clip = m_assets.sound(container, name))
        m_audio.playEffect(clip);
}

void Shell::playMusic(const QString &name, bool loop)
{
    if (!m_prefs.music || name.isEmpty())
        return;
    PcmClipPtr clip;
    // A name with a dot is a disk file; one without is a WAV object looked up in the
    // containers first, then on disk (spec 07 §2.4).
    if (name.contains(QLatin1Char('.'))) {
        if (m_audio.currentMusic().compare(name, Qt::CaseInsensitive) == 0 && m_audio.musicPlaying())
            return;
        clip = m_assets.musicFile(name);
    } else {
        clip = m_assets.soundByNameAnywhere(name);
        if (!clip)
            clip = m_assets.musicFile(name + QStringLiteral(".wav"));
    }
    if (clip)
        m_audio.playMusic(name.toLower(), clip, loop);
}

void Shell::stopMusic()
{
    m_audio.stopMusic(0);
}

void Shell::stopAllSounds(int fadeMs)
{
    m_audio.stopVoice(fadeMs);
}

void Shell::playWaveDeck()
{
    if (!m_prefs.voice)
        return;
    if (m_waveDeck.isEmpty() || m_waveNext >= m_waveDeck.size()) {
        m_waveDeck.clear();
        for (int i = 0; i < 27; ++i)
            m_waveDeck.append(i);
        for (int i = 0; i < 81; ++i)
            m_waveDeck.swapItemsAt(int(QRandomGenerator::global()->bounded(27)), int(QRandomGenerator::global()->bounded(27)));
        m_waveNext = 0;
    }
    const int slot = m_waveDeck[m_waveNext++];
    static const QStringList names = {QStringLiteral("tohlp"), QStringLiteral("pace"), QStringLiteral("utry"),
                                      QStringLiteral("goals"), QStringLiteral("class"), QStringLiteral("game"),
                                      QStringLiteral("prac"), QStringLiteral("ufng"), QStringLiteral("home"),
                                      QStringLiteral("accu"), QStringLiteral("mstr"), QStringLiteral("type"),
                                      QStringLiteral("conf"), QStringLiteral("focus")};
    if (slot < 14) {
        playVoice(names[slot]);
    } else if (slot == 14) {
        playVoice(randomRange(0, 10000) == 777 ? QStringLiteral("hair") : QStringLiteral("mehelp"));
    } else if (slot <= 21) {
        playVoiceId(3311 + (slot - 15));
    } else if (slot == 22) {
        // silence
    } else {
        playVoiceId(3318 + (slot - 23));
    }
}

} // namespace qe
