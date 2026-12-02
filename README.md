# LoRa Telemetry Firmware (ESP32 Transmissor & Gateway)

[![Licença: MIT](https://img.shields.io/badge/Licen%C3%A7a-MIT-blue.svg)](./LICENSE)
[![Plataforma: ESP32](https://img.shields.io/badge/Plataforma-ESP32-green.svg)](https://www.espressif.com/)
[![Framework: Arduino / PlatformIO](https://img.shields.io/badge/Build-PlatformIO%20%7C%20Arduino%20IDE-orange.svg)](https://platformio.org/)
[![Rádio: LoRa LLCC68](https://img.shields.io/badge/R%C3%A1dio-LoRa%20LLCC68%20%28RadioLib%29-purple.svg)](https://github.com/jgromes/RadioLib)

> **Trabalho de Desenvolvimento de Ciência e Tecnologia II — IFRS**  
> **Autor:** João Pedro Almeida da Silveira  
> **Licença:** *Open Source* sob [Licença MIT](./LICENSE)

Firmware modular em **C++ (Arduino / ESP-IDF)** para um sistema IoT de telemetria e monitoramento ambiental de longo alcance via **LoRa (LLCC68)** baseado em microcontroladores **ESP32**.

Este repositório contém o código dos **dois nós de hardware** do ecossistema:
1. **Nó Transmissor (Coletor):** opera com baixo consumo usando *Deep Sleep*, acorda periodicamente, coleta dados ambientais, inerciais, acústicos e de alimentação, transmite um pacote binário compacto via LoRa e volta a dormir.
2. **Nó Receptor (Gateway):** permanece continuamente ouvindo o canal LoRa, mede a qualidade do enlace RF (`RSSI`, `SNR` e erro de frequência), exibe os dados em um display **OLED SSD1306** local e envia os registros autenticados em JSON via **Wi-Fi** para o backend [`lora-telemetry-api`](../lora-telemetry-api).

---

## 🧭 Arquitetura do Ecossistema

```mermaid
flowchart LR
    subgraph TX["Nó Transmissor (ESP32 + Deep Sleep)"]
        S1["AHT20 + BMP280<br/>(I2C0)"]
        S2["MPU-9250<br/>(I2C1)"]
        S3["INMP441<br/>(I2S)"]
        S4["Power / INA219<br/>(I2C0 Stub)"]
        R1["LLCC68 LoRa<br/>(VSPI)"]
        S1 & S2 & S3 & S4 --> R1
    end

    subgraph RX["Nó Receptor / Gateway (ESP32)"]
        R2["LLCC68 LoRa<br/>(VSPI)"]
        OLED["Display OLED SSD1306<br/>(I2C0)"]
        WIFI["HTTPClient Wi-Fi<br/>(POST JSON + X-API-Key)"]
        R2 --> OLED
        R2 --> WIFI
    end

    subgraph CLOUD["Backend (lora-telemetry-api)"]
        API["Spring Boot REST API"]
        DB[("MongoDB")]
        DASH["Dashboard Web + SSE"]
        API --> DB
        API --> DASH
    end

    R1 -- "Pacote Binário LoRa<br/>(TelemetryPayload - 44 bytes)" --> R2
    WIFI -- "POST /api/v1/telemetry" --> API
```

---

## 📁 Estrutura do Repositório

O projeto oferece suporte simultâneo ao **PlatformIO** (estrutura modular recomendada) e à **Arduino IDE** (sketches autocontidos):

```text
lora-telemetry/
├── platformio.ini                 # Configuração PlatformIO (ambientes transmitter e receiver)
├── include/
│   └── Payload.h                  # Struct binária compartilhada (#pragma pack(1))
├── transmitter/                   # Firmware PlatformIO do Nó Transmissor
│   ├── include/                   # Config.h e cabeçalhos dos drivers de sensores/rádio
│   └── src/                       # Implementações (.cpp) e main.cpp
├── receiver/                      # Firmware PlatformIO do Nó Receptor (Gateway)
│   ├── include/                   # Config.h, LoRaReceiver.h, DisplayManager.h, ApiClient.h
│   └── src/                       # Implementações (.cpp) e main.cpp
├── transmitter_sketch/            # Sketch pronto para abrir direto na Arduino IDE
├── receiver_sketch/               # Sketch pronto para abrir direto na Arduino IDE
├── RECEIVER_PINOUT.md             # Guia elétrico e diagrama esquemático detalhado do Gateway
├── LICENSE                        # Licença Open Source (MIT)
└── README.md                      # Documentação principal
```

---

## 🔌 Hardware e Pinagem

### 1. Nó Transmissor (ESP32 Coletor)

> **Atenção elétrica:** alimente todos os módulos estritamente com **3.3V** (nunca ligue o módulo LoRa LLCC68 em 5V). Recomenda-se utilizar um capacitor eletrolítico (100 µF a 470 µF) próximo ao `VCC`/`GND` do rádio para suportar picos de transmissão e **nunca energize o rádio sem a antena conectada**.

| Módulo | Protocolo | Pinos ESP32 | Endereço / Observação |
| :--- | :--- | :--- | :--- |
| **AHT20 + BMP280** | I2C0 (`Wire`) | `SDA: 21`, `SCL: 22` | AHT20 (`0x38`) e BMP280 (`0x76` / `0x77`) |
| **MPU-9250** | I2C1 (`Wire1`) | `SDA: 32`, `SCL: 33` | Barramento isolado (`0x68`), escala ±2g |
| **INMP441** | I2S (ESP-IDF) | `SCK: 14`, `WS: 15`, `SD: 13` | Amostragem a 44,1 kHz (canal esquerdo) |
| **Monitor de Energia** | I2C0 (`Wire`) | `SDA: 21`, `SCL: 22` | *Stub* pronto para INA219 (`0x40`) |
| **LLCC68 (LoRa)** | SPI (`VSPI`) | `SCK: 18`, `MISO: 19`, `MOSI: 23`, `NSS: 5` | Comunicação SPI com o transceptor |
| **Controle LoRa** | GPIO | `NRST: 17`, `BUSY: 16`, `DIO1: 4`, `TXEN: 25`, `RXEN: 26` | Reset, status, interrupção e chave de RF |

### 2. Nó Receptor (ESP32 Gateway)

O Gateway utiliza a mesma pinagem **VSPI + GPIOs de controle** para o rádio **LLCC68** e o barramento **I2C0** (`SDA: 21`, `SCL: 22`) para o **Display OLED SSD1306** (`0x3C`).

👉 Consulte o guia completo com diagrama ASCII e recomendações elétricas em **[`RECEIVER_PINOUT.md`](./RECEIVER_PINOUT.md)**.

---

## 📡 Parâmetros de Rádio LoRa e Protocolo

### Parâmetros RF Padrão (`Config.h`)
Ambos os nós devem usar exatamente os mesmos parâmetros para estabelecer comunicação:

| Parâmetro | Valor Padrão | Observação |
| :--- | :--- | :--- |
| Frequência | `433.0 MHz` | Ajuste conforme a faixa permitida na sua região/hardware (ex.: 433 / 868 / 915 MHz) |
| Largura de Banda (BW) | `125.0 kHz` | Equilíbrio entre alcance e taxa de símbolos |
| Spreading Factor (SF) | `9` | Maior imunidade a ruído e alcance |
| Coding Rate (CR) | `4/7` (`7`) | Correção de erros direta (FEC) |
| Sync Word | `0x12` | Rede LoRa privada (SX126x / LLCC68) |
| Potência de Saída | `+22 dBm` | Potência máxima do LLCC68 |
| Preâmbulo | `8` símbolos | Padrão LoRa |

### Estrutura do Pacote Binário (`include/Payload.h`)
Para reduzir o tempo no ar (*Time-on-Air*) e economizar bateria, os dados são transmitidos em uma `struct` compactada de **44 bytes** (`#pragma pack(push, 1)`):

* `packetId` (`uint32_t`): contador sequencial persistido em memória RTC durante o *Deep Sleep*.
* `deviceId` (`uint32_t`): identificador único do nó sensor (ex.: `0x00010001`).
* `temperature`, `humidity`, `pressure` (`float`): temperatura (°C), umidade relativa (%) e pressão barométrica (hPa).
* `accelX`, `accelY`, `accelZ` (`float`): aceleração triaxial em unidades de gravidade ($g$).
* `audioPeak` (`int32_t`): amplitude de pico PCM de 24 bits capturada pelo microfone INMP441.
* `batteryVoltage`, `current_mA` (`float`): tensão do barramento (V) e corrente instantânea (mA).

### Interface Local (Display OLED do Gateway)
O `DisplayManager` rotaciona automaticamente entre **4 páginas** a cada 2,8 segundos sem bloquear a escuta do rádio:
1. **Ambiente:** temperatura, umidade e pressão atmosférica.
2. **Movimento & Áudio:** aceleração X/Y/Z e pico acústico.
3. **Link RF LoRa:** `RSSI` (dBm), `SNR` (dB) e erro de frequência (Hz).
4. **API & Energia:** tensão da bateria, status do último `POST` HTTP e tempo decorrido desde a última recepção.

---

## ⚙️ Configuração de Credenciais (Obrigatório no Gateway)

Por segurança, nenhuma senha de Wi-Fi ou chave de API real é versionada neste repositório. Antes de compilar o **Nó Receptor**, edite o arquivo `receiver/include/Config.h` (ou `receiver_sketch/Config.h` na Arduino IDE) e substitua os placeholders:

```cpp
#define WIFI_SSID               "YOUR_WIFI_SSID"
#define WIFI_PASSWORD           "YOUR_WIFI_PASSWORD"
#define API_ENDPOINT_URL        "http://your-api-host:8080/api/v1/telemetry"
#define API_KEY                 "YOUR_FIXED_API_KEY_SECRET_TOKEN"
```

> **Importante:** o valor de `API_KEY` deve ser idêntico à variável `TELEMETRY_API_KEY` configurada no backend `lora-telemetry-api`. Evite commitar alterações com suas credenciais reais.

No **Nó Transmissor**, você pode ajustar o `DEVICE_ID` e o intervalo de sono (`SLEEP_DURATION_MINUTES`, padrão `5` minutos) em `transmitter/include/Config.h` (ou `transmitter_sketch/Config.h`).

---

## 🚀 Como Compilar e Gravar o Firmware

### Opção 1: PlatformIO (Recomendado)

Com o [PlatformIO CLI](https://platformio.org/) ou a extensão PlatformIO no VS Code instalada:

```bash
# Compilar ambos os firmwares
pio run

# Gravar o Nó Transmissor via USB
pio run -e transmitter -t upload

# Gravar o Nó Receptor (Gateway) via USB
pio run -e receiver -t upload

# Abrir monitor serial (115200 baud)
pio device monitor -b 115200
```

### Opção 2: Arduino IDE

1. Instale o suporte de placas **ESP32 by Espressif Systems** no Gerenciador de Placas.
2. Instale as bibliotecas via Gerenciador de Bibliotecas:
   * **Transmissor:** `RadioLib` (`^6.6.0`), `Adafruit AHTX0`, `Adafruit BMP280 Library`, `Adafruit Unified Sensor`.
   * **Receptor:** `RadioLib` (`^6.6.0`), `Adafruit SSD1306`, `Adafruit GFX Library`.
3. Abra `transmitter_sketch/transmitter_sketch.ino` ou `receiver_sketch/receiver_sketch.ino`.
4. Selecione a placa **ESP32 Dev Module**, ajuste a porta serial e clique em **Carregar (Upload)**.

---

## 🔄 Integração com a API REST

A cada pacote LoRa válido recebido, o Gateway envia um `HTTP POST` autenticado via cabeçalho `X-API-Key` para `API_ENDPOINT_URL` no formato JSON esperado pela **`lora-telemetry-api`**:

```json
{
  "gatewayMac": "24:6F:28:1A:2B:3C",
  "deviceId": "0x00010001",
  "packetId": 42,
  "environment": { "temperature": 25.30, "humidity": 61.20, "pressure": 1012.80 },
  "motion": { "accelX": 0.012, "accelY": -0.005, "accelZ": 0.985 },
  "audio": { "peakAmplitude": 1420 },
  "power": { "batteryVoltage": 3.30, "current_mA": 45.00 },
  "lora": { "rssi": -82.50, "snr": 9.20, "freqError": 115.00 }
}
```

---

## 📄 Licença Open Source e Autoria

Este projeto é distribuído como software livre sob a **Licença MIT**. Você pode usar, estudar, modificar e redistribuir o código livremente, mantendo o aviso de copyright e licença. Consulte o arquivo [`LICENSE`](./LICENSE) para os termos completos.

Desenvolvido por **João Pedro Almeida da Silveira** no âmbito da disciplina de **Desenvolvimento de Ciência e Tecnologia II** — **Instituto Federal do Rio Grande do Sul (IFRS)**.
