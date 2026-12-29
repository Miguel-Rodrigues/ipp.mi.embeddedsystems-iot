#define GPS_SIMULATION 1

#include <unity.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <string.h>
#include "config.hpp"
#include "platform.hpp"

static const char *PATH = "/config.json";
static const uint32_t MAGIC = 0xC0FFEE01;

static void writeFile(const char *content)
{
    File f = LittleFS.open(PATH, "w");
    TEST_ASSERT_TRUE(f);
    f.write(content, strlen(content));
    f.close();
}

static void readConfig(JsonDocument &doc)
{
    File f = LittleFS.open(PATH, "r");
    TEST_ASSERT_TRUE(f);
    TEST_ASSERT_TRUE(deserializeJson(doc, f) == DeserializationError::Ok);
    f.close();
}

static void assertDefaults()
{
    TEST_ASSERT_EQUAL_HEX32(MAGIC, cfg.magic);
    TEST_ASSERT_EQUAL_STRING("tram-01", cfg.device_id);
    TEST_ASSERT_EQUAL_STRING("admin", cfg.admin_password);
    TEST_ASSERT_EQUAL_STRING("mqtt.local", cfg.mqtt_server);
    TEST_ASSERT_EQUAL_UINT16(1883, cfg.mqtt_port);
    TEST_ASSERT_EQUAL_STRING("", cfg.mqtt_user);
    TEST_ASSERT_EQUAL_STRING("", cfg.mqtt_password);
    TEST_ASSERT_EQUAL_STRING("transit/node", cfg.mqtt_topic);
    TEST_ASSERT_EQUAL_STRING("", cfg.wifi_ssid);
    TEST_ASSERT_EQUAL_STRING("", cfg.wifi_password);
    TEST_ASSERT_EQUAL_UINT16(1000, cfg.publicationInterval);
    TEST_ASSERT_EQUAL_UINT16(500, cfg.sampleInterval);
    TEST_ASSERT_EQUAL_STRING("", cfg.line);
    TEST_ASSERT_EQUAL_STRING("", cfg.headsign);
}

void setUp()
{
    // Se o seu LittleFSMock precisar de ser instanciado, faça-o aqui.
    initializeSettings();
    LittleFS.remove(PATH);
    memset(&cfg, 0xAA, sizeof(cfg)); // "lixo" para detetar campos esquecidos
    restartCount = 0;
}

void tearDown() {}

void test_defaults()
{
    setDefaultSettings();
    assertDefaults();
}

void test_save_writes_all_fields()
{
    setDefaultSettings();
    saveSettings();

    JsonDocument doc;
    readConfig(doc);
    TEST_ASSERT_EQUAL_UINT32(MAGIC, doc["magic"].as<uint32_t>());
    TEST_ASSERT_EQUAL_STRING("tram-01", doc["device_id"]);
    TEST_ASSERT_EQUAL_STRING("admin", doc["admin_password"]);
    TEST_ASSERT_EQUAL_STRING("mqtt.local", doc["mqtt_server"]);
    TEST_ASSERT_EQUAL_UINT16(1883, doc["mqtt_port"].as<uint16_t>());
    TEST_ASSERT_EQUAL_STRING("", doc["mqtt_user"]);
    TEST_ASSERT_EQUAL_STRING("", doc["mqtt_password"]);
    TEST_ASSERT_EQUAL_STRING("transit/node", doc["mqtt_topic"]);
    TEST_ASSERT_EQUAL_STRING("", doc["wifi_ssid"]);
    TEST_ASSERT_EQUAL_STRING("", doc["wifi_password"]);
    TEST_ASSERT_EQUAL_UINT16(1000, doc["publicationInterval"].as<uint16_t>());
    TEST_ASSERT_EQUAL_UINT16(500, doc["sampleInterval"].as<uint16_t>());
    TEST_ASSERT_EQUAL_STRING("", doc["line"]);
    TEST_ASSERT_EQUAL_STRING("", doc["headsign"]);
}

void test_round_trip()
{
    setDefaultSettings();
    strcpy(cfg.device_id, "tram-42");
    strcpy(cfg.admin_password, "segredo");
    strcpy(cfg.mqtt_server, "broker");
    cfg.mqtt_port = 8883;
    strcpy(cfg.mqtt_user, "u");
    strcpy(cfg.mqtt_password, "p");
    strcpy(cfg.mqtt_topic, "a/b");
    strcpy(cfg.wifi_ssid, "rede");
    strcpy(cfg.wifi_password, "chave");
    cfg.publicationInterval = 2000;
    cfg.sampleInterval = 250;
    strcpy(cfg.line, "4");
    strcpy(cfg.headsign, "Katajanokka");
    saveSettings();
    memset(&cfg, 0, sizeof(cfg));

    loadSettings();

    TEST_ASSERT_EQUAL_HEX32(MAGIC, cfg.magic);
    TEST_ASSERT_EQUAL_STRING("tram-42", cfg.device_id);
    TEST_ASSERT_EQUAL_STRING("segredo", cfg.admin_password);
    TEST_ASSERT_EQUAL_STRING("broker", cfg.mqtt_server);
    TEST_ASSERT_EQUAL_UINT16(8883, cfg.mqtt_port);
    TEST_ASSERT_EQUAL_STRING("u", cfg.mqtt_user);
    TEST_ASSERT_EQUAL_STRING("p", cfg.mqtt_password);
    TEST_ASSERT_EQUAL_STRING("a/b", cfg.mqtt_topic);
    TEST_ASSERT_EQUAL_STRING("rede", cfg.wifi_ssid);
    TEST_ASSERT_EQUAL_STRING("chave", cfg.wifi_password);
    TEST_ASSERT_EQUAL_UINT16(2000, cfg.publicationInterval);
    TEST_ASSERT_EQUAL_UINT16(250, cfg.sampleInterval);
    TEST_ASSERT_EQUAL_STRING("4", cfg.line);
    TEST_ASSERT_EQUAL_STRING("Katajanokka", cfg.headsign);
    TEST_ASSERT_EQUAL_INT(0, restartCount);
}

static void assertFallbackToDefaults()
{
    loadSettings();
    assertDefaults();
    JsonDocument doc;
    readConfig(doc);
    TEST_ASSERT_EQUAL_UINT32(MAGIC, doc["magic"].as<uint32_t>());
    TEST_ASSERT_EQUAL_INT(0, restartCount);
}

void test_load_missing_file() { assertFallbackToDefaults(); }

void test_load_empty_file()
{
    writeFile("");
    assertFallbackToDefaults();
}

void test_load_corrupt_json()
{
    writeFile("{\"magic\":3237998081,\"device_id\":");
    assertFallbackToDefaults();
}

void test_load_wrong_magic()
{
    writeFile("{\"magic\":1,\"device_id\":\"x\"}");
    assertFallbackToDefaults();
}

void test_load_missing_magic()
{
    writeFile("{\"device_id\":\"x\"}");
    assertFallbackToDefaults();
}

// 3237998081 == 0xC0FFEE01
void test_load_missing_fields_keeps_defaults()
{
    writeFile("{\"magic\":3237998081}");
    loadSettings();
    assertDefaults();
}

void test_load_wrong_types_keeps_defaults()
{
    writeFile("{\"magic\":3237998081,\"device_id\":5,\"mqtt_port\":\"abc\",\"line\":null}");
    loadSettings();
    assertDefaults();
}

void test_load_invalid_numbers_keeps_defaults()
{
    writeFile("{\"magic\":3237998081,\"mqtt_port\":70000,"
              "\"publicationInterval\":0,\"sampleInterval\":-1}");
    loadSettings();
    assertDefaults();
}

void test_load_truncates_long_string()
{
    writeFile("{\"magic\":3237998081,"
              "\"device_id\":\"0123456789012345678901234567890123456789\"}");
    loadSettings();
    TEST_ASSERT_EQUAL_UINT8(0, cfg.device_id[sizeof(cfg.device_id) - 1]);
    TEST_ASSERT_EQUAL_STRING("0123456789012345678901234567890", cfg.device_id);
}

void test_factory_reset()
{
    writeFile("{\"magic\":3237998081,\"device_id\":\"antigo\"}");
    factoryReset();

    assertDefaults();
    TEST_ASSERT_EQUAL_INT(1, restartCount);
    JsonDocument doc;
    readConfig(doc);
    TEST_ASSERT_EQUAL_STRING("tram-01", doc["device_id"]);
}

int main(int, char **)
{
    UNITY_BEGIN();
    RUN_TEST(test_defaults);
    RUN_TEST(test_save_writes_all_fields);
    RUN_TEST(test_round_trip);
    RUN_TEST(test_load_missing_file);
    RUN_TEST(test_load_empty_file);
    RUN_TEST(test_load_corrupt_json);
    RUN_TEST(test_load_wrong_magic);
    RUN_TEST(test_load_missing_magic);
    RUN_TEST(test_load_missing_fields_keeps_defaults);
    RUN_TEST(test_load_wrong_types_keeps_defaults);
    RUN_TEST(test_load_invalid_numbers_keeps_defaults);
    RUN_TEST(test_load_truncates_long_string);
    RUN_TEST(test_factory_reset);
    return UNITY_END();
}
