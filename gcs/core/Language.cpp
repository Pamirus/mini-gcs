#include "Language.h"

#include <QCoreApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QQmlEngine>

static QString firstWithTexts(const QStringList &languages)
{
    for (const QString &name : languages) {
        switch (QLocale(name).language()) {
        case QLocale::English: return QStringLiteral("en");
        case QLocale::Turkish: return QStringLiteral("tr");
        default: break;
        }
    }
    return QStringLiteral("en");
}

Language::Language(const QStringList &systemLanguages, QObject *parent)
    : QObject(parent)
    , m_code(firstWithTexts(systemLanguages))
{
    Q_ASSERT(!s_instance);
    s_instance = this;

    // There is no file for English, the texts in the source code are English.
    if (m_texts.load(QStringLiteral(":/i18n/mini-gcs_") + m_code))
        QCoreApplication::installTranslator(&m_texts);
    // For example the reasons why a file cannot be opened.
    if (m_textsOfQt.load(QStringLiteral("qt_") + m_code, QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        QCoreApplication::installTranslator(&m_textsOfQt);
}

Language::~Language()
{
    s_instance = nullptr;
}

Language *Language::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT(s_instance);
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}
