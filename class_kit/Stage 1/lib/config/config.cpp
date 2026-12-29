#include <ArduinoJson.h>
#include <LittleFS.h>
#include <stdio.h>
#include <string.h>
#include "config.hpp"
#include "platform.hpp"

const char *CONFIG_PATH = "/config.json";
constexpr uint32_t CONFIG_MAGIC = 0xC0FFEE01;
Settings cfg;

// Copia só se o valor existir e for texto; trunca e termina sempre com '\0'.
static void copyString(char *dst, size_t size, JsonVariantConst value)
{
    const char *src = value.as<const char *>();
    if (src)
        snprintf(dst, size, "%s", src);
}

// Mantém o valor atual se o campo faltar, for inválido ou for zero.
static void copyNonZero(uint16_t &dst, JsonVariantConst value)
{
    uint16_t v = value | dst;
    if (v != 0)
        dst = v;
}

void initializeSettings()
{
    LittleFS.begin();
}

void setDefaultSettings()
{
    memset(&cfg, 0, sizeof(cfg));

    cfg.magic = CONFIG_MAGIC;
    snprintf(cfg.device_id, sizeof(cfg.device_id), "%s", "tram-01");
    snprintf(cfg.admin_password, sizeof(cfg.admin_password), "%s", "admin");
    snprintf(cfg.mqtt_server, sizeof(cfg.mqtt_server), "%s", "mqtt.local");
    snprintf(cfg.mqtt_topic, sizeof(cfg.mqtt_topic), "%s", "transit/node");
    cfg.mqtt_port = 1883;
    cfg.publicationInterval = 1000;
    cfg.sampleInterval = 500;
    // Os restantes campos ficam vazios por causa do memset.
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

    // Começa sempre pelos valores por omissão.
    setDefaultSettings();

    if (!parsed || doc["magic"].as<uint32_t>() != CONFIG_MAGIC)
    {
        // Sem reinício: evita um ciclo de reboots se a escrita falhar.
        saveSettings();
        return;
    }

    copyString(cfg.device_id, sizeof(cfg.device_id), doc["device_id"]);
    copyString(cfg.admin_password, sizeof(cfg.admin_password), doc["admin_password"]);
    copyString(cfg.mqtt_server, sizeof(cfg.mqtt_server), doc["mqtt_server"]);
    copyNonZero(cfg.mqtt_port, doc["mqtt_port"]);
    copyString(cfg.mqtt_user, sizeof(cfg.mqtt_user), doc["mqtt_user"]);
    copyString(cfg.mqtt_password, sizeof(cfg.mqtt_password), doc["mqtt_password"]);
    copyString(cfg.mqtt_topic, sizeof(cfg.mqtt_topic), doc["mqtt_topic"]);
    copyString(cfg.wifi_ssid, sizeof(cfg.wifi_ssid), doc["wifi_ssid"]);
    copyString(cfg.wifi_password, sizeof(cfg.wifi_password), doc["wifi_password"]);
    copyNonZero(cfg.publicationInterval, doc["publicationInterval"]);
    copyNonZero(cfg.sampleInterval, doc["sampleInterval"]);
    copyString(cfg.line, sizeof(cfg.line), doc["line"]);
    copyString(cfg.headsign, sizeof(cfg.headsign), doc["headsign"]);
}