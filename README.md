# 🚨 Alarme Wi-Fi com ESP32 — LC Sistemas

Sistema de alarme IoT alimentado por pilhas, projeto pensado pra tirar o máximo proveito das pilhas, não usamos um sensor magnético, usamos um botão do tipo chave, capaz de enviar uma notificação ao Discord automaticamente ao receber energia. Após a confirmação do envio, o ESP32 entra em Deep Sleep para reduzir o consumo.

## Funcionalidades

- Acionamento automático ao ligar o ESP32.
- Configuração inicial da rede pelo WiFiManager.
- Armazenamento das credenciais Wi-Fi.
- Reconexão automática por reinicialização em caso de falha.
- Notificação via webhook do Discord.
- LED indicador de conexão no GPIO 2.
- Buzzer de confirmação no GPIO 4.
- Deep Sleep sem despertar programado após o envio confirmado.

## Componentes

- ESP32 ou ESP32-C3 Super Mini (verifique a pinagem da placa).
- Buzzer passivo compatível com 3,3 V.
- LED e resistor de 330 Ω, caso não utilize o LED integrado.
- Pilhas ou bateria com alimentação regulada adequada à placa.
- Interruptor ou circuito de acionamento da alimentação.

## Ligações

| Componente | ESP32 |
|---|---|
| LED positivo (com resistor) | GPIO 2 |
| Buzzer positivo | GPIO 4 |
| Negativos | GND |

Utilize um transistor de acionamento se a corrente do buzzer exceder a capacidade do GPIO. Confira a polaridade do LED integrado.

## Sinalização

| LED | Significado |
|---|---|
| Piscando | Procurando Wi-Fi ou portal de configuração aberto |
| Aceso | Conectado com acesso à internet verificado |
| Apagado | Sem conexão, sem internet ou em Deep Sleep |

| Buzzer | Significado |
|---|---|
| 1 bipe | Alarme ligado |
| 2 bipes | Notificação enviada com sucesso |

Para buzzer passivo, utilize `tone(PIN_BUZZER, 2500)` e `noTone(PIN_BUZZER)`, com duração de 250 ms e intervalo de 200 ms. Para buzzer ativo, utilize HIGH e LOW.

## Instalação

1. Instale o Arduino IDE e o pacote de placas ESP32 da Espressif.
2. Instale a biblioteca **WiFiManager**, de tzapu, pelo gerenciador de bibliotecas.
3. Abra o código do projeto e selecione a placa e a porta serial correspondentes.
4. Configure a URL do webhook do Discord.
5. Compile e envie o programa para o ESP32.

As bibliotecas WiFi, HTTPClient, WiFiClientSecure, Ticker e esp_sleep fazem parte do ambiente Arduino-ESP32.

## Configuração do Discord

Nas configurações de um canal do Discord, acesse **Integrações → Webhooks**, crie um webhook e copie sua URL.

```cpp
const char* WEBHOOK_URL = "https://discord.com/api/webhooks/SEU_WEBHOOK";
```

Mensagem enviada:

```json
{"content":"🚨 ALERTA! O alarme foi acionado!"}
```

Não publique a URL real do webhook no GitHub. O código de demonstração utiliza `setInsecure()`; para produção, configure a validação do certificado TLS.

## Primeira utilização

1. Ligue o ESP32.
2. Conecte o celular à rede `LC-ALARME`.
3. Informe a senha `12345678`.
4. Acesse `http://192.168.4.1` se o portal não abrir automaticamente.
5. Selecione a rede Wi-Fi local e informe sua senha.
6. Aguarde a conexão e os dois bipes de confirmação.

As credenciais ficam armazenadas para os próximos acionamentos. Recomenda-se alterar a senha padrão do portal.

## Fluxo de funcionamento

```mermaid
flowchart TD
    A[Recebe energia] --> B[Emite um bipe]
    B --> C[LED piscando e conexão Wi-Fi]
    C --> D{Wi-Fi e internet disponíveis?}
    D -- Não --> E[LED apagado e reinicialização]
    E --> A
    D -- Sim --> F[LED aceso]
    F --> G[Envia notificação]
    G --> H{HTTP 2xx?}
    H -- Não --> I[Aguarda e tenta novamente]
    I --> G
    H -- Sim --> J[Emite dois bipes]
    J --> K[Desliga LED e Wi-Fi]
    K --> L[Deep Sleep]
```

## Economia de energia

Após o sucesso do envio, o ESP32 entra em Deep Sleep sem temporizador de despertar. Para disparar novamente o alarme, desligue e religue a alimentação.

O consumo real depende da placa, do regulador e dos LEDs integrados. Para reduzir ainda mais o consumo, pode-se implementar um circuito externo de desligamento automático (power latch).

## Limitações e cuidados

- O programa interrompe os envios após receber HTTP 2xx. Uma resposta perdida pode causar duplicidade; garantia de envio único exige deduplicação no servidor.
- Tentativas ilimitadas de conexão ou envio podem descarregar as pilhas.
- A verificação de internet depende do endpoint `connectivitycheck.gstatic.com/generate_204`.
- O código deve ser validado fisicamente na placa utilizada.
- O projeto não substitui um sistema de segurança certificado.

## Autor

**LC Sistemas**

Instagram: [@br.lcsistemas](https://www.instagram.com/br.lcsistemas/)
