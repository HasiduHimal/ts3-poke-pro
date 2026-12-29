#ifdef _WIN32
#pragma warning (disable : 4100)
#include <Windows.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#include <QSettings>
#include <QString>

#include "teamspeak/public_errors.h"
#include "teamspeak/public_errors_rare.h"
#include "teamspeak/public_definitions.h"
#include "teamspeak/public_rare_definitions.h"
#include "teamspeak/clientlib_publicdefinitions.h"
#include "ts3_functions.h"
#include "plugin.h"
#include "pokedialog.h"

static struct TS3Functions ts3Functions;
static char* pluginID = nullptr;

#define PLUGIN_API_VERSION 26

#ifdef _WIN32
#define _strcpy(dest, destSize, src) strcpy_s(dest, destSize, src)
#else
#define _strcpy(dest, destSize, src) { strncpy(dest, src, destSize-1); (dest)[destSize-1] = '\0'; }
#endif

enum {
    MENU_ID_CLIENT_POKE = 1,
    MENU_ID_CHANNEL_MASS,
    MENU_ID_CHANNEL_KICK,
    MENU_ID_GLOBAL_OPEN
};

const char* ts3plugin_name() {
    return "Poke Pro";
}

const char* ts3plugin_version() {
    return "1.0";
}

int ts3plugin_apiVersion() {
    return PLUGIN_API_VERSION;
}

const char* ts3plugin_author() {
    return "Custom";
}

const char* ts3plugin_description() {
    return "Custom Poke, Mass Poke, User/Channel/Server Chat, Templates, History, Auto-Poke, Auto-Reply and Hotkeys.";
}

void ts3plugin_setFunctionPointers(const struct TS3Functions funcs) {
    ts3Functions = funcs;
}

int ts3plugin_init() {
    return 0;
}

void ts3plugin_shutdown() {
    if (pluginID) {
        free(pluginID);
        pluginID = nullptr;
    }
}

int ts3plugin_offersConfigure() {
    return PLUGIN_OFFERS_NO_CONFIGURE;
}

void ts3plugin_configure(void* handle, void* qParentWidget) {
}

void ts3plugin_registerPluginID(const char* id) {
    const size_t sz = strlen(id) + 1;
    pluginID = (char*)malloc(sz * sizeof(char));
    _strcpy(pluginID, sz, id);
}

const char* ts3plugin_commandKeyword() {
    return "";
}

void ts3plugin_freeMemory(void* data) {
    free(data);
}

int ts3plugin_requestAutoload() {
    return 1;
}

static struct PluginMenuItem* createMenuItem(enum PluginMenuType type, int id, const char* text, const char* icon) {
    struct PluginMenuItem* menuItem = (struct PluginMenuItem*)malloc(sizeof(struct PluginMenuItem));
    menuItem->type = type;
    menuItem->id = id;
    _strcpy(menuItem->text, PLUGIN_MENU_BUFSZ, text);
    _strcpy(menuItem->icon, PLUGIN_MENU_BUFSZ, icon);
    return menuItem;
}

#define BEGIN_CREATE_MENUS(x) const size_t sz = x + 1; size_t n = 0; *menuItems = (struct PluginMenuItem**)malloc(sizeof(struct PluginMenuItem*) * sz);
#define CREATE_MENU_ITEM(a, b, c, d) (*menuItems)[n++] = createMenuItem(a, b, c, d);
#define END_CREATE_MENUS (*menuItems)[n++] = NULL; assert(n == sz);

void ts3plugin_initMenus(struct PluginMenuItem*** menuItems, char** menuIcon) {
    BEGIN_CREATE_MENUS(4);
    CREATE_MENU_ITEM(PLUGIN_MENU_TYPE_CLIENT,  MENU_ID_CLIENT_POKE,  "Send Poke / Message", "");
    CREATE_MENU_ITEM(PLUGIN_MENU_TYPE_CHANNEL, MENU_ID_CHANNEL_MASS, "Mass Poke / Message", "");
    CREATE_MENU_ITEM(PLUGIN_MENU_TYPE_CHANNEL, MENU_ID_CHANNEL_KICK, "Mass Kick Channel",   "");
    CREATE_MENU_ITEM(PLUGIN_MENU_TYPE_GLOBAL,  MENU_ID_GLOBAL_OPEN,  "Open Poke Pro",       "");
    END_CREATE_MENUS;

    *menuIcon = nullptr;
}

static struct PluginHotkey* createHotkey(const char* keyword, const char* description) {
    struct PluginHotkey* hotkey = (struct PluginHotkey*)malloc(sizeof(struct PluginHotkey));
    _strcpy(hotkey->keyword, PLUGIN_HOTKEY_BUFSZ, keyword);
    _strcpy(hotkey->description, PLUGIN_HOTKEY_BUFSZ, description);
    return hotkey;
}

#define BEGIN_CREATE_HOTKEYS(x) const size_t sz = x + 1; size_t n = 0; *hotkeys = (struct PluginHotkey**)malloc(sizeof(struct PluginHotkey*) * sz);
#define CREATE_HOTKEY(a, b) (*hotkeys)[n++] = createHotkey(a, b);
#define END_CREATE_HOTKEYS (*hotkeys)[n++] = NULL; assert(n == sz);

void ts3plugin_initHotkeys(struct PluginHotkey*** hotkeys) {
    BEGIN_CREATE_HOTKEYS(1);
    CREATE_HOTKEY("open_poke_pro", "Open Poke Pro dialog");
    END_CREATE_HOTKEYS;
}

static void openPokeDialog(uint64 scHandlerID, anyID clientID, uint64 channelID, PokeDialog::SendMode mode) {
    QString targetName;
    if (clientID != 0) {
        char* name = nullptr;
        if (ts3Functions.getClientVariableAsString(scHandlerID, clientID, CLIENT_NICKNAME, &name) == ERROR_ok && name) {
            targetName = QString::fromUtf8(name);
            ts3Functions.freeMemory(name);
        }
    }
    PokeDialog dlg(&ts3Functions, scHandlerID, clientID, channelID, targetName, mode);
    dlg.exec();
}

void ts3plugin_onMenuItemEvent(uint64 serverConnectionHandlerID, enum PluginMenuType type, int menuItemID, uint64 selectedItemID) {
    switch (type) {
        case PLUGIN_MENU_TYPE_CLIENT:
            if (menuItemID == MENU_ID_CLIENT_POKE) {
                anyID cid = static_cast<anyID>(selectedItemID);
                uint64 chID = 0;
                ts3Functions.getChannelOfClient(serverConnectionHandlerID, cid, &chID);
                openPokeDialog(serverConnectionHandlerID, cid, chID, PokeDialog::ModePokeUser);
            }
            break;

        case PLUGIN_MENU_TYPE_CHANNEL:
            if (menuItemID == MENU_ID_CHANNEL_MASS) {
                openPokeDialog(serverConnectionHandlerID, 0, selectedItemID, PokeDialog::ModeMassPokeChannel);
            } else if (menuItemID == MENU_ID_CHANNEL_KICK) {
                anyID myID = 0;
                ts3Functions.getClientID(serverConnectionHandlerID, &myID);
                anyID* clients = nullptr;
                if (ts3Functions.getChannelClientList(serverConnectionHandlerID, selectedItemID, &clients) == ERROR_ok && clients) {
                    for (int i = 0; clients[i] != 0; ++i) {
                        if (clients[i] == myID) continue;
                        int ctype = 0;
                        if (ts3Functions.getClientVariableAsInt(serverConnectionHandlerID, clients[i], CLIENT_TYPE, &ctype) == ERROR_ok && ctype == 1) {
                            continue;
                        }
                        ts3Functions.requestClientKickFromChannel(serverConnectionHandlerID, clients[i], "Mass kick by admin", nullptr);
                    }
                    ts3Functions.freeMemory(clients);
                }
            }
            break;

        case PLUGIN_MENU_TYPE_GLOBAL:
            if (menuItemID == MENU_ID_GLOBAL_OPEN) {
                openPokeDialog(serverConnectionHandlerID, 0, 0, PokeDialog::ModeServerChat);
            }
            break;

        default:
            break;
    }
}

void ts3plugin_onHotkeyEvent(const char* keyword) {
    if (strcmp(keyword, "open_poke_pro") == 0) {
        uint64 scHandlerID = ts3Functions.getCurrentServerConnectionHandlerID();
        openPokeDialog(scHandlerID, 0, 0, PokeDialog::ModeServerChat);
    }
}

void ts3plugin_onClientMoveEvent(uint64 serverConnectionHandlerID, anyID clientID, uint64 oldChannelID, uint64 newChannelID, int visibility, const char* moveMessage) {
    QSettings settings("PokeProPlugin", "TS3PokePro");
    if (!settings.value("autoPokeEnabled", false).toBool()) return;

    anyID myID = 0;
    if (ts3Functions.getClientID(serverConnectionHandlerID, &myID) != ERROR_ok) return;
    if (clientID == myID) return;

    uint64 myChID = 0;
    if (ts3Functions.getChannelOfClient(serverConnectionHandlerID, myID, &myChID) != ERROR_ok) return;
    if (newChannelID != myChID || oldChannelID == newChannelID) return;

    QString msg = settings.value("autoPokeMsg", "Welcome {name}!").toString();
    if (msg.contains("{name}")) {
        char* name = nullptr;
        if (ts3Functions.getClientVariableAsString(serverConnectionHandlerID, clientID, CLIENT_NICKNAME, &name) == ERROR_ok && name) {
            msg.replace("{name}", QString::fromUtf8(name));
            ts3Functions.freeMemory(name);
        }
    }
    ts3Functions.requestClientPoke(serverConnectionHandlerID, clientID, msg.toUtf8().constData(), nullptr);
}

int ts3plugin_onClientPokeEvent(uint64 serverConnectionHandlerID, anyID fromClientID, const char* pokerName, const char* pokerUniqueIdentity, const char* message, int ffIgnored) {
    QSettings settings("PokeProPlugin", "TS3PokePro");
    if (!settings.value("autoReplyEnabled", false).toBool()) return 0;

    anyID myID = 0;
    if (ts3Functions.getClientID(serverConnectionHandlerID, &myID) == ERROR_ok && fromClientID == myID) return 0;

    QString msg = settings.value("autoReplyMsg", "Auto-reply: I'm currently busy.").toString();
    msg.replace("{name}", QString::fromUtf8(pokerName ? pokerName : ""));
    ts3Functions.requestSendPrivateTextMsg(serverConnectionHandlerID, msg.toUtf8().constData(), fromClientID, nullptr);
    return 0;
}

int ts3plugin_onTextMessageEvent(uint64 serverConnectionHandlerID, anyID targetMode, anyID toID, anyID fromID, const char* fromName, const char* fromUniqueIdentifier, const char* message, int ffIgnored) {
    if (targetMode != TextMessageTarget_CLIENT) return 0;
    QSettings settings("PokeProPlugin", "TS3PokePro");
    if (!settings.value("autoReplyEnabled", false).toBool()) return 0;

    anyID myID = 0;
    if (ts3Functions.getClientID(serverConnectionHandlerID, &myID) == ERROR_ok && fromID == myID) return 0;

    QString msg = settings.value("autoReplyMsg", "Auto-reply: I'm currently busy.").toString();
    msg.replace("{name}", QString::fromUtf8(fromName ? fromName : ""));
    ts3Functions.requestSendPrivateTextMsg(serverConnectionHandlerID, msg.toUtf8().constData(), fromID, nullptr);
    return 0;
}
