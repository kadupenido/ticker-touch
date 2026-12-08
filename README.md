# ticker-touch

Firmware em **PlatformIO / Arduino** para a placa **ESP32-S3 ES3C35P 3,5"** (LCD ST77922 em QSPI, 320×480, touch). O dispositivo mostra uma **lista de cotações** obtidas na Yahoo Finance, a **hora** sincronizada por NTP (fuso BRT) e permite **incluir ou remover papéis** pela tela sensível ao toque, com interface **LVGL 8**.

## Funcionalidades

- Watchlist de até **16** tickers, persistida na flash (NVS)
- Atualização automática das cotações a cada **~20 s** (com Wi-Fi)
- Relógio **HH:MM** no cabeçalho e indicador **online/offline**
- Formatação de preços e variação no padrão brasileiro (vírgula decimal)
- Lista padrão na primeira gravação: **USD**, **RENT3**, **IBOV**

## Hardware

- Placa: ESP32-S3 com **16 MB** flash e **8 MB** PSRAM (configuração em [`platformio.ini`](platformio.ini))
- Display: **320×480**, backlight e touch integrados
- Pinagem, áudio, SD e detalhes da placa: [`docs/pinout.md`](docs/pinout.md)
- Constantes usadas pelo firmware (LCD/touch): [`src/board_pins.h`](src/board_pins.h)

Bibliotecas principais (via PlatformIO): **ES3C35P** (painel + LovyanGFX), **LVGL**, **ArduinoJson**.

## Pré-requisitos

- [PlatformIO](https://platformio.org/) (CLI ou extensão no VS Code / Cursor)
- Cabo USB na interface **USB Serial/JTAG** do ESP32-S3
- Rede Wi-Fi **2,4 GHz** acessível pela placa

## Primeira execução

1. Copie o template de credenciais:

   ```bash
   cp src/secrets.h.example src/secrets.h
   ```

2. Edite [`src/secrets.h`](src/secrets.h) e defina `WIFI_SSID` e `WIFI_PASSWORD`.

   O arquivo `src/secrets.h` está no [`.gitignore`](.gitignore) — **não** faça commit de senhas.

## Build e gravação

Na raiz do projeto:

```bash
pio run
pio run -t upload
pio device monitor
```

O monitor serial usa **115200** baud (configurado em `platformio.ini`).

### Porta serial

`upload_port` e `monitor_port` ficam comentados em [`platformio.ini`](platformio.ini). Com uma placa ligada, o PlatformIO detecta a porta USB Serial/JTAG sozinho.

Se a gravação falhar ou houver mais de uma placa:

- Liste dispositivos: `ls -la /dev/serial/by-id/`
- Descomente `upload_port` e `monitor_port` e aponte para o caminho `by-id` da placa.

## Uso na tela

| Área | Comportamento |
|------|----------------|
| Cabeçalho | Hora local; ponto verde = dados ao vivo, cinza = offline ou sem cotações |
| Tabela | Colunas **Papel**, **Cotação** (R$), **Var.** (%); verde/vermelho na variação |
| Botão **+** (canto inferior) | Abre painel para digitar o ticker e teclado na tela |
| Coluna **×** | Toque na célula para confirmar **Remover** o papel |
| Lista vazia | Mensagem orientando a tocar em **+** |

Ao incluir um papel novo, o firmware tenta buscar a cotação imediatamente e salva a lista na NVS.

## Regras de símbolos (Yahoo Finance)

A conversão do texto digitado para o caminho da API está em [`src/quotes.cpp`](src/quotes.cpp) (`quotes_configureWatch`):

| Entrada | Caminho Yahoo | Observação |
|---------|---------------|------------|
| `IBOV` | `%5EBVSP` | Índice; preço inteiro, só variação % |
| `USD` ou `DOLAR` | `USDBRL=X` | Rótulo exibido: USD |
| Ticker com `=` (ex. `USDBRL=X`) | usado como está | |
| Ticker terminando em `.SA` | usado como está | Variação em % |
| Outros (ex. `RENT3`, `PETR4`) | `TICKER.SA` | Ações B3; variação em % |

A requisição HTTP usa `https://query1.finance.yahoo.com/v8/finance/chart/...` (intervalo diário). Não há chave de API; o serviço pode mudar ou limitar acesso sem aviso.

## Estrutura do repositório

| Caminho | Descrição |
|---------|-----------|
| [`src/main.cpp`](src/main.cpp) | `setup` / `loop`, task de rede, despacho de atualização da UI |
| [`src/display_lvgl.cpp`](src/display_lvgl.cpp) | Inicialização LGFX, framebuffer em PSRAM, touch → LVGL |
| [`src/ui_quotes.cpp`](src/ui_quotes.cpp) | Tela de cotações (tabela, FAB, teclado, remoção) |
| [`src/ui_theme.cpp`](src/ui_theme.cpp) | Cores e estilos LVGL |
| [`src/app_status.cpp`](src/app_status.cpp) | Wi-Fi, NTP, ciclo de fetch, estado de conexão |
| [`src/quotes.cpp`](src/quotes.cpp) | HTTP, JSON e formatação pt-BR |
| [`src/watchlist.cpp`](src/watchlist.cpp) | CRUD da lista em RAM |
| [`src/watchlist_store.cpp`](src/watchlist_store.cpp) | Persistência JSON em Preferences |
| [`src/board_pins.h`](src/board_pins.h) | Resolução e pinos LCD/touch |
| [`src/secrets.h.example`](src/secrets.h.example) | Modelo Wi-Fi |
| [`include/lv_conf.h`](include/lv_conf.h) | Configuração LVGL (16 bpp, PSRAM) |
| [`platformio.ini`](platformio.ini) | Ambiente `esp32-s3-devkitc-1` e dependências |

## Documentação adicional

- [Arquitetura do firmware](docs/arquitetura.md) — tarefas FreeRTOS, módulos e fluxo de dados
- [Pinout da placa](docs/pinout.md) — GPIO, áudio ES8311, SDMMC, restauração do firmware de fábrica

## Avisos

- **Yahoo Finance**: endpoint não oficial; cotações podem falhar intermitentemente (`NoData` no indicador).
- **TLS**: conexões HTTPS usam `setInsecure()` (sem verificação do certificado).
- **Firmware de fábrica**: gravar este projeto substitui o demo original da placa; veja a seção *Dump* em [`docs/pinout.md`](docs/pinout.md) para restaurar a imagem lida da flash, se necessário.

## Licença

[MIT](LICENSE).