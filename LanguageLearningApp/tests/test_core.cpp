#include "database/Database.h"
#include "learning/SM2Algorithm.h"
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

class CoreTest : public QObject {
    Q_OBJECT
private slots:
    void sm2Schedule() {
        auto s = sm2({}, 2);   QCOMPARE(s.intervalDays, 1);
        s = sm2(s, 2);         QCOMPARE(s.intervalDays, 6);
        s = sm2(s, 2);         QCOMPARE(s.intervalDays, 15);
        s = sm2(s, 0);         QCOMPARE(s.repetitions, 0); QCOMPARE(s.lapses, 1); QCOMPARE(s.intervalDays, 0); QCOMPARE(s.ease, 2.5);
        for (int i = 0; i < 20; ++i) s = sm2(s, 1);
        QCOMPARE(s.ease, 1.3);
    }
    void unicodePersistsAndSchedules() {
        QTemporaryDir dir;
        const QString path = dir.filePath("t.sqlite");
        const QList<std::pair<QString, QString>> words = {{"en","Achieve"},{"es","niño"},{"fr","façade"},{"ja","ありがとう"},
            {"zh","你好"},{"de","Straße"},{"ko","감사합니다"},{"pt","coração"}};
        const QDate today(2026, 12, 31);
        {
            Database db; QVERIFY(db.open(path));
            QCOMPARE(db.addCard({{"word", " "}, {"translation", "x"}, {"language", "en"}}), -1);
            for (const auto &[lang, word] : words)
                QVERIFY(db.addCard({{"word", word}, {"translation", "перевод"}, {"language", lang}}) > 0);
        }
        Database db; QVERIFY(db.open(path));
        for (const auto &[lang, word] : words) {
            const auto due = db.dueCards(lang, today);
            QCOMPARE(due.size(), 1);
            QCOMPARE(due[0].toMap()["word"].toString(), word);
            QVERIFY(db.review(due[0].toMap()["id"].toInt(), 2, today));
            QCOMPARE(db.dueCards(lang, today).size(), 0);
            QCOMPARE(db.dueCards(lang, today.addDays(1)).size(), 1);
            QCOMPARE(db.stats(lang, today)["today"].toInt(), 1);
        }
    }
    void editSearchDecksAndUpgrade() {
        QTemporaryDir dir;
        const QString path = dir.filePath("d.sqlite");
        const QDate today(2026, 12, 31);
        int id = 0;
        {
            Database db; QVERIFY(db.open(path));
            id = db.addCard({{"word", "cat"}, {"translation", "Кот"}, {"language", "en"}});
            QCOMPARE(db.cards("en", "кот", 0).size(), 1);
            QVERIFY(db.updateCard(id, {{"word", "dog"}, {"translation", "Пёс"}, {"level", "A2"}}));
            QCOMPARE(db.cards("en", "DOG", 0).size(), 1);
        }
        { // turn the file into a version 1 database, then upgrade it
            { auto raw = QSqlDatabase::addDatabase("QSQLITE", "raw"); raw.setDatabaseName(path); QVERIFY(raw.open());
              QSqlQuery q(raw);
              for (const char *sql : {"DROP TABLE deck_cards", "DROP TABLE decks", "PRAGMA user_version = 1"}) QVERIFY(q.exec(sql)); }
            QSqlDatabase::removeDatabase("raw");
        }
        Database db; QVERIFY(db.open(path));
        QCOMPARE(db.cards("en", "", 0).size(), 1);
        const int a = db.addDeck("A", "en"), b = db.addDeck("B", "en");
        QVERIFY(db.setInDeck(id, a, true));
        QVERIFY(db.setInDeck(id, b, true));
        QCOMPARE(db.dueCards("en", today, a).size(), 1);
        QVERIFY(db.deleteDeck(a));
        QCOMPARE(db.cards("en", "", b).first().toMap()["in_deck"].toInt(), 1);
        QVERIFY(db.deleteCard(id));
        QCOMPARE(db.dueCards("en", today).size(), 0);
    }
    void againReturnsAfterOtherCards() {
        QTemporaryDir dir;
        Database db; QVERIFY(db.open(dir.filePath("a.sqlite")));
        const QDate today(2026, 12, 31);
        const int a = db.addCard({{"word", "a"}, {"translation", "1"}, {"language", "en"}});
        const int b = db.addCard({{"word", "b"}, {"translation", "2"}, {"language", "en"}});
        const auto first = [&] { return db.dueCards("en", today).first().toMap()["id"].toInt(); };
        QVERIFY(db.review(a, 0, today));
        QCOMPARE(db.dueCards("en", today).size(), 2);
        QCOMPARE(first(), b);
        QVERIFY(db.review(b, 0, today));
        QCOMPARE(first(), a);
        QVERIFY(db.review(a, 2, today));
        QCOMPARE(db.dueCards("en", today).size(), 1);
    }
    void csvBackupAndDashboard() {
        QTemporaryDir dir;
        Database db; QVERIFY(db.open(dir.filePath("m.sqlite")));
        const QDate today(2026, 12, 31);
        const QString word = "say \"你好\", twice\nplease";
        const int id = db.addCard({{"word", word}, {"translation", "Привет; пока"}, {"language", "zh"}});
        QVERIFY(db.review(id, 2, today.addDays(-1)));
        QVERIFY(db.review(id, 0, today));
        const auto d = db.dashboard("zh", today);
        QCOMPARE(d["streak"].toInt(), 2);
        QCOMPARE(d["percent"].toInt(), 50);
        const QString csv = dir.filePath("w.csv"), copy = dir.filePath("b.sqlite");
        db.exportCsv(csv, "zh");
        QCOMPARE(db.backup(copy), QString("Резервная копия сохранена."));
        QVERIFY(db.importCsv(csv).contains("Пропущено дубликатов: 1"));
        QVERIFY(db.deleteCard(id));
        QVERIFY(db.importCsv(csv).startsWith("Импортировано: 1"));
        QCOMPARE(db.cards("zh", "", 0).first().toMap()["word"].toString(), word);
        QVERIFY(db.addCard({{"word", "x"}, {"translation", "y"}, {"language", "zh"}}) > 0);
        QCOMPARE(db.restore(copy), QString("Данные восстановлены."));
        QCOMPARE(db.cards("zh", "", 0).size(), 1);
        QVERIFY(db.restore(csv).contains("не является"));
    }
    void corruptFileIsReported() {
        QTemporaryDir dir;
        QFile f(dir.filePath("bad.sqlite"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(QByteArray(4096, 'x')); f.close();
        Database db;
        QVERIFY(!db.open(f.fileName()));
        QVERIFY(!db.error().isEmpty());
    }
};
QTEST_GUILESS_MAIN(CoreTest)
#include "test_core.moc"
