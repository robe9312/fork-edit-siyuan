#pragma once
#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QVariantMap>
#include <QStringList>

class ThemeManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString name READ name NOTIFY themeChanged)
    Q_PROPERTY(QString bgWorkspace READ bgWorkspace NOTIFY themeChanged)
    Q_PROPERTY(QString bgPage READ bgPage NOTIFY themeChanged)
    Q_PROPERTY(QString fgPrimary READ fgPrimary NOTIFY themeChanged)
    Q_PROPERTY(QString fgMuted READ fgMuted NOTIFY themeChanged)
    Q_PROPERTY(QString accent READ accent NOTIFY themeChanged)
    Q_PROPERTY(QString accentHover READ accentHover NOTIFY themeChanged)
    Q_PROPERTY(QString accentText READ accentText NOTIFY themeChanged)
    Q_PROPERTY(QString border READ border NOTIFY themeChanged)
    Q_PROPERTY(QString borderLight READ borderLight NOTIFY themeChanged)
    Q_PROPERTY(QString hover READ hover NOTIFY themeChanged)
    Q_PROPERTY(QString selectionBg READ selectionBg NOTIFY themeChanged)
    Q_PROPERTY(QString selectionFg READ selectionFg NOTIFY themeChanged)
    Q_PROPERTY(QString scrollbar READ scrollbar NOTIFY themeChanged)
    Q_PROPERTY(QString scrollbarHover READ scrollbarHover NOTIFY themeChanged)
    Q_PROPERTY(int radius READ radius NOTIFY themeChanged)
    Q_PROPERTY(QString fontFamily READ fontFamily NOTIFY themeChanged)
    Q_PROPERTY(int fontSize READ fontSize NOTIFY themeChanged)
    Q_PROPERTY(QString fontMono READ fontMono NOTIFY themeChanged)
    Q_PROPERTY(qreal lineHeight READ lineHeight NOTIFY themeChanged)
    Q_PROPERTY(int sidebarWidth READ sidebarWidth NOTIFY themeChanged)
    Q_PROPERTY(int topbarHeight READ topbarHeight NOTIFY themeChanged)
    Q_PROPERTY(int pageMaxWidth READ pageMaxWidth NOTIFY themeChanged)
    Q_PROPERTY(int pagePaddingV READ pagePaddingV NOTIFY themeChanged)
    Q_PROPERTY(int pagePaddingH READ pagePaddingH NOTIFY themeChanged)
    Q_PROPERTY(int blockSpacing READ blockSpacing NOTIFY themeChanged)
    Q_PROPERTY(int transitionFast READ transitionFast NOTIFY themeChanged)
    Q_PROPERTY(int transitionNormal READ transitionNormal NOTIFY themeChanged)
    Q_PROPERTY(QStringList themeNames READ themeNames NOTIFY themeChanged)

public:
    explicit ThemeManager(const QString &themesDir, QObject *parent = nullptr);

    QString name() const;
    QString bgWorkspace() const;
    QString bgPage() const;
    QString fgPrimary() const;
    QString fgMuted() const;
    QString accent() const;
    QString accentHover() const;
    QString accentText() const;
    QString border() const;
    QString borderLight() const;
    QString hover() const;
    QString selectionBg() const;
    QString selectionFg() const;
    QString scrollbar() const;
    QString scrollbarHover() const;
    int radius() const;
    QString fontFamily() const;
    int fontSize() const;
    QString fontMono() const;
    qreal lineHeight() const;
    int sidebarWidth() const;
    int topbarHeight() const;
    int pageMaxWidth() const;
    int pagePaddingV() const;
    int pagePaddingH() const;
    int blockSpacing() const;
    int transitionFast() const;
    int transitionNormal() const;

    QStringList themeNames() const;

public slots:
    void switchTheme(const QString &themeName);

signals:
    void themeChanged();

private:
    void loadTheme(const QString &themeName);
    QString token(const QString &key) const;
    int tokenInt(const QString &key, int fallback) const;
    qreal tokenReal(const QString &key, qreal fallback) const;

    QString m_themesDir;
    QString m_currentName;
    QJsonObject m_tokens;
    QVariantMap m_themeCache;
    QStringList m_availableThemes;
    bool m_animationsEnabled = true;
};