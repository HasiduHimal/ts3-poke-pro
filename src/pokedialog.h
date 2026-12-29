#ifndef POKEDIALOG_H
#define POKEDIALOG_H

#include <QDialog>
#include <QTimer>
#include <QStringList>
#include "teamspeak/public_definitions.h"
#include "ts3_functions.h"

class QComboBox;
class QLineEdit;
class QSpinBox;
class QProgressBar;
class QLabel;
class QPushButton;
class QCheckBox;

class PokeDialog : public QDialog {
    Q_OBJECT

public:
    enum SendMode {
        ModePokeUser = 0,
        ModeUserChat = 1,
        ModeChannelChat = 2,
        ModeServerChat = 3,
        ModeMassPokeChannel = 4,
        ModeMassMsgChannel = 5,
        ModeMassPokeAll = 6,
        ModeMassMsgAll = 7
    };

    explicit PokeDialog(
        const TS3Functions* funcs,
        uint64 serverConnectionHandlerID,
        anyID targetClientID,
        uint64 targetChannelID,
        const QString& targetName,
        SendMode initialMode = ModePokeUser,
        QWidget* parent = nullptr
    );
    ~PokeDialog() override;

private slots:
    void onStartClicked();
    void onStopClicked();
    void onTick();
    void onSaveTemplate();
    void onDeleteTemplate();
    void onTemplateSelected(int index);
    void onHistorySelected(int index);
    void onSaveAutomation();

private:
    void loadSettings();
    void saveHistory(const QString& msg);
    QList<anyID> collectChannelClients(uint64 channelID);
    QList<anyID> collectAllVisibleClients();
    QString getClientNickname(anyID clientID);
    QString formatMessage(const QString& rawMsg, anyID clientID);

    const TS3Functions* m_funcs;
    uint64 m_scHandlerID;
    anyID m_targetClientID;
    uint64 m_targetChannelID;
    QString m_targetName;

    QComboBox* m_modeCombo;
    QComboBox* m_templateCombo;
    QComboBox* m_historyCombo;
    QLineEdit* m_messageEdit;
    QSpinBox* m_countSpin;
    QSpinBox* m_delaySpin;
    QProgressBar* m_progressBar;
    QLabel* m_statusLabel;
    QPushButton* m_sendBtn;
    QPushButton* m_stopBtn;

    // Automation settings
    QCheckBox* m_autoPokeCheck;
    QLineEdit* m_autoPokeMsgEdit;
    QCheckBox* m_autoReplyCheck;
    QLineEdit* m_autoReplyMsgEdit;

    QTimer* m_timer;
    int m_currentRound;
    int m_totalRounds;
    SendMode m_activeMode;
    QString m_activeMessage;
    QStringList m_templates;
    QStringList m_history;
};

#endif
