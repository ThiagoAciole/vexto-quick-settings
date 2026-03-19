#!/bin/bash
echo "Removendo Labs Quick Settings..."
sudo make uninstall
sudo gtk-update-icon-cache -f -t /usr/share/icons/hicolor
xfce4-panel -r &
echo "Desinstalação concluída."
