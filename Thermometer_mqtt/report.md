# Manipulação/Armazenamento de Dados - Introdução ao Node-RED
**Level:** 1

**Theme:** InfluxDB | Node-RED | ESPxx | Arduino WiFi | MQTT
**Due Date:** 08/01/2026

## 1. Faça a instalação do Node-RED, conforme: https://nodered.org/docs/getting-started/local

Para este componente é usado o ficheiro compose.yaml que define a infraestrutura para o NodeRed:
```yaml
networks:
  localnet:
    driver: bridge

services:
  node-red:
    container_name: node-red
    restart: always
    image: nodered/node-red:latest
    networks:
      - localnet
    ports:
      - "1880:1880"
    volumes:
      - ./.ct_deps/node-red:/data
    environment:
      TZ: "Europe/Lisbon"
```

## 2. Realize a configuração do Node-RED para conectar-se a um broker público MQTT.
### Com os conhecimentos de Python e Node-RED que já possuem, criem “sensores virtuais” que publiquem dados consoante os tópicos (a), (b), e (c) respetivamente.
<ol type="a">
    <li>IoT/Lab/AirQuality</li>
    <li>IoT/Lab/Light</li>
    <li>IoT/External/EnvironmentInfo</li>
</ol>
Para este componente de sensores virtuais usa-se o seguinte código:

```python
import time
import random
import json
import paho.mqtt.client as mqtt

# MQTT configuration
MQTT_BROKER = "localhost"  # Substitua pelo endereço do seu broker
MQTT_PORT = 1883

# Topics
MQTT_USER = "admin"
MQTT_PASSWORD = "12345678"
MQTT_TOPIC_AIR = "IoT/Lab/AirQuality"
MQTT_TOPIC_ENVIRONMENT = "IoT/External/EnvironmentInfo"
MQTT_TOPIC_LIGHT = "IoT/Lab/Light"

# Create MQTT client
client = mqtt.Client()
client.username_pw_set(username=MQTT_USER, password=MQTT_PASSWORD)
client.connect(MQTT_BROKER, MQTT_PORT, 60)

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
        light_level = round(random.uniform(100, 1000), 2)  # e.g., lux
        payload_light = json.dumps({
            "light": light_level,
            "unit": "lux",
            "timestamp": int(time.time())
        })
        client.publish(MQTT_TOPIC2, payload_light)
        print(f"Published to {MQTT_TOPIC2}: {payload_light}")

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
    client.disconnect()
```

Vai simular a transmissão dos dados de 3 sensores a cada 5 segundos, cada payload com o seu tópico. Os dados são também transmitidos para a consola do python.

### Mostrar os dados dos sensores no dashboard do Node-RED
Tarefas:
- Utilizar o nó “gauge” para mostrar os valores de temperatura.
- Utilizar o nó “chart” para mostrar os valores de humidade.
- Utilizar o nó “switch/button” para controlar a iluminação. Mostrar a indicação de “on” ou “off” através do nó “text”.

Por forma a usar estes sensores, é necessária a instalação do FlowFuse, uma vez que estes componentes foram segregados para o seu próprio pacote.

![Pacote flowfuse](report_assets\flowfuse_package.png)

Aqui fica o fluxograma para estas tarefas:
![flow1](report_assets/flow1.png)

E o respetivo dashboard:
![Dashboard](report_assets/dashboard.png)

## 5. Observe o Bloco de código 1 onde há a aplicação do MQTT para ESPxx | Arduino WiFi e descreva a funcionalidade de cada um dos seguintes trechos do código:
- `void callback()`: É pressuposto ser despoletado quando há uma nova mensagem no buffer `payload`, num dos tópicos ao qual o dispositivo está subscrito. A primeira parte é converter o byte array numa string e escreve-a na porta de serie. Na segunda parte, se o tópico despoletado for `IoT/LEI/Grupo<Num>/Presence` vai ver o valor do campo `Detection`. Se for `1` desliga o Led, se for 0, liga o led.

- `void reconnect()`: É responsável por estabelecer a ligação ao servidor MQTT, com um ClientId aleatório. Enquanto não ter a ligação estabelecida, gera um clientId novo, tenta ligar ao servidor. Se a ligação foi estabelecida informa na porta de série que estabeleceu conexão e subscreve no tópico `IoT/LEI/Grupo<Num>/Presence`. Caso contrário avisa que não se consegue ligar, com o estado do erro e volta a tentar 5 segundos depois.

- `if (now - lastTime > 2000)`: Este bloco corresponde às operações que faz sempre que se passaram 2 segundos desde a ultima execução. Define o contador com o tempo atual, incrementa o `value` por 1, e envia a mensagem `hello world <value>` para o tópico `IoT/Aula/GrupoX` e para a porta de série.

# Comunicação entre Node-RED e ESPxx | Arduino WiFi

## 6. Crie um novo Dashboard no Node-RED contendo um botão do tipo ”switch” que irá enviar comandos para ligar ou desligar o LED do ESPxx | Arduino WiFi

Por forma a simular o anexo sem luz, o simulador quando recebe o sinal para desligar a luz, devolve entre 0 e 5 lux:

```python
# ...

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

# ...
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
#...

except KeyboardInterrupt:
    print("Stopping publisher...")
    client.loop_stop()
    client.disconnect()
```

Isto fora implementado para o exercicio anterior (2), no entanto vejo que seja mais adequado para esta parte. Quanto à implementação no ESP32, estou a usar o led interno como indicador de *heartbeat*. Irei usar um segundo led para este efeito. Foi usado o seguinte flow:
![flow2](report_assets/flow2.png)

E o respetivo dashboard:
![dashboard2](report_assets/dashboard2.png)

Que devolve a seguinte mensagem mqtt:
```json
{
  "set_lights": true
}
```

Com a lógica implementada faz ativar o led externo no esp32:
```C++
void mqttReceiver(String topic, byte *payload, unsigned int length)
{
  Serial.print(" Message arrived [");
  Serial.print(topic);
  Serial.print("] ");

  StaticJsonDocument<200> jsonDoc;
  DeserializationError err = deserializeJson(jsonDoc, payload, length);
  if (err) {
    Serial.println(err.c_str());
    return;
  }
  
  if (topic == MQTT_TOPIC_LED && jsonDoc["set_lights"].is<bool>()) {
    bool lights = jsonDoc["set_lights"].as<bool>();
    digitalWrite(PIN_EXTERNAL_LED, lights ? HIGH : LOW);
  }

  Serial.println();
}
```
## 7. Mantendo a funcionalidade do exercício anterior de ligar e desligar o LED:
### Conecte um potenciómetro ao ESPxx | Arduino WiFi

Aqui fica o potenciómetro ligado. Pin 1 ligado ao GND, pin 2 ligado ao GPIO34 e pin3 ligado aos 3.3v
![ESP32](report_assets/esp32.jpg)

### Com o ESPxx | Arduino WiFi publique este valor para um tópico.

```C++
//...

const char *MQTT_TOPIC_POT = "IoT/Lab/Potentiometer";

//...

void acquireSample()
{
  // ...

  potValue = analogRead(PIN_POTENTIOMETER);     // read the ADC value from the potentiometer

  // ...
}
// ...

acquireSample();
// ...

// convert ADC potentiometer value to percentage
float potRatio = (potValue / ADC_RESOLUTION) * 100;
Serial.println(potValue);
String potRatio_str(potRatio, 2);

Serial.print("%; Potentiometer: ");
Serial.print(potRatio_str);     // print the potetiometer ratio in %
Serial.println("%");

// ...

potJson["potentiometer"] = potRatio_str;

// ...

serializeJson(potJson, outputChar);
mqtt_client.publish(MQTT_TOPIC_POT, outputChar);
```

### No Node-RED subscreva a este tópico e utilizando um gráfico do tipo gauge, apresente este valor no Dashboard.

No flow2 do node-red edita-se o fluxograma do seguinte modo:
![flow3](report_assets/flow3.png)

E o respetivo dashboard:
![dashboard3](report_assets/dashboard3.png)