# Vexto Quick Settings

Um plugin moderno de configurações rápidas para o painel do XFCE, integrado com os backends nativos do Linux.

## Funcionalidades
- **Rede**: Exibe SSID do Wi-Fi ou estado da Ethernet via `libnm`.
- **Áudio**: Controle de volume real e sincronizado via `libpulse`.
- **Bateria**: Monitoramento de carga e percentual via `libupower-glib`.
- **Bluetooth**: Detecção de estado via GDBus do BlueZ.
- **Visual**: Popup escuro (grafite), arredondado e sem decoração.

## Dependências
Para compilar, você precisa das seguintes bibliotecas de desenvolvimento:
```bash
sudo apt install libxfce4panel-2.0-dev libxfce4ui-2-dev libgtk-3-dev libnm-dev libpulse-dev libupower-glib-dev libdbus-1-dev
```

## Instalação
Basta rodar o script automatizado:
```bash
bash install.sh
```

## Arquitetura
O plugin segue um modelo modular inspirado no `vexto-launcher`:
- `src/core/`: Ciclo de vida do plugin no painel.
- `src/components/`: Gerenciamento do Popup e Widgets.
- `src/utils/`: Drivers de integração com o hardware do sistema.
- `data/`: Estilização CSS e definições `.desktop`.
