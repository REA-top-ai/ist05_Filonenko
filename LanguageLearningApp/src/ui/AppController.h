#pragma once
#include "database/Database.h"
#include "services/SpeechService.h"
#include <QFileDialog>
#include <QObject>
#include <QSettings>

class AppController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList languages READ languages CONSTANT)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY changed)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY changed)
    Q_PROPERTY(QVariantMap card READ card NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QVariantList decks READ decks NOTIFY decksChanged)
    Q_PROPERTY(int deck MEMBER m_deck NOTIFY changed)
    Q_PROPERTY(QString search MEMBER m_search NOTIFY changed)
    Q_PROPERTY(QVariantList words READ words NOTIFY changed)
public:
    explicit AppController(Database &db) : m_db(db) {}
    QVariantList languages() const { return m_db.languages(); }
    QString language() const { return QSettings().value("language", "en").toString(); }
    void setLanguage(const QString &code) { QSettings().setValue("language", code); m_deck = 0; emit decksChanged(); emit changed(); }
    QVariantList decks() const { return m_db.decks(language()); }
    QVariantList words() const { return m_db.cards(language(), m_search, m_deck); }
    Q_INVOKABLE void addDeck(const QString &name) {
        const int id = m_db.addDeck(name, language());
        if (id > 0) m_deck = id;
        emit decksChanged(); emit changed();
    }
    Q_INVOKABLE void deleteDeck() { m_db.deleteDeck(m_deck); m_deck = 0; emit decksChanged(); emit changed(); }
    Q_INVOKABLE void setInDeck(int card, bool on) { m_db.setInDeck(card, m_deck, on); emit changed(); }
    Q_INVOKABLE bool update(int id, const QVariantMap &c) { const bool ok = m_db.updateCard(id, c); emit changed(); return ok; }
    Q_INVOKABLE void remove(int id) { m_db.deleteCard(id); emit changed(); }
    Q_INVOKABLE QString speak(const QString &text) { return m_speech.speak(text, language()); }
    QVariantMap stats() const {
        auto s = m_db.stats(language(), QDate::currentDate());
        s["due"] = m_db.dueCards(language(), QDate::currentDate(), m_deck).size();
        return s;
    }
    QVariantMap card() const {
        const auto due = m_db.dueCards(language(), QDate::currentDate(), m_deck);
        return due.isEmpty() ? QVariantMap() : due.first().toMap();
    }
    QString error() const { return m_db.error(); }
    Q_INVOKABLE bool add(QVariantMap c) {
        c["language"] = language();
        const int id = m_db.addCard(c);
        const bool ok = id >= 0;
        if (ok && m_deck > 0) m_db.setInDeck(id, m_deck, true);
        emit changed();
        return ok;
    }
    Q_INVOKABLE void rate(int rating) {
        m_db.review(card().value("id").toInt(), rating, QDate::currentDate());
        emit changed();
    }
    Q_PROPERTY(QVariantMap dashboard READ dashboard NOTIFY changed)
    Q_PROPERTY(int goal READ goal WRITE setGoal NOTIFY changed)
public:
    QVariantMap dashboard() const { return m_db.dashboard(language(), QDate::currentDate()); }
    int goal() const { return QSettings().value("goal", 20).toInt(); }
    void setGoal(int value) { QSettings().setValue("goal", value); emit changed(); }
    Q_INVOKABLE QVariantMap find(const QString &word) const {
        for (const auto &item : m_db.cards(language(), word.trimmed(), 0))
            if (item.toMap()["word"].toString().compare(word.trimmed(), Qt::CaseInsensitive) == 0) return item.toMap();
        return {};
    }
    Q_INVOKABLE QString transfer(const QString &action) {
        const bool save = action == "export" || action == "backup";
        const bool csv = action == "export" || action == "import";
        const QString filter = csv ? "CSV (*.csv)" : "Резервная копия (*.sqlite)";
        const QString path = save
            ? QFileDialog::getSaveFileName(nullptr, "Сохранить", csv ? "vocabulary.csv" : "backup.sqlite", filter)
            : QFileDialog::getOpenFileName(nullptr, "Открыть", QString(), filter);
        if (path.isEmpty()) return {};
        const QString result = action == "export" ? m_db.exportCsv(path, language())
            : action == "import" ? m_db.importCsv(path)
            : action == "backup" ? m_db.backup(path) : m_db.restore(path);
        m_deck = 0;
        emit decksChanged();
        emit changed();
        return result;
    }
signals:
    void changed();
    void decksChanged();
private:
    Database &m_db;
    SpeechService m_speech;
    QString m_search;
    int m_deck = 0;
};
