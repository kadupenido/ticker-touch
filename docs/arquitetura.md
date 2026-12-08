# Arquitetura do firmware

Visão técnica do firmware **ticker-touch** para quem for alterar o código. Entrada do projeto: [README.md](../README.md). Hardware: [pinout.md](pinout.md).

## Visão geral

O firmware divide o trabalho entre o **loop Arduino** (tipicamente core 0) e uma **task FreeRTOS** de rede no **core 1**. A UI roda em **LVGL 8** com atualização de tela fullscreen via sprite LovyanGFX e buffer de desenho alocado na **PSRAM**.

```mermaid
flowchart TB
  subgraph core0 [Core0_loop_Arduino]
    loop[loop LVGL tick e ui refresh]
    ui[ui_quotes ui_theme]
    disp[display_lvgl]
    loop --> disp
    loop --> ui
  end
  subgraph core1 [Core1_FreeRTOS]
    net[app_status_network_task]
    net --> wifi[WiFi e NTP]
    net --> fetch[quotes_fetchOne HTTP]
    net --> wl[watchlist mutex]
  end
  wl --> ui
  fetch --> Yahoo[query1.finance.yahoo.com]
  prefs[(NVS Preferences ticker-touch watchlist)]
  wl --> prefs
```

## Inicialização (`setup`)

Ordem em [`src/main.cpp`](../src/main.cpp):

1. Serial 115200
2. `watchlist_init()` — mutex, carga da NVS ou defaults (USD, RENT3, IBOV)
3. `app_status_init()` — estado de conexão
4. `display_lvgl_init()` — painel, sprite, LVGL, touch
5. `ui_theme_apply()` + `ui_quotes_create()`
6. `xTaskCreatePinnedToCore(..., app_status_network_task, ..., 1)` — prioridade 1 no core 1

Se o display falhar, o `setup` retorna cedo e a UI não sobe.

## Loop principal (`loop`)

| Etapa | Intervalo / gatilho | Função |
|-------|---------------------|--------|
| Tick LVGL | ~5 ms | `display_lvgl_tick`, `lv_timer_handler` |
| Refresh estrutural | `UiRefreshKind::Structure` | `ui_quotes_rebuild()` — linhas da tabela |
| Refresh valores | `Values` ou flag suja | `ui_quotes_update_values()` |
| Cabeçalho | `Header` ou a cada 1 s | `ui_quotes_sync_header()` — relógio e ponto de conexão |

`app_take_ui_refresh()` consome um pedido pendente por ciclo. A prioridade ao **empilhar** pedidos em [`app_status.cpp`](../src/app_status.cpp) é: **Structure** > **Values** > **Header** (valor numérico maior vence).

## Task de rede (`app_status_network_task`)

Loop infinito no core 1:

1. **`connect_wifi()`** — modo STA, timeout ~20 s; em falha, marca cabeçalho e espera 5 s
2. **`sync_clock()`** — `configTzTime("BRT3", ...)` até 15 tentativas
3. A cada **20 s** (`REFRESH_MS`), com mutex da watchlist:
   - `quotes_fetchOne()` para cada entrada
   - Define `AppConnStatus::Live` ou `NoData`
4. Marca `app_mark_ui_values()` e `g_values_dirty`

Wi-Fi e HTTP **não** rodam no `loop`; apenas esta task acessa a rede para cotações.

## Módulos

### `display_lvgl`

- Instância global `LGFX` + `LGFX_Sprite` fullscreen ([`display_lvgl.cpp`](../src/display_lvgl.cpp))
- Framebuffer LVGL: `SCREEN_W × SCREEN_H` pixels em PSRAM; `full_refresh = 1`
- Flush: copia o buffer para o sprite e `pushSprite`
- Touch: `lcd.getTouch` → driver de ponteiro LVGL
- Pinos e resolução: [`board_pins.h`](../src/board_pins.h)

### `ui_quotes` / `ui_theme`

- Layout em coluna: cabeçalho (relógio + dot), tabela ou estado vazio, FAB
- Tabela LVGL: cabeçalho + uma linha por ticker; desenho customizado para cores de variação
- Sheet modal: textarea + teclado LVGL; **Incluir** chama `watchlist_add`, fetch imediato do novo ticker, `watchlist_save` (via add), rebuild
- Remoção: célula com `LV_SYMBOL_CLOSE` → msgbox → `watchlist_remove_at` + rebuild
- Tema claro (Montserrat 12–18) em [`ui_theme.cpp`](../src/ui_theme.cpp)

### `quotes`

- **`quotes_configureWatch`**: label, `yahooPath`, flags `integerPrice` / `percentOnly`
- **`quotes_fetchOne`**: `WiFiClientSecure` + `HTTPClient`, parse ArduinoJson do endpoint chart v8
- Preço: `regularMarketPrice`; variação: `regularMarketChangePercent` ou cálculo vs `chartPreviousClose`
- **`quotes_formatBrPrice`** / **`quotes_formatChangePct`**: vírgula como separador decimal na UI

### `watchlist` / `watchlist_store`

- Array global `g_watches[WATCHLIST_MAX]` (`WATCHLIST_MAX = 16`)
- Validação de ticker: alfanumérico + `.`, `=`, `^`; máx. 12 caracteres
- NVS namespace `ticker-touch`, chave `watchlist`: JSON array de strings (só os labels); ao carregar, reconfigura cada item com `quotes_configureWatch`

### `app_status`

- Estado global: `g_wifi`, `g_ntp`, `AppConnStatus`
- Sinais voláteis para a UI: `g_values_dirty`, `g_ui_pending`
- API pública em [`app_status.h`](../src/app_status.h)

## Concorrência

| Recurso | Proteção |
|---------|----------|
| `g_watches` / `g_watch_count` | `watchlist_mutex()` em fetch na task de rede, leituras na UI, add/remove |
| Flags de UI | `volatile` + escrita na task de rede, leitura no `loop` |

Evite chamadas longas de rede ou alteração da lista **sem** o mutex. A UI só lê/escreve a watchlist em trechos curtos com `xSemaphoreTake` / `Give`.

Inclusão na UI chama `quotes_fetchOne` **no core 0** (uma vez, com mutex) para feedback rápido; o ciclo de 20 s na task continua atualizando todos.

## Configuração LVGL

Arquivo [`include/lv_conf.h`](../include/lv_conf.h):

- Cor **16 bpp**, `LV_COLOR_16_SWAP`
- Alocador customizado em **PSRAM** (`LV_MEM_CUSTOM`)
- Widgets: label, btn, btnmatrix, textarea, keyboard, msgbox, table, flex
- Fontes Montserrat 12–18; tema default claro

`build_flags` em `platformio.ini`: `-D LV_CONF_INCLUDE_SIMPLE` e `-I include`.

## Dependências (`platformio.ini`)

| Pacote | Papel |
|--------|--------|
| `jasonbolach/ES3C35P` | Definição da placa 3,5", `LGFX_ES3C35P.hpp`, driver ST77922 QSPI e touch |
| `lvgl/lvgl@~8.3.11` | Toolkit de UI |
| `bblanchon/ArduinoJson@^7.0.0` | Parse da resposta Yahoo e serialização da watchlist |

Framework **Arduino** sobre **espressif32**; board `esp32-s3-devkitc-1` com `qio_opi`, partição `default_16MB.csv`, USB CDC no boot.

## Extensões comuns

- **Outro fuso**: alterar string em `sync_clock()` (`BRT3`)
- **Intervalo de cotações**: `REFRESH_MS` em `app_status.cpp`
- **Nova fonte de dados**: substituir `quotes_fetchOne` mantendo `QuoteState` / formatação na UI
- **Pinos diferentes**: alinhar [`board_pins.h`](../src/board_pins.h) com [pinout.md](pinout.md) e a lib ES3C35P