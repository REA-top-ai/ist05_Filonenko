#include "Database.h"
#include "learning/SM2Algorithm.h"
#include <QDateTime>
#include <QSqlError>
#include <QSqlRecord>
#include <QUuid>

Database::~Database() {
    close();
}

bool Database::run(QSqlQuery &q) const {
    if (q.exec()) return true;
    m_error = q.lastError().text();
    qWarning() << m_error;
    return false;
}

bool Database::open(const QString &path) {
    m_path = path;
    m_db = QSqlDatabase::addDatabase("QSQLITE", QUuid::createUuid().toString());
    m_db.setDatabaseName(path);
    if (!m_db.open()) { m_error = m_db.lastError().text(); return false; }
    QSqlQuery q(m_db);
    q.exec("PRAGMA foreign_keys = ON");
    return migrate();
}

bool Database::migrate() {
    QSqlQuery q(m_db);
    if (!q.exec("PRAGMA user_version") || !q.next()) {
        m_error = "Не удалось прочитать файл базы данных: " + q.lastError().text();
        return false;
    }
    const int version = q.value(0).toInt();
    q.finish();
    if (version == 2) return true;
    if (version > 2) { m_error = "База данных создана более новой версией программы."; return false; }
    QStringList steps = {
        "CREATE TABLE languages(id INTEGER PRIMARY KEY, code TEXT UNIQUE NOT NULL, name TEXT NOT NULL,"
        " native_name TEXT NOT NULL, accent_color TEXT NOT NULL)",
        "INSERT INTO languages(code,name,native_name,accent_color) VALUES"
        "('en','English','English','#3985E8'),('es','Spanish','Español','#E85D63'),"
        "('fr','French','Français','#8566D8'),('ja','Japanese','日本語','#E65B78'),"
        "('zh','Chinese','中文','#D94B45'),('de','German','Deutsch','#329B69'),"
        "('ko','Korean','한국어','#6376D8'),('pt','Portuguese','Português','#22A99A')",
        "CREATE TABLE flashcards(id INTEGER PRIMARY KEY, word TEXT NOT NULL CHECK(trim(word)<>''),"
        " translation TEXT NOT NULL CHECK(trim(translation)<>''), pronunciation TEXT, part_of_speech TEXT,"
        " example_sentence TEXT, example_translation TEXT, explanation TEXT, notes TEXT,"
        " language_id INTEGER NOT NULL REFERENCES languages(id),"
        " level TEXT NOT NULL CHECK(level IN ('A1','A2','B1','B2','C1','C2')),"
        " created_at TEXT DEFAULT CURRENT_TIMESTAMP, updated_at TEXT DEFAULT CURRENT_TIMESTAMP)",
        "CREATE TABLE review_data(id INTEGER PRIMARY KEY, flashcard_id INTEGER UNIQUE NOT NULL"
        " REFERENCES flashcards(id) ON DELETE CASCADE, repetitions INTEGER DEFAULT 0,"
        " interval_days INTEGER DEFAULT 0, ease_factor REAL DEFAULT 2.5, next_review_date TEXT,"
        " last_review_date TEXT, lapses INTEGER DEFAULT 0, learning_status TEXT DEFAULT 'new')",
        "CREATE TABLE review_history(id INTEGER PRIMARY KEY, flashcard_id INTEGER NOT NULL"
        " REFERENCES flashcards(id) ON DELETE CASCADE, rating INTEGER NOT NULL,"
        " reviewed_at TEXT NOT NULL, response_time_ms INTEGER)",
        "CREATE INDEX idx_cards_language ON flashcards(language_id)",
        "CREATE INDEX idx_review_due ON review_data(next_review_date)",
        };
    if (version == 1) steps.clear(); // keep existing data, only add what is new
    steps << "CREATE TABLE decks(id INTEGER PRIMARY KEY, name TEXT NOT NULL CHECK(trim(name)<>''),"
             " language_id INTEGER NOT NULL REFERENCES languages(id), created_at TEXT DEFAULT CURRENT_TIMESTAMP)"
          << "CREATE TABLE deck_cards(deck_id INTEGER NOT NULL REFERENCES decks(id) ON DELETE CASCADE,"
             " flashcard_id INTEGER NOT NULL REFERENCES flashcards(id) ON DELETE CASCADE,"
             " PRIMARY KEY(deck_id, flashcard_id))"
          << "PRAGMA user_version = 2";
    m_db.transaction();
    for (const auto &sql : steps)
        if (!q.exec(sql)) { m_error = q.lastError().text(); m_db.rollback(); return false; }
    return m_db.commit();
}

QVariantList Database::languages() const {
    QVariantList out;
    QSqlQuery q("SELECT code, native_name, accent_color FROM languages ORDER BY id", m_db);
    while (q.next())
        out << QVariantMap{{"code", q.value(0)}, {"native_name", q.value(1)}, {"accent_color", q.value(2)}};
    return out;
}

int Database::addCard(const QVariantMap &c) {
    m_error.clear();
    const QString word = c.value("word").toString().trimmed();
    const QString translation = c.value("translation").toString().trimmed();
    if (word.isEmpty() || translation.isEmpty()) { m_error = "Введите слово и перевод."; return -1; }
    const bool own = m_db.transaction(); // false inside an import
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO flashcards(word,translation,pronunciation,part_of_speech,example_sentence,"
              "example_translation,explanation,notes,level,language_id) VALUES(?,?,?,?,?,?,?,?,?,"
              "(SELECT id FROM languages WHERE code=?))");
    q.addBindValue(word);
    q.addBindValue(translation);
    for (const char *key : {"pronunciation", "part_of_speech", "example_sentence", "example_translation",
                            "explanation", "notes"})
        q.addBindValue(c.value(key).toString());
    q.addBindValue(c.value("level", "A1"));
    q.addBindValue(c.value("language"));
    if (!run(q)) { if (own) m_db.rollback(); return -1; }
    const int id = q.lastInsertId().toInt();
    q.prepare("INSERT INTO review_data(flashcard_id) VALUES(?)");
    q.addBindValue(id);
    if (!run(q) || (own && !m_db.commit())) { if (own) m_db.rollback(); return -1; }
    return id;
}

QVariantList Database::dueCards(const QString &language, const QDate &today, int deck) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT f.* FROM flashcards f JOIN languages l ON l.id=f.language_id "
              "JOIN review_data r ON r.flashcard_id=f.id WHERE l.code=? AND "
              "(r.next_review_date IS NULL OR r.next_review_date<=?) "
              "AND (?=0 OR f.id IN (SELECT flashcard_id FROM deck_cards WHERE deck_id=?)) "
              // Cards failed today go to the back of the queue, oldest rating first.
              "ORDER BY CASE WHEN r.last_review_date=? THEN "
              "(SELECT MAX(h.id) FROM review_history h WHERE h.flashcard_id=f.id) ELSE 0 END, "
              "r.next_review_date IS NULL, r.next_review_date, f.id");
    q.addBindValue(language);
    q.addBindValue(today.toString(Qt::ISODate));
    q.addBindValue(deck);
    q.addBindValue(deck);
    q.addBindValue(today.toString(Qt::ISODate));
    QVariantList out;
    if (!run(q)) return out;
    while (q.next()) {
        QVariantMap card;
        for (int i = 0; i < q.record().count(); ++i) card[q.record().fieldName(i)] = q.value(i);
        out << card;
    }
    return out;
}

bool Database::review(int cardId, int rating, const QDate &today) {
    m_error.clear();
    QSqlQuery q(m_db);
    q.prepare("SELECT repetitions, interval_days, ease_factor, lapses FROM review_data WHERE flashcard_id=?");
    q.addBindValue(cardId);
    if (!run(q) || !q.next()) return false;
    const Sm2State s = sm2({q.value(0).toInt(), q.value(1).toInt(), q.value(2).toDouble(), q.value(3).toInt()}, rating);
    q.finish();
    m_db.transaction();
    q.prepare("UPDATE review_data SET repetitions=?, interval_days=?, ease_factor=?, lapses=?,"
              " next_review_date=?, last_review_date=?, learning_status=? WHERE flashcard_id=?");
    for (const QVariant &v : {QVariant(s.repetitions), QVariant(s.intervalDays), QVariant(s.ease), QVariant(s.lapses),
                              QVariant(today.addDays(s.intervalDays).toString(Qt::ISODate)),
                              QVariant(today.toString(Qt::ISODate)),
                              QVariant(s.repetitions >= 3 ? "learned" : "learning"), QVariant(cardId)})
        q.addBindValue(v);
    bool ok = run(q);
    if (ok) {
        q.prepare("INSERT INTO review_history(flashcard_id,rating,reviewed_at) VALUES(?,?,?)");
        q.addBindValue(cardId);
        q.addBindValue(rating);
        q.addBindValue(QDateTime(today, QTime::currentTime()).toString(Qt::ISODate));
        ok = run(q);
    }
    if (ok && m_db.commit()) return true;
    m_db.rollback();
    return false;
}

QVariantMap Database::stats(const QString &language, const QDate &today) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT COUNT(*), (SELECT COUNT(*) FROM review_history h JOIN flashcards c ON c.id=h.flashcard_id"
              " JOIN languages x ON x.id=c.language_id WHERE x.code=? AND substr(h.reviewed_at,1,10)=?)"
              " FROM flashcards f JOIN languages l ON l.id=f.language_id WHERE l.code=?");
    q.addBindValue(language);
    q.addBindValue(today.toString(Qt::ISODate));
    q.addBindValue(language);
    if (!run(q) || !q.next()) return {};
    return {{"total", q.value(0)}, {"today", q.value(1)}, {"due", dueCards(language, today).size()}};
}

bool Database::exec(const QString &sql, const QVariantList &values) {
    m_error.clear();
    QSqlQuery q(m_db);
    q.prepare(sql);
    for (const auto &v : values) q.addBindValue(v);
    return run(q);
}

QVariantList Database::cards(const QString &language, const QString &search, int deck) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT f.*, EXISTS(SELECT 1 FROM deck_cards d WHERE d.flashcard_id=f.id AND d.deck_id=?) AS in_deck "
              "FROM flashcards f JOIN languages l ON l.id=f.language_id WHERE l.code=? ORDER BY f.id DESC");
    q.addBindValue(deck);
    q.addBindValue(language);
    QVariantList out;
    if (!run(q)) return out;
    while (q.next()) {
        QVariantMap card;
        for (int i = 0; i < q.record().count(); ++i) card[q.record().fieldName(i)] = q.value(i);
        // Filtered here because SQLite LIKE ignores case only for ASCII.
        for (const char *key : {"word", "translation", "notes"})
            if (card[key].toString().contains(search, Qt::CaseInsensitive)) { out << card; break; }
    }
    return out;
}

bool Database::updateCard(int id, const QVariantMap &c) {
    QVariantList values;
    for (const char *key : {"word", "translation", "pronunciation", "part_of_speech", "example_sentence",
                            "example_translation", "explanation", "notes", "level"})
        values << c.value(key).toString().trimmed();
    values << id;
    return exec("UPDATE flashcards SET word=?, translation=?, pronunciation=?, part_of_speech=?, example_sentence=?,"
                " example_translation=?, explanation=?, notes=?, level=?, updated_at=CURRENT_TIMESTAMP WHERE id=?", values);
}

bool Database::deleteCard(int id) { return exec("DELETE FROM flashcards WHERE id=?", {id}); }

QVariantList Database::decks(const QString &language) const {
    QSqlQuery q(m_db);
    q.prepare("SELECT d.id, d.name FROM decks d JOIN languages l ON l.id=d.language_id WHERE l.code=? ORDER BY d.name");
    q.addBindValue(language);
    QVariantList out;
    if (run(q))
        while (q.next()) out << QVariantMap{{"id", q.value(0)}, {"name", q.value(1)}};
    return out;
}

int Database::addDeck(const QString &name, const QString &language) {
    m_error.clear();
    QSqlQuery q(m_db);
    q.prepare("INSERT INTO decks(name,language_id) VALUES(?,(SELECT id FROM languages WHERE code=?))");
    q.addBindValue(name.trimmed());
    q.addBindValue(language);
    return run(q) ? q.lastInsertId().toInt() : -1;
}

bool Database::deleteDeck(int id) { return exec("DELETE FROM decks WHERE id=?", {id}); }

bool Database::setInDeck(int card, int deck, bool on) {
    return exec(on ? "INSERT OR IGNORE INTO deck_cards(flashcard_id,deck_id) VALUES(?,?)"
                   : "DELETE FROM deck_cards WHERE flashcard_id=? AND deck_id=?", {card, deck});
}
