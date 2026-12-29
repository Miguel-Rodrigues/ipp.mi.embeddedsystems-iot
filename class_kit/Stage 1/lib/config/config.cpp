#include <ArduinoJson.h>
#include <LittleFS.h>
#include <string.h>
#include "config.hpp"
#include "platform.hpp"

const char *CONFIG_PATH = "/config.json";
constexpr uint32_t CONFIG_MAGIC = 0xC0FFEE01;
Settings cfg;

void initializeSettings() {
    LittleFS.begin();
}

void setDefaultSettings()
{
    memset(&cfg, 0, sizeof(cfg));

    cfg.magic = CONFIG_MAGIC;
    strncpy(cfg.device_id, "tram-01", sizeof(cfg.device_id));
    strncpy(cfg.admin_password, "admin", sizeof(cfg.admin_password));

    strncpy(cfg.mqtt_server, "mqtt.local", sizeof(cfg.mqtt_server));
    cfg.mqtt_port = 1883;
    strncpy(cfg.mqtt_user, "", sizeof(cfg.mqtt_user));
    strncpy(cfg.mqtt_password, "", sizeof(cfg.mqtt_password));
    strncpy(cfg.mqtt_topic, "transit/node", sizeof(cfg.mqtt_topic));

    strncpy(cfg.wifi_ssid, "", sizeof(cfg.wifi_ssid));
    strncpy(cfg.wifi_password, "", sizeof(cfg.wifi_password));
    cfg.publicationInterval = 1000;
    cfg.sampleInterval = 500;

    strncpy(cfg.line, "", sizeof(cfg.line));
    strncpy(cfg.headsign, "", sizeof(cfg.headsign));
}

void saveSettings()
{
    JsonDocument doc;

    doc["magic"] = cfg.magic;
    doc["device_id"] = cfg.device_id;
    doc["admin_password"] = cfg.admin_password;

    doc["mqtt_server"] = cfg.mqtt_server;
    doc["mqtt_port"] = cfg.mqtt_port;
    doc["mqtt_user"] = cfg.mqtt_user;
    doc["mqtt_password"] = cfg.mqtt_password;
    doc["mqtt_topic"] = cfg.mqtt_topic;

    doc["wifi_ssid"] = cfg.wifi_ssid;
    doc["wifi_password"] = cfg.wifi_password;

    doc["publicationInterval"] = cfg.publicationInterval;
    doc["sampleInterval"] = cfg.sampleInterval;
    doc["line"] = cfg.line;
    doc["headsign"] = cfg.headsign;

    File f = LittleFS.open(CONFIG_PATH, "w");
    if (!f)
        return;
    serializeJson(doc, f);
    f.close();
}

void factoryReset()
{
    setDefaultSettings();
    saveSettings();
    RestartDevice();
}

void loadSettings()
{
    JsonDocument doc;
    File f = LittleFS.open(CONFIG_PATH, "r");
    bool parsed = f && (deserializeJson(doc, f) == DeserializationError::Ok);
    if (f)
        f.close();

    cfg.magic = doc["magic"];

    if (!parsed || cfg.magic != CONFIG_MAGIC) {
        factoryReset();
    }
    else {
        strncpy(cfg.device_id, doc["device_id"], sizeof(cfg.device_id));
        strncpy(cfg.admin_password, doc["admin_password"], sizeof(cfg.admin_password));
        
        strncpy(cfg.mqtt_server, doc["mqtt_server"], sizeof(cfg.mqtt_server));
        cfg.mqtt_port = doc["mqtt_port"];
        strncpy(cfg.mqtt_user, doc["mqtt_user"], sizeof(cfg.mqtt_user));
        strncpy(cfg.mqtt_password, doc["mqtt_password"], sizeof(cfg.mqtt_password));
        strncpy(cfg.mqtt_topic, doc["mqtt_topic"], sizeof(cfg.mqtt_topic));
        
        strncpy(cfg.wifi_ssid, doc["wifi_ssid"], sizeof(cfg.wifi_ssid));
        strncpy(cfg.wifi_password, doc["wifi_password"], sizeof(cfg.wifi_password));
        
        cfg.publicationInterval = doc["publicationInterval"];
        cfg.sampleInterval = doc["sampleInterval"];
        strncpy(cfg.line, doc["line"], sizeof(cfg.line));
        strncpy(cfg.headsign, doc["headsign"], sizeof(cfg.headsign));
    }
}