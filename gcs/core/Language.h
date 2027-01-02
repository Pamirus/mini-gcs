#pragma once

#include <QObject>
#include <QTranslator>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// The language of the window: the first one of the system that there are texts for.
class Language : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString code READ code CONSTANT)

public:
    explicit Language(const QStringList &systemLanguages, QObject *parent = nullptr);
    ~Language() override;

    static Language *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);

    QString code() const { return m_code; }

private:
    static inline Language *s_instance = nullptr;

    QString m_code;
    QTranslator m_texts;
    QTranslator m_textsOfQt;
};
