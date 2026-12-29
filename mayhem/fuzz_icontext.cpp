/* JSON topic handler of a plugin: IconTextPlugin::setTopic(). The REST API, MQTT API and WebSocket
 * topic handlers all end up here with the JsonObject deserialized from the request body, so the body
 * is deserialized exactly as RestApiTopicHandler does (ArduinoJson) and handed to the plugin. */
#include <stdint.h>
#include <string>
#include <Arduino.h>
#include <ArduinoJson.h>
#include <IconTextPlugin.h>
#include <FileSystem.h>
#include <YAGfxBitmap.h>
#include <Json.hpp>

static const char*    PLUGIN_NAME = "IconTextPlugin";
static const uint16_t PLUGIN_UID  = 1U;
static const char*    TOPIC_TEXT  = "iconText";

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const size_t        JSON_DOC_SIZE = Json::getJsonSize(1024U);
    DynamicJsonDocument jsonDoc(JSON_DOC_SIZE);
    std::string         body(reinterpret_cast<const char*>(data), size);

    if (DeserializationError::Ok != deserializeJson(jsonDoc, body.c_str()))
    {
        return 0;
    }

    JsonObject jsonValue = jsonDoc.as<JsonObject>();

    {
        IconTextPlugin     plugin(PLUGIN_NAME, PLUGIN_UID);
        YAGfxDynamicBitmap canvas;

        plugin.start(32U, 8U);
        (void)plugin.setTopic(TOPIC_TEXT, jsonValue);

        if (canvas.create(32U, 8U))
        {
            plugin.update(canvas);
        }

        plugin.stop();
    }

    /* The plugin may have stored its configuration (storeFlag): reset the state, so that every
     * input only depends on itself. */
    (void)FILESYSTEM.remove(Plugin::generateFullPath(PLUGIN_UID, ".json"));
    return 0;
}
