#!/bin/bash
# spielstand_ansehen.sh - zeigt einen Spielstand (.GAM) der Schicksalsklinge als Text (Linux/macOS).
# Aufruf: bash spielstand_ansehen.sh PFAD/ZUM/SPIEL.GAM   (Ergebnis zusaetzlich als .txt neben diesem Skript)
HIER="$(cd "$(dirname "$0")" && pwd)"
if [ -z "${1:-}" ]; then
	echo "Aufruf: bash spielstand_ansehen.sh PFAD/ZUM/SPIEL.GAM"
	exit 1
fi
exec python3 "$HIER/spielstand_ansehen.py" "$@" --datei
