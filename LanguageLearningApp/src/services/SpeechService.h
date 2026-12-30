#pragma once
#include <QLocale>
#include <QTextToSpeech>

// System text-to-speech. Returns an error message when no matching voice exists.
class SpeechService {
public:
    QString speak(const QString &text, const QString &language) {
        for (const QLocale &locale : m_tts.availableLocales())
            if (locale.name().startsWith(language)) {
                m_tts.setLocale(locale);
                m_tts.say(text);
                return {};
            }
        return QStringLiteral("Для этого языка в системе не установлен голос.");
    }
private:
    QTextToSpeech m_tts;
};
