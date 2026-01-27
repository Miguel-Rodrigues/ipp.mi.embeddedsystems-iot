import time
import random
import json
import paho.mqtt.client as mqtt

# MQTT configuration
MQTT_BROKER = "localhost"  # Substitua pelo endereço do seu broker
MQTT_PORT = 1883

# Topics
MQTT_USER = "admin"
MQTT_PASSWORD = "admin12345"
MQTT_TOPIC_AIR = "IoT/Lab/AirQuality"
MQTT_TOPIC_ENVIRONMENT = "IoT/External/EnvironmentInfo"
MQTT_TOPIC_LIGHT = "IoT/Lab/Light"
MQTT_TOPIC_LIGHT_CONTROL = "IoT/Lab/LightControl"

# Light state
lights_enabled = True

# Callback when a control message arrives
def on_message(client, userdata, msg):
    global lights_enabled
    try:
        data = json.loads(msg.payload.decode())
        if "set_lights" in data:
            lights_enabled = bool(data["set_lights"])
            print(f"Set lights: {lights_enabled}")
    except Exception as e:
        print(f"Error reading control message: {e}")

# Create MQTT client
client = mqtt.Client()
client.on_message = on_message
client.username_pw_set(username=MQTT_USER, password=MQTT_PASSWORD)
client.connect(MQTT_BROKER, MQTT_PORT, 60)

# Subscribe control topic
client.subscribe(MQTT_TOPIC_LIGHT_CONTROL)
client.loop_start()  # background loop for receiving messages

try:
    while True:
        # --- Air Quality ---
        air_quality = round(random.uniform(300, 600), 2)  # e.g., CO2 ppm
        payload_air = json.dumps({
            "CO2": air_quality,
            "unit": "ppm",
            "timestamp": int(time.time())
        })
        client.publish(MQTT_TOPIC_AIR, payload_air)
        print(f"Published to {MQTT_TOPIC_AIR}: {payload_air}")

        # --- Light ---
        if lights_enabled:
            light_level = round(random.uniform(100, 1000), 2)
        else:
            light_level = round(random.uniform(0, 5), 2)
        payload_light = json.dumps({
            "light": light_level,
            "unit": "lux",
            "timestamp": int(time.time())
        })
        client.publish(MQTT_TOPIC_LIGHT, payload_light)
        print(f"Published to {MQTT_TOPIC_LIGHT}: {payload_light}")

        # --- Environment Info ---
        temperature = round(random.uniform(15, 35), 2)  # °C
        humidity = round(random.uniform(30, 70), 2)     # %
        payload_env = json.dumps({
            "temperature": temperature,
            "humidity": humidity,
            "unit_temperature": "C",
            "unit_humidity": "%",
            "timestamp": int(time.time())
        })
        client.publish(MQTT_TOPIC_ENVIRONMENT, payload_env)
        print(f"Published to {MQTT_TOPIC_ENVIRONMENT}: {payload_env}")

        # Wait 5 seconds
        time.sleep(5)

except KeyboardInterrupt:
    print("Stopping publisher...")
    client.loop_stop()
    client.disconnect()