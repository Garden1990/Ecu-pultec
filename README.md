# Pultec-1A Lilac Pro (v3.0)

Plugin ecualizador **VST3 (64 bits)** de **Lilac Audio** inspirado en la topologia pasiva a valvulas tipo Pultec EQP-1A / MEQ-5.

## Compilacion automatica en GitHub Actions (.VST3 + Instalador .EXE)
Cada `push` o ejecucion manual (`workflow_dispatch`) en GitHub Actions:
1. Descarga JUCE 8 y compila el plugin en Windows x64 (`Release`).
2. Empaqueta el `.vst3` directo en ZIP.
3. Genera automaticamente el instalador **`Instalador_Pultec-1A_Lilac_Pro_v3.0_x64.exe`** con Inno Setup (64 bits, con selector de ruta de guardado y desinstalador).

Ambos archivos aparecen listos para descargar en la pestana **Actions** dentro del artefacto `Pultec-1A-Lilac-Pro-v3.0-Windows-x64-Installer-and-VST3`.

## Compilacion local de Inno Setup (opcional)
Si ya tienes el `.vst3` compilado en `build\PultecLilacPro_artefacts\Release\VST3\Pultec-1A Lilac Pro.vst3`, tambien puedes compilar `Crear_Instalador_Pultec.iss` directamente en tu PC con Inno Setup 6.
