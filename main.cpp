#include <QApplication>
#include <QMainWindow>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollArea>
#include <QPushButton>
#include <QLineEdit>
#include <QLabel>
#include <QCheckBox>
#include <QDateEdit>
#include <QInputDialog>
#include <QFrame>
#include <QSettings>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QDate>
#include <QMenu>
#include <QAction>
#include <algorithm>

struct Task {
    QString title;
    QString desc;
    QString date;
    QString category;
    bool done = false;
};

class TaskWidget : public QFrame {
    Q_OBJECT
public:
    TaskWidget(Task *task, bool isDark, QWidget *parent = nullptr) 
        : QFrame(parent), m_task(task), m_isDark(isDark) {
        setObjectName("taskCard");
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);

        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(15, 15, 15, 15);
        layout->setSpacing(8);

        auto *topRow = new QHBoxLayout();
        check = new QCheckBox(m_task->title);
        check->setCursor(Qt::PointingHandCursor);
        
        auto *btnEdit = new QPushButton("Edit");
        auto *btnDelete = new QPushButton("Delete");
        btnEdit->setObjectName("editBtn");
        btnDelete->setObjectName("deleteBtn");
        btnEdit->setFixedSize(55, 28);
        btnDelete->setFixedSize(70, 28);
        btnEdit->setCursor(Qt::PointingHandCursor);
        btnDelete->setCursor(Qt::PointingHandCursor);

        topRow->addWidget(check);
        topRow->addStretch();
        topRow->addWidget(btnEdit);
        topRow->addWidget(btnDelete);

        descLabel = new QLabel(m_task->desc);
        descLabel->setWordWrap(true);
        dateLabel = new QLabel(m_task->date);

        layout->addLayout(topRow);
        layout->addWidget(descLabel);
        layout->addWidget(dateLabel);

        applyStyles();

        connect(check, &QCheckBox::toggled, this, [=](bool checked) {
            m_task->done = checked;
            applyStyles();
            emit dataChanged();
        });

        connect(btnDelete, &QPushButton::clicked, this, [=]() { emit deleteRequested(); });
        connect(btnEdit, &QPushButton::clicked, this, &TaskWidget::onEditClicked);
    }

    void applyStyles() {
        check->blockSignals(true);
        check->setChecked(m_task->done);
        check->blockSignals(false);

        QFont f = check->font();
        f.setStrikeOut(m_task->done);
        f.setBold(true);
        check->setFont(f);
        descLabel->setFont(f);

        QString cardBg, textColor, borderColor;
        if (m_isDark) {
            cardBg = m_task->done ? "#252525" : "#333333";
            textColor = m_task->done ? "#666" : "#fff";
            borderColor = "#444";
        } else {
            cardBg = m_task->done ? "#f0f0f5" : "#ffffff";
            textColor = m_task->done ? "#aaa" : "#2d2d2d";
            borderColor = "#ddd";
        }

        setStyleSheet(QString(R"(
            QFrame#taskCard { background: %1; border-radius: 12px; border: 1px solid %3; }
            QCheckBox, QLabel { color: %2; background: transparent; border: none; }
            QPushButton { border-radius: 6px; color: white; font-weight: bold; font-size: 11px; }
            QPushButton#editBtn { background: #3498db; }
            QPushButton#editBtn:hover { background: #5dade2; }
            QPushButton#deleteBtn { background: #e74c3c; }
            QPushButton#deleteBtn:hover { background: #ff5e57; }
            QPushButton:pressed { margin-top: 2px; }
        )").arg(cardBg, textColor, borderColor));
    }

signals:
    void dataChanged();
    void deleteRequested();

private slots:
    void onEditClicked() {
        bool ok;
        QString newTitle = QInputDialog::getText(this, "Edit Task", "Title:", QLineEdit::Normal, m_task->title, &ok);
        if (!ok || newTitle.isEmpty()) return;

        QString newDesc = QInputDialog::getText(this, "Edit Task", "Description:", QLineEdit::Normal, m_task->desc, &ok);
        if (!ok) return;

        QString newDate = QInputDialog::getText(this, "Edit Task", "Date:", QLineEdit::Normal, m_task->date, &ok);
        if (!ok) return;

        m_task->title = newTitle;
        m_task->desc = newDesc;
        m_task->date = newDate;

        check->setText(m_task->title);
        descLabel->setText(m_task->desc);
        dateLabel->setText(m_task->date);

        emit dataChanged();
    }

private:
    Task *m_task;
    bool m_isDark;
    QCheckBox *check;
    QLabel *descLabel, *dateLabel;
};

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow() {
        loadData();
        setupUI();
        applyTheme();
        refresh();
    }

private:
    QVBoxLayout *categoryListLayout, *taskLayout;
    QWidget *container, *central;
    QLineEdit *inputTitle, *inputDesc;
    QDateEdit *dateEdit;
    QPushButton *themeBtn;
    
    bool isDarkMode = true;
    QString currentCategory = "General";
    QStringList categories;
    QList<Task*> tasks;

    void setupUI() {
        central = new QWidget();
        auto *mainLayout = new QHBoxLayout(central);
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(0);

        auto *sidebar = new QVBoxLayout();
        sidebar->setContentsMargins(10, 20, 10, 20);
        
        QLabel *title = new QLabel("MyPlanner");
        title->setStyleSheet("font-size: 22px; font-weight: bold; margin-bottom: 10px; color: #6c5ce7; background: transparent;");
        sidebar->addWidget(title);

        categoryListLayout = new QVBoxLayout();
        sidebar->addLayout(categoryListLayout);

        auto *addCatBtn = new QPushButton("+ Add Category");
        addCatBtn->setFixedHeight(40);
        addCatBtn->setCursor(Qt::PointingHandCursor);
        sidebar->addWidget(addCatBtn);
        sidebar->addStretch();

        auto *sidebarWidget = new QWidget();
        sidebarWidget->setObjectName("sidebar");
        sidebarWidget->setLayout(sidebar);
        sidebarWidget->setFixedWidth(220);

        auto *content = new QVBoxLayout();
        content->setContentsMargins(25, 15, 25, 25);

        auto *header = new QHBoxLayout();
        themeBtn = new QPushButton(isDarkMode ? "🌙 Dark Mode" : "☀️ Light Mode");
        themeBtn->setObjectName("themeBtn");
        themeBtn->setFixedSize(130, 35);
        themeBtn->setCursor(Qt::PointingHandCursor);
        header->addStretch();
        header->addWidget(themeBtn);

        auto *scroll = new QScrollArea();
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        container = new QWidget();
        taskLayout = new QVBoxLayout(container);
        taskLayout->setAlignment(Qt::AlignTop);
        taskLayout->setSpacing(12);
        scroll->setWidget(container);

        auto *inputCard = new QFrame();
        inputCard->setObjectName("inputCard");
        auto *inLay = new QVBoxLayout(inputCard);
        
        inputTitle = new QLineEdit(); inputTitle->setPlaceholderText("Task name...");
        inputDesc = new QLineEdit(); inputDesc->setPlaceholderText("Description...");
        dateEdit = new QDateEdit(QDate::currentDate()); dateEdit->setCalendarPopup(true);
        
        auto *addBtn = new QPushButton("Create Task");
        addBtn->setObjectName("addBtn"); 
        addBtn->setFixedHeight(45);
        addBtn->setCursor(Qt::PointingHandCursor);

        inLay->addWidget(inputTitle);
        inLay->addWidget(inputDesc);
        auto *row = new QHBoxLayout();
        row->addWidget(dateEdit);
        row->addWidget(addBtn);
        inLay->addLayout(row);

        content->addLayout(header);
        content->addWidget(scroll);
        content->addWidget(inputCard);

        mainLayout->addWidget(sidebarWidget);
        mainLayout->addLayout(content);
        setCentralWidget(central);
        resize(1100, 800);

        connect(addBtn, &QPushButton::clicked, this, &MainWindow::addTask);
        connect(addCatBtn, &QPushButton::clicked, this, &MainWindow::addCategoryDialog);
        connect(themeBtn, &QPushButton::clicked, this, &MainWindow::toggleTheme);
        
        updateCategoryButtons();
    }

    void toggleTheme() {
        isDarkMode = !isDarkMode;
        themeBtn->setText(isDarkMode ? "🌙 Dark Mode" : "☀️ Light Mode");
        applyTheme();
        refresh();
        saveData();
    }

    void addCategoryDialog() {
        bool ok;
        QString name = QInputDialog::getText(this, "New Category", "Name:", QLineEdit::Normal, "", &ok);
        if (ok && !name.isEmpty() && !categories.contains(name)) {
            categories << name;
            updateCategoryButtons();
            saveData();
        }
    }

    void updateCategoryButtons() {
        QLayoutItem *item;
        while ((item = categoryListLayout->takeAt(0))) { 
            if (item->widget()) item->widget()->deleteLater(); 
            delete item; 
        }

        for (const QString &cat : categories) {
            auto *btn = new QPushButton(cat);
            btn->setObjectName("catBtn");
            btn->setCheckable(true);
            btn->setChecked(cat == currentCategory);
            btn->setCursor(Qt::PointingHandCursor);
            btn->setContextMenuPolicy(Qt::CustomContextMenu);

            connect(btn, &QPushButton::clicked, this, [=]() { 
                currentCategory = cat; 
                updateCategoryButtons();
                refresh(); 
            });

            // Контекстное меню по ПКМ
            connect(btn, &QWidget::customContextMenuRequested, this, [=](const QPoint &pos) {
                if (cat == "General") return; // Запрещаем менять General

                QMenu menu(this);
                QAction *renameAct = menu.addAction("Rename");
                QAction *deleteAct = menu.addAction("Delete");

                QAction *selected = menu.exec(btn->mapToGlobal(pos));
                if (selected == renameAct) {
                    bool ok;
                    QString newName = QInputDialog::getText(this, "Rename Category", "New name:", QLineEdit::Normal, cat, &ok);
                    if (ok && !newName.isEmpty() && !categories.contains(newName)) {
                        // Обновляем имя в списке категорий
                        int idx = categories.indexOf(cat);
                        categories[idx] = newName;
                        // Обновляем категорию во всех задачах
                        for (Task *t : tasks) {
                            if (t->category == cat) t->category = newName;
                        }
                        if (currentCategory == cat) currentCategory = newName;
                        updateCategoryButtons();
                        refresh();
                        saveData();
                    }
                } else if (selected == deleteAct) {
                    categories.removeAll(cat);
                    if (currentCategory == cat) currentCategory = "General";
                    // Удаляем задачи этой категории
                    tasks.erase(std::remove_if(tasks.begin(), tasks.end(), [&](Task* t){
                        if (t->category == cat) { delete t; return true; }
                        return false;
                    }), tasks.end());
                    updateCategoryButtons();
                    refresh();
                    saveData();
                }
            });

            categoryListLayout->addWidget(btn);
        }
    }

    void addTask() {
        if (inputTitle->text().isEmpty()) return;
        tasks.append(new Task{inputTitle->text(), inputDesc->text(), dateEdit->date().toString("dd MMM yyyy"), currentCategory, false});
        inputTitle->clear(); inputDesc->clear();
        refresh();
        saveData();
    }

    void refresh() {
        QLayoutItem *item;
        while ((item = taskLayout->takeAt(0))) { if (item->widget()) item->widget()->deleteLater(); delete item; }
        for (Task *t : tasks) {
            if (t->category == currentCategory) {
                auto *w = new TaskWidget(t, isDarkMode);
                connect(w, &TaskWidget::dataChanged, this, &MainWindow::saveData);
                connect(w, &TaskWidget::deleteRequested, this, [=]() { 
                    tasks.removeOne(t); 
                    delete t;
                    refresh(); 
                    saveData(); 
                });
                taskLayout->addWidget(w);
            }
        }
        taskLayout->addStretch();
        container->adjustSize();
    }

    void saveData() {
        QSettings settings("MyCompany", "SimpleTodo");
        QJsonArray jTasks;
        for (Task *t : tasks) {
            QJsonObject obj;
            obj["t"] = t->title; obj["d"] = t->desc; obj["dt"] = t->date;
            obj["c"] = t->category; obj["done"] = t->done;
            jTasks.append(obj);
        }
        settings.setValue("tasks", QJsonDocument(jTasks).toJson());
        settings.setValue("cats", categories);
        settings.setValue("dark", isDarkMode);
        settings.setValue("lastCat", currentCategory);
    }

    void loadData() {
        QSettings settings("MyCompany", "SimpleTodo");
        isDarkMode = settings.value("dark", true).toBool();
        categories = settings.value("cats", QStringList() << "General").toStringList();
        currentCategory = settings.value("lastCat", "General").toString();
        
        QByteArray data = settings.value("tasks").toByteArray();
        if (!data.isEmpty()) {
            QJsonArray jTasks = QJsonDocument::fromJson(data).array();
            for (auto v : jTasks) {
                QJsonObject o = v.toObject();
                tasks.append(new Task{o["t"].toString(), o["d"].toString(), o["dt"].toString(), o["c"].toString(), o["done"].toBool()});
            }
        }
    }

    void applyTheme() {
        if (isDarkMode) {
            central->setStyleSheet(R"(
                QWidget { background: #1e1e1e; color: white; font-family: 'Segoe UI'; font-size: 15px; }
                QWidget#sidebar { background: #151515; border-right: 1px solid #252525; }
                QLineEdit, QDateEdit { background: #2b2b2b; border: 1px solid #444; border-radius: 8px; padding: 8px; color: white; }
                QPushButton#addBtn { background: #6c5ce7; color: white; border: none; font-weight: bold; border-radius: 8px; }
                QPushButton#addBtn:hover { background: #8271ff; }
                QPushButton#catBtn { text-align: left; padding: 10px; border: none; background: transparent; color: #aaa; border-radius: 8px; }
                QPushButton#catBtn:hover { background: #252525; color: white; }
                QPushButton#catBtn:checked { background: #2d2d2d; color: #6c5ce7; font-weight: bold; }
                QFrame#inputCard { background: #252525; border-radius: 15px; }
                QPushButton#themeBtn { background: #333; border: 1px solid #444; border-radius: 10px; }
                QMenu { background-color: #2b2b2b; color: white; border: 1px solid #444; }
                QMenu::item:selected { background-color: #6c5ce7; }
            )");
        } else {
            central->setStyleSheet(R"(
                QWidget { background: #f9f9fb; color: #2d3436; font-family: 'Segoe UI'; font-size: 15px; }
                QWidget#sidebar { background: #f0f0f5; border-right: 1px solid #e0e0e0; }
                QLineEdit, QDateEdit { background: #fff; border: 1px solid #ddd; border-radius: 8px; padding: 8px; color: #2d3436; }
                QPushButton#addBtn { background: #a29bfe; color: white; border: none; font-weight: bold; border-radius: 8px; }
                QPushButton#addBtn:hover { background: #b2adff; }
                QPushButton#catBtn { text-align: left; padding: 10px; border: none; background: transparent; color: #636e72; border-radius: 8px; }
                QPushButton#catBtn:hover { background: #e0e0e8; color: #2d3436; }
                QPushButton#catBtn:checked { background: #dcdde1; color: #a29bfe; font-weight: bold; }
                QFrame#inputCard { background: #fff; border: 1px solid #ddd; border-radius: 15px; }
                QPushButton#themeBtn { background: #fff; border: 1px solid #ddd; border-radius: 10px; }
                QMenu { background-color: white; color: black; border: 1px solid #ddd; }
                QMenu::item:selected { background-color: #a29bfe; color: white; }
            )");
        }
    }
};

#include "main.moc"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    MainWindow w;
    w.show();
    return app.exec();
}