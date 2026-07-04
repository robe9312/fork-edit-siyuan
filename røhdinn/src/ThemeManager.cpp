#include "ThemeManager.h"
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonArray>
#include <QTimer>

ThemeManager::ThemeManager(const QString &themesDir, QObject *parent)
    : QObject(parent)
    , m_themesDir(themesDir)
{
    QDir dir(themesDir);
    for (const QFileInfo &fi : dir.entryInfoList({"*.json"}, QDir::Files)) {
        m_availableThemes.append(fi.baseName());
    }
    if (!m_availableThemes.isEmpty())
        loadTheme(m_availableThemes.first());
}

QStringList ThemeManager::themeNames() const {
    return m_availableThemes;
}

void ThemeManager::switchTheme(const QString &themeName) {
    if (m_availableThemes.contains(themeName) && themeName != m_currentName) {
        m_animationsEnabled = false;
        loadTheme(themeName);
        emit themeChanged();
        QTimer::singleShot(0, this, [this]() {
            m_animationsEnabled = true;
        });
    }
}

void ThemeManager::loadTheme(const QString &themeName) {
    QFile file(m_themesDir + "/" + themeName + ".json");
    if (!file.open(QIODevice::ReadOnly))
        return;

    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    file.close();

    QJsonObject root = doc.object();
    m_currentName = root["name"].toString();
    m_tokens = root["tokens"].toObject();
    m_themeCache.clear();
    for (auto it = m_tokens.begin(); it != m_tokens.end(); ++it)
        m_themeCache[it.key()] = it.value().toVariant();
}

QString ThemeManager::token(const QString &key) const {
    return m_themeCache.value(key).toString();
}

int ThemeManager::tokenInt(const QString &key, int fallback) const {
    return m_themeCache.value(key, fallback).toInt();
}

qreal ThemeManager::tokenReal(const QString &key, qreal fallback) const {
    return m_themeCache.value(key, fallback).toReal();
}

QString ThemeManager::name() const { return m_currentName; }
QString ThemeManager::bgWorkspace() const { return token("bg-workspace"); }
QString ThemeManager::bgPage() const { return token("bg-page"); }
QString ThemeManager::fgPrimary() const { return token("fg-primary"); }
QString ThemeManager::fgMuted() const { return token("fg-muted"); }
QString ThemeManager::accent() const { return token("accent"); }
QString ThemeManager::accentHover() const { return token("accent-hover"); }
QString ThemeManager::accentText() const { return token("accent-text"); }
QString ThemeManager::border() const { return token("border"); }
QString ThemeManager::borderLight() const { return token("border-light"); }
QString ThemeManager::hover() const { return token("hover"); }
QString ThemeManager::selectionBg() const { return token("selection-bg"); }
QString ThemeManager::selectionFg() const { return token("selection-fg"); }
QString ThemeManager::scrollbar() const { return token("scrollbar"); }
QString ThemeManager::scrollbarHover() const { return token("scrollbar-hover"); }
int ThemeManager::radius() const { return tokenInt("radius", 4); }
QString ThemeManager::fontFamily() const { return token("font-family"); }
int ThemeManager::fontSize() const { return tokenInt("font-size", 16); }
QString ThemeManager::fontMono() const { return token("font-mono"); }
qreal ThemeManager::lineHeight() const { return tokenReal("line-height", 1.6); }
int ThemeManager::sidebarWidth() const { return tokenInt("sidebar-width", 272); }
int ThemeManager::topbarHeight() const { return tokenInt("topbar-height", 40); }
int ThemeManager::pageMaxWidth() const { return tokenInt("page-max-width", 960); }
int ThemeManager::pagePaddingV() const { return tokenInt("page-padding-v", 48); }
int ThemeManager::pagePaddingH() const { return tokenInt("page-padding-h", 48); }
int ThemeManager::blockSpacing() const { return tokenInt("block-spacing", 8); }
int ThemeManager::transitionFast() const {
    if (!m_animationsEnabled) return 0;
    return tokenInt("transition-fast", 100);
}
int ThemeManager::transitionNormal() const {
    if (!m_animationsEnabled) return 0;
    return tokenInt("transition-normal", 150);
}