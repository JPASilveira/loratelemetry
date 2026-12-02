# Pinagem e Esquema de Conexões do Nó Receptor (Gateway LoRa ESP32)

Este documento descreve detalhadamente a pinagem, ligações elétricas e recomendações de hardware para o **Nó Receptor (Gateway IoT LoRa)** baseado em **ESP32**, rádio **LLCC68 (SPI)** e display **OLED SSD1306 (I2C)**.

---

## 1. Tabela Geral de Pinagem

| Módulo / Periférico | Pino do ESP32 | Barramento / Função | Pino no Módulo | Observações |
| :--- | :--- | :--- | :--- | :--- |
| **LLCC68 (LoRa)** | **GPIO 18** | SPI (VSPI SCK) | `SCK` / `CLK` | Clock SPI |
| **LLCC68 (LoRa)** | **GPIO 19** | SPI (VSPI MISO) | `MISO` / `MISO` | Master In Slave Out |
| **LLCC68 (LoRa)** | **GPIO 23** | SPI (VSPI MOSI) | `MOSI` / `MOSI` | Master Out Slave In |
| **LLCC68 (LoRa)** | **GPIO 5** | GPIO (Chip Select) | `NSS` / `CS` | Slave Select |
| **LLCC68 (LoRa)** | **GPIO 17** | GPIO (Output) | `NRST` / `RST` | Reset do Rádio |
| **LLCC68 (LoRa)** | **GPIO 16** | GPIO (Input) | `BUSY` | Status Ocupado do Rádio |
| **LLCC68 (LoRa)** | **GPIO 4** | GPIO (Interrupt) | `DIO1` | Interrupção de Pacote RX/TX |
| **LLCC68 (LoRa)** | **GPIO 25** | GPIO (Output) | `TXEN` | Chave de RF - Habilita Transmissão |
| **LLCC68 (LoRa)** | **GPIO 26** | GPIO (Output) | `RXEN` | Chave de RF - Habilita Recepção |
| **LLCC68 (LoRa)** | **3.3V** | Alimentação | `VCC` | Tensão nominal 3.3V (NÃO ligar em 5V) |
| **LLCC68 (LoRa)** | **GND** | Alimentação | `GND` | Terra comum |
| **Display OLED SSD1306** | **GPIO 21** | I2C0 (SDA) | `SDA` | Dados I2C (Pull-up interno) |
| **Display OLED SSD1306** | **GPIO 22** | I2C0 (SCL) | `SCL` | Clock I2C |
| **Display OLED SSD1306** | **3.3V** | Alimentação | `VCC` | Alimentação 3.3V |
| **Display OLED SSD1306** | **GND** | Alimentação | `GND` | Terra comum |

---

## 2. Diagrama Esquemático de Ligações

```
                             +-------------------+
                             |     ESP32 DEVKIT  |
                             |                   |
    +-------------------+    |                   |    +--------------------+
    |  OLED SSD1306 I2C |    |                   |    |    LLCC68 LoRa     |
    |                   |    |                   |    |                    |
    |               SDA +----+ GPIO 21   GPIO 18 +----+ SCK                |
    |               SCL +----+ GPIO 22   GPIO 19 +----+ MISO               |
    |               VCC +----+ 3.3V      GPIO 23 +----+ MOSI               |
    |               GND +----+ GND       GPIO 5  +----+ NSS / CS           |
    +-------------------+    |           GPIO 17 +----+ NRST               |
                             |           GPIO 16 +----+ BUSY               |
                             |           GPIO 4  +----+ DIO1               |
                             |           GPIO 25 +----+ TXEN               |
                             |           GPIO 26 +----+ RXEN               |
                             |           3.3V    +----+ VCC                |
                             |           GND     +----+ GND                |
                             +-------------------+    +--------------------+
                                                        || (Capacitor 100uF)
```

---

## 3. Recomendações Elétricas e de Montagem

1. **Alimentação (3.3V Estável):**
   * O rádio LoRa LLCC68 opera estritamente com **3.3V**. Conectar ao pino de 5V (VIN) danificará o módulo.
   * Recomenda-se colocar um **capacitor eletrolítico de 100 µF a 470 µF** (em paralelo com um cerâmico de 100 nF) o mais próximo possível dos pinos `VCC` e `GND` do módulo LoRa para absorver picos de corrente.

2. **Antena LoRa:**
   * **NUNCA energize ou transmita sem a antena conectada** ao conector SMA/IPEX do módulo LLCC68, sob risco de queimar o estágio amplificador de RF (PA).

3. **Display OLED (I2C):**
   * Endereço I2C padrão configurado no firmware: `0x3C`.
   * Conectado no barramento primário I2C do ESP32 (`Wire`: SDA 21, SCL 22).

4. **Chaves de RF (`TXEN` / `RXEN`):**
   * Essenciais nos módulos SX1262 / LLCC68 que possuem chave de antena integrada (RF Switch) para alternar corretamente entre os caminhos de amplificação de RX e TX.

---

## 4. Arquivos de Configuração no Código
* As definições de pinos e parâmetros de rádio estão centralizadas em:
  `receiver/include/Config.h`
