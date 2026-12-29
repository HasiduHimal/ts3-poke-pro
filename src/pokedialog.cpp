#include "pokedialog.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QGroupBox>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QProgressBar>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QSettings>
#include <QMessageBox>
#include "teamspeak/public_errors.h"
#include "teamspeak/public_rare_definitions.h"

PokeDialog::PokeDialog(
    const TS3Functions* funcs,
    uint64 serverConnectionHandlerID,
    anyID targetClientID,
    uint64 targetChannelID,
    const QString& targetName,
    SendMode initialMode,
    QWidget* parent
)
    : QDialog(parent)
    , m_funcs(funcs)
    , m_scHandlerID(serverConnectionHandlerID)
    , m_targetClientID(targetClientID)
    , m_targetChannelID(targetChannelID)
    , m_targetName(targetName)
    , m_timer(new QTimer(this))
    , m_currentRound(0)
    , m_totalRounds(0)
    , m_activeMode(initialMode)
{
    setWindowTitle(QString("Poke Pro - %1").arg(m_targetName.isEmpty() ? "TS3" : m_targetName));
    setMinimumWidth(460);

    auto* mainLayout = new QVBoxLayout(this);

    // --- Main Send Group ---
    auto* sendGroup = new QGroupBox("Send Poke / Message", this);
    auto* form = new QFormLayout(sendGroup);

    m_modeCombo = new QComboBox(this);
    m_modeCombo->addItem("Poke User", ModePokeUser);
    m_modeCombo->addItem("User Private Chat", ModeUserChat);
    m_modeCombo->addItem("Channel Chat", ModeChannelChat);
    m_modeCombo->addItem("Server Chat", ModeServerChat);
    m_modeCombo->addItem("Mass Poke (Channel)", ModeMassPokeChannel);
    m_modeCombo->addItem("Mass Msg (Channel)", ModeMassMsgChannel);
    m_modeCombo->addItem("Mass Poke (All Visible)", ModeMassPokeAll);
    m_modeCombo->addItem("Mass Msg (All Visible)", ModeMassMsgAll);
    m_modeCombo->setCurrentIndex(static_cast<int>(initialMode));
    form->addRow("Mode:", m_modeCombo);

    // Templates row
    auto* templateRow = new QHBoxLayout();
    m_templateCombo = new QComboBox(this);
    m_templateCombo->addItem("-- Select template --");
    auto* saveTplBtn = new QPushButton("Save", this);
    auto* delTplBtn = new QPushButton("Delete", this);
    saveTplBtn->setFixedWidth(60);
    delTplBtn->setFixedWidth(60);
    templateRow->addWidget(m_templateCombo, 1);
    templateRow->addWidget(saveTplBtn);
    templateRow->addWidget(delTplBtn);
    form->addRow("Templates:", templateRow);

    // History row
    m_historyCombo = new QComboBox(this);
    m_historyCombo->addItem("-- Recent messages --");
    form->addRow("History:", m_historyCombo);

    // Message input
    m_messageEdit = new QLineEdit(this);
    m_messageEdit->setPlaceholderText("Message (use {name} for target nickname)");
    form->addRow("Message:", m_messageEdit);

    // Count & Delay
    m_countSpin = new QSpinBox(this);
    m_countSpin->setRange(1, 999999);
    m_countSpin->setValue(1);
    form->addRow("Count (Limit):", m_countSpin);

    m_delaySpin = new QSpinBox(this);
    m_delaySpin->setRange(0, 60000);
    m_delaySpin->setValue(0);
    m_delaySpin->setSuffix(" ms");
    form->addRow("Delay:", m_delaySpin);

    mainLayout->addWidget(sendGroup);

    // --- Progress ---
    m_progressBar = new QProgressBar(this);
    m_progressBar->setValue(0);
    m_statusLabel = new QLabel("Ready", this);
    mainLayout->addWidget(m_progressBar);
    mainLayout->addWidget(m_statusLabel);

    // --- Buttons ---
    auto* btnRow = new QHBoxLayout();
    m_sendBtn = new QPushButton("Send", this);
    m_stopBtn = new QPushButton("Stop", this);
    auto* closeBtn = new QPushButton("Close", this);
    m_stopBtn->setEnabled(false);
    btnRow->addStretch();
    btnRow->addWidget(m_sendBtn);
    btnRow->addWidget(m_stopBtn);
    btnRow->addWidget(closeBtn);
    mainLayout->addLayout(btnRow);

    // --- Automation Group ---
    auto* autoGroup = new QGroupBox("Auto Tools (Saved Globally)", this);
    auto* autoForm = new QFormLayout(autoGroup);

    m_autoPokeCheck = new QCheckBox("Auto-Poke users joining my channel", this);
    m_autoPokeMsgEdit = new QLineEdit(this);
    m_autoPokeMsgEdit->setPlaceholderText("Welcome {name}!");
    m_autoReplyCheck = new QCheckBox("Auto-Reply to incoming pokes/messages", this);
    m_autoReplyMsgEdit = new QLineEdit(this);
    m_autoReplyMsgEdit->setPlaceholderText("I'm busy right now, {name}.");
    auto* saveAutoBtn = new QPushButton("Save Auto Settings", this);

    autoForm->addRow(m_autoPokeCheck);
    autoForm->addRow("Join Poke Msg:", m_autoPokeMsgEdit);
    autoForm->addRow(m_autoReplyCheck);
    autoForm->addRow("Auto-Reply Msg:", m_autoReplyMsgEdit);
    autoForm->addRow(saveAutoBtn);
    mainLayout->addWidget(autoGroup);

    // Connections
    connect(m_sendBtn, &QPushButton::clicked, this, &PokeDialog::onStartClicked);
    connect(m_stopBtn, &QPushButton::clicked, this, &PokeDialog::onStopClicked);
    connect(closeBtn, &QPushButton::clicked, this, &PokeDialog::close);
    connect(m_timer, &QTimer::timeout, this, &PokeDialog::onTick);
    connect(saveTplBtn, &QPushButton::clicked, this, &PokeDialog::onSaveTemplate);
    connect(delTplBtn, &QPushButton::clicked, this, &PokeDialog::onDeleteTemplate);
    connect(m_templateCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PokeDialog::onTemplateSelected);
    connect(m_historyCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &PokeDialog::onHistorySelected);
    connect(saveAutoBtn, &QPushButton::clicked, this, &PokeDialog::onSaveAutomation);

    loadSettings();
}

PokeDialog::~PokeDialog() {
    m_timer->stop();
}

void PokeDialog::loadSettings() {
    QSettings settings("PokeProPlugin", "TS3PokePro");
    m_templates = settings.value("templates").toStringList();
    for (const QString& t : m_templates) {
        m_templateCombo->addItem(t);
    }

    m_history = settings.value("history").toStringList();
    for (const QString& h : m_history) {
        m_historyCombo->addItem(h);
    }

    m_autoPokeCheck->setChecked(settings.value("autoPokeEnabled", false).toBool());
    m_autoPokeMsgEdit->setText(settings.value("autoPokeMsg", "Welcome {name}!").toString());
    m_autoReplyCheck->setChecked(settings.value("autoReplyEnabled", false).toBool());
    m_autoReplyMsgEdit->setText(settings.value("autoReplyMsg", "Auto-reply: I'm currently busy.").toString());

    m_countSpin->setValue(settings.value("lastCount", 1).toInt());
    m_delaySpin->setValue(settings.value("lastDelay", 0).toInt());
}

void PokeDialog::saveHistory(const QString& msg) {
    if (msg.isEmpty()) return;
    m_history.removeAll(msg);
    m_history.prepend(msg);
    while (m_history.size() > 10) {
        m_history.removeLast();
    }
    QSettings settings("PokeProPlugin", "TS3PokePro");
    settings.setValue("history", m_history);

    m_historyCombo->blockSignals(true);
    m_historyCombo->clear();
    m_historyCombo->addItem("-- Recent messages --");
    for (const QString& h : m_history) {
        m_historyCombo->addItem(h);
    }
    m_historyCombo->blockSignals(false);
}

void PokeDialog::onSaveTemplate() {
    const QString msg = m_messageEdit->text().trimmed();
    if (msg.isEmpty()) return;
    if (!m_templates.contains(msg)) {
        m_templates.append(msg);
        m_templateCombo->addItem(msg);
        QSettings settings("PokeProPlugin", "TS3PokePro");
        settings.setValue("templates", m_templates);
    }
}

void PokeDialog::onDeleteTemplate() {
    int idx = m_templateCombo->currentIndex();
    if (idx <= 0) return;
    m_templates.removeAt(idx - 1);
    m_templateCombo->removeItem(idx);
    QSettings settings("PokeProPlugin", "TS3PokePro");
    settings.setValue("templates", m_templates);
}

void PokeDialog::onTemplateSelected(int index) {
    if (index > 0) {
        m_messageEdit->setText(m_templateCombo->itemText(index));
    }
}

void PokeDialog::onHistorySelected(int index) {
    if (index > 0) {
        m_messageEdit->setText(m_historyCombo->itemText(index));
    }
}

void PokeDialog::onSaveAutomation() {
    QSettings settings("PokeProPlugin", "TS3PokePro");
    settings.setValue("autoPokeEnabled", m_autoPokeCheck->isChecked());
    settings.setValue("autoPokeMsg", m_autoPokeMsgEdit->text());
    settings.setValue("autoReplyEnabled", m_autoReplyCheck->isChecked());
    settings.setValue("autoReplyMsg", m_autoReplyMsgEdit->text());
    m_statusLabel->setText("Auto settings saved.");
}

QString PokeDialog::getClientNickname(anyID clientID) {
    char* name = nullptr;
    if (m_funcs->getClientVariableAsString(m_scHandlerID, clientID, CLIENT_NICKNAME, &name) == ERROR_ok && name) {
        QString result = QString::fromUtf8(name);
        m_funcs->freeMemory(name);
        return result;
    }
    return m_targetName;
}

QString PokeDialog::formatMessage(const QString& rawMsg, anyID clientID) {
    QString out = rawMsg;
    if (out.contains("{name}")) {
        out.replace("{name}", getClientNickname(clientID));
    }
    return out;
}

QList<anyID> PokeDialog::collectChannelClients(uint64 channelID) {
    QList<anyID> list;
    anyID* clients = nullptr;
    if (m_funcs->getChannelClientList(m_scHandlerID, channelID, &clients) == ERROR_ok && clients) {
        for (int i = 0; clients[i] != 0; ++i) {
            int type = 0;
            if (m_funcs->getClientVariableAsInt(m_scHandlerID, clients[i], CLIENT_TYPE, &type) == ERROR_ok && type == 1) {
                continue; // skip query clients
            }
            list.append(clients[i]);
        }
        m_funcs->freeMemory(clients);
    }
    return list;
}

QList<anyID> PokeDialog::collectAllVisibleClients() {
    QList<anyID> list;
    anyID* clients = nullptr;
    if (m_funcs->getClientList(m_scHandlerID, &clients) == ERROR_ok && clients) {
        for (int i = 0; clients[i] != 0; ++i) {
            int type = 0;
            if (m_funcs->getClientVariableAsInt(m_scHandlerID, clients[i], CLIENT_TYPE, &type) == ERROR_ok && type == 1) {
                continue; // skip query clients
            }
            list.append(clients[i]);
        }
        m_funcs->freeMemory(clients);
    }
    return list;
}

void PokeDialog::onStartClicked() {
    m_activeMode = static_cast<SendMode>(m_modeCombo->currentData().toInt());
    m_activeMessage = m_messageEdit->text();
    m_totalRounds = m_countSpin->value();
    m_currentRound = 0;

    QSettings settings("PokeProPlugin", "TS3PokePro");
    settings.setValue("lastCount", m_totalRounds);
    settings.setValue("lastDelay", m_delaySpin->value());

    saveHistory(m_activeMessage);

    m_progressBar->setRange(0, m_totalRounds);
    m_progressBar->setValue(0);
    m_sendBtn->setEnabled(false);
    m_stopBtn->setEnabled(true);
    m_statusLabel->setText("Sending...");

    int delayMs = m_delaySpin->value();
    m_timer->start(delayMs);
}

void PokeDialog::onStopClicked() {
    m_timer->stop();
    m_sendBtn->setEnabled(true);
    m_stopBtn->setEnabled(false);
    m_statusLabel->setText(QString("Stopped at %1 / %2").arg(m_currentRound).arg(m_totalRounds));
}

void PokeDialog::onTick() {
    if (m_currentRound >= m_totalRounds) {
        m_timer->stop();
        m_sendBtn->setEnabled(true);
        m_stopBtn->setEnabled(false);
        m_statusLabel->setText(QString("Done! Sent %1 / %2").arg(m_currentRound).arg(m_totalRounds));
        return;
    }

    switch (m_activeMode) {
        case ModePokeUser: {
            QString msg = formatMessage(m_activeMessage, m_targetClientID);
            m_funcs->requestClientPoke(m_scHandlerID, m_targetClientID, msg.toUtf8().constData(), nullptr);
            break;
        }
        case ModeUserChat: {
            QString msg = formatMessage(m_activeMessage, m_targetClientID);
            m_funcs->requestSendPrivateTextMsg(m_scHandlerID, msg.toUtf8().constData(), m_targetClientID, nullptr);
            break;
        }
        case ModeChannelChat: {
            uint64 chID = m_targetChannelID;
            if (chID == 0) {
                anyID myID = 0;
                if (m_funcs->getClientID(m_scHandlerID, &myID) == ERROR_ok) {
                    m_funcs->getChannelOfClient(m_scHandlerID, myID, &chID);
                }
            }
            m_funcs->requestSendChannelTextMsg(m_scHandlerID, m_activeMessage.toUtf8().constData(), chID, nullptr);
            break;
        }
        case ModeServerChat: {
            m_funcs->requestSendServerTextMsg(m_scHandlerID, m_activeMessage.toUtf8().constData(), nullptr);
            break;
        }
        case ModeMassPokeChannel: {
            uint64 chID = m_targetChannelID;
            if (chID == 0) {
                anyID myID = 0;
                if (m_funcs->getClientID(m_scHandlerID, &myID) == ERROR_ok) {
                    m_funcs->getChannelOfClient(m_scHandlerID, myID, &chID);
                }
            }
            for (anyID cid : collectChannelClients(chID)) {
                QString msg = formatMessage(m_activeMessage, cid);
                m_funcs->requestClientPoke(m_scHandlerID, cid, msg.toUtf8().constData(), nullptr);
            }
            break;
        }
        case ModeMassMsgChannel: {
            uint64 chID = m_targetChannelID;
            if (chID == 0) {
                anyID myID = 0;
                if (m_funcs->getClientID(m_scHandlerID, &myID) == ERROR_ok) {
                    m_funcs->getChannelOfClient(m_scHandlerID, myID, &chID);
                }
            }
            for (anyID cid : collectChannelClients(chID)) {
                QString msg = formatMessage(m_activeMessage, cid);
                m_funcs->requestSendPrivateTextMsg(m_scHandlerID, msg.toUtf8().constData(), cid, nullptr);
            }
            break;
        }
        case ModeMassPokeAll: {
            for (anyID cid : collectAllVisibleClients()) {
                QString msg = formatMessage(m_activeMessage, cid);
                m_funcs->requestClientPoke(m_scHandlerID, cid, msg.toUtf8().constData(), nullptr);
            }
            break;
        }
        case ModeMassMsgAll: {
            for (anyID cid : collectAllVisibleClients()) {
                QString msg = formatMessage(m_activeMessage, cid);
                m_funcs->requestSendPrivateTextMsg(m_scHandlerID, msg.toUtf8().constData(), cid, nullptr);
            }
            break;
        }
    }

    m_currentRound++;
    m_progressBar->setValue(m_currentRound);
    m_statusLabel->setText(QString("Progress: %1 / %2").arg(m_currentRound).arg(m_totalRounds));
}
