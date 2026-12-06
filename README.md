# RBXExecutor (bench kit)

Executor Windows (EXE) + DLL injetada para Roblox com ESP (box/nome/vida/distância) e console de comandos.

## O que vem
- `RBXExecutor.exe` — injector. Acha `RobloxPlayerBeta.exe`, injeta `rbx_executor.dll` via `LoadLibraryW`.
- `rbx_executor.dll` — hook DXGI Present (overlay D3D11), ESP de jogadores, console com comandos.

## Build (gera o .exe)
Requer: Visual Studio 2022 (Desktop C++) + CMake 3.20+.

```bat
build.bat
```

Saída: `build\Release\RBXExecutor.exe` e `build\Release\rbx_executor.dll`.

## Uso
1. Abra o Roblox e entre em um jogo.
2. Rode `RBXExecutor.exe` como Administrador (mesma pasta do `rbx_executor.dll`).
3. Hotkeys in-game:
   - `INSERT` — mostra/oculta overlay
   - `F1` — liga/desliga ESP
   - `F2` — liga/desliga boxes
   - `F3` — liga/desliga nomes/vida
   - `END` — desinjeta e limpa

## Console/comandos (na janela do console da DLL)
- `speed <n>` — walkspeed local
- `jump <n>` — jumppower local
- `esp on|off`
- `boxes on|off`
- `names on|off`
- `unload`

## Offsets (obrigatório atualizar por build do Roblox)
Todos os offsets ficam em `src/offsets.hpp`. Quando o Roblox atualizar, o ESP pode parar de ler até você preencher os RVAs.

Como preencher:
1. Abra `RobloxPlayerBeta.exe` no ReClass.NET/CE.
2. Ache o ponteiro do `VisualEngine` e do `DataModel` (RVA a partir do módulo base).
3. Confirme a cadeia: `DataModel -> Players -> LocalPlayer -> Character -> Humanoid/Head(HRP)`.
4. Atualize os `k*` marcados com `FILL`.
5. Recompile.

## Nota de segurança da sua máquina
Rode em VM/conta de teste. Hook global de processo de jogo e injeção são operações invasivas; anti-cheat pode derrubar a sessão.
