#pragma once
#include <QDate>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariantMap>

class Database {
public:
    ~Database();
    bool open(const QString &path);
    QString error() const { return m_error; }
    QVariantList languages() const;
    int addCard(const QVariantMap &card); // -1 on failure
    QVariantList dueCards(const QString &language, const QDate &today, int deck = 0) const;
    QVariantList cards(const QString &language, const QString &search, int deck) const;
    bool updateCard(int id, const QVariantMap &card);
    bool deleteCard(int id);
    QVariantList decks(const QString &language) const;
    int addDeck(const QString &name, const QString &language);
    bool deleteDeck(int id);
    bool setInDeck(int card, int deck, bool on);
    bool review(int cardId, int rating, const QDate &today);
    QVariantMap stats(const QString &language, const QDate &today) const;
    QString exportCsv(const QString &path, const QString &language);
    QString importCsv(const QString &path);
    QString backup(const QString &path);
    QString restore(const QString &path);
    QVariantMap dashboard(const QString &language, const QDate &today) const;
private:
    void close();
    QString m_path;
    bool run(QSqlQuery &q) const;
    bool migrate();
    bool exec(const QString &sql, const QVariantList &values);
    QSqlDatabase m_db;
    mutable QString m_error;
};
