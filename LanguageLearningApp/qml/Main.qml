import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 960; height: 680; minimumWidth: 900; minimumHeight: 600
    visible: true; title: "Изучение языков"; color: "white"
    property color accent: backend.languages.length && picker.currentIndex >= 0
        ? backend.languages[picker.currentIndex].accent_color : "#3985E8"
    property bool flipped: false
    property int editing: 0

    function clearForm() {
        editing = 0; status.text = ""
        for (let i = 0; i < fields.count; i++) fields.itemAt(i).clear()
    }
    function edit(card) {
        clearForm(); editing = card.id
        for (let i = 0; i < fields.count; i++) fields.itemAt(i).text = card[fields.itemAt(i).key] || ""
        level.currentIndex = level.find(card.level); pages.currentIndex = 0
    }
    function store(card, id) {
        if (id ? backend.update(id, card) : backend.add(card)) {
            clearForm(); status.text = id ? "Изменения сохранены." : "Слово сохранено. Можно добавить следующее."
            fields.itemAt(0).forceActiveFocus()
        } else status.text = backend.error
    }
    Dialog {
        id: confirm
        property var action
        property var other
        function ask(text, run, no) { body.text = text; action = run; other = no; open() }
        anchors.centerIn: parent; width: 420; modal: true; title: "Подтверждение"
        footer: DialogButtonBox {
            Button { text: "Да"; DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole }
            Button { text: "Нет"; DialogButtonBox.buttonRole: DialogButtonBox.RejectRole }
        }
        Text { id: body; width: parent.width; wrapMode: Text.Wrap; textFormat: Text.PlainText }
        onAccepted: action()
        onRejected: if (other) other()
    }
    component Bars: RowLayout {
        id: bars
        property var values: []
        property int peak: Math.max(1, ...values)
        Layout.fillWidth: true; Layout.preferredHeight: 70; spacing: 3
        Repeater {
            model: bars.values
            Item {
                required property int modelData
                Layout.fillWidth: true; Layout.fillHeight: true
                Rectangle { anchors.bottom: parent.bottom; width: parent.width; radius: 3; color: root.accent
                            height: Math.max(2, parent.height * parent.modelData / bars.peak) }
            }
        }
    }
    component Action: Button {
        id: control
        implicitHeight: 42; padding: 14
        contentItem: Text { text: control.text; color: "white"; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
        background: Rectangle { radius: 10; color: control.down || control.hovered ? Qt.darker(root.accent, 1.15) : root.accent
                                border.width: control.visualFocus ? 2 : 0; border.color: "#222" }
    }
    component Line: Text {
        Layout.fillWidth: true; horizontalAlignment: Text.AlignHCenter; wrapMode: Text.Wrap
        font.pixelSize: 17; color: "#333"; visible: text !== ""; textFormat: Text.PlainText
    }

    RowLayout {
        anchors.fill: parent; spacing: 0
        Rectangle {
            Layout.fillHeight: true; Layout.preferredWidth: 210; color: "#F3F4F6"
            ColumnLayout {
                anchors.fill: parent; anchors.margins: 16; spacing: 10
                ComboBox {
                    id: picker
                    Layout.fillWidth: true; model: backend.languages; textRole: "native_name"; valueRole: "code"
                    Component.onCompleted: currentIndex = indexOfValue(backend.language)
                    onActivated: { root.flipped = false; root.clearForm(); backend.language = currentValue }
                }
                ComboBox {
                    id: deckPicker
                    Layout.fillWidth: true; textRole: "name"; valueRole: "id"
                    model: [{ id: 0, name: "Все колоды" }].concat(backend.decks)
                    function sync() { currentIndex = indexOfValue(backend.deck) }
                    onModelChanged: Qt.callLater(sync)
                    onActivated: { root.flipped = false; backend.deck = currentValue }
                }
                Action { Layout.fillWidth: true; text: "Главная"; onClicked: pages.currentIndex = 3; opacity: pages.currentIndex === 3 ? 1 : 0.55 }
                Action { Layout.fillWidth: true; text: "Добавить слово"; onClicked: pages.currentIndex = 0; opacity: pages.currentIndex === 0 ? 1 : 0.55 }
                Action { Layout.fillWidth: true; text: "Повторение"; onClicked: pages.currentIndex = 1; opacity: pages.currentIndex === 1 ? 1 : 0.55 }
                Action { Layout.fillWidth: true; text: "Все слова"; onClicked: pages.currentIndex = 2; opacity: pages.currentIndex === 2 ? 1 : 0.55 }
                Item { Layout.fillHeight: true }
                Text { color: "#444"; lineHeight: 1.4
                       text: "Карточек: " + (backend.stats.total ?? 0) + "\nК повторению: " + (backend.stats.due ?? 0) + "\nПовторов сегодня: " + (backend.stats.today ?? 0) }
                Text { Layout.fillWidth: true; wrapMode: Text.Wrap; color: "#B00020"; text: backend.error }
            }
        }
        StackLayout {
            id: pages
            currentIndex: 3
            Layout.margins: 24
            ScrollView {
                id: scroll
                contentWidth: availableWidth
                ColumnLayout {
                    width: scroll.availableWidth; spacing: 10
                    Repeater {
                        id: fields
                        model: [["word","Слово или фраза (обязательно)"],["translation","Перевод (обязательно)"],["pronunciation","Произношение"],["part_of_speech","Часть речи"],["example_sentence","Пример"],["example_translation","Перевод примера"],["explanation","Объяснение"],["notes","Заметки"]]
                        TextField { required property var modelData; property string key: modelData[0]; placeholderText: modelData[1]; Layout.fillWidth: true }
                    }
                    ComboBox { id: level; model: ["A1","A2","B1","B2","C1","C2"] }
                    Action {
                        text: root.editing ? "Сохранить изменения" : "Сохранить слово"
                        onClicked: {
                            const card = { level: level.currentText }
                            for (let i = 0; i < fields.count; i++) card[fields.itemAt(i).key] = fields.itemAt(i).text
                            const id = root.editing
                            const old = backend.find(card.word)
                            if (!id && old.id !== undefined)
                                confirm.ask("Это слово уже есть с переводом: " + old.translation + ". Добавить ещё одно значение? «Нет» откроет сохранённую карточку.",
                                            () => root.store(card, 0), () => root.edit(old))
                            else root.store(card, id)
                        }
                    }
                    Action { text: "Отменить редактирование"; visible: root.editing > 0; onClicked: root.clearForm() }
                    Text { id: status; color: "#333" }
                }
            }
            ColumnLayout {
                spacing: 16
                property var card: backend.card
                property bool has: card.id !== undefined
                Rectangle {
                    id: face
                    Layout.fillWidth: true; Layout.fillHeight: true; radius: 20; color: "white"
                    border.color: root.accent; border.width: 2
                    transform: Scale { id: turn; origin.x: face.width / 2 }
                    ColumnLayout {
                        anchors.centerIn: parent; width: parent.width - 48; spacing: 12
                        property var c: face.parent.card
                        property bool has: face.parent.has
                        Line { font.pixelSize: 36; font.bold: true
                               text: !parent.has ? "Сейчас повторять нечего. Добавьте слово или зайдите позже." : root.flipped ? parent.c.translation : parent.c.word }
                        Line { text: !parent.has ? "" : root.flipped ? (parent.c.example_translation || "") : (parent.c.pronunciation || "") }
                        Line { text: !parent.has ? "" : root.flipped ? (parent.c.notes || "") : (parent.c.part_of_speech || "") }
                        Line { text: !parent.has ? "" : root.flipped ? (parent.c.explanation || "") : (parent.c.example_sentence || "") }
                    }
                    TapHandler { onTapped: flip.start() }
                }
                SequentialAnimation {
                    id: flip
                    NumberAnimation { target: turn; property: "xScale"; to: 0; duration: 130 }
                    ScriptAction { script: root.flipped = !root.flipped }
                    NumberAnimation { target: turn; property: "xScale"; to: 1; duration: 130 }
                }
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    enabled: parent.has
                    Action { text: "Прослушать слово"; focusPolicy: Qt.NoFocus; onClicked: voice.text = backend.speak(backend.card.word) }
                    Action { text: "Прослушать пример"; focusPolicy: Qt.NoFocus; enabled: !!backend.card.example_sentence
                             opacity: enabled ? 1 : 0.4; onClicked: voice.text = backend.speak(backend.card.example_sentence) }
                }
                Line { id: voice }
                RowLayout {
                    Layout.alignment: Qt.AlignHCenter
                    enabled: parent.has
                    Action { text: "Перевернуть (пробел)"; focusPolicy: Qt.NoFocus; onClicked: flip.start() }
                    Repeater {
                        model: ["Снова", "Трудно", "Хорошо", "Легко"]
                        Action { required property int index; required property string modelData
                                 text: modelData; focusPolicy: Qt.NoFocus; enabled: root.flipped && !flip.running
                                 opacity: enabled ? 1 : 0.4
                                 onClicked: { root.flipped = false; backend.rate(index) } }
                    }
                }
                Shortcut { sequence: "Space"; enabled: pages.currentIndex === 1 && parent.has; onActivated: flip.start() }
            }
            ColumnLayout {
                spacing: 10
                TextField { Layout.fillWidth: true; placeholderText: "Поиск по слову, переводу и заметкам"; onTextChanged: backend.search = text }
                RowLayout {
                    TextField { id: deckName; Layout.fillWidth: true; placeholderText: "Название новой колоды" }
                    Action { text: "Создать колоду"; onClicked: if (deckName.text.trim()) { backend.addDeck(deckName.text); deckName.clear() } }
                    Action { text: "Удалить колоду"; visible: backend.deck > 0
                             onClicked: confirm.ask("Удалить колоду? Слова из неё останутся.", () => backend.deleteDeck()) }
                }
                ListView {
                    id: list
                    Layout.fillWidth: true; Layout.fillHeight: true; clip: true; spacing: 6; model: backend.words
                    delegate: RowLayout {
                        required property var modelData
                        width: list.width
                        Text { Layout.fillWidth: true; elide: Text.ElideRight; textFormat: Text.PlainText; font.pixelSize: 16
                               text: modelData.word + " : " + modelData.translation + " (" + modelData.level + ")" }
                        CheckBox { text: "В колоде"; visible: backend.deck > 0; checked: modelData.in_deck === 1
                                   onClicked: { const y = list.contentY; backend.setInDeck(modelData.id, checked); list.contentY = y } }
                        Action { text: "Изменить"; onClicked: root.edit(modelData) }
                        Action { text: "Удалить"
                                 onClicked: { const id = modelData.id
                                              confirm.ask("Удалить слово и историю его повторений?", () => { root.clearForm(); backend.remove(id) }) } }
                    }
                }
            }
            ScrollView {
                id: home
                contentWidth: availableWidth
                ColumnLayout {
                    width: home.availableWidth; spacing: 10
                    property var d: backend.dashboard
                    Text { font.pixelSize: 24; font.bold: true; text: "Дней подряд: " + parent.d.streak }
                    Text { font.pixelSize: 16; lineHeight: 1.3
                           text: "Слов: " + parent.d.total + ", новых: " + parent.d.fresh + ", выучено: " + parent.d.learned
                                 + "\nПовторов: " + parent.d.reviews + ", верных: " + parent.d.percent + "%" }
                    RowLayout {
                        Text { text: "Цель на день: " + backend.dashboard.cardsToday + " из" }
                        SpinBox { from: 1; to: 500; editable: true; value: backend.goal; onValueModified: backend.goal = value }
                    }
                    ProgressBar { Layout.fillWidth: true; value: Math.min(1, parent.d.cardsToday / backend.goal) }
                    Action { text: "Продолжить обучение"; onClicked: { root.flipped = false; pages.currentIndex = 1 } }
                    Text { text: "Повторы за 7 дней (максимум " + Math.max(...parent.d.week) + " в день)" }
                    Bars { values: parent.d.week }
                    Text { text: "Повторы за 30 дней (максимум " + Math.max(...parent.d.month) + " в день)" }
                    Bars { values: parent.d.month }
                    Flow {
                        Layout.fillWidth: true; spacing: 8
                        Action { text: "Экспорт CSV"; onClicked: note.text = backend.transfer("export") }
                        Action { text: "Импорт CSV"; onClicked: note.text = backend.transfer("import") }
                        Action { text: "Резервная копия"; onClicked: note.text = backend.transfer("backup") }
                        Action { text: "Восстановить"
                                 onClicked: confirm.ask("Заменить все слова и прогресс данными из копии?",
                                                        () => { root.clearForm(); note.text = backend.transfer("restore") }) }
                    }
                    Text { id: note; Layout.fillWidth: true; wrapMode: Text.Wrap }
                }
            }
        }
    }
}
